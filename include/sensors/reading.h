#pragma once

#include <cstdint>
#include <string>
#include <variant>

/**
 * @typedef Reading
 * @brief Variant a sensor returns: std::monostate means no valid reading, int32_t the value in the target unit
 */
using Reading = std::variant<std::monostate, int32_t, double, std::string, bool>;
