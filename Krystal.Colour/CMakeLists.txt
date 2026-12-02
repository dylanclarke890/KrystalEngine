add_library(Krystal.Colour STATIC)

target_link_libraries(Krystal.Colour
  PUBLIC
    Krystal.Core
    Krystal.Maths
)

set_target_properties(Krystal.Colour
  PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    COMPILE_WARNING_AS_ERROR ON
)

target_compile_features(Krystal.Colour
  PUBLIC
    cxx_std_23
)

target_compile_options(Krystal.Colour
  PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /MP /utf-8>
)

target_sources(Krystal.Colour
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS
      include
    FILES
      include/Krystal.Colour/AlphaPremultiplication.hpp
      include/Krystal.Colour/Colour.hpp
      include/Krystal.Colour/ColourBlending.hpp
      include/Krystal.Colour/ColourComponents.hpp
      include/Krystal.Colour/ColourFlags.hpp
      include/Krystal.Colour/ColourConversion.hpp
      include/Krystal.Colour/ColourInterpolation.hpp
      include/Krystal.Colour/ColourInterpolationMethod.hpp
      include/Krystal.Colour/ColourLuminance.hpp
      include/Krystal.Colour/ColourMatrix.hpp
      include/Krystal.Colour/ColourModels.hpp
      include/Krystal.Colour/ColourNormalization.hpp
      include/Krystal.Colour/ColourSerialisation.hpp
      include/Krystal.Colour/ColourSpace.hpp
      include/Krystal.Colour/ColourTextStream.hpp
      include/Krystal.Colour/ColourTransferFunctions.hpp
      include/Krystal.Colour/ColourTypes.hpp
      include/Krystal.Colour/ColourUtilities.hpp
      include/Krystal.Colour/DestinationColourSpace.hpp
      include/Krystal.Colour/NamedColours.hpp

  PRIVATE
    src/Colour.cpp
    src/ColourBlending.cpp
    src/ColourConversion.cpp
    src/ColourInterpolation.cpp
    src/ColourLuminance.cpp
    src/ColourSerialisation.cpp
    src/NamedColours.cpp
    src/ColourTextStream.cpp
)
