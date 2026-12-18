#include "supplier_db/ui/input_validation.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <string>

namespace supplier_db::ui::input_validation
{
namespace
{

[[nodiscard]] std::string digitsOnly(const std::string_view value)
{
    std::string digits;
    for (const char rawCharacter : value)
    {
        const auto character = static_cast<unsigned char>(rawCharacter);
        if (std::isdigit(character) != 0)
        {
            digits.push_back(static_cast<char>(character));
        }
        else if (character != '+' && character != ' ' &&
                 character != '-' && character != '(' && character != ')')
        {
            return {};
        }
    }
    return digits;
}

template <std::size_t Size>
[[nodiscard]] int checksum(
    const std::string_view digits,
    const std::array<int, Size>& weights) noexcept
{
    int sum = 0;
    for (std::size_t index = 0; index < Size; ++index)
    {
        sum += (digits[index] - '0') * weights[index];
    }
    return (sum % 11) % 10;
}

} // namespace

bool isValidInn(const std::string_view value) noexcept
{
    if (value.size() != 10 && value.size() != 12)
    {
        return false;
    }

    if (!std::all_of(value.begin(), value.end(), [](const char character)
        { return character >= '0' && character <= '9'; }))
    {
        return false;
    }

    if (value.size() == 10)
    {
        constexpr std::array<int, 9> weights{
            2, 4, 10, 3, 5, 9, 4, 6, 8};
        return checksum(value, weights) == value[9] - '0';
    }

    constexpr std::array<int, 11> firstWeights{
        7, 2, 4, 10, 3, 5, 9, 4, 6, 8, 0};
    constexpr std::array<int, 11> secondWeights{
        3, 7, 2, 4, 10, 3, 5, 9, 4, 6, 8};
    const int first = checksum(value, firstWeights);
    const int second = checksum(value, secondWeights);
    return first == value[10] - '0' && second == value[11] - '0';
}

bool isValidEmail(const std::string_view value) noexcept
{
    if (value.empty() ||
        std::any_of(value.begin(), value.end(), [](const unsigned char c)
            { return std::isspace(c) != 0; }))
    {
        return false;
    }

    const std::size_t at = value.find('@');
    if (at == std::string_view::npos || at == 0 ||
        at != value.rfind('@') || at + 1 >= value.size())
    {
        return false;
    }

    const std::size_t dot = value.find('.', at + 2);
    return dot != std::string_view::npos &&
           dot + 1 < value.size() &&
           value[at + 1] != '.' &&
           value.front() != '.' &&
           value.back() != '.';
}

std::optional<std::string> normalizePhone(const std::string_view value)
{
    std::string digits = digitsOnly(value);
    if (digits.empty())
    {
        return std::nullopt;
    }

    if (digits.size() == 10)
    {
        digits.insert(digits.begin(), '7');
    }
    else if (digits.size() == 11 && digits.front() == '8')
    {
        digits.front() = '7';
    }

    if (digits.size() != 11 || digits.front() != '7')
    {
        return std::nullopt;
    }

    return "+7 " + digits.substr(1, 3) + " " +
           digits.substr(4, 3) + "-" +
           digits.substr(7, 2) + "-" +
           digits.substr(9, 2);
}

bool isValidPhone(const std::string_view value)
{
    return normalizePhone(value).has_value();
}

} // namespace supplier_db::ui::input_validation
