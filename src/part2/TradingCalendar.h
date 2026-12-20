#pragma once
#include <string>
#include <vector>

// Goal: list all days stock market was open
// (exclude weekends and holidays)

//Idea: If Russell3000ETF provides a price on a date, the market was open that day.

namespace fre {
    class TradingCalendar {
        private:
            std::vector<std::string> days;    // all open days, oldest first

        public:
            void setDays(const std::vector<std::string>& days_) { days = days_; }  //store the list of open days
            std::string onOrAfter(const std::string& date) const;   // is market open on or after the given date
            std::string nextAfter(const std::string& date) const;   // find next market open day after the given date
            int indexOf(const std::string& day) const;              // positon of date in vector
            std::string dayAt(int i) const;                         // Date at given index
            int size() const { return (int)days.size(); }           // how many open days stored
    };
}
