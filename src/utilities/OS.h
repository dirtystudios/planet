#pragma once

#include <optional>
#include <string>

namespace OS {
std::optional<std::string> getenv(const std::string& varname);
void setenv(const std::string& var, const std::string& val);
}