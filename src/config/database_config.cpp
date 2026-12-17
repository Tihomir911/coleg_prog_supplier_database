#include "supplier_db/config/database_config.hpp"

#include <charconv>
#include <cstdlib>
#include <stdexcept>
#include <string_view>
#include <system_error>

namespace supplier_db::config
{
namespace
{

[[nodiscard]] std::string readEnvironmentVariable(const char* name)
{
    const char* const value = std::getenv(name);
    return value == nullptr ? std::string{} : std::string{value};
}

[[nodiscard]] std::uint16_t readPort()
{
    const std::string value = readEnvironmentVariable("SUPPLIER_DB_PORT");

    if (value.empty())
    {
        return 5432;
    }

    unsigned int parsedPort = 0;
    const char* const begin = value.data();
    const char* const end = begin + value.size();

    const auto [position, error] = std::from_chars(begin, end, parsedPort);

    if (error != std::errc{} || position != end ||
        parsedPort == 0 || parsedPort > 65535)
    {
        throw std::invalid_argument{
            "SUPPLIER_DB_PORT must be an integer between 1 and 65535"
        };
    }

    return static_cast<std::uint16_t>(parsedPort);
}

} // namespace

DatabaseConfig DatabaseConfig::fromEnvironment()
{
    DatabaseConfig config;

    const std::string host = readEnvironmentVariable("SUPPLIER_DB_HOST");
    if (!host.empty())
    {
        config.host = host;
    }

    config.port = readPort();
    config.database = readEnvironmentVariable("SUPPLIER_DB_NAME");
    config.username = readEnvironmentVariable("SUPPLIER_DB_USER");
    config.password = readEnvironmentVariable("SUPPLIER_DB_PASSWORD");

    return config;
}

bool DatabaseConfig::hasRequiredFields() const noexcept
{
    return !host.empty() && !database.empty() && !username.empty();
}

} // namespace supplier_db::config
