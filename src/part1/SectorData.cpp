#include "SectorData.h"

#include <cctype>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace fre {
namespace {

std::string trim(const std::string& text)
{
    std::size_t first = 0;
    while (first < text.size() &&
           std::isspace(static_cast<unsigned char>(text[first]))) ++first;
    std::size_t last = text.size();
    while (last > first &&
           std::isspace(static_cast<unsigned char>(text[last - 1]))) --last;
    return text.substr(first, last - first);
}

std::vector<std::string> splitCsvLine(const std::string& line)
{
    std::vector<std::string> fields;
    std::string current;
    bool quoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (ch == '"') {
            if (quoted && i + 1 < line.size() && line[i + 1] == '"') {
                current += '"';
                ++i;
            } else {
                quoted = !quoted;
            }
        } else if (ch == ',' && !quoted) {
            fields.push_back(trim(current));
            current.clear();
        } else {
            current += ch;
        }
    }
    if (quoted) throw std::runtime_error("Unclosed quoted CSV field");
    fields.push_back(trim(current));
    return fields;
}

} // namespace

std::map<std::string, std::string> loadSectorCsv(const std::string& fileName)
{
    std::ifstream input(fileName);
    if (!input) throw std::runtime_error("Cannot open sector file: " + fileName);

    std::string line;
    if (!std::getline(input, line)) {
        throw std::runtime_error("Sector file is empty: " + fileName);
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        line.erase(0, 3);
    }
    const std::vector<std::string> header = splitCsvLine(line);
    std::size_t tickerColumn = header.size();
    std::size_t sectorColumn = header.size();
    for (std::size_t i = 0; i < header.size(); ++i) {
        if (header[i] == "Ticker") tickerColumn = i;
        if (header[i] == "Sector") sectorColumn = i;
    }
    if (tickerColumn == header.size() || sectorColumn == header.size()) {
        throw std::runtime_error("Sector CSV needs Ticker and Sector columns");
    }

    std::map<std::string, std::string> sectors;
    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;

        std::vector<std::string> fields;
        try {
            fields = splitCsvLine(line);
        } catch (const std::exception&) {
            throw std::runtime_error("Invalid sector CSV quoting on line " +
                                     std::to_string(lineNumber));
        }
        if (fields.size() != header.size()) {
            throw std::runtime_error("Wrong sector field count on line " +
                                     std::to_string(lineNumber));
        }
        const std::string& ticker = fields[tickerColumn];
        if (ticker.empty()) {
            throw std::runtime_error("Missing sector ticker on line " +
                                     std::to_string(lineNumber));
        }
        const std::string sector = fields[sectorColumn].empty()
                                       ? "Unknown" : fields[sectorColumn];
        if (!sectors.emplace(ticker, sector).second) {
            throw std::runtime_error("Duplicate sector ticker: " + ticker);
        }
    }
    return sectors;
}

} // namespace fre
