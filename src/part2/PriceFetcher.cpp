#include "PriceFetcher.h"
#include <cstdlib>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>
#include <memory>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace std;

namespace fre {
// N must be between 30 and 60
bool validN(int N)
{
    return N >= 30 && N <= 60;
}

namespace {
// Ignore a bad ticker, but stop a batch when the service rejects all requests.
struct RequestError : runtime_error {
    using runtime_error::runtime_error;
};

struct TransferError : runtime_error {
    using runtime_error::runtime_error;
};

bool validDate(const string& date)
{
    if (date.size() != 10 || date[4] != '-' || date[7] != '-' ||
        date.find_first_not_of("0123456789-") != string::npos ||
        count(date.begin(), date.end(), '-') != 2) return false;
    const int y = stoi(date.substr(0, 4));
    const int m = stoi(date.substr(5, 2));
    const int d = stoi(date.substr(8, 2));
    const bool leap = y % 4 == 0 && (y % 100 != 0 || y % 400 == 0);
    const int lengths[] = {31, leap ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return y > 0 && m > 0 && m <= 12 && d > 0 && d <= lengths[m - 1];
}

void checkCurl(CURLcode status)
{
    if (status != CURLE_OK)
        throw RequestError(string("EODHD request failed: ") + curl_easy_strerror(status));
}

size_t write_data2(char* ptr, size_t size, size_t count, void* data) noexcept
{
    if (!size || count > numeric_limits<size_t>::max() / size) return 0;
    const size_t bytes = size * count;
    try {
        static_cast<string*>(data)->append(ptr, bytes);
        return bytes;
    } catch (...) {
        return 0; // Tell libcurl the write failed. Do not throw through C code.
    }
}
} // namespace

string PriceFetcher::read_api_token(const string& filename) const
{
    ifstream fin(filename);
    string token;
    if (!(fin >> token)) throw runtime_error("Cannot read the API token. Check EODHD_TOKEN_FILE.");
    return token;
}

string PriceFetcher::build_request_url(const string& symbol) const
{
    unique_ptr<char, decltype(&curl_free)> token(curl_easy_escape(handle, api_token.c_str(), 0), curl_free);
    if (!token) throw RequestError("Cannot prepare EODHD request.");
    return url_common + symbol + ".US?from=" + start_date + "&to=" + end_date +
           "&period=d&order=a&fmt=csv&api_token=" + token.get();
}

void PriceFetcher::set_common_curl_options(const string& requestUrl)
{
    checkCurl(curl_easy_setopt(handle, CURLOPT_URL, requestUrl.c_str()));
    checkCurl(curl_easy_setopt(handle, CURLOPT_USERAGENT, "FRE6883-EventStudy/1.0"));
    checkCurl(curl_easy_setopt(handle, CURLOPT_SSL_VERIFYPEER, 1L));
    checkCurl(curl_easy_setopt(handle, CURLOPT_SSL_VERIFYHOST, 2L));
    checkCurl(curl_easy_setopt(handle, CURLOPT_CONNECTTIMEOUT, 10L));
    checkCurl(curl_easy_setopt(handle, CURLOPT_TIMEOUT, 30L));
}

void PriceFetcher::fetch_data_to_memory(const string& symbol, vector<string>& dates, vector<double>& prices)
{
    string body;
    set_common_curl_options(build_request_url(symbol));
    checkCurl(curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, write_data2));
    checkCurl(curl_easy_setopt(handle, CURLOPT_WRITEDATA, &body));
    ++apiCalls;
    const auto statusCode = curl_easy_perform(handle);
    if (statusCode == CURLE_OPERATION_TIMEDOUT || statusCode == CURLE_RECV_ERROR)
        throw TransferError("price transfer interrupted");
    checkCurl(statusCode);
    long status = 0;
    checkCurl(curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &status));
    if (status == 404) throw runtime_error("ticker unavailable (HTTP 404)");
    if (status == 401) throw RequestError("EODHD access denied (HTTP 401). Check the API token and restart after changing it.");
    if (status == 402) throw RequestError("EODHD daily quota exhausted (HTTP 402). Retry after the daily reset.");
    if (status == 403) throw RequestError("EODHD access denied (HTTP 403). Check subscription permissions. Restart if changing tokens.");
    if (status == 429) throw RequestError("EODHD rate limit reached (HTTP 429). Retry later.");
    if (status >= 500) throw TransferError("temporary EODHD server error (HTTP " + to_string(status) + ")");
    if (status != 200) throw RequestError("EODHD returned HTTP " + to_string(status));
    parse_data(body, dates, prices);
}

// Date, Open, High, Low, Close, Adjusted_close, Volume
void PriceFetcher::parse_data(const string& rawData, vector<string>& dates, vector<double>& prices) const
{
    istringstream input(rawData);
    string line;
    while (getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
        if (line.empty()) continue;
        if (dates.empty() && line == "Date,Open,High,Low,Close,Adjusted_close,Volume") continue;
        if (line == "[]") throw runtime_error("no prices returned");
        if (dates.empty() && !isdigit(static_cast<unsigned char>(line.front())))
            throw RequestError("EODHD did not return price data. Check API access.");
        if (count(line.begin(), line.end(), ',') != 6) throw runtime_error("invalid daily CSV row");
        const string date = line.substr(0, line.find(','));
        if (!validDate(date) || (!dates.empty() && dates.back() >= date))
            throw runtime_error("invalid, duplicate or unordered trading date");
        const auto last = line.rfind(',');
        const auto first = line.rfind(',', last - 1) + 1;
        const string value = line.substr(first, last - first);
        char* end = nullptr;
        const double close = strtod(value.c_str(), &end);
        const bool valid = end == value.c_str() + value.size() && isfinite(close) && close > 0;
        dates.push_back(date);
        prices.push_back(valid ? close : 0.0); // Keep the date so IWV gaps cannot become holidays.
    }
    if (dates.empty()) throw runtime_error("no prices returned");
}

// constructor
PriceFetcher::PriceFetcher(const string& apiTokenFile_,
                            const string& startDate_,
                            const string& endDate_)
    : api_token_file(apiTokenFile_),
      url_common("https://eodhd.com/api/eod/"),
      start_date(startDate_),
      end_date(endDate_),
      handle(NULL), apiCalls(0)
    {
        api_token = read_api_token(api_token_file);
        checkCurl(curl_global_init(CURL_GLOBAL_ALL));
        handle = curl_easy_init();
        if (!handle) {
            curl_global_cleanup();
            throw runtime_error("Curl init failed!");
        }
    }

PriceFetcher::~PriceFetcher()
{
    if (handle) {
        curl_easy_cleanup(handle);
        handle = NULL;
    }
    curl_global_cleanup();
}

// Commit the benchmark only if the entire calendar is usable.
void PriceFetcher::setBenchmarkHistory(const vector<string>& dates, const vector<double>& prices)
{
    if (dates.empty() || dates.size() != prices.size())
        throw invalid_argument("IWV dates and prices must be nonempty and aligned.");
    map<string, double> validated;
    for (size_t i = 0; i < dates.size(); ++i) {
        if (!validDate(dates[i]) || (i && dates[i - 1] >= dates[i]))
            throw invalid_argument("IWV dates must be valid and strictly increasing.");
        if (!isfinite(prices[i]) || prices[i] <= 0)
            throw invalid_argument("Invalid IWV adjusted close on " + dates[i]);
        validated.emplace(dates[i], prices[i]);
    }
    iwvDates = dates;
    iwvPrices.swap(validated);
    windows.clear();
}

// Download IWV prices once.
bool PriceFetcher::fetchBenchmark()
{
    if (iwvDates.size() > 0) return true;
    vector<string> dates;
    vector<double> prices;

    // trying to fetch IWV data from the API
    try {
        fetch_data_to_memory("IWV", dates, prices);
        setBenchmarkHistory(dates, prices);
    } catch (const exception& e) {
        cerr << "IWV download failed: " << e.what() << endl;
        return false; //download failed
    }

    return true;  //download successful
}

// Building one stock's price window (2N+1 days)
PriceWindow PriceFetcher::makeWindow(const Stock& stock, const TradingCalendar& cal, int N) const
{
    PriceWindow w;
    w.day0 = stock.getDay0();
    int c = cal.indexOf(w.day0);

    // check for error
    if (!validN(N)) w.errorMessage = "invalid window size";
    else if (failed.count(stock.getTicker())) w.errorMessage = failed.at(stock.getTicker()); //Download failed
    else if (c < 0) w.errorMessage = "Day 0 is not a trading day in the IWV calendar";
    else if (c - N < 0) w.errorMessage = "not enough trading days before Day 0";
    else if (c + N >= cal.size()) w.errorMessage = "not enough trading days after Day 0";

    // error --> invalid window = skip
    if (w.errorMessage != "") return w;

    const map<string, double>& history = stock.getPriceHistory();

    // loop over the window dates to collect stock and IWV prices
    for (int k = c - N; k <= c + N; k++) {
        string date = cal.dayAt(k);

        if (static_cast<size_t>(k) >= iwvDates.size() || iwvDates[k] != date) {
            w.errorMessage = "trading dates do not match IWV";
            return w;
        }
        if (history.count(date) == 0 || iwvPrices.count(date) == 0) {
            w.errorMessage = "missing or bad price on " + date;
            return w;
        }

        // date: stock price, IWV price
        w.tradingDates.push_back(date);
        w.stockPrices.push_back(history.at(date));
        w.iwvPrices.push_back(iwvPrices.at(date));
    }
    w.valid = true;
    return w;
}

// makeWindow for all stock in one group (general)
void PriceFetcher::fetchGroup(map<string, Stock>& group, const TradingCalendar& cal, int N, int& valid)
{
    size_t processed = 0;
    int consecutiveErrors = 0;
    for (map<string, Stock>::iterator itr = group.begin(); itr != group.end(); itr++) {
        Stock& stock = itr->second;
        string ticker = stock.getTicker();

        if (stock.getPriceHistory().empty()) {
            string symbol = ticker;

            // change ticker format: replace '.' with '-'
            for (int i = 0; i < (int)symbol.size(); i++)
                if (symbol[i] == '.') symbol[i] = '-';

            vector<string> dates;
            vector<double> prices;

            try {
                fetch_data_to_memory(symbol, dates, prices);
                consecutiveErrors = 0;
                for (int i = 0; i < (int)dates.size(); i++)
                    if (prices[i] > 0) stock.setAdjustedClose(dates[i], prices[i]);
                if (stock.getPriceHistory().empty()) throw runtime_error("no valid prices");
            } catch (const RequestError& e) {
                throw RequestError(ticker + ": " + e.what());
            } catch (const TransferError& e) {
                failed[ticker] = e.what();
                if (++consecutiveErrors >= 5)
                    throw RequestError("Repeated transfer failures. Check the connection and retry option 1.");
            } catch (const runtime_error& e) {
                consecutiveErrors = 0;
                failed[ticker] = e.what();
            }
        }

        ++processed;
        if (processed % 100 == 0 || processed == group.size())
            cout << "  " << stock.getGroup() << " processed: " << processed << "/" << group.size() << endl;
        // build and store stock price window
        windows[ticker] = makeWindow(stock, cal, N);
        if (windows[ticker].valid) valid++;
        else cout << "Warning: " << ticker << " skipped: " << windows[ticker].errorMessage << endl;
    }
}


// for all groups (Beat, Meet, Miss)
void PriceFetcher::fetchAll(GroupingResult& grouped, const TradingCalendar& cal, int N)
{
    if (!validN(N)) throw invalid_argument("N must be between 30 and 60.");
    if (iwvDates.empty()) throw runtime_error("Load IWV before retrieving stock prices.");
    int valid = 0;
    failed.clear(); // Retry failed downloads on the next run, keeping successful histories.
    windows.clear();                        // remove windows from the previous N
    try {
        fetchGroup(grouped.beatStocks, cal, N, valid);
        fetchGroup(grouped.meetStocks, cal, N, valid);
        fetchGroup(grouped.missStocks, cal, N, valid);
    } catch (const RequestError&) {
        cout << "Stopped after " << apiCalls << " API requests this session. "
             << "Completed histories remain cached." << endl;
        throw;
    }
    cout << "N = " << N << ": " << valid << " stocks have 2N+1 prices. API calls so far: " << apiCalls << endl;
}

// Return one stock's price window
const PriceWindow& PriceFetcher::getPriceWindow(const string& ticker) const
{
    if (windows.count(ticker) == 0) return noWindow;
    return windows.at(ticker);
}

// Return valid tickers in a group
vector<string> PriceFetcher::getValidTickers(const map<string, Stock>& group) const
{
    vector<string> tickers;
    for (map<string, Stock>::const_iterator itr = group.begin(); itr != group.end(); itr++)
        if (getPriceWindow(itr->first).valid) tickers.push_back(itr->first);
    return tickers;
}


}
