#pragma once

#include <cstdint>
#include <string>

namespace supplier_db::config
{

struct DatabaseConfig final
{
    std::string host{"127.0.0.1"};
    std::uint16_t port{5432};
    std::string database;
    std::string username;
    std::string password;

    [[nodiscard]] static DatabaseConfig fromEnvironment();
    [[nodiscard]] bool hasRequiredFields() const noexcept;
};

} // namespace supplier_db::config
