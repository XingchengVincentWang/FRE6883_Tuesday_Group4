#include "TradingCalendar.h"
using namespace std;

namespace fre {


    // Date format: "YYYY-MM-DD"
    // Compare Dates: using < >


    // Given Date: open or after
    // open: given date = trading date
    // no open: trading date = next available trading date
    // empty string - no trading date available
    string TradingCalendar::onOrAfter(const string& date) const
    {
        for (int i = 0; i < (int)days.size(); i++)
            if (days[i] >= date) return days[i];
        return "";
    }

    // trading date = next available trading date
    // empty string - no next trading date available
    string TradingCalendar::nextAfter(const string& date) const
    {
        for (int i = 0; i < (int)days.size(); i++)
            if (days[i] > date) return days[i];
        return "";
    }


    // index of given trading day in object days vectir
    // -1 = no date found
    int TradingCalendar::indexOf(const string& day) const
    {
        for (int i = 0; i < (int)days.size(); i++)
            if (days[i] == day) return i;
        return -1;
    }

    // Trading day at given index in object days vector
    // empty string - index is out of range
    string TradingCalendar::dayAt(int i) const
    {
        if (i < 0 || i >= (int)days.size()) return "";
        return days[i];
    }

}
