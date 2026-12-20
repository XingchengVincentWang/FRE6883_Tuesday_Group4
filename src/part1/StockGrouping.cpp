#include "StockGrouping.h"

#include <algorithm>
#include <iomanip>
#include <ostream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace fre {
namespace {

void printSummaryRow(std::ostream& out, const std::string& sector,
                     const SectorSummary& summary)
{
    out << std::left << std::setw(26) << sector << std::right
        << std::setw(9) << summary.total
        << std::setw(11) << summary.retained
        << std::setw(11) << summary.excluded
        << std::setw(8) << summary.beat
        << std::setw(8) << summary.meet
        << std::setw(8) << summary.miss << '\n';
}

} // namespace

GroupingResult groupEarnings(
    const std::vector<EarningsRecord>& earnings,
    const std::map<std::string, std::string>& sectorByTicker)
{
    std::map<std::string, std::vector<const EarningsRecord*>> bySector;
    for (const EarningsRecord& record : earnings) {
        auto sectorIt = sectorByTicker.find(record.ticker);
        const std::string sector =
            sectorIt == sectorByTicker.end() || sectorIt->second.empty()
                ? "Unknown" : sectorIt->second;
        bySector[sector].push_back(&record);
    }

    GroupingResult result;
    for (auto& entry : bySector) {
        const std::string& sector = entry.first;
        std::vector<const EarningsRecord*>& stocks = entry.second;
        std::sort(stocks.begin(), stocks.end(),
                  [](const EarningsRecord* a, const EarningsRecord* b) {
                      if (a->surprise != b->surprise)
                          return a->surprise > b->surprise;
                      return a->ticker < b->ticker;
                  });

        SectorSummary summary;
        summary.total = stocks.size();
        const std::size_t removedFromEachEnd = summary.total / 50;
        summary.excluded = 2 * removedFromEachEnd;
        summary.retained = summary.total - summary.excluded;

        // Give at most one extra stock each to Beat, then Meet.
        const std::size_t beatCount = (summary.retained + 2) / 3;
        const std::size_t meetCount = (summary.retained + 1) / 3;

        for (std::size_t i = 0; i < summary.retained; ++i) {
            const EarningsRecord* stock = stocks[removedFromEachEnd + i];
            std::string group;
            if (i < beatCount) {
                group = "Beat";
                ++summary.beat;
            } else if (i < beatCount + meetCount) {
                group = "Meet";
                ++summary.meet;
            } else {
                group = "Miss";
                ++summary.miss;
            }

            if (!result.assignments.emplace(
                    stock->ticker, GroupAssignment{sector, group}).second) {
                throw std::runtime_error("Duplicate ticker: " + stock->ticker);
            }

            Stock groupedStock(*stock);
            groupedStock.setSector(sector);
            groupedStock.setGroup(group);
            const std::string ticker = groupedStock.getTicker();
            if (group == "Beat") {
                result.beatStocks.emplace(ticker, std::move(groupedStock));
            } else if (group == "Meet") {
                result.meetStocks.emplace(ticker, std::move(groupedStock));
            } else {
                result.missStocks.emplace(ticker, std::move(groupedStock));
            }
        }
        result.sectorSummary.emplace(sector, summary);
        result.allTotals.total += summary.total;
        result.allTotals.retained += summary.retained;
        result.allTotals.excluded += summary.excluded;
        result.allTotals.beat += summary.beat;
        result.allTotals.meet += summary.meet;
        result.allTotals.miss += summary.miss;
    }
    return result;
}

void printSectorSummary(const GroupingResult& result, std::ostream& out)
{
    const std::ios::fmtflags originalFlags = out.flags();
    out << std::left << std::setw(26) << "Sector" << std::right
        << std::setw(9) << "Total"
        << std::setw(11) << "Retained"
        << std::setw(11) << "Excluded"
        << std::setw(8) << "Beat"
        << std::setw(8) << "Meet"
        << std::setw(8) << "Miss" << '\n';
    for (const auto& entry : result.sectorSummary) {
        printSummaryRow(out, entry.first, entry.second);
    }
    printSummaryRow(out, "ALL", result.allTotals);
    out.flags(originalFlags);
}

} // namespace fre
