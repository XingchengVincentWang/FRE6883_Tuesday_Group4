// FRE-GY 6883, Group 4. Part 4 integrates the earnings, pricing and statistics modules.
// AI assistance: Codex helped with integration and testing. The course ONNX model
// is used only for unknown release times. Known labels are checked separately.
#include "Bootstrap.h"
#include "Day0.h"
#include "GnuPlot.h"
#include "PriceFetcher.h"
#include "SectorData.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
using namespace fre;
using namespace std;

const array<string, 3> names = {"Beat", "Meet", "Miss"};
using StockMap = map<string, Stock>;

struct PlotOption {
    string label;
    size_t column;
};

// The menu lists CAAR first. The result matrix stores AAR, AAR STD, CAAR, CAAR STD.
const array<PlotOption, 4> plots{{
    {"Avg CAAR", 2}, {"STD CAAR", 3}, {"Avg AAR", 0}, {"STD AAR", 1}
}};

bool readNumber(const string& prompt, int low, int high, int& number)
{
    string line;
    while (cout << prompt && getline(cin, line)) {
        istringstream input(line);
        char extra;
        if ((input >> number) && !(input >> extra) && number >= low && number <= high)
            return true;
        cout << "Please enter an integer from " << low << " to " << high << ".\n";
    }
    return false;
}

string uppercase(string text)
{
    for (char& c : text)
        c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    return text;
}

string readWord(const string& prompt)
{
    string line, word, extra;
    while (cout << prompt && getline(cin, line)) {
        istringstream input(line);
        if ((input >> word) && !(input >> extra)) return uppercase(word);
        cout << "Please enter a single value.\n";
    }
    return {}; // EOF
}

optional<size_t> readGroup()
{
    for (;;) {
        const auto group = readWord("Enter Group (Beat, Meet, Miss) Name: ");
        if (group.empty()) return nullopt;
        for (size_t i = 0; i < names.size(); ++i)
            if (group == uppercase(names[i])) return i;
        cout << "Invalid group. Choose Beat, Meet or Miss.\n";
    }
}

template<typename T>
void printSeries(const string& label, const vector<T>& series, int columns)
{
    cout << '\n' << label << ":\n" << fixed << setprecision(3);
    for (size_t i = 0; i < series.size(); ++i) {
        cout << setw(12) << series[i];
        if ((i + 1) % columns == 0 || i + 1 == series.size()) cout << '\n';
    }
}

void printTable(const string& name, const vector<int>& days, const Vector& mean,
                const Vector& sd, const SignificanceResult& sig)
{
    cout << '\n' << name << " significance (95% CI, resampling runs=" << BootstrapCount
         << ", event window N=" << days.size() / 2 << ")\n"
         << setw(5) << "Day" << setw(13) << "Mean(%)" << setw(13) << "STD(%)"
         << setw(13) << "t-stat" << setw(14) << "CI Low(%)" << setw(14) << "CI High(%)"
         << '\n' << fixed << setprecision(4);
    for (size_t i = 0; i < days.size(); ++i) {
        cout << setw(5) << days[i] << setw(13) << 100 * mean[i] << setw(13) << 100 * sd[i]
             << setw(13);
        if (isfinite(sig.tStat[i])) cout << sig.tStat[i];
        else cout << "N/A";
        cout << setw(14) << 100 * sig.ciLower[i] << setw(14) << 100 * sig.ciUpper[i] << '\n';
    }
}

Vector percentages(Vector values)
{
    for (double& value : values) value *= 100;
    return values;
}

void showGroup(const StudyResult& result, size_t group)
{
    const auto& g = result.groups[group];
    const string labels[] = {"Avg AARs", "AARs STD", "Avg CAARs", "CAARs STD"};
    for (size_t i = 0; i < 4; ++i) {
        printSeries(labels[i] + " for Group " + uppercase(names[group]) + " (%)",
                    percentages(result.resultMatrix[group][i]), 11);
    }
    printTable("AAR", result.days, g.expectedAAR, g.aarStd, g.aarSignificance);
    printTable("CAAR", result.days, g.expectedCAAR, g.caarStd, g.caarSignificance);
}

void showPlot(const StudyResult& result, const PlotOption& option)
{
    if (result.resultMatrix.size() != names.size())
        throw invalid_argument("Plotting requires Beat, Meet and Miss.");

    vector<double> xData(result.days.begin(), result.days.end());
    vector<vector<double>> ySeries;
    for (const auto& group : result.resultMatrix)
        ySeries.push_back(percentages(group.at(option.column)));

    Gnuplot plotter(option.label + " - Timing-Adjusted Day 0 (Report Time + ONNX Model)",
                    "Relative Trading Day", option.label + " (%)", xData, ySeries);
    if (!plotter.plot())
        throw runtime_error("Check the plot data, gnuplot and the X11 connection.");
}

// Build one row per complete stock window. Each row contains 2N returns.
Matrix buildPool(const StockMap& stocks, const PriceFetcher& prices, int n)
{
    Matrix pool;
    const auto length = static_cast<size_t>(2 * n + 1);
    for (const auto& ticker : prices.getValidTickers(stocks)) {
        const auto& w = prices.getPriceWindow(ticker);
        if (w.stockPrices.size() != length || w.iwvPrices.size() != length ||
            w.tradingDates.size() != length || w.tradingDates[n] != w.day0 ||
            w.day0 != stocks.at(ticker).getDay0())
            throw runtime_error("Inconsistent price window for " + ticker);
        pool.push_back(abnormalReturns(w.stockPrices, w.iwvPrices));
    }
    return pool;
}

struct Study {
    GroupingResult& stocks;
    const array<const StockMap*, 3> groups{&stocks.beatStocks, &stocks.meetStocks, &stocks.missStocks};
    unique_ptr<PriceFetcher> prices;
    TradingCalendar calendar;
    TimingPredictions predictions;
    int windowN = 0;
    optional<StudyResult> result;

    explicit Study(GroupingResult& grouped) : stocks(grouped) {}

    void initialize()
    {
        if (prices) return;
        const char* path = getenv("EODHD_TOKEN_FILE");
        if (!path || !*path) path = "api_token.txt";

        // The announcements span May to September 2026. Count sessions using IWV.
        auto market = make_unique<PriceFetcher>(path, "2026-01-01", "2026-12-31");
        cout << "Fetching IWV daily prices..." << endl;
        if (!market->fetchBenchmark())
            throw runtime_error("Cannot load IWV. Check the API token and connection.");
        const auto& dates = market->getIWVDates();
        if (dates.empty() || adjacent_find(dates.begin(), dates.end(), greater_equal<string>()) != dates.end())
            throw runtime_error("IWV dates must be nonempty and strictly increasing.");
        calendar.setDays(dates);
        unique_ptr<AnnouncementTimingModel> model;
        try {
            model = make_unique<AnnouncementTimingModel>("model/announcement_timing_model.onnx");
        } catch (const exception&) {
            cerr << "Warning: cannot load the ONNX model. Unknown report times will use "
                    "the announcement date or the next open session.\n";
        }
        assignDay0(stocks, calendar, model.get(), &predictions);
        prices = std::move(market);
    }

    void run(int n)
    {
        result.reset(); // A failed recalculation must not expose a previous study.
        windowN = 0;
        initialize();
        if (calendar.size() < 2 * n + 1)
            throw runtime_error("Not enough IWV trading days for this window.");

        cout << "Fetching stock daily prices and preparing windows, N = " << n << "..." << endl;
        prices->fetchAll(stocks, calendar, n);
        windowN = n; // Price diagnostics are useful even if too few stocks qualify for bootstrap.

        cout << "\nEvent Coverage\n"
             << "Group      Candidates    Complete\n";
        array<Matrix, 3> pools;
        for (size_t i = 0; i < groups.size(); ++i) {
            pools[i] = buildPool(*groups[i], *prices, n);
            cout << left << setw(8) << names[i] << right << setw(13) << groups[i]->size()
                 << setw(12) << pools[i].size() << '\n';
        }
        if (any_of(pools.begin(), pools.end(), [](const Matrix& pool) { return pool.size() < BootstrapSize; }))
            throw runtime_error("Each group needs at least 30 complete stocks. Check prices or reduce N.");

        cout << "Bootstrap configuration: runs=" << BootstrapCount
             << ", sample size=" << BootstrapSize << " per group\n";
        result = runEventStudy(pools[0], pools[1], pools[2], n);
        cout << "AAR and CAAR calculations complete.\n";
    }

    void showBadPrices(size_t index) const
    {
        const auto& group = *groups[index];
        cout << "\nPrice check for " << names[index] << " (N = " << windowN << ")\n";
        size_t bad = 0;
        for (const auto& entry : group) {
            const auto& w = prices->getPriceWindow(entry.first);
            if (w.valid) continue;
            cout << entry.first << " - " << w.errorMessage << '\n';
            ++bad;
        }
        if (!bad) cout << "No stocks with bad prices found.\n";
        cout << "Incomplete price windows: " << bad << " of " << group.size() << '\n';
    }

    void showStock(const string& ticker, const vector<EarningsRecord>& earnings) const
    {
        const Stock* stock = nullptr;
        for (const auto* group : groups) {
            const auto it = group->find(ticker);
            if (it != group->end()) {
                stock = &it->second;
                break;
            }
        }
        if (!stock) {
            const auto found = find_if(earnings.begin(), earnings.end(),
                [&](const EarningsRecord& row) { return row.ticker == ticker; });
            if (found == earnings.end()) cout << "Ticker not found: " << ticker << '\n';
            else cout << ticker << " was excluded as a sector outlier.\n";
            return;
        }
        cout << fixed << setprecision(4)
             << "\nTicker: " << ticker
             << "\nSector: " << stock->getSector()
             << "\nOriginal Announcement Date: " << stock->getAnnouncementDate()
             << "\nEffective Day 0: " << (result && !stock->getDay0().empty() ? stock->getDay0() : "N/A")
             << "\nReport Time: " << stock->getReportTime();
        if (result) {
            const string& date = stock->getAnnouncementDate();
            const bool open = calendar.indexOf(date) >= 0;
            const bool sameDay = stock->getDay0() == date;
            cout << "\nDay 0 Rule: " << (stock->getDay0().empty() ? "No available session" :
                                         sameDay ? "SameTradingDay" : "NextTradingDay");
            if (!open) cout << " (market closed on the announcement date)";
            if (stock->getReportTime() != "Unknown") {
                cout << "\nTiming Source: Observed report time";
            } else {
                const auto it = predictions.find(ticker);
                if (it == predictions.end()) {
                    cout << "\nTiming Source: Announcement date fallback (model unavailable)";
                } else {
                    const auto& prediction = it->second;
                    cout << "\nONNX Prediction: " << prediction.predictedReportTime << " ("
                         << setprecision(2) << 100 * prediction.confidenceProbability << "% confidence)";
                    if (prediction.confidenceProbability >= CONFIDENCE_THRESHOLD)
                        cout << "\nTiming Source: ONNX timing model";
                    else
                        cout << "\nTiming Source: Announcement date fallback (confidence below 65%)";
                }
            }
        }
        cout << setprecision(4) << "\nEarning Period Ending: " << stock->getPeriodEnding()
             << "\nEarning Estimate: " << stock->getEstimatedEPS()
             << "\nReported Earning Per Share: " << stock->getReportedEPS()
             << "\nEarning Surprise: $" << stock->getSurprise()
             << "\nEarning Surprise Percentage: " << setprecision(4) << stock->getSurprisePercentage() << "%"
             << "\nGroup: " << stock->getGroup() << '\n';
        if (!result) {
            cout << "The price window is available after option 1 succeeds.\n";
            return;
        }
        const auto& w = prices->getPriceWindow(ticker);
        if (!w.valid) {
            cout << "Insufficient price data: " << w.errorMessage << '\n';
            return;
        }
        // Prices run from -N to N. The first return ends on day -N+1.
        const auto daily = dailyReturns(w.stockPrices);
        printSeries("Stock Daily Price Dates", w.tradingDates, 10);
        printSeries("Stock Daily Price (Adjusted Close)", w.stockPrices, 11);
        printSeries("Stock Daily Returns", daily, 11);
        printSeries("Stock Cumulative Daily Returns (log)", cumulativeReturns(daily), 11);
        printSeries("Stock Abnormal Daily Returns", abnormalReturns(w.stockPrices, w.iwvPrices), 11);
    }
};

void menu(GroupingResult& groups, const vector<EarningsRecord>& earnings)
{
    Study study(groups);
    for (;;) {
        cout << "\n 1 - Enter N to retrieve prices from Day -N through Day +N.\n"
                " 2 - Pull information for one stock.\n"
                " 3 - Show AAR, AAR-STD, CAAR and CAAR-STD for one group.\n";
        for (size_t i = 0; i < plots.size(); ++i)
            cout << ' ' << i + 4 << " - Plot " << plots[i].label << " for 3 groups.\n";
        cout << " 8 - Identify stocks with bad prices.\n"
                " 9 - Show sector summary report.\n"
                "10 - Exit.\n";
        int choice;
        if (!readNumber("Enter your choice and press return: ", 1, 10, choice) || choice == 10) return;

        try {
            if (choice == 1) {
                int n;
                if (!readNumber("Enter N (30 to 60): ", 30, 60, n)) return;
                study.run(n);
            } else if (choice == 2) {
                auto ticker = readWord("Enter Symbol for Detailed Information: ");
                if (ticker.empty()) return;
                study.showStock(ticker, earnings);
            } else if (choice == 9) {
                cout << "\nSector Summary Report (after outlier removal, before price screening)\n";
                printSectorSummary(groups, cout);
            } else if (!study.windowN || (choice != 8 && !study.result)) {
                cout << "Please complete option 1 before using this option.\n";
            } else if (choice == 3 || choice == 8) {
                const auto group = readGroup();
                if (!group) return;
                if (choice == 8) study.showBadPrices(*group);
                else showGroup(*study.result, *group);
            } else {
                showPlot(*study.result, plots.at(choice - 4));
            }
        } catch (const exception& e) {
            cerr << "Option " << choice << " failed: " << e.what() << '\n';
        }
    }
}
} // namespace

int main()
{
    try {
        const auto sectors = fre::loadSectorCsv(SECTOR_FILE);
        const auto earnings = fre::loadEarningsCsv("data/Russell3000EarningsAnnouncements_Q2_2026.csv");
        auto groups = fre::groupEarnings(earnings, sectors);
        std::cout << "Loaded " << sectors.size() << " ticker-to-sector mappings.\n"
                  << "Loaded " << earnings.size() << " report-time earnings events.\n";
        menu(groups, earnings);
    } catch (const std::exception& e) {
        std::cerr << "Startup failed: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
