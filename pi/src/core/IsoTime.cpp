#include "vigil/core/IsoTime.hpp"

#include <ctime>
#include <stdexcept>

namespace vigil {

std::string formatIsoUtc(std::chrono::system_clock::time_point t) {
    // floor, not to_time_t(): to_time_t() may round, and rounding up would show a time
    // that has not happened yet.
    const std::time_t seconds = static_cast<std::time_t>(
        std::chrono::floor<std::chrono::seconds>(t.time_since_epoch()).count());

    std::tm utc{};
    if (gmtime_r(&seconds, &utc) == nullptr) {  // gmtime_r: thread-safe, unlike gmtime
        throw std::runtime_error("formatIsoUtc: time out of range");
    }
    char text[32];
    if (std::strftime(text, sizeof text, "%Y-%m-%dT%H:%M:%SZ", &utc) == 0) {
        throw std::runtime_error("formatIsoUtc: strftime failed");
    }
    return text;
}

}  // namespace vigil
