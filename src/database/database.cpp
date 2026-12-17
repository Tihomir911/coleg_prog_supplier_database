#include "supplier_db/database/database.hpp"

#include <string>
#include <string_view>

namespace supplier_db::database
{
namespace
{

[[nodiscard]] std::string quoteConnectionValue(const std::string_view value)
{
    std::string escaped;
    escaped.reserve(value.size() + 2);
    escaped.push_back('\'');

    for (const char character : value)
    {
        if (character == '\\' || character == '\'')
        {
            escaped.push_back('\\');
        }
        escaped.push_back(character);
    }

    escaped.push_back('\'');
    return escaped;
}

void appendParameter(
    std::string& connectionString,
    const std::string_view name,
    const std::string_view value)
{
    if (!connectionString.empty())
    {
        connectionString.push_back(' ');
    }

    connectionString.append(name);
    connectionString.push_back('=');
    connectionString.append(quoteConnectionValue(value));
}

} // namespace

Database::Database(const config::DatabaseConfig& config)
    : connection_{buildConnectionString(config)}
{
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

std::string Database::buildConnectionString(
    const config::DatabaseConfig& config)
{
    std::string result;

    appendParameter(result, "host", config.host);
    appendParameter(result, "port", std::to_string(config.port));
    appendParameter(result, "dbname", config.database);
    appendParameter(result, "user", config.username);

    if (!config.password.empty())
    {
        appendParameter(result, "password", config.password);
    }

    return result;
}

} // namespace supplier_db::database
