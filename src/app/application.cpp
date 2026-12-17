#include "supplier_db/app/application.hpp"

#include "supplier_db/config/database_config.hpp"

#include <iostream>

namespace supplier_db::app
{

int Application::run() const
{
    const config::DatabaseConfig databaseConfig =
        config::DatabaseConfig::fromEnvironment();

    std::cout
        << "========================================\n"
        << "          SUPPLIER DATABASE             \n"
        << "========================================\n"
        << "Supplier and procurement management\n"
        << "Version: 0.1.0\n\n"
        << "Database configuration: "
        << (databaseConfig.hasRequiredFields() ? "ready" : "incomplete")
        << '\n';

    if (!databaseConfig.hasRequiredFields())
    {
        std::cout
            << "Set SUPPLIER_DB_NAME and SUPPLIER_DB_USER "
            << "to configure the database connection.\n";
    }

    std::cout << "\nApplication foundation is ready.\n";

    return 0;
}

} // namespace supplier_db::app
