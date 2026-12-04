# What every test target shares: Catch2 printers for UTF-8 strings, in each target's precompiled header so every
# test sees them.
add_library(Krystal.TestSupport INTERFACE)

target_include_directories(Krystal.TestSupport INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_link_libraries(Krystal.TestSupport INTERFACE Catch2::Catch2)

target_precompile_headers(Krystal.TestSupport
  INTERFACE
    <Krystal.TestSupport/CatchStringMakers.hpp>
)
