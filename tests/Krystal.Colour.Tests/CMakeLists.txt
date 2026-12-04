add_executable(Krystal.Colour.Tests)

target_link_libraries(Krystal.Colour.Tests
  PRIVATE
    Krystal.Colour
    Catch2::Catch2WithMain
    Krystal.TestSupport
)

set_target_properties(Krystal.Colour.Tests
  PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    COMPILE_WARNING_AS_ERROR ON
)

target_compile_features(Krystal.Colour.Tests
  PUBLIC
    cxx_std_23
)

target_compile_options(Krystal.Colour.Tests
  PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /MP /utf-8>
)

catch_discover_tests(Krystal.Colour.Tests)

target_sources(Krystal.Colour.Tests
  PRIVATE
    tests/Colour.cpp
    tests/ColourBlending.cpp
    tests/ColourConversion.cpp
    tests/ColourInterpolation.cpp
    tests/ColourSerialisation.cpp
    tests/ColourUtilities.cpp
    tests/DestinationColourSpace.cpp
    tests/NamedColours.cpp
)
