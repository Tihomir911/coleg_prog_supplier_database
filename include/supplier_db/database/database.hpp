#pragma once

#include "supplier_db/config/database_config.hpp"

#include <pqxx/pqxx>

namespace supplier_db::database
{

class Database final
{
public:
    explicit Database(const config::DatabaseConfig& config);

    [[nodiscard]] pqxx::connection& connection() noexcept;
    [[nodiscard]] const pqxx::connection& connection() const noexcept;
    [[nodiscard]] bool isOpen() const noexcept;

private:
    pqxx::connection connection_;
};

} // namespace supplier_db::database
