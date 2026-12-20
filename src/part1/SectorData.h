#pragma once

#include <map>
#include <string>

namespace fre {

// The holdings file maps its Ticker column to its Sector column.
std::map<std::string, std::string> loadSectorCsv(const std::string& fileName);

} // namespace fre
