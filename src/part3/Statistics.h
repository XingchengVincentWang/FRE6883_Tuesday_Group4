
#pragma once

#include "QuantMath.h"

namespace fre {

struct DistributionStats {
    Vector mean;
    Vector stdDev;
};

struct SignificanceResult {
    Vector tStat;
    Vector ciLower;
    Vector ciUpper;
};

DistributionStats summarizeSamples(const Matrix& samples);

SignificanceResult calculateSignificance(const Vector& mean, const Vector& stdDev);

} // namespace fre
