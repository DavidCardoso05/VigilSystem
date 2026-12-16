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
  test_core_types.cpp
  test_database.cpp
  test_event_store.cpp
  test_fire_fsm.cpp
  test_intrusion_fsm.cpp
  test_iso_time.cpp
  test_periodic_thread.cpp
  test_pin_digits.cpp
  test_pin_guard.cpp
  test_pin_hasher.cpp
  test_pin_store.cpp
  test_queue_thread.cpp
  test_worker_thread.cpp)
target_compile_options(vigil_tests PRIVATE -Wall -Wextra -Wpedantic)
# SQLiteCpp directly: the storage tests use raw SQL to inspect rows and to break the database.
target_link_libraries(vigil_tests PRIVATE vigil_core SQLiteCpp GTest::gtest_main)
gtest_discover_tests(vigil_tests)
