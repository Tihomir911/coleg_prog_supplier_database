#include "supplier_db/ui/truck_scene.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <istream>
#include <mutex>
#include <stop_token>
#include <ostream>
#include <string>
#include <string_view>
#include <thread>

namespace supplier_db::ui
{
namespace
{

constexpr std::array<std::string_view, 8> truck{{
    "           ",
    "            |  _____________________",
    "         ----| (===[[[========]]]====)",
    "      __//__]| (===[[[========]]]====)",
    "    >| ___  ||'(===[[[========]]]====)",
    "     [/.-.\\= |-|-.-.-----------.-.---|",
    "      |(o)|\\~~~~|(o)|\\~''~~''~|(o)|\\~",
    "       '-'       '-'           '-'"
}};

constexpr int sceneWidth = 72;
constexpr int sceneHeight = 12;
constexpr int sceneTop = 2;
constexpr int sceneLeft = 1;
constexpr int inputRow = sceneTop + sceneHeight + 2;
constexpr std::string_view truckColor{"\033[1;36m"};
constexpr std::string_view resetColor{"\033[0m"};

[[nodiscard]] int truckWidth() noexcept
{
    std::size_t width = 0;
    for (const std::string_view line : truck)
    {
        width = std::max(width, line.size());
    }
    return static_cast<int>(width);
}

void clearScene(std::ostream& output)
{
    for (int row = 0; row < sceneHeight; ++row)
    {
        output << "\033[" << (sceneTop + row) << ";" << sceneLeft << "H"
               << std::string(static_cast<std::size_t>(sceneWidth), ' ');
    }
}

void drawFrame(std::ostream& output, std::mutex& outputMutex, const int x, const int y)
{
    const std::lock_guard<std::mutex> lock{outputMutex};
    output << "\033[s";
    clearScene(output);

    for (std::size_t row = 0; row < truck.size(); ++row)
    {
        const int screenY = y + static_cast<int>(row);
        if (screenY < 0 || screenY >= sceneHeight)
        {
            continue;
        }

        const int lineWidth = static_cast<int>(truck[row].size());
        const int visibleLeft = std::max(x, 0);
        const int visibleRight = std::min(x + lineWidth, sceneWidth);
        if (visibleLeft >= visibleRight)
        {
            continue;
        }

        const std::size_t sourceOffset =
            static_cast<std::size_t>(visibleLeft - x);
        const std::size_t visibleLength =
            static_cast<std::size_t>(visibleRight - visibleLeft);

        output << "\033[" << (sceneTop + screenY) << ";"
               << (sceneLeft + visibleLeft) << "H"
               << truckColor
               << truck[row].substr(sourceOffset, visibleLength)
               << resetColor;
    }

    output << "\033[u";
    output.flush();
}

void clearSceneAndPrompt(std::ostream& output)
{
    output << "\033[s";
    clearScene(output);
    output << "\033[" << inputRow << ";1H"
           << std::string(static_cast<std::size_t>(sceneWidth), ' ')
           << "\033[u";
    output.flush();
}

void animate(
    const std::stop_token stop,
    std::ostream& output,
    std::mutex& outputMutex)
{
    const int width = truckWidth();

    while (!stop.stop_requested())
    {
        // The truck enters from the right and drives left across the stage.
        for (int x = sceneWidth; x >= -width; --x)
        {
            if (stop.stop_requested())
            {
                return;
            }
            drawFrame(output, outputMutex, x, 1);
            std::this_thread::sleep_for(std::chrono::milliseconds{65});
        }

        // It disappears around the invisible lower-left corner of the stage.
        for (int y = 2; y <= sceneHeight; ++y)
        {
            if (stop.stop_requested())
            {
                return;
            }
            drawFrame(output, outputMutex, -width + 2, y);
            std::this_thread::sleep_for(std::chrono::milliseconds{65});
        }

        std::this_thread::sleep_for(std::chrono::milliseconds{250});
    }
}

} // namespace

void TruckScene::run(
    std::istream& input,
    std::ostream& output,
    const bool interactive) const
{
    output << "\033[2J\033[H"
           << "\033[1;35m"
           << "                         N Y A   E X P R E S S\n"
           << resetColor;

    if (!interactive)
    {
        for (const std::string_view line : truck)
        {
            output << line << '\n';
        }
        output << "\nВведите 0 и нажмите Enter, чтобы вернуться в меню: ";
        output.flush();

        std::string value;
        while (std::getline(input, value) && value != "0")
        {
            output << "Для выхода в меню введите 0: ";
            output.flush();
        }
        return;
    }

    output << "\033[" << inputRow << ";1H"
           << "Введите 0 и нажмите Enter, чтобы вернуться в меню: ";
    output.flush();

    std::mutex outputMutex;
    std::jthread animation{[&output, &outputMutex](const std::stop_token stop)
    {
        animate(stop, output, outputMutex);
    }};

    std::string value;
    while (std::getline(input, value))
    {
        if (value == "0")
        {
            break;
        }

        {
            const std::lock_guard<std::mutex> lock{outputMutex};
            output << "\033[" << inputRow << ";1H"
                   << "Для выхода в меню введите 0: ";
            output.flush();
        }
    }

    animation.request_stop();
    animation.join();
    clearSceneAndPrompt(output);
}

} // namespace supplier_db::ui
