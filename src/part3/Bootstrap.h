#pragma once

#include "Statistics.h"
#include <array>

namespace fre {

constexpr int BootstrapCount = 1000;
constexpr int BootstrapSize = 30;

struct GroupResult {
    Vector expectedAAR;
    Vector aarStd;
    Vector expectedCAAR;
    Vector caarStd;

    SignificanceResult aarSignificance;
    SignificanceResult caarSignificance;
};

// Row: group (Beat, Meet, Miss);
// Column: statistic;
// Cell: time series.
using ResultMatrix = std::vector<std::vector<Vector>>;

struct StudyResult {
    std::vector<int> days;
    std::array<GroupResult, 3> groups;
    ResultMatrix resultMatrix;
};

GroupResult runBootstrap(const Matrix& abnormalReturnPool, int N, unsigned int seed = 6883);

StudyResult runEventStudy(
    const Matrix& beatPool,
    const Matrix& meetPool,
    const Matrix& missPool,
    int N,
    unsigned int seed = 6883);

} // namespace fre
