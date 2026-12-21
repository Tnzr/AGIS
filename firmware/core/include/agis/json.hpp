#pragma once

#include <stddef.h>

#include "agis/types.hpp"

namespace agis {

// Writes the complete telemetry JSON document into out. Returns false when
// the supplied buffer is too small; output is always NUL-terminated when cap > 0.
bool telemetryToJson(const Telemetry &telemetry, char *out, size_t cap);

}  // namespace agis
