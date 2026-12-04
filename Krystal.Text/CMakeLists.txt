add_library(Krystal.Text STATIC)

target_link_libraries(Krystal.Text
  PUBLIC
    Krystal.Core
    Krystal.Maths
    Krystal.Paint
)

set_target_properties(Krystal.Text
  PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    COMPILE_WARNING_AS_ERROR ON
)

target_compile_features(Krystal.Text
  PUBLIC
    cxx_std_23
)

target_compile_options(Krystal.Text
  PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /MP /utf-8>
)

# Third-party - ICU (break iteration, character properties, bidi, scripts, case mapping, IDNA and regular
# expressions); only the sources include it. Krystal.I18n has its locale data.
find_package(ICU REQUIRED COMPONENTS uc in dt)
target_link_libraries(Krystal.Text PRIVATE ICU::uc ICU::in ICU::dt)

# Third-party - FreeType (font files and faces)
find_package(Freetype REQUIRED)
target_link_libraries(Krystal.Text PRIVATE Freetype::Freetype)

# Third-party - HarfBuzz (each face's HarfBuzz face)
find_package(harfbuzz CONFIG REQUIRED)
target_link_libraries(Krystal.Text PRIVATE harfbuzz::harfbuzz)

# Third-party - WOFF fonts: WOFF 2 with google/woff2 (static libraries without a CMake package) over Brotli, WOFF 1 with zlib.
find_package(ZLIB REQUIRED)
find_package(unofficial-brotli CONFIG REQUIRED)
find_path(WOFF2_INCLUDE_DIR woff2/decode.h REQUIRED)
find_library(WOFF2_DEC_LIBRARY_RELEASE woff2dec PATHS "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/lib" NO_DEFAULT_PATH REQUIRED)
find_library(WOFF2_DEC_LIBRARY_DEBUG woff2dec PATHS "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/debug/lib" NO_DEFAULT_PATH REQUIRED)
find_library(WOFF2_COMMON_LIBRARY_RELEASE woff2common PATHS "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/lib" NO_DEFAULT_PATH REQUIRED)
find_library(WOFF2_COMMON_LIBRARY_DEBUG woff2common PATHS "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/debug/lib" NO_DEFAULT_PATH REQUIRED)
target_include_directories(Krystal.Text PRIVATE "${WOFF2_INCLUDE_DIR}")
target_link_libraries(Krystal.Text PRIVATE
  ZLIB::ZLIB
  optimized "${WOFF2_DEC_LIBRARY_RELEASE}" debug "${WOFF2_DEC_LIBRARY_DEBUG}"
  optimized "${WOFF2_COMMON_LIBRARY_RELEASE}" debug "${WOFF2_COMMON_LIBRARY_DEBUG}"
  unofficial::brotli::brotlidec)

target_sources(Krystal.Text
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS
      include
    FILES
      include/Krystal.Text/Base64.hpp
      include/Krystal.Text/Bidi.hpp
      include/Krystal.Text/CaseMapping.hpp
      include/Krystal.Text/CharacterProperties.hpp
      include/Krystal.Text/EncodingRegistry.hpp
      include/Krystal.Text/FontFace.hpp
      include/Krystal.Text/FontFaceCache.hpp
      include/Krystal.Text/FontTag.hpp
      include/Krystal.Text/Encodings/All.hpp
      include/Krystal.Text/Encodings/ASCII.hpp
      include/Krystal.Text/Encodings/Atari.hpp
      include/Krystal.Text/Encodings/Base.hpp
      include/Krystal.Text/Encodings/Big5-HKSCS.hpp
      include/Krystal.Text/Encodings/Decode.hpp
      include/Krystal.Text/Encodings/Encode.hpp
      include/Krystal.Text/Encodings/EncodingId.hpp
      include/Krystal.Text/Encodings/EUC-KR-UHC.hpp
      include/Krystal.Text/Encodings/GB18030.hpp
      include/Krystal.Text/Encodings/IBM.hpp
      include/Krystal.Text/Encodings/ISO-8859.hpp
      include/Krystal.Text/Encodings/Kamenicky.hpp
      include/Krystal.Text/Encodings/KOI8.hpp
      include/Krystal.Text/Encodings/KZ-1048.hpp
      include/Krystal.Text/Encodings/Macintosh.hpp
      include/Krystal.Text/Encodings/PETSCII.hpp
      include/Krystal.Text/Encodings/ShiftJIS.hpp
      include/Krystal.Text/Encodings/Tatar.hpp
      include/Krystal.Text/Encodings/UTF.hpp
      include/Krystal.Text/Encodings/Windows.hpp
      include/Krystal.Text/FreeTypeFace.hpp
      include/Krystal.Text/Glyph.hpp
      include/Krystal.Text/HarfBuzz.hpp
      include/Krystal.Text/Hyphenation.hpp
      include/Krystal.Text/ICodec.hpp
      include/Krystal.Text/IDNA.hpp
      include/Krystal.Text/Regex.hpp
      include/Krystal.Text/Script.hpp
      include/Krystal.Text/TextBoundaries.hpp
      include/Krystal.Text/TextBreakIterator.hpp
      include/Krystal.Text/TextDirection.hpp
      include/Krystal.Text/UnicodeHelpers.hpp
      include/Krystal.Text/WOFFFileFormat.hpp

  PRIVATE
    src/Base64.cpp
    src/Bidi.cpp
    src/CaseMapping.cpp
    src/CharacterProperties.cpp
    src/FontFace.cpp
    src/FontFaceCache.cpp
    src/FreeTypeFace.cpp
    src/HarfBuzz.cpp
    src/Hyphenation.cpp
    src/IDNA.cpp
    src/Regex.cpp
    src/Script.cpp
    src/TextBoundaries.cpp
    src/TextBreakIterator.cpp
    src/UnicodeHelpers.cpp
    src/WOFFFileFormat.cpp
)
