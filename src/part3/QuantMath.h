
#pragma once

#include <vector>

namespace fre {

using Vector = std::vector<double>;
using Matrix = std::vector<Vector>;

Vector operator+(const Vector& a, const Vector& b);
Vector operator-(const Vector& a, const Vector& b);
Vector operator/(const Vector& a, double divisor);

Matrix operator+(const Matrix& a, const Matrix& b);

Vector dailyReturns(const Vector& prices);

Vector cumulativeReturns(const Vector& returns);

Vector cumulativeSimpleReturns(const Vector& returns);

Vector abnormalReturns(const Vector& stockPrices, const Vector& iwvPrices);

} // namespace fre
