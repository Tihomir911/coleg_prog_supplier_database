#include "supplier_db/ui/input_validation.hpp"

#include <iostream>
#include <string_view>

namespace
{
int failures = 0;

void expect(const bool condition, const std::string_view description)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << description << '\n';
        ++failures;
    }
}
}

int main()
{
    using namespace supplier_db::ui::input_validation;

    expect(isValidInn("7707083893"), "valid 10-digit INN");
    expect(!isValidInn("7707083894"), "invalid INN checksum");
    expect(!isValidInn("12345"), "short INN");
    expect(isValidEmail("user@example.com"), "valid email");
    expect(!isValidEmail("user.example.com"), "email without at sign");
    expect(!isValidEmail("user@"), "incomplete email");

    const auto phone = normalizePhone("+7 999 123-45-67");
    expect(phone.has_value(), "formatted phone is accepted");
    expect(phone == "+7 999 123-45-67", "phone formatting is stable");
    expect(normalizePhone("89991234567") == "+7 999 123-45-67",
           "phone with leading 8 is normalized");
    expect(!isValidPhone("123"), "short phone is rejected");

    if (failures != 0)
    {
        std::cerr << failures << " input validation test(s) failed.\n";
        return 1;
    }

    std::cout << "All input validation tests passed.\n";
    return 0;
}
