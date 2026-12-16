#pragma once
// Wall-clock time as ISO 8601 UTC text, the form used in the database and in the MQTT
// payloads.

#include <chrono>
#include <string>

namespace vigil {

// "2026-12-15T10:00:00Z": UTC, whole seconds (fractions are dropped, never rounded up, so a
// time never appears to be later than it was). Allocates; throws std::runtime_error if the
// time cannot be converted.
std::string formatIsoUtc(std::chrono::system_clock::time_point t);

}  // namespace vigil
