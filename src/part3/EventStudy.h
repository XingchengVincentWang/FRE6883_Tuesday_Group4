#pragma once

#include "QuantMath.h"

namespace fre {

Vector calculateAAR(const Matrix& abnormalReturnSample);

Vector calculateCAAR(const Vector& aar);

std::vector<int> eventDays(int N);

} // namespace fre
