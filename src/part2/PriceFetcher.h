#ifndef PRICE_FETCHER_H
#define PRICE_FETCHER_H

#include <map>
#include <string>
#include <vector>
#include "curl/curl.h"
#include "StockGrouping.h"
#include "TradingCalendar.h"
#include "PriceWindow.h"

namespace fre {

    bool validN(int N);   //true only if N is between 30 and 60

    class PriceFetcher {
        private:
            // From EODMARKETDATA Lesson File
            std::string api_token_file;
            std::string url_common;
            std::string start_date;
            std::string end_date;
            std::string api_token;
            CURL* handle;

            std::string read_api_token(const std::string& filename) const;
            std::string build_request_url(const std::string& symbol) const;
            void set_common_curl_options(const std::string& requestUrl);
            void fetch_data_to_memory(const std::string& symbol,std::vector<std::string>& dates, std::vector<double>& prices);
            void parse_data(const std::string& rawData, std::vector<std::string>& dates,std::vector<double>& prices) const;

            // ---- added for the project ----
            int apiCalls;                                  // how many downloads we made
            std::vector<std::string> iwvDates;             // List of IWV dates
            std::map<std::string, double> iwvPrices;       // date, IWV price
            std::map<std::string, std::string> failed;     // Ticker, reason for failure
            std::map<std::string, PriceWindow> windows;    // Ticker, PriceWindow
            PriceWindow noWindow;                          // returned if we have no window for a ticker

            void fetchGroup(std::map<std::string, Stock>& group, const TradingCalendar& cal, int N, int& valid);

        public:
            PriceFetcher(const std::string& apiTokenFile_, const std::string& startDate_, const std::string& endDate_);
            ~PriceFetcher();
            PriceFetcher(const PriceFetcher&) = delete;
            PriceFetcher& operator=(const PriceFetcher&) = delete;

            // Download IWV price once
            bool fetchBenchmark();

            // Return IWV trading dates
            const std::vector<std::string>& getIWVDates() const { return iwvDates; }

            // Download stock prices once
            // Then Rebuild price windows when N changes
            void fetchAll(GroupingResult& grouped, const TradingCalendar& cal, int N);

            // Get one stock's price window
            const PriceWindow& getPriceWindow(const std::string& ticker) const;

            // Return all valid tickers in a group
            std::vector<std::string> getValidTickers(const std::map<std::string, Stock>& group) const;

            // one stock's 2N+1 price window
            PriceWindow makeWindow(const Stock& stock, const TradingCalendar& cal, int N) const;

            // Save IWV trading dates and prices
            void setBenchmarkHistory(const std::vector<std::string>& dates, const std::vector<double>& prices);

            // Return the number of API calls made
            int getApiCalls() const { return apiCalls; }
        };

}

#endif
