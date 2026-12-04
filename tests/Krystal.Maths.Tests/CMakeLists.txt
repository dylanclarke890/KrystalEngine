add_executable(Krystal.Maths.Tests)

target_link_libraries(Krystal.Maths.Tests
  PRIVATE
    Krystal.Maths
    Catch2::Catch2WithMain
    Krystal.TestSupport
)

set_target_properties(Krystal.Maths.Tests
  PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    COMPILE_WARNING_AS_ERROR ON
)

target_compile_features(Krystal.Maths.Tests
  PUBLIC
    cxx_std_23
)

target_compile_options(Krystal.Maths.Tests
  PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /MP /utf-8>
)

catch_discover_tests(Krystal.Maths.Tests)

target_precompile_headers(Krystal.Maths.Tests
  PRIVATE
    <catch2/catch_test_macros.hpp>
    <catch2/matchers/catch_matchers_floating_point.hpp>
    "../../Krystal.Maths/include/Krystal.Maths/Matrix.hpp"
    "../../Krystal.Maths/include/Krystal.Maths/Quaternion.hpp"
    "../../Krystal.Maths/include/Krystal.Maths/Vector.hpp"
)

target_sources(Krystal.Maths.Tests
  PRIVATE
    tests/Clamp.cpp
    tests/Clipspace.cpp
    tests/Compare.cpp
    tests/Convert.cpp
    tests/Easing.cpp
    tests/Extras.cpp
    tests/Interpolate.cpp
    tests/Maths.cpp
    tests/Matrix.cpp
    tests/MortonCodes.cpp
    tests/Packing.cpp
    tests/Project.cpp
    tests/Quaternion.cpp
    tests/Round.cpp
    tests/Swizzle.cpp
    tests/TimingFunction.cpp
    tests/Traits.cpp
    tests/Transform.cpp
    tests/Vector.cpp

    # Geometry
    tests/Geometry/AffineTransform.cpp
    tests/Geometry/GeometryUtilities.cpp
    tests/Geometry/Point.cpp
    tests/Geometry/Point3.cpp
    tests/Geometry/PointGraph.cpp
    tests/Geometry/Polygon.cpp
    tests/Geometry/Quad.cpp
    tests/Geometry/Rect.cpp
    tests/Geometry/Region.cpp
    tests/Geometry/RoundedRect.cpp
    tests/Geometry/Segment.cpp
    tests/Geometry/Size.cpp
    tests/Geometry/TransformationMatrix.cpp

    # Serialisation
    tests/Serialisation/Types/Quaternion.cpp
    tests/Serialisation/Types/Vector.cpp
)
