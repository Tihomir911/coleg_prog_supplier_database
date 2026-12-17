#include "supplier_db/config/database_config.hpp"

#include <cstdlib>
#include <string>

namespace supplier_db::config
{

DatabaseConfig DatabaseConfig::fromEnvironment()
{
    constexpr const char* localConnection =
        "host=127.0.0.1 port=5432 dbname=supplier_db user=supplier_app";

    const char* const environmentValue = std::getenv("SUPPLIER_DB_CONN");

    if (environmentValue != nullptr && environmentValue[0] != '\0')
    {
        return DatabaseConfig{std::string{environmentValue}};
    }

    return DatabaseConfig{localConnection};
}

bool DatabaseConfig::hasRequiredFields() const noexcept
{
    return !connectionString.empty();
}

} // namespace supplier_db::config
