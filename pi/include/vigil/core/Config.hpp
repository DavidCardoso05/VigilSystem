#pragma once
// Config: the two configuration files, read once by main at start-up (Master Context §E.7,
// step 1). Both are INI files, parsed with inih (used only in Config.cpp).
//
//   vigil.conf   optional: a missing file, or a value that is not valid, means the default
//   broker.conf  needed for MQTT only: missing or incomplete means "no MQTT", never "no alarm"
//
// Nothing here throws on a bad file and nothing is logged: every problem is added to `issues`
// as a line that main writes to syslog. The lines name the key, never its value, so the MQTT
// password cannot reach the log.

#include <chrono>
#include <optional>
#include <string>
#include <vector>

#include "vigil/core/Time.hpp"

namespace vigil {

struct AppConfig {
    std::string homeId = "home1";    // not checked here: Protocol::validHomeId() owns the rule
    Duration exitDelay{60000};
    Duration entryDelay{30000};
    Duration silencePeriod{600000};  // fire alarm silenced from the keypad
    Duration mq2Warmup{60000};
    std::string databasePath = "/var/lib/vigil/vigil.db";
};

struct BrokerConfig {
    std::string serverUri;  // "ssl://host:8883"
    std::string caFile;
    std::string password;   // read from secret_file; never logged
    std::chrono::seconds keepAlive{30};
};

// Times are whole seconds from 1 to 3600.
AppConfig loadAppConfig(const std::string& path, std::vector<std::string>& issues);

// nullopt: MQTT cannot be used; `issues` says why.
std::optional<BrokerConfig> loadBrokerConfig(const std::string& path,
                                             std::vector<std::string>& issues);

}  // namespace vigil
