#pragma once

#include "supplier_db/database/database.hpp"
#include "supplier_db/models/supplier.hpp"

#include <cstdint>
#include <string_view>
#include <vector>

namespace supplier_db::repositories
{

class SupplierRepository final
{
public:
    explicit SupplierRepository(database::Database& database) noexcept;

    [[nodiscard]] std::vector<models::Supplier> listAll() const;
    [[nodiscard]] std::vector<models::Supplier> search(
        std::string_view query) const;
    [[nodiscard]] std::int64_t add(const models::SupplierInput& input);
    [[nodiscard]] bool updateStatus(
        std::int64_t supplierId,
        models::SupplierStatus status);
    [[nodiscard]] bool addRating(const models::SupplierRatingInput& input);
    [[nodiscard]] models::SupplierSummary getSummary() const;

private:
    database::Database& database_;
};

} // namespace supplier_db::repositories
