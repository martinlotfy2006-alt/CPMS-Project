#pragma once
// Plate normalisation. Every team member must use this one function (UC-01, AT02):
// "abc 123", "ABC-123" and " abc123 " all become "ABC123".
#include <string>

namespace cpms {

const std::size_t kMaxPlateLength = 30;

std::string normalizePlate(const std::string& raw);
bool isValidPlate(const std::string& normalizedPlate);   // 1-30 letters/digits

}  // namespace cpms
