#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace supplier_db::ui::input_validation
{

[[nodiscard]] bool isValidInn(std::string_view value) noexcept;
[[nodiscard]] bool isValidEmail(std::string_view value) noexcept;
[[nodiscard]] std::optional<std::string> normalizePhone(
    std::string_view value);
[[nodiscard]] bool isValidPhone(std::string_view value);

} // namespace supplier_db::ui::input_validation
