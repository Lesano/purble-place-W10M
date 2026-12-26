#pragma once

#include <string>
#include <vector>

namespace pple::viewer {
// UWP has no command line: assemble the viewer's argv from files inside the AppX package.
std::vector<std::string> uwp_default_args();
} // namespace pple::viewer
