#include "QuantMath.h"
#include <cmath>
#include <stdexcept>

namespace fre {

Vector operator+(const Vector& a, const Vector& b)
{
    if (a.size() != b.size())
        throw std::invalid_argument("Vector sizes do not match");

    Vector result(a.size());

    for (std::size_t i = 0; i < a.size(); ++i)
        result[i] = a[i] + b[i];

    return result;
}

Vector operator-(const Vector& a, const Vector& b)
{
    if (a.size() != b.size())
        throw std::invalid_argument("Vector sizes do not match");

    Vector result(a.size());

    for (std::size_t i = 0; i < a.size(); ++i)
        result[i] = a[i] - b[i];

    return result;
}

Vector operator/(const Vector& a, double divisor)
{
    if (!std::isfinite(divisor) || divisor == 0.0)
        throw std::invalid_argument("Invalid divisor");

    Vector result(a.size());

    for (std::size_t i = 0; i < a.size(); ++i)
        result[i] = a[i] / divisor;

    return result;
}

Matrix operator+(const Matrix& a, const Matrix& b)
{
    if (a.size() != b.size())
        throw std::invalid_argument("Matrix row counts do not match");

    Matrix result(a.size());

    for (std::size_t i = 0; i < a.size(); ++i)
        result[i] = a[i] + b[i];

    return result;
}

Vector dailyReturns(const Vector& prices)
{
    if (prices.size() < 2)
        throw std::invalid_argument("At least two prices required");

    for (double price : prices)
        if (!std::isfinite(price) || price <= 0.0)
            throw std::invalid_argument("Invalid adjusted close");

    Vector result(prices.size() - 1);

    for (std::size_t i = 1; i < prices.size(); ++i)
        result[i - 1] = std::log(prices[i]) - std::log(prices[i - 1]);

    return result;
}

Vector cumulativeReturns(const Vector& returns)
{
    Vector result(returns.size());
    double total = 0.0;

    for (std::size_t i = 0; i < returns.size(); ++i)
    {
        if (!std::isfinite(returns[i]))
            throw std::invalid_argument("Invalid return");

        total += returns[i];
        result[i] = total;
    }

    return result;
}

Vector cumulativeSimpleReturns(const Vector& returns)
{
    Vector result = cumulativeReturns(returns);

    for (double& value : result)
        value = std::expm1(value);

    return result;
}

Vector abnormalReturns(const Vector& stockPrices, const Vector& iwvPrices)
{
    return dailyReturns(stockPrices) - dailyReturns(iwvPrices);
}

} // namespace fre
