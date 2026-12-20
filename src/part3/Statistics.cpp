#include "Statistics.h"
#include <cmath>
#include <limits>
#include <stdexcept>

namespace fre {

DistributionStats summarizeSamples(const Matrix& samples)
{
    if (samples.size() < 2 || samples.front().empty())
        throw std::invalid_argument("At least two nonempty samples required");

    const std::size_t days = samples.front().size();

    const double B = static_cast<double>(samples.size());

    Vector mean(days, 0.0);
    Vector sd(days, 0.0);

    for (const Vector& row : samples)
    {
        if (row.size() != days)
            throw std::invalid_argument("Inconsistent sample lengths");

        for (double value : row)
            if (!std::isfinite(value))
                throw std::invalid_argument("Invalid sample value");

        mean = mean + row;
    }

    mean = mean / B;

    for (const Vector& row : samples)
    {
        for (std::size_t t = 0; t < days; ++t)
        {
            double diff = row[t] - mean[t];

            sd[t] += diff * diff;
        }
    }

    for (double& value : sd)
        value = std::sqrt(value / (B - 1.0));

    return {mean, sd};
}

SignificanceResult calculateSignificance(const Vector& mean, const Vector& stdDev)
{
    if (mean.empty() || mean.size() != stdDev.size())
        throw std::invalid_argument("Invalid statistics lengths");

    SignificanceResult result;

    for (std::size_t t = 0; t < mean.size(); ++t)
    {
        double m = mean[t];
        double s = stdDev[t];

        if (!std::isfinite(m) || !std::isfinite(s) || s < 0.0)
            throw std::invalid_argument("Invalid mean or standard deviation");

        // Treat numerical noise around zero as
        // a degenerate distribution.
        if (s <= 1e-12)
            result.tStat.push_back(std::numeric_limits<double>::quiet_NaN());
        else
            result.tStat.push_back(m / s);

        result.ciLower.push_back(m - 1.96 * s);

        result.ciUpper.push_back(m + 1.96 * s);
    }

    return result;
}

} // namespace fre
