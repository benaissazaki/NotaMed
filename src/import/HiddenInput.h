#pragma once

#include <QString>

namespace notamed::import {

// Reads a line from the terminal without showing it, or from a file or another program given as
// the standard input (in UTF-8). "" when there is none.
[[nodiscard]] QString readHiddenLine();

} // namespace notamed::import
