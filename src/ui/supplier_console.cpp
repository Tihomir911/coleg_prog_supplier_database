#include "supplier_db/ui/supplier_console.hpp"

#include <charconv>
#include <chrono>
#include <cstdlib>
#include <array>
#include <algorithm>
#include <istream>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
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

        if (running && terminal_.isInteractive())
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

    std::jthread truckAnimation;
    if (terminal_.isInteractive())
    {
        truckAnimation = std::jthread([this](const std::stop_token stop)
        {
            constexpr std::array<std::string_view, 6> truck{{
                "  __________________________________________",
                " | [====] [====] [====] [====]              |",
                " |_________________________________________|___",
                "                                             |  _ \\",
                "                                             |_____|",
                "                                               O O"
            }};
            constexpr std::array<std::string_view, 6> truckColors{{
                "\\033[1;36m", "\\033[1;36m", "\\033[1;36m",
                "\\033[1;35m", "\\033[1;35m", "\\033[1;33m"
            }};
            constexpr int areaWidth = 48;
            constexpr int firstColumn = 32;
            constexpr int firstRow = 5;
            constexpr int truckWidth = 47;

            while (!stop.stop_requested())
            {
                for (int position = areaWidth; position >= -truckWidth; --position)
                {
                    if (stop.stop_requested())
                    {
                        break;
                    }

                    output_ << "\\033[s";
                    for (std::size_t row = 0; row < truck.size(); ++row)
                    {
                        output_ << "\\033[" << (firstRow + row) << ";"
                                << firstColumn << "H"
                                << std::string(areaWidth, ' ');

                        const int visibleStart = std::max(position, 0);
                        const int visibleEnd = std::min(
                            position + static_cast<int>(truck[row].size()),
                            areaWidth);
                        if (visibleStart < visibleEnd)
                        {
                            const std::size_t sourceStart =
                                static_cast<std::size_t>(visibleStart - position);
                            const std::size_t visibleLength =
                                static_cast<std::size_t>(visibleEnd - visibleStart);
                            output_ << truckColors[row]
                                    << truck[row].substr(sourceStart, visibleLength)
                                    << "\\033[0m";
                        }
                    }
                    output_ << "\\033[u";
                    output_.flush();
                    std::this_thread::sleep_for(std::chrono::milliseconds{75});
                }

                std::this_thread::sleep_for(std::chrono::milliseconds{350});
            }

            output_ << "\\033[s";
            for (std::size_t row = 0; row < truck.size(); ++row)
            {
                output_ << "\\033[" << (firstRow + row) << ";"
                        << firstColumn << "H"
                        << std::string(areaWidth, ' ');
            }
            output_ << "\\033[u";
            output_.flush();
        });
    }

    std::string value;
    if (!std::getline(input_, value))
    {
        return false;
    }

    truckAnimation.request_stop();
    if (truckAnimation.joinable())
    {
        truckAnimation.join();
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
        output_ << ansi(warningColor)
                << "Идентификатор должен быть положительным целым числом."
                << ansi(resetColor) << '\n';
        return false;
    }

    return true;
}

bool SupplierConsole::readScore(int& score)
{
    const std::string value = readRequiredLine("Оценка (1-5): ");

    if (!parseInteger(value, score) || score < 1 || score > 5)
    {
        output_ << ansi(warningColor)
                << "Оценка должна быть целым числом от 1 до 5."
                << ansi(resetColor) << '\n';
        return false;
    }

    return true;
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
        << "                                            " << truck[0] << '\n'
        << "                                            " << truck[1] << '\n'
        << "                                            " << truck[2] << '\n'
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
    supplier.inn = makeOptional(readOptionalLine("ИНН: "));
    supplier.email = makeOptional(readOptionalLine("Электронная почта: "));
    supplier.phone = makeOptional(readOptionalLine("Телефон: "));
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
        output_ << ansi(warningColor)
                << "Неизвестный статус."
                << ansi(resetColor) << '\n';
        return;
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
