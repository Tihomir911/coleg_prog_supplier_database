#include "supplier_db/services/supplier_service.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <string>
#include <utility>

namespace supplier_db::services
{
namespace
{

[[nodiscard]] std::string trim(std::string value)
{
    const auto isNotSpace = [](const unsigned char character)
    {
        return std::isspace(character) == 0;
    };

    const auto first = std::find_if(value.begin(), value.end(), isNotSpace);
    const auto last = std::find_if(value.rbegin(), value.rend(), isNotSpace).base();

    if (first >= last)
    {
        return {};
    }

    return std::string{first, last};
}

[[nodiscard]] std::optional<std::string> normalizeOptional(
    std::optional<std::string> value)
{
    if (!value.has_value())
    {
        return std::nullopt;
    }

    std::string normalized = trim(std::move(*value));
    if (normalized.empty())
    {
        return std::nullopt;
    }

    return normalized;
}

} // namespace

SupplierService::SupplierService(
    repositories::SupplierRepository& repository) noexcept
    : repository_{repository}
{
}

std::vector<models::Supplier> SupplierService::listSuppliers() const
{
    return repository_.listAll();
}

std::vector<models::Supplier> SupplierService::searchSuppliers(
    const std::string_view query) const
{
    const std::string normalizedQuery = trim(std::string{query});
    if (normalizedQuery.empty())
    {
        throw std::invalid_argument{"Search query must not be empty"};
    }

    return repository_.search(normalizedQuery);
}

std::int64_t SupplierService::addSupplier(models::SupplierInput input)
{
    input.name = trim(std::move(input.name));
    if (input.name.empty())
    {
        throw std::invalid_argument{"Supplier name is required"};
    }

    input.inn = normalizeOptional(std::move(input.inn));
    input.email = normalizeOptional(std::move(input.email));
    input.phone = normalizeOptional(std::move(input.phone));
    input.address = normalizeOptional(std::move(input.address));

    return repository_.add(input);
}

bool SupplierService::updateSupplierStatus(
    const std::int64_t supplierId,
    const models::SupplierStatus status)
{
    if (supplierId <= 0)
    {
        throw std::invalid_argument{"Supplier ID must be positive"};
    }

    return repository_.updateStatus(supplierId, status);
}

bool SupplierService::addRating(models::SupplierRatingInput input)
{
    if (input.supplierId <= 0)
    {
        throw std::invalid_argument{"Supplier ID must be positive"};
    }

    if (input.score < 1 || input.score > 5)
    {
        throw std::invalid_argument{"Rating score must be between 1 and 5"};
    }

    input.comment = normalizeOptional(std::move(input.comment));
    return repository_.addRating(input);
}

models::SupplierSummary SupplierService::getSummary() const
{
    return repository_.getSummary();
}

} // namespace supplier_db::services
