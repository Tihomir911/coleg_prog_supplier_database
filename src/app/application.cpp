#include "supplier_db/app/application.hpp"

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
        << "Version: 0.1.0\n\n"
        << "Application foundation is ready.\n"
        << "Database connectivity is the next step.\n";

    return 0;
}

} // namespace supplier_db::app
