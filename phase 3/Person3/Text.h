#pragma once
// Small string helpers.
#include <string>
#include <vector>

namespace cpms {

std::string trim(const std::string& text);
std::string toLower(const std::string& text);
std::vector<std::string> split(const std::string& line, char separator);
// Replaces '|' and line breaks so a value can be stored safely in the '|' separated files.
std::string sanitizeField(const std::string& text);

}  // namespace cpms
