#pragma once

#include "supplier_db/config/database_config.hpp"

#include <pqxx/pqxx>

#include <string>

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
    [[nodiscard]] static std::string buildConnectionString(
        const config::DatabaseConfig& config);

    pqxx::connection connection_;
};

} // namespace supplier_db::database
