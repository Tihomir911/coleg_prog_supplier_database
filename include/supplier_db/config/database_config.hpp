#pragma once

#include <string>

namespace supplier_db::config
{

struct DatabaseConfig final
{
    std::string connectionString;

    [[nodiscard]] static DatabaseConfig fromEnvironment();
    [[nodiscard]] bool hasRequiredFields() const noexcept;
};

} // namespace supplier_db::config
