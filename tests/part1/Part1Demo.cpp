#include "EarningsData.h"
#include "SectorData.h"
#include "StockGrouping.h"

#include <exception>
#include <iostream>

int main(int argc, char* argv[])
{
    if (argc != 3) {
        std::cerr << "Usage: part1_demo EARNINGS.csv HOLDINGS.csv\n";
        return 1;
    }

    try {
        const auto earnings = fre::loadEarningsCsv(argv[1]);
        const auto sectors = fre::loadSectorCsv(argv[2]);
        const auto grouped = fre::groupEarnings(earnings, sectors);

        std::cout << "earnings=" << earnings.size()
                  << " holdings=" << sectors.size()
                  << " retained=" << grouped.assignments.size() << '\n';
        fre::printSectorSummary(grouped, std::cout);
    } catch (const std::exception& error) {
        std::cerr << "Part 1 error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
