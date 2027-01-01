#pragma once

#include <string>
#include <vector>

namespace pple::viewer {
// A phone app gets no command line: assemble the viewer's argv from the files in its package.
std::vector<std::string> phone_default_args();
} // namespace pple::viewer
