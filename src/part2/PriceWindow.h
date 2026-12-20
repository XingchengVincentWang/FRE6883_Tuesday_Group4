#pragma once
#include <string>
#include <vector>

namespace fre {

//IWV = Russell 300 ETF (the market benchmark)
struct PriceWindow {
    std::vector<double> stockPrices;         // stock adjusted closing prices
    std::vector<double> iwvPrices;           // IWV adjusted closing prices
    std::vector<std::string> tradingDates;   // dates in the format "YYYY-MM-DD"
    std::string day0;                        // the Day 0 date
    bool valid;                              // true = OK to use stock; false = skip this stock
    std::string errorMessage;                // explain why valid = false
    PriceWindow() : valid(false) {}
};

}
