#include "EarningsData.h"

#include <cctype>
#include <cmath>
#include <fstream>
#include <map>
#include <stdexcept>

namespace fre {
namespace {

std::string trim(const std::string& value)
{
    std::size_t first = 0;
    while (first < value.size() &&
           std::isspace(static_cast<unsigned char>(value[first]))) {
        ++first;
    }
    std::size_t last = value.size();
    while (last > first &&
           std::isspace(static_cast<unsigned char>(value[last - 1]))) {
        --last;
    }
    return value.substr(first, last - first);
}

std::vector<std::string> splitCsvLine(const std::string& line)
{
    std::vector<std::string> fields;
    std::string field;
    bool quoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        char ch = line[i];
        if (ch == '"') {
            if (quoted && i + 1 < line.size() && line[i + 1] == '"') {
                field += '"';
                ++i;
            } else {
                quoted = !quoted;
            }
        } else if (ch == ',' && !quoted) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field += ch;
        }
    }
    if (quoted) {
        throw std::runtime_error("Unclosed quoted CSV field");
    }
    fields.push_back(trim(field));
    return fields;
}

double parseNumber(const std::string& value, const std::string& column,
                   std::size_t lineNumber)
{
    std::size_t used = 0;
    double number;
    try {
        number = std::stod(value, &used);
    } catch (const std::exception&) {
        throw std::runtime_error("Invalid " + column + " on line " +
                                 std::to_string(lineNumber));
    }
    if (used != value.size() || !std::isfinite(number)) {
        throw std::runtime_error("Invalid " + column + " on line " +
                                 std::to_string(lineNumber));
    }
    return number;
}

} // namespace

std::vector<EarningsRecord> loadEarningsCsv(const std::string& fileName)
{
    std::ifstream input(fileName);
    if (!input) {
        throw std::runtime_error("Cannot open earnings file: " + fileName);
    }

    std::string line;
    if (!std::getline(input, line)) {
        throw std::runtime_error("Earnings file is empty: " + fileName);
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        line.erase(0, 3);
    }

    const std::vector<std::string> expected = {
        "ticker", "date", "period_ending", "estimate", "reported",
        "surprise", "surprise%", "report_time"
    };
    if (splitCsvLine(line) != expected) {
        throw std::runtime_error("Unexpected earnings CSV header");
    }

    std::vector<EarningsRecord> records;
    std::map<std::string, bool> seenTicker;
    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;

        std::vector<std::string> fields;
        try {
            fields = splitCsvLine(line);
        } catch (const std::exception&) {
            throw std::runtime_error("Invalid CSV quoting on line " +
                                     std::to_string(lineNumber));
        }
        if (fields.size() != expected.size()) {
            throw std::runtime_error("Wrong field count on line " +
                                     std::to_string(lineNumber));
        }
        if (fields[0].empty()) {
            throw std::runtime_error("Missing ticker on line " +
                                     std::to_string(lineNumber));
        }
        if (!seenTicker.emplace(fields[0], true).second) {
            throw std::runtime_error("Duplicate ticker on line " +
                                     std::to_string(lineNumber) + ": " + fields[0]);
        }

        EarningsRecord record;
        record.ticker = fields[0];
        record.announcementDate = fields[1];
        record.periodEnding = fields[2];
        record.estimatedEPS = parseNumber(fields[3], "estimate", lineNumber);
        record.reportedEPS = parseNumber(fields[4], "reported", lineNumber);
        record.surprise = parseNumber(fields[5], "surprise", lineNumber);
        record.surprisePercentage = parseNumber(fields[6], "surprise%", lineNumber);
        record.reportTime = fields[7];
        records.push_back(record);
    }
    return records;
}

} // namespace fre
