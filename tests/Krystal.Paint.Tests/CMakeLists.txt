add_executable(Krystal.Paint.Tests)

target_link_libraries(Krystal.Paint.Tests
  PRIVATE
    Krystal.Paint
    Catch2::Catch2WithMain
    Krystal.TestSupport
)

set_target_properties(Krystal.Paint.Tests
  PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    COMPILE_WARNING_AS_ERROR ON
)

target_compile_features(Krystal.Paint.Tests
  PUBLIC
    cxx_std_23
)

target_compile_options(Krystal.Paint.Tests
  PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /MP /utf-8>
)

catch_discover_tests(Krystal.Paint.Tests)

target_sources(Krystal.Paint.Tests
  PRIVATE
    tests/FilterFunction.cpp
    tests/Gradient.cpp
    tests/Path.cpp
    tests/PathMeasure.cpp
)
