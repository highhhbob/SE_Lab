cmake_minimum_required(VERSION 3.20)
project(ledger LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(THIRD_PARTY ${CMAKE_CURRENT_SOURCE_DIR}/server/third_party)
set(SQLITE_DIR ${THIRD_PARTY}/sqlite-amalgamation-3500400)

# ---- SQLite amalgamation (third party, not counted as handwritten code) ----
add_library(sqlite3 STATIC ${SQLITE_DIR}/sqlite3.c)
target_include_directories(sqlite3 PUBLIC ${SQLITE_DIR})
target_compile_definitions(sqlite3 PRIVATE
  SQLITE_THREADSAFE=1
  SQLITE_DQS=0
  SQLITE_DEFAULT_MEMSTATUS=0)

# ---- Core library: domain + repository + services + api ----
file(GLOB_RECURSE LEDGER_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/server/src/*.cpp)
list(FILTER LEDGER_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")

add_library(ledger_core STATIC ${LEDGER_SOURCES})
target_include_directories(ledger_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/server/include
  ${THIRD_PARTY})
target_link_libraries(ledger_core PUBLIC sqlite3 ws2_32)

if(MINGW)
  target_link_options(ledger_core PUBLIC -static-libgcc -static-libstdc++)
endif()

# ---- Server executable ----
add_executable(ledger_server ${CMAKE_CURRENT_SOURCE_DIR}/server/src/main.cpp)
target_link_libraries(ledger_server PRIVATE ledger_core)
target_include_directories(ledger_server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/server/include)

# ---- C++ unit tests ----
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/cpp/*.cpp)
if(TEST_SOURCES)
  add_executable(ledger_tests ${TEST_SOURCES})
  target_link_libraries(ledger_tests PRIVATE ledger_core)
  target_include_directories(ledger_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/server/include ${THIRD_PARTY})
  enable_testing()
  add_test(NAME cpp_unit COMMAND ledger_tests)
endif()

# ---- Optional gcov coverage build ----
option(LEDGER_COVERAGE "Instrument handwritten C++ with gcov coverage" OFF)
if(LEDGER_COVERAGE)
  target_compile_options(ledger_core PUBLIC --coverage -O0 -g)
  target_link_options(ledger_server PRIVATE --coverage)
  if(TARGET ledger_tests)
    target_link_options(ledger_tests PRIVATE --coverage)
  endif()
endif()
