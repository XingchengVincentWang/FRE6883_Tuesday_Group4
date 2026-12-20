#include "Bootstrap.h"
#include "EventStudy.h"
#include <cmath>
#include <random>
#include <stdexcept>

namespace fre {

GroupResult runBootstrap(const Matrix& abnormalReturnPool, int N, unsigned int seed)
{
    const std::size_t days = eventDays(N).size();

    if (abnormalReturnPool.size() < BootstrapSize)
        throw std::invalid_argument(
            "Fewer than 30 eligible stocks in group");

    // Validate once, before sampling.
    for (const Vector& row : abnormalReturnPool)
    {
        if (row.size() != days)
            throw std::invalid_argument("Incorrect event window length");

        for (double value : row)
            if (!std::isfinite(value))
                throw std::invalid_argument("Invalid abnormal return");
    }

    std::mt19937 engine(seed);

    std::uniform_int_distribution<std::size_t> pick(0, abnormalReturnPool.size() - 1);

    Matrix aarSamples;
    Matrix caarSamples;

    aarSamples.reserve(BootstrapCount);
    caarSamples.reserve(BootstrapCount);

    for (int b = 0; b < BootstrapCount; ++b)
    {
        Vector total(days, 0.0);

        for (int i = 0; i < BootstrapSize; ++i)
        {
            // Sampling with replacement.
            const Vector& stock = abnormalReturnPool[pick(engine)];

            for (std::size_t t = 0; t < days; ++t)
                total[t] += stock[t];
        }

        Vector aar = total / static_cast<double>(BootstrapSize);

        aarSamples.push_back(aar);

        caarSamples.push_back(calculateCAAR(aar));
    }

    DistributionStats aar = summarizeSamples(aarSamples);

    DistributionStats caar = summarizeSamples(caarSamples);

    GroupResult result;

    result.expectedAAR = aar.mean;
    result.aarStd = aar.stdDev;

    result.expectedCAAR = caar.mean;
    result.caarStd = caar.stdDev;

    result.aarSignificance = calculateSignificance(aar.mean, aar.stdDev);

    result.caarSignificance = calculateSignificance(caar.mean, caar.stdDev);

    return result;
}

StudyResult runEventStudy(
    const Matrix& beatPool,
    const Matrix& meetPool,
    const Matrix& missPool,
    int N,
    unsigned int seed)
{
    StudyResult result;

    result.days = eventDays(N);

    result.groups[0] = runBootstrap(beatPool, N, seed);

    result.groups[1] = runBootstrap(meetPool, N, seed + 1u);

    result.groups[2] = runBootstrap(missPool, N, seed + 2u);

    for (const GroupResult& group : result.groups)
    {
        result.resultMatrix.push_back({
            group.expectedAAR,
            group.aarStd,
            group.expectedCAAR,
            group.caarStd
        });
    }

    return result;
}

} // namespace fre
