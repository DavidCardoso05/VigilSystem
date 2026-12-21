#include "vigil/core/Watchdog.hpp"

#include <fcntl.h>
#include <linux/watchdog.h>
#include <sys/ioctl.h>
#include <syslog.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>

namespace vigil {

Watchdog::Watchdog(const std::string& path) {
    if (path.empty()) {
        return;
    }
    fd_ = ::open(path.c_str(), O_WRONLY | O_CLOEXEC);
    if (fd_ < 0) {
        syslog(LOG_WARNING, "watchdog: cannot open %s (%s); running without it", path.c_str(),
               std::strerror(errno));
        return;
    }
    int seconds = kTimeoutSeconds;
    if (::ioctl(fd_, WDIOC_SETTIMEOUT, &seconds) != 0) {
        syslog(LOG_WARNING, "watchdog: cannot set the timeout (%s); using the driver's default",
               std::strerror(errno));
    }
}

Watchdog::~Watchdog() {
    if (fd_ >= 0) {
        ::close(fd_);
    }
}

void Watchdog::feed() {
    // Any write restarts the countdown; only 'V' has a special meaning.
    if (fd_ >= 0 && ::write(fd_, "k", 1) != 1) {
        syslog(LOG_ERR, "watchdog: feed failed (%s)", std::strerror(errno));
    }
}

void Watchdog::disable() {
    if (fd_ < 0) {
        return;
    }
    if (::write(fd_, "V", 1) != 1) {
        syslog(LOG_ERR, "watchdog: disable failed (%s); the Pi will reset", std::strerror(errno));
    }
    ::close(fd_);
    fd_ = -1;
}

}  // namespace vigil
