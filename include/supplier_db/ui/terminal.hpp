#pragma once

#include <iosfwd>

namespace supplier_db::ui
{

class Terminal final
{
public:
    explicit Terminal(std::ostream& output) noexcept;
    ~Terminal();

    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;

    void begin();
    void clearScreen();
    void end() noexcept;
    [[nodiscard]] bool isInteractive() const noexcept;

private:
    std::ostream& output_;
    bool interactive_{false};
    bool active_{false};
};

} // namespace supplier_db::ui
