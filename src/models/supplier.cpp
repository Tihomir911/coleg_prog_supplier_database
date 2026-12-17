#include "supplier_db/models/supplier.hpp"

namespace supplier_db::models
{

std::string_view toString(const SupplierStatus status) noexcept
{
    switch (status)
    {
    case SupplierStatus::active:
        return "active";
    case SupplierStatus::blocked:
        return "blocked";
    case SupplierStatus::archived:
        return "archived";
    }

    return "archived";
}

std::optional<SupplierStatus> supplierStatusFromString(
    const std::string_view value) noexcept
{
    if (value == "active")
    {
        return SupplierStatus::active;
    }

    if (value == "blocked")
    {
        return SupplierStatus::blocked;
    }

    if (value == "archived")
    {
        return SupplierStatus::archived;
    }

    return std::nullopt;
}

} // namespace supplier_db::models
