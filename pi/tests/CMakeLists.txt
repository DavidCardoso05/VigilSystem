# GoogleTest: use an installed copy if present, otherwise fetch a pinned release.
find_package(GTest QUIET)
if(NOT GTest_FOUND)
  include(FetchContent)
  if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)  # extracted files get the extraction time
  endif()
  FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
endif()

include(GoogleTest)

add_executable(vigil_tests
  test_alarm_controller_thread.cpp
  test_alarm_logic.cpp
  test_blocking_queue.cpp
  test_comm_thread.cpp
  test_config.cpp
  test_core_types.cpp
  test_database.cpp
  test_event_store.cpp
  test_fire_fsm.cpp
  test_health_monitor.cpp
  test_intrusion_fsm.cpp
  test_iso_time.cpp
  test_neutral_devices.cpp
  test_outbox_publisher.cpp
  test_periodic_thread.cpp
  test_pin_digits.cpp
  test_pin_guard.cpp
  test_pin_hasher.cpp
  test_pin_store.cpp
  test_protocol.cpp
  test_queue_thread.cpp
  test_reconnect_backoff.cpp
  test_storage_startup.cpp
  test_watchdog.cpp
  test_worker_thread.cpp)
target_compile_options(vigil_tests PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(vigil_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})  # fakes/
# SQLiteCpp directly: the storage tests use raw SQL to inspect rows and to break the database.
target_link_libraries(vigil_tests PRIVATE vigil_core SQLiteCpp GTest::gtest_main)
gtest_discover_tests(vigil_tests)

# L2: MqttLink and CommThread against a real broker (local Mosquitto). Label "l2"; each test
# skips itself when the VIGIL_L2_* variables are not set, so a plain ctest still passes.
# Paho directly: the test plays the app with a second client.
add_executable(vigil_l2_tests l2/test_mqtt_l2.cpp)
target_compile_options(vigil_l2_tests PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(vigil_l2_tests PRIVATE vigil_core PahoMqttCpp::paho-mqttpp3
                      GTest::gtest_main)
gtest_discover_tests(vigil_l2_tests PROPERTIES LABELS l2)
