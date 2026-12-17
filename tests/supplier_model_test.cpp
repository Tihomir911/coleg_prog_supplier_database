#include "supplier_db/models/supplier.hpp"

#include <iostream>
#include <string_view>

namespace
{

int failures = 0;

void expectEqual(
    const std::string_view actual,
    const std::string_view expected,
    const std::string_view description)
{
    if (actual == expected)
    {
        return;
    }

    std::cerr << "FAIL: " << description
              << " (expected: " << expected
              << ", actual: " << actual << ")\n";
    ++failures;
}

void expectStatus(
    const std::optional<supplier_db::models::SupplierStatus> actual,
    const supplier_db::models::SupplierStatus expected,
    const std::string_view description)
{
    if (actual == expected)
    {
        return;
    }

    std::cerr << "FAIL: " << description << '\n';
    ++failures;
}

void expectNoStatus(
    const std::optional<supplier_db::models::SupplierStatus> actual,
    const std::string_view description)
{
    if (!actual.has_value())
    {
        return;
    }

    std::cerr << "FAIL: " << description << '\n';
    ++failures;
}

} // namespace

int main()
{
    using supplier_db::models::SupplierStatus;

    expectEqual(
        supplier_db::models::toString(SupplierStatus::active),
        "active",
        "active status serialization");
    expectEqual(
        supplier_db::models::toString(SupplierStatus::blocked),
        "blocked",
        "blocked status serialization");
    expectEqual(
        supplier_db::models::toString(SupplierStatus::archived),
        "archived",
        "archived status serialization");

    expectStatus(
        supplier_db::models::supplierStatusFromString("active"),
        SupplierStatus::active,
        "active status parsing");
    expectStatus(
        supplier_db::models::supplierStatusFromString("blocked"),
        SupplierStatus::blocked,
        "blocked status parsing");
    expectStatus(
        supplier_db::models::supplierStatusFromString("archived"),
        SupplierStatus::archived,
        "archived status parsing");

    expectNoStatus(
        supplier_db::models::supplierStatusFromString("unknown"),
        "unknown status must be rejected");
    expectNoStatus(
        supplier_db::models::supplierStatusFromString(""),
        "empty status must be rejected");

    if (failures != 0)
    {
        std::cerr << failures << " test(s) failed.\n";
        return 1;
    }

    std::cout << "All supplier model tests passed.\n";
    return 0;
}
