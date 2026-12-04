add_library(Krystal.Paint STATIC)

target_link_libraries(Krystal.Paint
  PUBLIC
    Krystal.Core
    Krystal.Colour
    Krystal.Maths
)

set_target_properties(Krystal.Paint
  PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    COMPILE_WARNING_AS_ERROR ON
)

target_compile_features(Krystal.Paint
  PUBLIC
    cxx_std_23
)

target_compile_options(Krystal.Paint
  PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /MP /utf-8>
)

target_sources(Krystal.Paint
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS
      include
    FILES
      include/Krystal.Paint/BlendMode.hpp
      include/Krystal.Paint/CompositeOperator.hpp
      include/Krystal.Paint/DropShadow.hpp
      include/Krystal.Paint/FilterFunction.hpp
      include/Krystal.Paint/FilterGraph.hpp
      include/Krystal.Paint/Gradient.hpp
      include/Krystal.Paint/InterpolationQuality.hpp
      include/Krystal.Paint/GradientSpreadMethod.hpp
      include/Krystal.Paint/LayerFilter.hpp
      include/Krystal.Paint/PaintTextStream.hpp
      include/Krystal.Paint/Path.hpp
      include/Krystal.Paint/PathDashing.hpp
      include/Krystal.Paint/PathFlattening.hpp
      include/Krystal.Paint/PathMeasure.hpp
      include/Krystal.Paint/PathStroker.hpp
      include/Krystal.Paint/PatternTiling.hpp
      include/Krystal.Paint/StrokeStyle.hpp
      include/Krystal.Paint/WindRule.hpp

  PRIVATE
    src/DropShadow.cpp
    src/FilterFunction.cpp
    src/Gradient.cpp
    src/PaintTextStream.cpp
    src/Path.cpp
    src/PathMeasure.cpp
    src/PathStroker.cpp
)
