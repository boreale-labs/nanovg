/* Stand-in for Aurore's util.hpp, for the compile check of the deko3d backend only:
   the one function the backend calls. Aurore's own header is used in the app. */
#pragma once
#include <string>

namespace aurore {
[[noreturn]] void fatal(const std::string &message);
}
