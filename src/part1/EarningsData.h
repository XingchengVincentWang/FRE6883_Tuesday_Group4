#pragma once

#include <string>
#include <vector>

namespace fre {

// A row from the supplied earnings CSV. The shared Stock class can be
// constructed from this record once the team's Stock.h is finalized.
struct EarningsRecord {
    std::string ticker;
    std::string announcementDate;
    std::string periodEnding;
    double estimatedEPS;
    double reportedEPS;
    double surprise;
    double surprisePercentage;
    std::string reportTime;
};

std::vector<EarningsRecord> loadEarningsCsv(const std::string& fileName);

} // namespace fre
