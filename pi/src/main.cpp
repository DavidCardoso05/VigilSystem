// main: the composition root. It reads the configuration, builds every object, starts the five
// threads, supervises them once per second and stops everything in order (Master Context §E.7).
// No alarm rule lives here.
//
// It never refuses to start because one part failed: a missing component is replaced by a
// neutral one and reported once as a FAULT; without MQTT the local alarm works alone.
//
//   vigil [-c broker.conf] [-C vigil.conf]
//
// Clean stop (SIGTERM, or Ctrl+C on the laptop): producers first, so every queued event is
// still handled and stored; the watchdog last, so a stop that hangs ends in a reset.
//
// An exception that reaches main() ends the process with the watchdog armed: the Pi resets.

#include <pthread.h>
#include <sys/mman.h>
#include <sys/random.h>
#include <sys/stat.h>
#include <syslog.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "vigil/core/BlockingQueue.hpp"
#include "vigil/core/CommCommand.hpp"
#include "vigil/core/Config.hpp"
#include "vigil/core/Event.hpp"
#include "vigil/core/HealthMonitor.hpp"
#include "vigil/core/PinDigits.hpp"
#include "vigil/core/Watchdog.hpp"
#include "vigil/devices/DebouncedInput.hpp"
#include "vigil/devices/KeypadScanner.hpp"
#include "vigil/devices/PinEntry.hpp"
#include "vigil/devices/PowerSupplyMonitor.hpp"
#include "vigil/hw/NullDevices.hpp"
#include "vigil/logic/AlarmLogic.hpp"
#include "vigil/net/MqttLink.hpp"
#include "vigil/net/OfflineTransport.hpp"
#include "vigil/net/OutboxPublisher.hpp"
#include "vigil/net/Protocol.hpp"
#include "vigil/net/ReconnectBackoff.hpp"
#include "vigil/outputs/AlarmOutputs.hpp"
#include "vigil/storage/EventStore.hpp"
#include "vigil/storage/PinStore.hpp"
#include "vigil/storage/StorageStartup.hpp"
#include "vigil/threads/AlarmControllerThread.hpp"
#include "vigil/threads/CommThread.hpp"
#include "vigil/threads/LocalInputThread.hpp"
#include "vigil/threads/PowerMonitorThread.hpp"
#include "vigil/threads/SafetySensorsThread.hpp"

using namespace vigil;

namespace {

#if VIGIL_SIM
constexpr const char* kFlavour = "sim";
constexpr const char* kWatchdogPath = "";  // never on a laptop
#else
constexpr const char* kFlavour = "target";
constexpr const char* kWatchdogPath = "/dev/watchdog";
#endif

// Margins, to be checked with highWater() on the Pi. One event gives at most 8 commands, and
// the CommQueue waits for the SD card.
constexpr std::size_t kEventQueueCapacity = 32;
constexpr std::size_t kCommQueueCapacity = 64;

constexpr const char* kDefaultPin = "1234";  // first boot or new database; changed from the app

struct Options {
    std::string brokerConf = "/etc/vigil/broker.conf";
    std::string vigilConf = "/etc/vigil/vigil.conf";
};

// ---- input lines -----------------------------------------------------------------------

DebouncedInputConfig irConfig() {
    DebouncedInputConfig c;
    c.confirmSamples = 2;
    c.activeLevel = Level::HIGH;  // door or window open
    return c;
}

DebouncedInputConfig mq2Config(Duration warmup) {
    DebouncedInputConfig c;
    c.confirmSamples = 5;
    c.activeLevel = Level::LOW;  // smoke or gas
    c.warmup = warmup;
    c.baselineInactive = true;   // smoke already present at start-up is reported
    return c;
}

DebouncedInputConfig buttonConfig() {
    DebouncedInputConfig c;
    c.confirmSamples = 2;
    c.activeLevel = Level::LOW;  // pressed
    return c;
}

// ---- hardware --------------------------------------------------------------------------

struct Hardware {
    std::unique_ptr<IGpioInput> ir1, ir2, mq2, button;
    std::array<std::unique_ptr<IGpioInput>, kKeypadRows> keypadRows;
    std::array<std::unique_ptr<IGpioOutput>, kKeypadColumns> keypadColumns;
    std::unique_ptr<IGpioOutput> rgbRed, rgbGreen, rgbBlue;
    std::unique_ptr<IPwm> pwm;
    std::unique_ptr<IPowerSensor> power;
    std::vector<EventSource> faults;  // components replaced by a neutral one
};

// GpioLines, PwmDevice and Ina219, and the simulated devices, are not written yet: every
// component is neutral for now. When they exist, each one is tried here first and replaced
// (with its fault) only if it cannot be opened.
Hardware openHardware() {
    Hardware hw;
    hw.ir1 = std::make_unique<NullGpioInput>(Level::LOW);
    hw.ir2 = std::make_unique<NullGpioInput>(Level::LOW);
    hw.mq2 = std::make_unique<NullGpioInput>(Level::HIGH);
    hw.button = std::make_unique<NullGpioInput>(Level::HIGH);
    for (auto& row : hw.keypadRows) {
        row = std::make_unique<NullGpioInput>(Level::HIGH);
    }
    for (auto& column : hw.keypadColumns) {
        column = std::make_unique<NullGpioOutput>();
    }
    hw.rgbRed = std::make_unique<NullGpioOutput>();
    hw.rgbGreen = std::make_unique<NullGpioOutput>();
    hw.rgbBlue = std::make_unique<NullGpioOutput>();
    hw.pwm = std::make_unique<NullPwm>();
    hw.power = std::make_unique<NullPowerSensor>();
#if VIGIL_SIM
    syslog(LOG_NOTICE, "hardware: neutral devices (no simulated hardware yet)");
#else
    syslog(LOG_ERR, "hardware: no driver classes yet; every component is reported as a fault");
    hw.faults = {EventSource::IR1,    EventSource::IR2,     EventSource::MQ2,
                 EventSource::KEYPAD, EventSource::SPEAKER, EventSource::POWER_MONITOR};
#endif
    return hw;
}

// The controller has been joined, so nothing else uses the outputs. The driver keeps playing
// the last sequence when the process ends: without this an alarm tone would never stop.
void outputsOff(Hardware& hw) {
    hw.pwm->stop(PwmChannel::SPEAKER);
    hw.pwm->stop(PwmChannel::RED_LED);
    for (IGpioOutput* line : {hw.rgbRed.get(), hw.rgbGreen.get(), hw.rgbBlue.get()}) {
        line->write(Level::LOW);
    }
}

// ---- MQTT ------------------------------------------------------------------------------

std::unique_ptr<IMessageTransport> openTransport(const std::optional<BrokerConfig>& broker,
                                                 const Protocol& protocol) {
    if (broker) {
        try {
            MqttConfig c;
            c.serverUri = broker->serverUri;
            c.caFile = broker->caFile;
            c.clientId = protocol.clientId();
            c.password = broker->password;
            c.cmdTopic = protocol.cmdTopic();
            c.will = protocol.will();
            c.keepAlive = broker->keepAlive;
            return std::make_unique<MqttLink>(std::move(c));
        } catch (const std::exception& e) {
            syslog(LOG_ERR, "mqtt: cannot create the client: %s", e.what());
        }
    }
    syslog(LOG_ERR, "mqtt: not configured; the local alarm works alone, events stay stored");
    return std::make_unique<OfflineTransport>();
}

std::uint32_t randomSeed() {
    std::uint32_t seed = 0;
    if (getrandom(&seed, sizeof seed, GRND_NONBLOCK) != static_cast<ssize_t>(sizeof seed)) {
        // Only spreads reconnections in time; it protects nothing.
        seed = static_cast<std::uint32_t>(Clock::now().time_since_epoch().count());
    }
    return seed;
}

// ---- supervision -----------------------------------------------------------------------

// Logs a counter that only grows once when it starts growing and once when it stops.
class GrowthLog {
public:
    explicit GrowthLog(const char* what) : what_(what) {}
    void update(std::uint64_t count) {
        const bool grew = count != last_;
        if (grew && !growing_) {
            syslog(LOG_WARNING, "%s: started (%llu so far)", what_, ull(count));
        } else if (!grew && growing_) {
            syslog(LOG_WARNING, "%s: stopped (%llu in total)", what_, ull(count));
        }
        growing_ = grew;
        last_ = count;
    }

private:
    static unsigned long long ull(std::uint64_t v) { return v; }
    const char* what_;
    std::uint64_t last_ = 0;
    bool growing_ = false;
};

// Feeds the watchdog while every thread is healthy; logs each change of the answer.
class Supervisor {
public:
    explicit Supervisor(Watchdog& watchdog) : watchdog_(watchdog) {}
    void watch(const WorkerThread& t) { health_.watch(t); }
    void check() {
        const std::optional<HealthMonitor::Problem> p = health_.check(Clock::now());
        const std::string now = p ? p->thread + (p->failed ? " failed" : " is late") : "";
        if (now != last_) {
            if (p) {
                syslog(LOG_CRIT, "health: %s; the watchdog is no longer fed", now.c_str());
            } else {
                syslog(LOG_WARNING, "health: all threads are running again");
            }
            last_ = now;
        }
        if (!p) {
            watchdog_.feed();
        }
    }

private:
    Watchdog& watchdog_;
    HealthMonitor health_;
    std::string last_;
};

// ---- process set-up --------------------------------------------------------------------

// Before any thread exists: they inherit the mask, so only main receives the stop signals.
sigset_t blockStopSignals() {
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGTERM);
    sigaddset(&set, SIGINT);
    if (const int rc = pthread_sigmask(SIG_BLOCK, &set, nullptr); rc != 0) {
        throw std::system_error(rc, std::generic_category(), "pthread_sigmask");
    }
    std::signal(SIGPIPE, SIG_IGN);  // a broken broker connection is an error code, not a death
    return set;
}

void lockMemory() {
#if !VIGIL_SIM
    // No page faults in the real-time threads. Not on the laptop, where the memory-lock limit
    // of a normal user would make later allocations fail.
    if (mlockall(MCL_CURRENT | MCL_FUTURE) != 0) {
        syslog(LOG_WARNING, "mlockall failed (%s)", std::strerror(errno));
    }
#endif
}

// ---- run -------------------------------------------------------------------------------

void run(const Options& options) {
    const sigset_t stopSignals = blockStopSignals();
    syslog(LOG_NOTICE, "vigil %s (%s) starting", VIGIL_VERSION, kFlavour);
    lockMemory();

    // 1. Configuration.
    std::vector<std::string> issues;
    const AppConfig app = loadAppConfig(options.vigilConf, issues);
    std::optional<BrokerConfig> broker = loadBrokerConfig(options.brokerConf, issues);
    const bool homeOk = Protocol::validHomeId(app.homeId);
    if (!homeOk) {
        issues.push_back(options.vigilConf + ": home.home_id is not valid (1-32 of a-z 0-9 -)");
        broker.reset();
    }
    for (const std::string& line : issues) {
        syslog(LOG_WARNING, "config: %s", line.c_str());
    }

    // 2-4. Queues, watchdog (early: it also covers the start-up), hardware.
    BlockingQueue<Event> events{kEventQueueCapacity};
    BlockingQueue<CommCommand> comm{kCommQueueCapacity};
    Watchdog watchdog{kWatchdogPath};
    Hardware hw = openHardware();

    // 5-6. Database, PIN and armed state.
    PinDigits defaultPin;
    defaultPin.assign(kDefaultPin, std::strlen(kDefaultPin));
    Storage storage = openStorage(app.databasePath, defaultPin);
    watchdog.feed();  // the check of a large database may have taken a while
    EventStore eventStore{*storage.db};
    PinStore pinStore{*storage.db};

    AlarmLogicConfig logicConfig;
    logicConfig.intrusion.exitDelay = app.exitDelay;
    logicConfig.intrusion.entryDelay = app.entryDelay;
    logicConfig.fire.silencePeriod = app.silencePeriod;
    AlarmLogic logic{logicConfig,
                     storage.armed ? IntrusionState::ARMED : IntrusionState::DISARMED,
                     storage.pin};
    AlarmOutputs outputs{*hw.pwm, *hw.rgbRed, *hw.rgbGreen, *hw.rgbBlue};

    DebouncedInput ir1{*hw.ir1, irConfig()};
    DebouncedInput ir2{*hw.ir2, irConfig()};
    DebouncedInput mq2{*hw.mq2, mq2Config(app.mq2Warmup)};
    DebouncedInput button{*hw.button, buttonConfig()};
    std::array<IGpioInput*, kKeypadRows> rows{};
    for (std::size_t i = 0; i < rows.size(); ++i) {
        rows[i] = hw.keypadRows[i].get();
    }
    std::array<IGpioOutput*, kKeypadColumns> columns{};
    for (std::size_t i = 0; i < columns.size(); ++i) {
        columns[i] = hw.keypadColumns[i].get();
    }
    KeypadScanner keypad{rows, columns};
    PinEntry pinEntry;
    PowerSupplyMonitor powerMonitor;

    // With an invalid home the protocol is never used to send: the transport is offline.
    const Protocol protocol{homeOk ? app.homeId : AppConfig{}.homeId};
    const std::unique_ptr<IMessageTransport> transport = openTransport(broker, protocol);
    OutboxPublisher outbox{eventStore, protocol, *transport};
    ReconnectBackoff backoff{randomSeed()};

    // The start-up faults wait in the queue; the controller reports them after its first status.
    if (storage.fault) {
        hw.faults.push_back(EventSource::DATABASE);
    }
    for (const EventSource component : hw.faults) {
        events.tryPush(Event{EventType::EVT_FAULT, component, Clock::now()});
    }

    // 7. Threads, consumers first. Declared last, so that if anything below throws they are
    // joined before the objects they use are destroyed.
    CommThread commThread{comm,       events, *transport, protocol, eventStore,
                          pinStore,   outbox, backoff};
    AlarmControllerThread controller{logic, outputs, events, comm};
    PowerMonitorThread power{*hw.power, powerMonitor, events};
    SafetySensorsThread safety{ir1, ir2, mq2, events};
    LocalInputThread input{keypad, pinEntry, button, events};

    Supervisor supervisor{watchdog};
    WorkerThread* const startOrder[] = {&commThread, &controller, &power, &safety, &input};
    for (WorkerThread* t : startOrder) {
        t->start();
        supervisor.watch(*t);
    }
    syslog(LOG_NOTICE, "running (%s)", storage.armed ? "armed" : "disarmed");

    // 9. Supervision, once per second, until a stop signal arrives.
    GrowthLog eventsRefused{"EventQueue: refused attempts"};
    GrowthLog commRefused{"CommQueue: refused commands"};
    GrowthLog sensorsLost{"safety sensors: events lost"};
    GrowthLog powerLost{"power monitor: events lost"};
    const timespec second{1, 0};
    while (sigtimedwait(&stopSignals, nullptr, &second) < 0) {
        supervisor.check();
        eventsRefused.update(events.rejected());
        commRefused.update(comm.rejected());
        sensorsLost.update(safety.dropped());
        powerLost.update(power.dropped());
    }

    // Clean stop.
    syslog(LOG_NOTICE, "stopping");
    watchdog.feed();  // the full 15 s for what follows
    input.stop();
    safety.stop();
    power.stop();
    events.close();  // the controller handles what is queued and ends by itself
    controller.join();
    outputsOff(hw);
    comm.close();    // CommThread stores what is queued and ends by itself
    commThread.join();
    transport->close();  // DISCONNECT 0x04: the app sees "offline" at once
    syslog(LOG_NOTICE, "queues: at most %zu of %zu events and %zu of %zu commands waiting",
           events.highWater(), events.capacity(), comm.highWater(), comm.capacity());
    storage.db.reset();  // eventStore and pinStore are not used any more
    watchdog.disable();
    syslog(LOG_NOTICE, "stopped");
}

}  // namespace

int main(int argc, char** argv) {
    Options options;
    for (int c; (c = getopt(argc, argv, "c:C:")) != -1;) {
        switch (c) {
            case 'c': options.brokerConf = optarg; break;
            case 'C': options.vigilConf = optarg; break;
            default:
                std::fprintf(stderr, "Usage: %s [-c broker.conf] [-C vigil.conf]\n", argv[0]);
                return 2;
        }
    }

    umask(077);  // the database holds the PIN hash
    openlog("vigil", LOG_PID | (VIGIL_SIM ? LOG_PERROR : 0), LOG_DAEMON);
    try {
        run(options);
        return 0;
    } catch (const std::exception& e) {
        syslog(LOG_CRIT, "start-up or stop failed: %s", e.what());
    } catch (...) {
        syslog(LOG_CRIT, "start-up or stop failed: unknown error");
    }
    return 1;
}
