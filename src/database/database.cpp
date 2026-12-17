#include "supplier_db/database/database.hpp"

#include <stdexcept>

namespace supplier_db::database
{

Database::Database(const config::DatabaseConfig& config)
    : connection_{config.connectionString}
{
    if (!connection_.is_open())
    {
        throw std::runtime_error{"PostgreSQL connection could not be opened"};
    }
}

pqxx::connection& Database::connection() noexcept
{
    return connection_;
}

const pqxx::connection& Database::connection() const noexcept
{
    return connection_;
}

bool Database::isOpen() const noexcept
{
    return connection_.is_open();
}

} // namespace supplier_db::database
