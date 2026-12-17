#include "supplier_db/ui/supplier_console.hpp"

#include <charconv>
#include <iomanip>
#include <istream>
#include <optional>
#include <ostream>
#include <string>
#include <system_error>
#include <utility>

namespace supplier_db::ui
{
namespace
{

[[nodiscard]] std::string optionalValue(
    const std::optional<std::string>& value)
{
    return value.value_or("-");
}

[[nodiscard]] std::optional<std::string> makeOptional(std::string value)
{
    if (value.empty())
    {
        return std::nullopt;
    }

    return value;
}

[[nodiscard]] bool parseInteger(
    const std::string& value,
    int& result) noexcept
{
    const char* const begin = value.data();
    const char* const end = begin + value.size();
    const auto [position, error] = std::from_chars(begin, end, result);

    return error == std::errc{} && position == end;
}

[[nodiscard]] bool parseInteger(
    const std::string& value,
    std::int64_t& result) noexcept
{
    const char* const begin = value.data();
    const char* const end = begin + value.size();
    const auto [position, error] = std::from_chars(begin, end, result);

    return error == std::errc{} && position == end;
}

} // namespace

SupplierConsole::SupplierConsole(
    services::SupplierService& supplierService,
    std::istream& input,
    std::ostream& output) noexcept
    : supplierService_{supplierService},
      input_{input},
      output_{output}
{
}

void SupplierConsole::run()
{
    bool running = true;

    while (running)
    {
        printMenu();

        int choice = 0;
        if (!readMenuChoice(choice))
        {
            break;
        }

        try
        {
            switch (choice)
            {
            case 1:
                listSuppliers();
                break;
            case 2:
                searchSuppliers();
                break;
            case 3:
                addSupplier();
                break;
            case 4:
                updateSupplierStatus();
                break;
            case 5:
                addRating();
                break;
            case 6:
                showSummary();
                break;
            case 0:
                running = false;
                break;
            default:
                output_ << "Неизвестный пункт меню. Повторите ввод.\n";
                break;
            }
        }
        catch (const std::exception& error)
        {
            printError(error);
        }

        if (running)
        {
            output_ << '\n';
        }
    }

    output_ << "Работа приложения завершена.\n";
}

bool SupplierConsole::readMenuChoice(int& choice)
{
    output_ << "Выберите действие: ";

    std::string value;
    if (!std::getline(input_, value))
    {
        return false;
    }

    if (!parseInteger(value, choice))
    {
        choice = -1;
        output_ << "Введите целое число.\n";
        return true;
    }

    return true;
}

std::string SupplierConsole::readRequiredLine(const std::string_view prompt)
{
    output_ << prompt;

    std::string value;
    std::getline(input_, value);
    return value;
}

std::string SupplierConsole::readOptionalLine(const std::string_view prompt)
{
    return readRequiredLine(prompt);
}

bool SupplierConsole::readPositiveId(
    const std::string_view prompt,
    std::int64_t& id)
{
    const std::string value = readRequiredLine(prompt);

    if (!parseInteger(value, id) || id <= 0)
    {
        output_ << "Идентификатор должен быть положительным целым числом.\n";
        return false;
    }

    return true;
}

bool SupplierConsole::readScore(int& score)
{
    const std::string value = readRequiredLine("Оценка (1-5): ");

    if (!parseInteger(value, score) || score < 1 || score > 5)
    {
        output_ << "Оценка должна быть целым числом от 1 до 5.\n";
        return false;
    }

    return true;
}

void SupplierConsole::printMenu() const
{
    output_
        << "========================================\n"
        << "          БАЗА ДАННЫХ ПОСТАВЩИКОВ      \n"
        << "========================================\n"
        << "1. Показать всех поставщиков\n"
        << "2. Найти поставщика\n"
        << "3. Добавить поставщика\n"
        << "4. Изменить статус поставщика\n"
        << "5. Добавить оценку поставщику\n"
        << "6. Сводная информация\n"
        << "0. Выход\n"
        << "----------------------------------------\n";
}

void SupplierConsole::listSuppliers()
{
    printSuppliers(supplierService_.listSuppliers());
}

void SupplierConsole::searchSuppliers()
{
    const std::string query = readRequiredLine(
        "Введите название, ИНН или электронную почту: ");

    printSuppliers(supplierService_.searchSuppliers(query));
}

void SupplierConsole::addSupplier()
{
    output_ << "Регистрация нового поставщика\n";

    models::SupplierInput supplier;
    supplier.name = readRequiredLine("Наименование (обязательно): ");
    supplier.inn = makeOptional(readOptionalLine("ИНН: "));
    supplier.email = makeOptional(readOptionalLine("Электронная почта: "));
    supplier.phone = makeOptional(readOptionalLine("Телефон: "));
    supplier.address = makeOptional(readOptionalLine("Адрес: "));

    const std::int64_t supplierId =
        supplierService_.addSupplier(std::move(supplier));

    output_ << "Поставщик успешно добавлен. ID: " << supplierId << '\n';
}

void SupplierConsole::updateSupplierStatus()
{
    std::int64_t supplierId = 0;
    if (!readPositiveId("ID поставщика: ", supplierId))
    {
        return;
    }

    output_
        << "Новый статус:\n"
        << "1. active (активен)\n"
        << "2. blocked (заблокирован)\n"
        << "3. archived (архив)\n";

    const std::string value = readRequiredLine("Выберите статус: ");

    models::SupplierStatus status;
    if (value == "1")
    {
        status = models::SupplierStatus::active;
    }
    else if (value == "2")
    {
        status = models::SupplierStatus::blocked;
    }
    else if (value == "3")
    {
        status = models::SupplierStatus::archived;
    }
    else
    {
        output_ << "Неизвестный статус.\n";
        return;
    }

    if (supplierService_.updateSupplierStatus(supplierId, status))
    {
        output_ << "Статус поставщика обновлён.\n";
    }
    else
    {
        output_ << "Поставщик с таким ID не найден.\n";
    }
}

void SupplierConsole::addRating()
{
    models::SupplierRatingInput rating;

    if (!readPositiveId("ID поставщика: ", rating.supplierId) ||
        !readScore(rating.score))
    {
        return;
    }

    rating.comment = makeOptional(readOptionalLine("Комментарий: "));

    if (supplierService_.addRating(std::move(rating)))
    {
        output_ << "Оценка успешно сохранена.\n";
    }
    else
    {
        output_ << "Не удалось сохранить оценку.\n";
    }
}

void SupplierConsole::showSummary() const
{
    const models::SupplierSummary summary = supplierService_.getSummary();

    output_
        << "Сводная информация по поставщикам\n"
        << "Всего:       " << summary.total << '\n'
        << "Активных:    " << summary.active << '\n'
        << "Заблокированных: " << summary.blocked << '\n'
        << "В архиве:    " << summary.archived << '\n';
}

void SupplierConsole::printSuppliers(
    const std::vector<models::Supplier>& suppliers) const
{
    if (suppliers.empty())
    {
        output_ << "Поставщики не найдены.\n";
        return;
    }

    output_ << std::left
            << std::setw(7) << "ID"
            << std::setw(30) << "Наименование"
            << std::setw(16) << "ИНН"
            << std::setw(28) << "Email"
            << std::setw(18) << "Телефон"
            << "Статус\n";

    output_ << std::string(112, '-') << '\n';

    for (const models::Supplier& supplier : suppliers)
    {
        output_ << std::left
                << std::setw(7) << supplier.id
                << std::setw(30) << supplier.name.substr(0, 28)
                << std::setw(16) << optionalValue(supplier.inn).substr(0, 14)
                << std::setw(28) << optionalValue(supplier.email).substr(0, 26)
                << std::setw(18) << optionalValue(supplier.phone).substr(0, 16)
                << models::toString(supplier.status) << '\n';
    }

    output_ << "Найдено записей: " << suppliers.size() << '\n';
}

void SupplierConsole::printError(const std::exception& error) const
{
    output_ << "Ошибка операции: " << error.what() << '\n';
}

} // namespace supplier_db::ui
