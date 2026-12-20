
#include "Bootstrap.h"
#include "EventStudy.h"
#include <cassert>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>

int main()
{
    using namespace fre;

    const int N = 30;
    const int zero = N - 1;

    // Test statistics against known values.
    DistributionStats stats =
        summarizeSamples({{1, 2}, {3, 4}, {5, 6}});

    assert(std::abs(stats.mean[0] - 3.0) < 1e-12);
    assert(std::abs(stats.stdDev[0] - 2.0) < 1e-12);

    assert(std::abs(stats.mean[1] - 4.0) < 1e-12);
    assert(std::abs(stats.stdDev[1] - 2.0) < 1e-12);

    SignificanceResult sig =
        calculateSignificance({0.02}, {0.01});

    assert(std::abs(sig.tStat[0] - 2.0) < 1e-12);

    assert(std::abs(sig.ciLower[0]
           - 0.0004) < 1e-12);

    assert(std::abs(sig.ciUpper[0]
           - 0.0396) < 1e-12);

    assert(std::isnan(
        calculateSignificance({0.01}, {0.0}).tStat[0]));

    // Thirty identical stocks:
    // exact mean and zero variance.
    Vector fixed(2 * N, 0.0);
    fixed[zero] = 0.02;

    GroupResult constant =
        runBootstrap(Matrix(30, fixed), N);

    assert(std::abs(constant.expectedAAR[zero]
           - 0.02) < 1e-12);

    assert(constant.aarStd[zero] < 1e-12);

    assert(std::isnan(
        constant.aarSignificance.tStat[zero]));

    // Half of the stocks have nonzero AR
    // on two consecutive event days.
    Matrix beat(30, Vector(2 * N, 0.0));
    Matrix meet(30, Vector(2 * N, 0.0));
    Matrix miss(30, Vector(2 * N, 0.0));

    for (int i = 0; i < 15; ++i)
    {
        beat[i][zero] =
            beat[i][zero + 1] = 0.04;

        miss[i][zero] =
            miss[i][zero + 1] = -0.04;
    }

    StudyResult result =
        runEventStudy(beat, meet, miss, N);

    const GroupResult& b = result.groups[0];
    const GroupResult& m = result.groups[1];
    const GroupResult& s = result.groups[2];

    double theoreticalStd =
        0.02 / std::sqrt(30.0);

    assert(std::abs(b.expectedAAR[zero]
           - 0.02) < 0.001);

    assert(std::abs(b.aarStd[zero]
           - theoreticalStd) < 0.0006);

    assert(b.aarStd[zero] > 0.0);

    assert(std::abs(b.caarStd[zero + 1]
           - 2.0 * b.aarStd[zero]) < 1e-12);

    assert(std::abs(s.expectedAAR[zero]
           + 0.02) < 0.001);

    assert(m.expectedAAR[zero] == 0.0);

    // Reproducibility and matrix structure.
    GroupResult repeat = runBootstrap(beat, N);

    assert(repeat.expectedAAR == b.expectedAAR);
    assert(repeat.aarStd == b.aarStd);

    assert(result.days[zero] == 0);
    assert(result.resultMatrix.size() == 3);

    for (const auto& row : result.resultMatrix)
    {
        assert(row.size() == 4);

        for (const Vector& series : row)
            assert(series.size() == 2 * N);
    }

    assert(result.resultMatrix[0][2]
           == b.expectedCAAR);

    assert(result.resultMatrix[1][0]
           == m.expectedAAR);

    assert(result.resultMatrix[2][2]
           == s.expectedCAAR);

    // Mean CAAR must equal
    // the cumulative mean AAR.
    for (const GroupResult& group : result.groups)
    {
        Vector caar =
            calculateCAAR(group.expectedAAR);

        for (std::size_t t = 0; t < caar.size(); ++t)
            assert(std::abs(caar[t]
                   - group.expectedCAAR[t]) < 1e-12);
    }

    // End-to-end check:
    // adjusted prices -> AR -> bootstrap.
    Vector iwv(2 * N + 1, 100.0);
    Vector prices(2 * N + 1, 100.0);

    for (std::size_t t = N; t < prices.size(); ++t)
        prices[t] = 110.0;

    Matrix pricePool(
        30, abnormalReturns(prices, iwv));

    GroupResult priceResult =
        runBootstrap(pricePool, N);

    assert(std::abs(priceResult.expectedAAR[zero]
           - std::log(1.1)) < 1e-12);

    assert(std::abs(priceResult.expectedCAAR.back()
           - std::log(1.1)) < 1e-12);

    // Boundary tests.
    GroupResult large =
        runBootstrap(
            Matrix(30, Vector(120, 0.0)), 60);

    assert(large.expectedAAR.size() == 120);

    try
    {
        runBootstrap({}, N);
        assert(false);
    }
    catch (const std::invalid_argument&) {}

    try
    {
        runBootstrap(Matrix(29, fixed), N);
        assert(false);
    }
    catch (const std::invalid_argument&) {}

    try
    {
        runBootstrap(
            Matrix(30, Vector(59, 0.0)), N);
        assert(false);
    }
    catch (const std::invalid_argument&) {}

    Matrix bad = beat;

    bad[0][0] =
        std::numeric_limits<double>::quiet_NaN();

    try
    {
        runBootstrap(bad, N);
        assert(false);
    }
    catch (const std::invalid_argument&) {}

    try
    {
        runBootstrap(beat, 61);
        assert(false);
    }
    catch (const std::invalid_argument&) {}

    try
    {
        summarizeSamples({{1.0}, {1.0, 2.0}});
        assert(false);
    }
    catch (const std::invalid_argument&) {}

    std::cout << std::fixed
              << std::setprecision(6);

    std::cout << "Beat Day 0 AAR: "
              << b.expectedAAR[zero] << '\n';

    std::cout << "Beat Day 0 STD: "
              << b.aarStd[zero] << '\n';

    std::cout << "Beat Day 0 t-stat: "
              << b.aarSignificance.tStat[zero]
              << '\n';

    std::cout << "Meet Day 0 AAR: "
              << m.expectedAAR[zero] << '\n';

    std::cout << "Miss Day 0 AAR: "
              << s.expectedAAR[zero] << '\n';

    std::cout << "Result matrix: 3 x 4 x "
              << result.days.size() << '\n';

    std::cout
        << "All Stage 4-6 tests passed.\n";

    return 0;
}
