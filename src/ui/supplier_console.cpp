#include "supplier_db/ui/supplier_console.hpp"
#include "supplier_db/ui/input_validation.hpp"

#include <charconv>
#include <cstdlib>
#include <algorithm>
#include <istream>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace supplier_db::ui
{
namespace
{

constexpr std::string_view resetColor{"\033[0m"};
constexpr std::string_view accentColor{"\033[1;32m"};
constexpr std::string_view mutedColor{"\033[2;37m"};
constexpr std::string_view successColor{"\033[32m"};
constexpr std::string_view warningColor{"\033[33m"};
constexpr std::string_view errorColor{"\033[31m"};

[[nodiscard]] bool useColors() noexcept
{
    const char* const noColor = std::getenv("NO_COLOR");
    const char* const terminal = std::getenv("TERM");

    return noColor == nullptr &&
           terminal != nullptr &&
           std::string_view{terminal} != "dumb";
}

[[nodiscard]] std::string_view ansi(const std::string_view code) noexcept
{
    return useColors() ? code : std::string_view{};
}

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

[[nodiscard]] std::size_t utf8Length(const std::string_view value) noexcept
{
    std::size_t length = 0;

    for (const char rawCharacter : value)
    {
        const auto character = static_cast<unsigned char>(rawCharacter);
        if ((character & 0xC0U) != 0x80U)
        {
            ++length;
        }
    }

    return length;
}

[[nodiscard]] std::string fitText(
    const std::string_view value,
    const std::size_t width)
{
    if (utf8Length(value) <= width)
    {
        return std::string{value};
    }

    if (width <= 3)
    {
        return std::string(width, '.');
    }

    std::size_t bytes = 0;
    std::size_t characters = 0;

    while (bytes < value.size() && characters < width - 3)
    {
        const unsigned char character =
            static_cast<unsigned char>(value[bytes]);
        const std::size_t sequenceLength =
            character < 0x80U ? 1 :
            (character & 0xE0U) == 0xC0U ? 2 :
            (character & 0xF0U) == 0xE0U ? 3 : 4;

        if (bytes + sequenceLength > value.size())
        {
            break;
        }

        bytes += sequenceLength;
        ++characters;
    }

    return std::string{value.substr(0, bytes)} + "...";
}

[[nodiscard]] std::string padded(
    const std::string_view value,
    const std::size_t width)
{
    std::string result = fitText(value, width);
    const std::size_t length = utf8Length(result);

    if (length < width)
    {
        result.append(width - length, ' ');
    }

    return result;
}

[[nodiscard]] std::string_view statusLabel(
    const models::SupplierStatus status) noexcept
{
    switch (status)
    {
    case models::SupplierStatus::active:
        return "Активен";
    case models::SupplierStatus::blocked:
        return "Заблокирован";
    case models::SupplierStatus::archived:
        return "В архиве";
    }

    return "Неизвестен";
}

[[nodiscard]] std::string_view statusColor(
    const models::SupplierStatus status) noexcept
{
    switch (status)
    {
    case models::SupplierStatus::active:
        return successColor;
    case models::SupplierStatus::blocked:
        return warningColor;
    case models::SupplierStatus::archived:
        return mutedColor;
    }

    return errorColor;
}

} // namespace

SupplierConsole::SupplierConsole(
    services::SupplierService& supplierService,
    std::istream& input,
    std::ostream& output) noexcept
    : supplierService_{supplierService},
      terminal_{output},
      input_{input},
      output_{output}
{
}

void SupplierConsole::run()
{
    terminal_.begin();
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
            case 7:
                truckScene_.run(input_, output_, terminal_.isInteractive());
                break;
            case 0:
                running = false;
                break;
            default:
                output_ << ansi(warningColor)
                        << "Неизвестный пункт меню. Повторите ввод."
                        << ansi(resetColor) << '\n';
                break;
            }
        }
        catch (const std::exception& error)
        {
            printError(error);
        }

        if (running && choice != 7 && terminal_.isInteractive())
        {
            output_ << "\nНажмите Enter, чтобы продолжить...";
            output_.flush();
            std::string pause;
            if (!std::getline(input_, pause))
            {
                running = false;
            }
        }
    }

    terminal_.end();
    output_ << ansi(accentColor)
            << "Работа приложения завершена."
            << ansi(resetColor) << '\n';
}

bool SupplierConsole::readMenuChoice(int& choice)
{
    output_ << "Выберите действие: ";
    output_.flush();

    std::string value;
    if (!std::getline(input_, value))
    {
        return false;
    }

    if (!parseInteger(value, choice))
    {
        choice = -1;
        output_ << ansi(warningColor)
                << "Введите целое число."
                << ansi(resetColor) << '\n';
        return true;
    }

    return true;
}

std::string SupplierConsole::readRequiredLine(const std::string_view prompt)
{
    while (true)
    {
        output_ << prompt;
        output_.flush();

        std::string value;
        if (!std::getline(input_, value))
        {
            return {};
        }

        const auto first = value.find_first_not_of(" \t\r\n");
        if (first != std::string::npos)
        {
            return value;
        }

        output_ << ansi(warningColor)
                << "Поле не должно быть пустым. Повторите ввод.\n"
                << ansi(resetColor);
    }
}

std::string SupplierConsole::readOptionalLine(const std::string_view prompt)
{
    output_ << prompt;
    output_.flush();
    std::string value;
    if (!std::getline(input_, value))
    {
        return {};
    }
    return value;
}

std::string SupplierConsole::readOptionalValidatedLine(
    const std::string_view prompt,
    const std::string_view formatHint,
    bool (*validator)(std::string_view))
{
    while (true)
    {
        output_ << ansi(mutedColor) << formatHint << ansi(resetColor) << '\n';
        const std::string value = readOptionalLine(prompt);
        if (value.empty() || validator(value))
        {
            return value;
        }

        output_ << ansi(warningColor)
                << "Некорректный формат. Повторите ввод.\n"
                << ansi(resetColor);
    }
}

bool SupplierConsole::readPositiveId(
    const std::string_view prompt,
    std::int64_t& id)
{
    while (true)
    {
        const std::string value = readRequiredLine(prompt);
        if (!input_)
        {
            return false;
        }
        if (parseInteger(value, id) && id > 0)
        {
            return true;
        }

        output_ << ansi(warningColor)
                << "Идентификатор должен быть положительным целым числом. Повторите ввод."
                << ansi(resetColor) << '\n';
    }
}

bool SupplierConsole::readScore(int& score)
{
    while (true)
    {
        const std::string value = readRequiredLine("Оценка (1-5): ");
        if (!input_)
        {
            return false;
        }
        if (parseInteger(value, score) && score >= 1 && score <= 5)
        {
            return true;
        }

        output_ << ansi(warningColor)
                << "Оценка должна быть целым числом от 1 до 5. Повторите ввод."
                << ansi(resetColor) << '\n';
    }
}

void SupplierConsole::printMenu()
{
    terminal_.clearScreen();

    output_
        << ansi(accentColor)
        << "╭──────────────────────────────────────────────────────────╮\n"
        << "│                 БАЗА ДАННЫХ ПОСТАВЩИКОВ                  │\n"
        << "╰──────────────────────────────────────────────────────────╯\n"
        << ansi(mutedColor)
        << "\n\n"
        << ansi(resetColor)
        << "  Управление поставщиками и закупочной информацией\n\n"
        << "  " << ansi(accentColor) << "1" << ansi(resetColor)
        << "  Просмотр всех поставщиков\n"
        << "  " << ansi(accentColor) << "2" << ansi(resetColor)
        << "  Поиск поставщика\n"
        << "  " << ansi(accentColor) << "3" << ansi(resetColor)
        << "  Добавить поставщика\n"
        << "  " << ansi(accentColor) << "4" << ansi(resetColor)
        << "  Изменить статус поставщика\n"
        << "  " << ansi(accentColor) << "5" << ansi(resetColor)
        << "  Добавить оценку поставщику\n"
        << "  " << ansi(accentColor) << "6" << ansi(resetColor)
        << "  Сводная информация\n"
        << "  " << ansi(accentColor) << "7" << ansi(resetColor)
        << "  Показать Nya Express\n"
        << "  " << ansi(mutedColor) << "0" << ansi(resetColor)
        << "  Выход\n"
        << ansi(mutedColor)
        << "  ──────────────────────────────────────────────────────────\n"
        << ansi(resetColor);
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
    output_ << ansi(accentColor)
            << "Регистрация нового поставщика\n"
            << ansi(resetColor);

    models::SupplierInput supplier;
    supplier.name = readRequiredLine("Наименование (обязательно): ");

    std::string inn;
    while (true)
    {
        output_ << ansi(mutedColor)
                << "Формат ИНН:\\n"
                << "  Организация — 10 цифр\\n"
                << "  Пример: 7707083893\\n"
                << "  Шаблон: XXXXXXXXXX\\n\\n"
                << "  Индивидуальный предприниматель — 12 цифр\\n"
                << "  Пример: 500100732259\\n"
                << "  Шаблон: XXXXXXXXXXXX\\n"
                << ansi(resetColor);

        inn = readOptionalLine("ИНН: ");
        if (inn.empty() || input_validation::isValidInn(inn))
        {
            break;
        }

        output_ << ansi(warningColor);
        if (inn.size() != 10 && inn.size() != 12)
        {
            output_ << "Некорректный ИНН: требуется 10 или 12 цифр.";
        }
        else
        {
            output_ << "Некорректный ИНН: неверная контрольная сумма.";
        }
        output_ << " Повторите ввод.\\n" << ansi(resetColor);
    }
    supplier.inn = makeOptional(inn);

    const std::string email = readOptionalValidatedLine(
        "Электронная почта: ", "Формат: name@example.com.",
        input_validation::isValidEmail);
    supplier.email = makeOptional(email);

    while (true)
    {
        output_ << ansi(mutedColor)
                << "Формат: +_ ___ ___-__-__ (пример: +7 999 123-45-67)."
                << ansi(resetColor) << '\n';
        const std::string phone = readOptionalLine("Телефон: ");
        if (phone.empty())
        {
            supplier.phone = std::nullopt;
            break;
        }

        const auto normalized = input_validation::normalizePhone(phone);
        if (normalized.has_value())
        {
            supplier.phone = *normalized;
            break;
        }

        output_ << ansi(warningColor)
                << "Номер должен содержать 10 цифр или 11 цифр с кодом 7/8. Повторите ввод."
                << ansi(resetColor) << '\n';
    }

    supplier.address = makeOptional(readOptionalLine("Адрес: "));

    const std::int64_t supplierId =
        supplierService_.addSupplier(std::move(supplier));

    output_ << ansi(successColor)
            << "Поставщик успешно добавлен. ID: " << supplierId
            << ansi(resetColor) << '\n';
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

    models::SupplierStatus status;
    while (true)
    {
        const std::string value = readRequiredLine("Выберите статус: ");
        if (value == "1")
        {
            status = models::SupplierStatus::active;
            break;
        }
        if (value == "2")
        {
            status = models::SupplierStatus::blocked;
            break;
        }
        if (value == "3")
        {
            status = models::SupplierStatus::archived;
            break;
        }

        output_ << ansi(warningColor)
                << "Выберите 1, 2 или 3. Повторите ввод."
                << ansi(resetColor) << '\n';
    }

    if (supplierService_.updateSupplierStatus(supplierId, status))
    {
        output_ << ansi(successColor)
                << "Статус поставщика обновлён."
                << ansi(resetColor) << '\n';
    }
    else
    {
        output_ << ansi(warningColor)
                << "Поставщик с таким ID не найден."
                << ansi(resetColor) << '\n';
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
        output_ << ansi(successColor)
                << "Оценка успешно сохранена."
                << ansi(resetColor) << '\n';
    }
    else
    {
        output_ << ansi(warningColor)
                << "Не удалось сохранить оценку."
                << ansi(resetColor) << '\n';
    }
}

void SupplierConsole::showSummary() const
{
    const models::SupplierSummary summary = supplierService_.getSummary();

    output_
        << ansi(accentColor)
        << "СВОДНАЯ ИНФОРМАЦИЯ ПО ПОСТАВЩИКАМ\n"
        << ansi(resetColor)
        << "  Всего поставщиков:       " << summary.total << '\n'
        << "  Активных:                " << summary.active << '\n'
        << "  Заблокированных:         " << summary.blocked << '\n'
        << "  В архиве:                " << summary.archived << '\n';
}

void SupplierConsole::printSuppliers(
    const std::vector<models::Supplier>& suppliers) const
{
    if (suppliers.empty())
    {
        output_ << ansi(warningColor)
                << "Поставщики не найдены."
                << ansi(resetColor) << '\n';
        return;
    }

    constexpr std::size_t idWidth = 6;
    constexpr std::size_t nameWidth = 28;
    constexpr std::size_t innWidth = 14;
    constexpr std::size_t emailWidth = 26;
    constexpr std::size_t phoneWidth = 16;
    constexpr std::size_t statusWidth = 14;

    output_ << ansi(accentColor)
            << padded("ID", idWidth) << " "
            << padded("Наименование", nameWidth) << " "
            << padded("ИНН", innWidth) << " "
            << padded("Email", emailWidth) << " "
            << padded("Телефон", phoneWidth) << " "
            << padded("Статус", statusWidth)
            << ansi(resetColor) << '\n';

    output_ << ansi(mutedColor)
            << std::string(
                idWidth + nameWidth + innWidth + emailWidth +
                phoneWidth + statusWidth + 5, '-')
            << ansi(resetColor) << '\n';

    for (const models::Supplier& supplier : suppliers)
    {
        output_ << padded(std::to_string(supplier.id), idWidth) << " "
                << padded(supplier.name, nameWidth) << " "
                << padded(optionalValue(supplier.inn), innWidth) << " "
                << padded(optionalValue(supplier.email), emailWidth) << " "
                << padded(optionalValue(supplier.phone), phoneWidth) << " "
                << ansi(statusColor(supplier.status))
                << statusLabel(supplier.status)
                << ansi(resetColor) << '\n';
    }

    output_ << '\n'
            << ansi(mutedColor)
            << "Найдено записей: " << suppliers.size()
            << ansi(resetColor) << '\n';
}

void SupplierConsole::printError(const std::exception& error) const
{
    output_ << ansi(errorColor)
            << "Ошибка операции: " << error.what()
            << ansi(resetColor) << '\n';
}

} // namespace supplier_db::ui
