#include "supplier_db/repositories/supplier_repository.hpp"

#include <pqxx/pqxx>

#include <cstddef>
#include <string>
#include <utility>

namespace supplier_db::repositories
{
namespace
{

[[nodiscard]] std::optional<std::string> readOptionalString(
    const pqxx::row& row,
    const char* column)
{
    if (row[column].is_null())
    {
        return std::nullopt;
    }

    return row[column].as<std::string>();
}

[[nodiscard]] models::Supplier readSupplier(const pqxx::row& row)
{
    const auto status = models::supplierStatusFromString(
        row["status"].as<std::string>());

    return models::Supplier{
        row["supplier_id"].as<std::int64_t>(),
        row["name"].as<std::string>(),
        readOptionalString(row, "inn"),
        readOptionalString(row, "email"),
        readOptionalString(row, "phone"),
        readOptionalString(row, "address"),
        status.value_or(models::SupplierStatus::archived)
    };
}

} // namespace

SupplierRepository::SupplierRepository(database::Database& database) noexcept
    : database_{database}
{
}

std::vector<models::Supplier> SupplierRepository::listAll() const
{
    pqxx::read_transaction transaction{database_.connection()};
    const pqxx::result rows = transaction.exec(
        "SELECT supplier_id, name, inn, email, phone, address, status "
        "FROM suppliers "
        "ORDER BY name ASC, supplier_id ASC");

    std::vector<models::Supplier> suppliers;
    if (rows.size() > 0)
    {
        suppliers.reserve(static_cast<std::size_t>(rows.size()));
    }

    for (const pqxx::row& row : rows)
    {
        suppliers.push_back(readSupplier(row));
    }

    return suppliers;
}

std::vector<models::Supplier> SupplierRepository::search(
    const std::string_view query) const
{
    pqxx::read_transaction transaction{database_.connection()};
    const pqxx::result rows = transaction.exec_params(
        "SELECT supplier_id, name, inn, email, phone, address, status "
        "FROM suppliers "
        "WHERE name ILIKE '%' || $1 || '%' "
        "   OR COALESCE(inn, '') ILIKE '%' || $1 || '%' "
        "   OR COALESCE(email, '') ILIKE '%' || $1 || '%' "
        "ORDER BY name ASC, supplier_id ASC",
        std::string{query});

    std::vector<models::Supplier> suppliers;
    if (rows.size() > 0)
    {
        suppliers.reserve(static_cast<std::size_t>(rows.size()));
    }

    for (const pqxx::row& row : rows)
    {
        suppliers.push_back(readSupplier(row));
    }

    return suppliers;
}

std::int64_t SupplierRepository::add(const models::SupplierInput& input)
{
    pqxx::work transaction{database_.connection()};
    const pqxx::result rows = transaction.exec_params(
        "INSERT INTO suppliers (name, inn, email, phone, address) "
        "VALUES ($1, NULLIF($2, ''), NULLIF($3, ''), "
        "        NULLIF($4, ''), NULLIF($5, '')) "
        "RETURNING supplier_id",
        input.name,
        input.inn.value_or(""),
        input.email.value_or(""),
        input.phone.value_or(""),
        input.address.value_or(""));

    const std::int64_t supplierId =
        rows.front()["supplier_id"].as<std::int64_t>();

    transaction.commit();
    return supplierId;
}

bool SupplierRepository::updateStatus(
    const std::int64_t supplierId,
    const models::SupplierStatus status)
{
    pqxx::work transaction{database_.connection()};
    const pqxx::result result = transaction.exec_params(
        "UPDATE suppliers "
        "SET status = $1, updated_at = CURRENT_TIMESTAMP "
        "WHERE supplier_id = $2",
        std::string{models::toString(status)},
        supplierId);

    const bool updated = result.affected_rows() > 0;
    transaction.commit();
    return updated;
}

bool SupplierRepository::addRating(const models::SupplierRatingInput& input)
{
    pqxx::work transaction{database_.connection()};
    const pqxx::result result = transaction.exec_params(
        "INSERT INTO supplier_ratings (supplier_id, score, comment) "
        "VALUES ($1, $2, NULLIF($3, '')) "
        "RETURNING rating_id",
        input.supplierId,
        input.score,
        input.comment.value_or(""));

    const bool inserted = !result.empty();
    transaction.commit();
    return inserted;
}

models::SupplierSummary SupplierRepository::getSummary() const
{
    pqxx::read_transaction transaction{database_.connection()};
    const pqxx::row row = transaction.exec1(
        "SELECT "
        "COUNT(*) AS total, "
        "COUNT(*) FILTER (WHERE status = 'active') AS active, "
        "COUNT(*) FILTER (WHERE status = 'blocked') AS blocked, "
        "COUNT(*) FILTER (WHERE status = 'archived') AS archived "
        "FROM suppliers");

    return models::SupplierSummary{
        row["total"].as<std::int64_t>(),
        row["active"].as<std::int64_t>(),
        row["blocked"].as<std::int64_t>(),
        row["archived"].as<std::int64_t>()
    };
}

} // namespace supplier_db::repositories
