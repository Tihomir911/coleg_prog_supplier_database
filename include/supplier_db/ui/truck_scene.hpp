#pragma once

#include <iosfwd>

namespace supplier_db::ui
{

class TruckScene final
{
public:
    // Shows the animated truck until the user enters 0 and presses Enter.
    void run(std::istream& input, std::ostream& output, bool interactive) const;
};

} // namespace supplier_db::ui
