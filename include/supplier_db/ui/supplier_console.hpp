#pragma once

#include "supplier_db/services/supplier_service.hpp"
#include "supplier_db/ui/terminal.hpp"
#include "supplier_db/ui/truck_scene.hpp"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <iosfwd>
#include <string>
#include <string_view>
#include <vector>

namespace supplier_db::ui
{

class SupplierConsole final
{
public:
    explicit SupplierConsole(
        services::SupplierService& supplierService,
        std::istream& input,
        std::ostream& output) noexcept;

    void run();

private:
    [[nodiscard]] bool readMenuChoice(int& choice);
    [[nodiscard]] std::string readRequiredLine(std::string_view prompt);
    [[nodiscard]] std::string readOptionalLine(std::string_view prompt);
    [[nodiscard]] std::string readOptionalValidatedLine(
        std::string_view prompt,
        std::string_view formatHint,
        bool (*validator)(std::string_view));
    [[nodiscard]] bool readPositiveId(std::string_view prompt, std::int64_t& id);
    [[nodiscard]] bool readScore(int& score);

    void printMenu();
    void listSuppliers();
    void searchSuppliers();
    void addSupplier();
    void updateSupplierStatus();
    void addRating();
    void showSummary() const;
    void printSuppliers(
        const std::vector<models::Supplier>& suppliers) const;
    void printError(const std::exception& error) const;

    services::SupplierService& supplierService_;
    Terminal terminal_;
    TruckScene truckScene_;
    std::istream& input_;
    std::ostream& output_;
};

} // namespace supplier_db::ui
