#include "supplier_db/app/application.hpp"

#include "supplier_db/config/database_config.hpp"
#include "supplier_db/database/database.hpp"
#include "supplier_db/repositories/supplier_repository.hpp"
#include "supplier_db/services/supplier_service.hpp"
#include "supplier_db/ui/supplier_console.hpp"

#include <exception>
#include <iostream>

namespace supplier_db::app
{

int Application::run() const
{
    std::cout
        << "========================================\n"
        << "          SUPPLIER DATABASE             \n"
        << "========================================\n"
        << "Supplier and procurement management\n"
        << "Version: 0.1.0\n\n";

    try
    {
        const config::DatabaseConfig databaseConfig =
            config::DatabaseConfig::fromEnvironment();

        if (!databaseConfig.hasRequiredFields())
        {
            std::cerr
                << "Database configuration is incomplete.\n"
                << "Set SUPPLIER_DB_NAME and SUPPLIER_DB_USER.\n"
                << "SUPPLIER_DB_HOST and SUPPLIER_DB_PORT are optional.\n";
            return 2;
        }

        database::Database database{databaseConfig};
        std::cout << "PostgreSQL connection established.\n\n";

        repositories::SupplierRepository supplierRepository{database};
        services::SupplierService supplierService{supplierRepository};
        ui::SupplierConsole console{supplierService, std::cin, std::cout};

        console.run();
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Application error: " << error.what() << '\n';
        return 1;
    }
}

} // namespace supplier_db::app
