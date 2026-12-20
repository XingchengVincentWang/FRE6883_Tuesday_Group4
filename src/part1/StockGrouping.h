#pragma once

#include "EarningsData.h"
#include "Stock.h"

#include <cstddef>
#include <iosfwd>
#include <map>
#include <string>

namespace fre {

struct SectorSummary {
    std::size_t total = 0;
    std::size_t retained = 0;
    std::size_t excluded = 0;
    std::size_t beat = 0;
    std::size_t meet = 0;
    std::size_t miss = 0;
};

struct GroupAssignment {
    std::string sector;
    std::string group; // "Beat", "Meet", or "Miss".
};

struct GroupingResult {
    std::map<std::string, Stock> beatStocks;
    std::map<std::string, Stock> meetStocks;
    std::map<std::string, Stock> missStocks;
    // Only retained stocks appear in these maps and assignments.
    std::map<std::string, GroupAssignment> assignments;
    std::map<std::string, SectorSummary> sectorSummary;
    SectorSummary allTotals;
};

GroupingResult groupEarnings(
    const std::vector<EarningsRecord>& earnings,
    const std::map<std::string, std::string>& sectorByTicker);

void printSectorSummary(const GroupingResult& result, std::ostream& out);

} // namespace fre
