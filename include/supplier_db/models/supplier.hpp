#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace supplier_db::models
{

enum class SupplierStatus
{
    active,
    blocked,
    archived
};

[[nodiscard]] std::string_view toString(SupplierStatus status) noexcept;
[[nodiscard]] std::optional<SupplierStatus> supplierStatusFromString(
    std::string_view value) noexcept;

struct Supplier final
{
    std::int64_t id{};
    std::string name;
    std::optional<std::string> inn;
    std::optional<std::string> email;
    std::optional<std::string> phone;
    std::optional<std::string> address;
    SupplierStatus status{SupplierStatus::active};
};

struct SupplierInput final
{
    std::string name;
    std::optional<std::string> inn;
    std::optional<std::string> email;
    std::optional<std::string> phone;
    std::optional<std::string> address;
};

struct SupplierRatingInput final
{
    std::int64_t supplierId{};
    int score{};
    std::optional<std::string> comment;
};

struct SupplierSummary final
{
    std::int64_t total{};
    std::int64_t active{};
    std::int64_t blocked{};
    std::int64_t archived{};
};

} // namespace supplier_db::models
