add_library(Krystal.Maths STATIC)

target_link_libraries(Krystal.Maths
  PUBLIC
    Krystal.Core
)

set_target_properties(Krystal.Maths
  PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    COMPILE_WARNING_AS_ERROR ON
)

target_compile_features(Krystal.Maths
  PUBLIC
    cxx_std_23
)

target_compile_options(Krystal.Maths
  PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /MP /utf-8>
)

target_precompile_headers(Krystal.Maths PRIVATE
  "include/Krystal.Maths/Matrix.hpp"
  "include/Krystal.Maths/Quaternion.hpp"
  "include/Krystal.Maths/Vector.hpp"
)

target_sources(Krystal.Maths
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS
      include
    FILES
      include/Krystal.Maths/Clamp.hpp
      include/Krystal.Maths/Clipspace.hpp
      include/Krystal.Maths/Compare.hpp
      include/Krystal.Maths/CompositeOperation.hpp
      include/Krystal.Maths/Conventions.hpp
      include/Krystal.Maths/Convert.hpp
      include/Krystal.Maths/Easing.hpp
      include/Krystal.Maths/EulerAngles.hpp
      include/Krystal.Maths/Extras.hpp
      include/Krystal.Maths/Format.hpp
      include/Krystal.Maths/Gauss.hpp
      include/Krystal.Maths/Hash.hpp
      include/Krystal.Maths/Interpolate.hpp
      include/Krystal.Maths/Maths.hpp
      include/Krystal.Maths/Matrix.hpp
      include/Krystal.Maths/MortonCodes.hpp
      include/Krystal.Maths/MovingAverage.hpp
      include/Krystal.Maths/Packing.hpp
      include/Krystal.Maths/Project.hpp
      include/Krystal.Maths/Quaternion.hpp
      include/Krystal.Maths/Random.hpp
      include/Krystal.Maths/RotationDirection.hpp
      include/Krystal.Maths/Round.hpp
      include/Krystal.Maths/SpringSolver.hpp
      include/Krystal.Maths/Swizzle.hpp
      include/Krystal.Maths/Traits.hpp
      include/Krystal.Maths/TimingFunction.hpp
      include/Krystal.Maths/Transform.hpp
      include/Krystal.Maths/UnitBezier.hpp
      include/Krystal.Maths/Vector.hpp

      # Geometry
      include/Krystal.Maths/Geometry/AffineTransform.hpp
      include/Krystal.Maths/Geometry/GeometryForward.hpp
      include/Krystal.Maths/Geometry/GeometryUtilities.hpp
      include/Krystal.Maths/Geometry/Point.hpp
      include/Krystal.Maths/Geometry/Point3.hpp
      include/Krystal.Maths/Geometry/PointGraph.hpp
      include/Krystal.Maths/Geometry/Polygon.hpp
      include/Krystal.Maths/Geometry/Quad.hpp
      include/Krystal.Maths/Geometry/Rect.hpp
      include/Krystal.Maths/Geometry/RectHash.hpp
      include/Krystal.Maths/Geometry/Region.hpp
      include/Krystal.Maths/Geometry/RoundedRect.hpp
      include/Krystal.Maths/Geometry/Segment.hpp
      include/Krystal.Maths/Geometry/Size.hpp
      include/Krystal.Maths/Geometry/TransformationMatrix.hpp

      # Serialisation
      include/Krystal.Maths/Serialisation/Types/Quaternion.hpp
      include/Krystal.Maths/Serialisation/Types/Vector.hpp

  PRIVATE
    src/Easing.cpp
    src/TimingFunction.cpp

    # Geometry
    src/Geometry/AffineTransform.cpp
    src/Geometry/GeometryUtilities.cpp
    src/Geometry/Point.cpp
    src/Geometry/Point3.cpp
    src/Geometry/PointGraph.cpp
    src/Geometry/Polygon.cpp
    src/Geometry/Quad.cpp
    src/Geometry/Rect.cpp
    src/Geometry/RoundedRect.cpp
    src/Geometry/Region.cpp
    src/Geometry/Segment.cpp
    src/Geometry/Size.cpp
    src/Geometry/TransformationMatrix.cpp
)
