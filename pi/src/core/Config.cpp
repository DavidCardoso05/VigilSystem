#include "vigil/core/Config.hpp"

#include <ini.h>

#include <charconv>
#include <fstream>
#include <functional>
#include <map>
#include <utility>

namespace vigil {

namespace {

constexpr int kMaxSeconds = 3600;
constexpr int kMaxPort = 65535;

using Setter = std::function<bool(const std::string&)>;  // false: the value is not valid
using Setters = std::map<std::string, Setter>;           // by "section.key"

struct Reader {
    const Setters& setters;
    const std::string& path;
    std::vector<std::string>& issues;
};

// Called by inih for every "key = value" line. Returns 1: the rest of the file is always read.
int onValue(void* user, const char* section, const char* name, const char* value) {
    Reader& r = *static_cast<Reader*>(user);
    const std::string key = std::string(section) + "." + name;
    const auto it = r.setters.find(key);
    if (it == r.setters.end()) {
        r.issues.push_back(r.path + ": unknown key " + key + " ignored");
    } else if (!it->second(value)) {
        r.issues.push_back(r.path + ": invalid value for " + key + "; not used");
    }
    return 1;
}

// False if the file cannot be opened.
bool readIni(const std::string& path, const Setters& setters, std::vector<std::string>& issues) {
    Reader r{setters, path, issues};
    const int rc = ini_parse(path.c_str(), onValue, &r);
    if (rc > 0) {
        issues.push_back(path + ": line " + std::to_string(rc) + " cannot be understood");
    }
    return rc >= 0;
}

// The whole text must be a number from 1 to max: "60s", "-5", "0" and "" are refused.
std::optional<int> positive(const std::string& text, int max) {
    int v = 0;
    const char* end = text.data() + text.size();
    const auto [p, ec] = std::from_chars(text.data(), end, v);
    if (ec != std::errc{} || p != end || v < 1 || v > max) {
        return std::nullopt;
    }
    return v;
}

Setter secondsInto(Duration& target) {
    return [&target](const std::string& text) {
        const std::optional<int> v = positive(text, kMaxSeconds);
        if (v) {
            target = std::chrono::seconds(*v);
        }
        return v.has_value();
    };
}

Setter textInto(std::string& target) {
    return [&target](const std::string& text) {
        if (text.empty()) {
            return false;
        }
        target = text;
        return true;
    };
}

}  // namespace

AppConfig loadAppConfig(const std::string& path, std::vector<std::string>& issues) {
    AppConfig c;
    const Setters setters{
        // Kept even when empty or malformed: a wrong home must stop MQTT, not become home1.
        {"home.home_id", [&c](const std::string& text) { c.homeId = text; return true; }},
        {"timing.exit_delay_s", secondsInto(c.exitDelay)},
        {"timing.entry_delay_s", secondsInto(c.entryDelay)},
        {"timing.silence_period_s", secondsInto(c.silencePeriod)},
        {"timing.mq2_warmup_s", secondsInto(c.mq2Warmup)},
        {"paths.database", textInto(c.databasePath)},
    };
    if (!readIni(path, setters, issues)) {
        issues.push_back(path + ": not found; using the defaults");
    }
    return c;
}

std::optional<BrokerConfig> loadBrokerConfig(const std::string& path,
                                             std::vector<std::string>& issues) {
    BrokerConfig c;
    std::string host;
    std::string secretFile;
    int port = 8883;
    const Setters setters{
        {"broker.host", textInto(host)},
        {"broker.port",
         [&port](const std::string& text) {
             const std::optional<int> v = positive(text, kMaxPort);
             port = v.value_or(0);  // a wrong port is not replaced by a guess
             return v.has_value();
         }},
        {"broker.ca_file", textInto(c.caFile)},
        {"broker.secret_file", textInto(secretFile)},
        {"broker.keepalive_s",
         [&c](const std::string& text) {
             const std::optional<int> v = positive(text, kMaxSeconds);
             if (v) {
                 c.keepAlive = std::chrono::seconds(*v);
             }
             return v.has_value();
         }},
    };
    if (!readIni(path, setters, issues)) {
        issues.push_back(path + ": not found");
        return std::nullopt;
    }

    bool complete = port != 0;
    const std::pair<const char*, const std::string&> required[] = {
        {"host", host}, {"ca_file", c.caFile}, {"secret_file", secretFile}};
    for (const auto& [name, value] : required) {
        if (value.empty()) {
            issues.push_back(path + ": broker." + name + " is missing");
            complete = false;
        }
    }
    if (!complete) {
        return std::nullopt;
    }

    if (!std::ifstream(c.caFile).good()) {
        issues.push_back(path + ": the file of broker.ca_file cannot be read");
        return std::nullopt;
    }
    // One line; an editor may have added the line ending.
    std::ifstream secret(secretFile);
    std::getline(secret, c.password);
    if (!c.password.empty() && c.password.back() == '\r') {
        c.password.pop_back();
    }
    if (c.password.empty()) {
        issues.push_back(path + ": the file of broker.secret_file is empty or cannot be read");
        return std::nullopt;
    }
    c.serverUri = "ssl://" + host + ":" + std::to_string(port);
    return c;
}

}  // namespace vigil
