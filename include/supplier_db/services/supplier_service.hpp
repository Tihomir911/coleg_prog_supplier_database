#pragma once

#include "supplier_db/models/supplier.hpp"
#include "supplier_db/repositories/supplier_repository.hpp"

#include <cstdint>
#include <string_view>
#include <vector>

namespace supplier_db::services
{

class SupplierService final
{
public:
    explicit SupplierService(repositories::SupplierRepository& repository) noexcept;

    [[nodiscard]] std::vector<models::Supplier> listSuppliers() const;
    [[nodiscard]] std::vector<models::Supplier> searchSuppliers(
        std::string_view query) const;
    [[nodiscard]] std::int64_t addSupplier(models::SupplierInput input);
    [[nodiscard]] bool updateSupplierStatus(
        std::int64_t supplierId,
        models::SupplierStatus status);
    [[nodiscard]] bool addRating(models::SupplierRatingInput input);
    [[nodiscard]] models::SupplierSummary getSummary() const;

private:
    repositories::SupplierRepository& repository_;
};

} // namespace supplier_db::services
