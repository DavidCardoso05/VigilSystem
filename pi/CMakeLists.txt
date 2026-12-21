cmake_minimum_required(VERSION 3.16)
project(vigil VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build flavour: simulated hardware on the laptop, real hardware on the Pi.
# Defaults follow the toolchain: cross-compiling selects the target build.
if(CMAKE_CROSSCOMPILING)
  set(_vigil_default_sim OFF)
else()
  set(_vigil_default_sim ON)
endif()

option(VIGIL_SIM         "Build with simulated hardware (laptop)"      ${_vigil_default_sim})
option(VIGIL_TARGET      "Build with real hardware (Raspberry Pi)"     ${CMAKE_CROSSCOMPILING})
option(VIGIL_BUILD_TESTS "Build the GoogleTest unit tests (host only)" OFF)

if((VIGIL_SIM AND VIGIL_TARGET) OR (NOT VIGIL_SIM AND NOT VIGIL_TARGET))
  message(FATAL_ERROR "Exactly one of VIGIL_SIM or VIGIL_TARGET must be ON")
endif()
if(VIGIL_TARGET AND VIGIL_BUILD_TESTS)
  message(FATAL_ERROR "Unit tests run on the laptop only; use VIGIL_SIM=ON")
endif()

find_package(Threads REQUIRED)
find_package(OpenSSL 3.0 REQUIRED COMPONENTS Crypto)   # PBKDF2 for PINs (DEC-023)
find_package(SQLiteCpp REQUIRED)                        # SQLite C++ wrapper (storage only)
# MQTT 5 + TLS (net/MqttLink only). 1.3 is required: the v5 option constructors MqttLink uses
# do not exist in 1.2 (Ubuntu's package), whose defaults drop the DISCONNECT reason code.
# Laptop: pi/tools/build-paho-host.sh, then -DCMAKE_PREFIX_PATH=$HOME/.local/paho-1.3.
find_package(PahoMqttCpp 1.3 REQUIRED)
find_package(nlohmann_json 3.11 REQUIRED)               # JSON (net/Protocol only)

# INI files (core/Config only). Laptop: sudo apt install libinih-dev; Pi: BR2_PACKAGE_INIH.
find_package(PkgConfig REQUIRED)
pkg_check_modules(INIH REQUIRED IMPORTED_TARGET inih)

# Application library: everything except main(). Sources listed explicitly.
add_library(vigil_core STATIC
  src/core/Config.cpp
  src/core/HealthMonitor.cpp
  src/core/IsoTime.cpp
  src/core/PinDigits.cpp
  src/core/Watchdog.cpp
  src/devices/DebouncedInput.cpp
  src/devices/KeypadScanner.cpp
  src/devices/PinEntry.cpp
  src/devices/PowerSupplyMonitor.cpp
  src/logic/AlarmLogic.cpp
  src/logic/FireFsm.cpp
  src/logic/IntrusionFsm.cpp
  src/logic/OutputPolicy.cpp
  src/logic/PinGuard.cpp
  src/logic/PinHasher.cpp
  src/net/MqttLink.cpp
  src/net/OutboxPublisher.cpp
  src/net/Protocol.cpp
  src/net/ReconnectBackoff.cpp
  src/outputs/AlarmOutputs.cpp
  src/storage/Database.cpp
  src/storage/EventStore.cpp
  src/storage/PinStore.cpp
  src/storage/StorageStartup.cpp
  src/threads/AlarmControllerThread.cpp
  src/threads/CommThread.cpp
  src/threads/LocalInputThread.cpp
  src/threads/PeriodicThread.cpp
  src/threads/PowerMonitorThread.cpp
  src/threads/SafetySensorsThread.cpp
  src/threads/WorkerThread.cpp)
target_include_directories(vigil_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(vigil_core PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(vigil_core PUBLIC Threads::Threads)  # core/BlockingQueue uses pthreads
target_link_libraries(vigil_core PRIVATE PkgConfig::INIH)      # core/Config.cpp only
target_link_libraries(vigil_core PRIVATE OpenSSL::Crypto)   # logic/PinHasher only (PBKDF2)
target_link_libraries(vigil_core PRIVATE SQLiteCpp)         # storage/*.cpp only; headers hide it
target_link_libraries(vigil_core PRIVATE PahoMqttCpp::paho-mqttpp3)     # net/MqttLink.cpp only
target_link_libraries(vigil_core PRIVATE nlohmann_json::nlohmann_json)  # net/Protocol.cpp only

add_executable(vigil src/main.cpp)
target_compile_options(vigil PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(vigil PRIVATE
  VIGIL_SIM=$<BOOL:${VIGIL_SIM}>
  VIGIL_VERSION="${PROJECT_VERSION}")
target_link_libraries(vigil PRIVATE vigil_core Threads::Threads)
install(TARGETS vigil RUNTIME DESTINATION bin)

if(VIGIL_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
