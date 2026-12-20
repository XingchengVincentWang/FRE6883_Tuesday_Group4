
#include "EventStudy.h"
#include <cassert>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>

int main()
{
    using namespace fre;

    Vector stockA = {100, 100, 110, 110, 121};
    Vector stockB = {100, 100, 102, 102, 102};
    Vector iwv = {100, 100, 102, 102, 102};

    Vector arA = abnormalReturns(stockA, iwv);
    Vector arB = abnormalReturns(stockB, iwv);

    assert(arA.size() == 4);

    assert(std::abs(arA[1]
           - std::log(110.0 / 102.0)) < 1e-10);

    assert(std::abs(arB[1]) < 1e-10);

    Matrix sample = {arA, arB};

    Vector aar = calculateAAR(sample);
    Vector caar = calculateCAAR(aar);

    assert(std::abs(aar[1]
           - arA[1] / 2.0) < 1e-10);

    assert(std::abs(caar.back()
           - std::log(121.0 / 102.0) / 2.0) < 1e-10);

    Vector simple = cumulativeSimpleReturns(
                        dailyReturns(stockA));

    assert(std::abs(simple.back() - 0.21) < 1e-10);

    Matrix doubled = sample + sample;

    assert(std::abs(doubled[0][1]
           - 2.0 * arA[1]) < 1e-10);

    for (int N : {30, 60})
    {
        auto days = eventDays(N);

        Vector p(2 * N + 1, 100.0);
        p[N] = 105.0;

        Vector ar = abnormalReturns(
                        p, Vector(p.size(), 100.0));

        assert(days.size()
               == static_cast<std::size_t>(2 * N));

        assert(days.front() == -N + 1);
        assert(days.back() == N);
        assert(days[N - 1] == 0);
        assert(ar.size() == days.size());

        assert(std::abs(ar[N - 1]
               - std::log(1.05)) < 1e-10);
    }

    try
    {
        dailyReturns({100, 0});
        assert(false);
    }
    catch (const std::invalid_argument&) {}

    try
    {
        abnormalReturns(stockA, {100, 101});
        assert(false);
    }
    catch (const std::invalid_argument&) {}

    try
    {
        calculateAAR({{0.1, 0.2}, {0.1}});
        assert(false);
    }
    catch (const std::invalid_argument&) {}

    try
    {
        calculateAAR({});
        assert(false);
    }
    catch (const std::invalid_argument&) {}

    try
    {
        eventDays(29);
        assert(false);
    }
    catch (const std::invalid_argument&) {}

    std::cout << std::fixed << std::setprecision(6);

    std::cout
        << "Day       AR(A)       AR(B)"
        << "         AAR        CAAR\n";

    for (std::size_t i = 0; i < aar.size(); ++i)
    {
        std::cout << std::setw(3)
                  << static_cast<int>(i) - 1
                  << std::setw(12) << arA[i]
                  << std::setw(12) << arB[i]
                  << std::setw(12) << aar[i]
                  << std::setw(12) << caar[i]
                  << '\n';
    }

    std::cout << "All Stage 1-3 tests passed.\n";

    return 0;
}
