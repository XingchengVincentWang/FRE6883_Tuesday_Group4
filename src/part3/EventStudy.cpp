#include "EventStudy.h"
#include <cmath>
#include <stdexcept>

namespace fre {

Vector calculateAAR(const Matrix& abnormalReturnSample)
{
    if (abnormalReturnSample.empty() || abnormalReturnSample[0].empty())
        throw std::invalid_argument("Empty abnormal return sample");

    const std::size_t days = abnormalReturnSample[0].size();

    Vector total(days, 0.0);

    for (const Vector& stock : abnormalReturnSample)
    {
        if (stock.size() != days)
            throw std::invalid_argument("Inconsistent event window lengths");

        for (double value : stock)
            if (!std::isfinite(value))
                throw std::invalid_argument("Invalid abnormal return");

        total = total + stock;
    }

    return total / static_cast<double>(abnormalReturnSample.size());
}

Vector calculateCAAR(const Vector& aar)
{
    if (aar.empty())
        throw std::invalid_argument("Empty AAR vector");

    return cumulativeReturns(aar);
}

std::vector<int> eventDays(int N)
{
    if (N < 30 || N > 60)
        throw std::invalid_argument("N must be between 30 and 60");

    std::vector<int> days;

    for (int t = -N + 1; t <= N; ++t)
        days.push_back(t);

    return days;
}

} // namespace fre
