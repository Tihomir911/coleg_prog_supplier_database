#include "supplier_db/ui/terminal.hpp"

#include <cstdlib>
#include <cstdio>
#include <string_view>
#include <ostream>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

namespace supplier_db::ui
{

Terminal::Terminal(std::ostream& output) noexcept
    : output_{output}
{
#ifdef _WIN32
    interactive_ = _isatty(_fileno(stdout)) != 0;
#else
    interactive_ = isatty(STDOUT_FILENO) != 0;
#endif

    const char* const terminal = std::getenv("TERM");
    if (terminal != nullptr && std::string_view{terminal} == "dumb")
    {
        interactive_ = false;
    }
}

Terminal::~Terminal()
{
    end();
}

void Terminal::begin()
{
    if (!interactive_ || active_)
    {
        return;
    }

    output_ << "\033[?1049h\033[?25l";
    output_.flush();
    active_ = true;
}

void Terminal::clearScreen()
{
    if (!interactive_)
    {
        return;
    }

    output_ << "\033[2J\033[H";
}

bool Terminal::isInteractive() const noexcept
{
    return interactive_;
}

void Terminal::end() noexcept
{
    if (!active_)
    {
        return;
    }

    output_ << "\033[0m\033[?25h\033[?1049l";
    output_.flush();
    active_ = false;
}

} // namespace supplier_db::ui
