#include "TradingCalendar.h"
#include "AnnouncementTimingModel.h"
#include "Day0.h"
#include "PriceFetcher.h"
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
using namespace std;
using namespace fre;

int failures = 0;

void check(bool ok, const string& what)
{
    cout << (ok ? "  ok   " : "  FAIL ") << what << endl;
    if (!ok) failures++;
}

vector<string> fakeTradingDays()
{
    int daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    vector<string> holidays;
    holidays.push_back("2026-01-01"); holidays.push_back("2026-05-25");
    holidays.push_back("2026-06-19"); holidays.push_back("2026-07-03");
    holidays.push_back("2026-09-07"); holidays.push_back("2026-11-26");
    holidays.push_back("2026-12-25");

    vector<string> days;
    int dayNumber = 0;
    for (int m = 1; m <= 12; m++) {
        for (int d = 1; d <= daysInMonth[m - 1]; d++) {
            int weekday = (3 + dayNumber) % 7;
            dayNumber++;
            if (weekday >= 5) continue;
            string date = "2026-" + string(m < 10 ? "0" : "") + to_string(m) + "-"
                        + string(d < 10 ? "0" : "") + to_string(d);
            bool holiday = false;
            for (int h = 0; h < (int)holidays.size(); h++)
                if (holidays[h] == date) holiday = true;
            if (!holiday) days.push_back(date);
        }
    }
    return days;
}

vector<double> fakePrices(int n, double p0)
{
    vector<double> p;
    for (int i = 0; i < n; i++) p.push_back(p0 * (1.0 + 0.001 * i));
    return p;
}

EarningsRecord record(const string& ticker, const string& date, const string& reportTime)
{
    EarningsRecord r;
    r.ticker = ticker;
    r.announcementDate = date;
    r.periodEnding = "2026-06-30";
    r.estimatedEPS = 1.0;
    r.reportedEPS = 1.1;
    r.surprise = 0.1;
    r.surprisePercentage = 10.0;
    r.reportTime = reportTime;
    return r;
}

void addStock(map<string, Stock>& group, const string& groupName, const EarningsRecord& r,
              const vector<string>& days, const string& skipDate)
{
    group.emplace(r.ticker, Stock(r));
    Stock& s = group.at(r.ticker);
    s.setGroup(groupName);
    vector<double> p = fakePrices((int)days.size(), 50.0);
    for (int i = 0; i < (int)days.size(); i++)
        if (days[i] != skipDate) s.setAdjustedClose(days[i], p[i]);
}

int main(int argc, char* argv[])
{
    string arg = (argc > 1) ? argv[1] : "";
    vector<string> days = fakeTradingDays();

    cout << "TradingCalendar" << endl;
    TradingCalendar cal;
    cal.setDays(days);
    check(cal.onOrAfter("2026-07-02") == "2026-07-02", "Thursday open -> same day");
    check(cal.onOrAfter("2026-07-03") == "2026-07-06", "Friday holiday -> Monday");
    check(cal.onOrAfter("2026-07-04") == "2026-07-06", "Saturday -> Monday");
    check(cal.nextAfter("2026-07-02") == "2026-07-06", "next after Thursday skips the holiday");
    check(cal.nextAfter("2026-07-06") == "2026-07-07", "next after Monday is Tuesday");
    check(cal.indexOf("2026-07-04") == -1, "Saturday is not in the calendar");
    check(cal.dayAt(cal.indexOf("2026-07-06")) == "2026-07-06", "dayAt(indexOf(d)) == d");
    check(cal.dayAt(-1) == "" && cal.dayAt(cal.size()) == "", "dayAt out of range is empty");

    cout << "Day0 rules" << endl;
    string modelPath = (arg != "" && arg != "--live") ? arg : "model/announcement_timing_model.onnx";
    AnnouncementTimingModel* model = NULL;
    try {
        model = new AnnouncementTimingModel(modelPath);
        cout << "  model loaded: " << modelPath << endl;
    } catch (const exception& e) {
        cout << "  model not loaded (" << e.what() << ")" << endl;
    }
    bool usedModel;
    check(computeDay0(Stock(record("A", "2026-07-02", "BeforeMarket")), cal, model, usedModel) == "2026-07-02",
          "BeforeMarket Thursday -> Thursday");
    check(computeDay0(Stock(record("B", "2026-07-04", "DuringMarket")), cal, model, usedModel) == "2026-07-06",
          "DuringMarket Saturday -> Monday");
    check(computeDay0(Stock(record("C", "2026-07-02", "AfterMarket")), cal, model, usedModel) == "2026-07-06",
          "AfterMarket Thursday -> Monday (Friday is a holiday)");
    string d = computeDay0(Stock(record("AAPL", "2026-07-02", "Unknown")), cal, model, usedModel);
    cout << "  Unknown AAPL: " << (usedModel ? "model" : "fallback") << " -> Day 0 " << d << endl;
    check(computeDay0(Stock(record("AAPL", "2026-07-02", "Unknown")), cal, NULL, usedModel) == "2026-07-02"
          && !usedModel, "no model -> announcement day");

    cout << "PriceFetcher windows (fake prices, no internet)" << endl;
    ofstream fakeKey("test_token.txt");
    fakeKey << "no-key-needed" << endl;
    fakeKey.close();
    PriceFetcher pf("test_token.txt", "2026-01-01", "2026-12-31");
    pf.setBenchmarkHistory(days, fakePrices((int)days.size(), 300.0));
    GroupingResult grouped;
    addStock(grouped.beatStocks, "Beat", record("GOOD", "2026-07-02", "AfterMarket"), days, "");
    addStock(grouped.meetStocks, "Meet", record("LATE", "2026-11-20", "BeforeMarket"), days, "");
    addStock(grouped.missStocks, "Miss", record("HOLE", "2026-07-15", "BeforeMarket"), days, "2026-07-20");
    assignDay0(grouped, cal, model);

    int Ns[2] = {60, 30};
    for (int t = 0; t < 2; t++) {
        int N = Ns[t];
        cout << " N = " << N << endl;
        pf.fetchAll(grouped, cal, N);
        const PriceWindow& w = pf.getPriceWindow("GOOD");
        check(w.valid, "GOOD is valid");
        check((int)w.stockPrices.size() == 2 * N + 1, "2N+1 stock prices");
        check(w.iwvPrices.size() == w.stockPrices.size() && w.tradingDates.size() == w.stockPrices.size(),
              "IWV prices and dates have the same length");
        check(w.tradingDates[N] == w.day0 && w.day0 == "2026-07-06", "Day 0 is at index N");
        check(w.tradingDates[0] < w.tradingDates[2 * N], "oldest first");
        check(!pf.getPriceWindow("HOLE").valid, "missing day -> invalid");
        check(!pf.getPriceWindow("LATE").valid, "too few days after Day 0 -> invalid");
        check(!pf.getPriceWindow("XXXX").valid, "unknown ticker -> invalid");
        check(pf.getValidTickers(grouped.beatStocks).size() == 1 &&
              pf.getValidTickers(grouped.missStocks).size() == 0, "getValidTickers");
    }
    check(pf.getApiCalls() == 0, "no API calls (prices were already in the Stocks)");
    check(validN(30) && validN(60) && !validN(29) && !validN(61), "validN");

    if (arg == "--live") {
        cout << "Live test (EOD API)" << endl;
        try {
            PriceFetcher live("api_token.txt", "2026-01-01", "2026-12-31");
            GroupingResult real;
            real.beatStocks.emplace("AAPL", Stock(record("AAPL", "2026-07-30", "AfterMarket")));
            real.meetStocks.emplace("JPM", Stock(record("JPM", "2026-07-14", "BeforeMarket")));
            real.missStocks.emplace("BRK.B", Stock(record("BRK.B", "2026-08-01", "Unknown")));
            check(live.fetchBenchmark(), "IWV downloaded");
            TradingCalendar realCal;
            realCal.setDays(live.getIWVDates());
            assignDay0(real, realCal, model);
            live.fetchAll(real, realCal, 60);
            live.fetchAll(real, realCal, 30);
            check(live.getApiCalls() == 4, "4 API calls: IWV + 3 stocks, none for the second N");
            const char* tickers[3] = {"AAPL", "JPM", "BRK.B"};
            for (int i = 0; i < 3; i++) {
                const PriceWindow& w = live.getPriceWindow(tickers[i]);
                cout << "  " << tickers[i] << " Day 0 " << w.day0;
                if (w.valid) cout << "  first " << w.tradingDates[0] << " " << w.stockPrices[0]
                                  << "  last " << w.tradingDates[60] << " " << w.stockPrices[60];
                else cout << "  invalid: " << w.errorMessage;
                cout << endl;
            }
        } catch (const exception& e) {
            cout << "  " << e.what() << endl;
            failures++;
        }
    }

    delete model;
    cout << (failures == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED") << endl;
    return failures;
}
