add_executable(Krystal.Booey.Tests)

target_link_libraries(Krystal.Booey.Tests
  PRIVATE
    Krystal.Booey
    Catch2::Catch2WithMain
    Krystal.TestSupport
    stb
)

set_target_properties(Krystal.Booey.Tests
  PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    COMPILE_WARNING_AS_ERROR ON
)

target_compile_features(Krystal.Booey.Tests
  PUBLIC
    cxx_std_23
)

target_compile_options(Krystal.Booey.Tests
  PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /MP /utf-8 /bigobj>
)

# The GPU tests use Krystal.Gfx.Tests' test device (header-only).
target_include_directories(Krystal.Booey.Tests
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/tests/Krystal.Gfx.Tests/include
    # The editor's page is benchmarked with what the editor adds to it (header-only).
    ${CMAKE_SOURCE_DIR}/Krystal.Editor/include
)

target_compile_definitions(Krystal.Booey.Tests
  PRIVATE
    KRYS_BOOEY_TESTS_FONTS_DIR="${CMAKE_SOURCE_DIR}/third-party/liberation-fonts"
    # Ahem, for the web platform tests.
    KRYS_WEB_TESTS_FONTS_DIR="${CMAKE_SOURCE_DIR}/tests/Krystal.Web.Tests/data/fonts"
    # The page goldens are kept in the source tree, compared with Krystal.Gfx.Tests' golden helpers.
    KRYS_GFX_TESTS_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden"
    # Fresh output (actual images and diffs) goes to the build tree, wherever the tests run from.
    KRYS_GFX_TESTS_GOLDEN_OUTPUT_DIR="${CMAKE_CURRENT_BINARY_DIR}/golden-output"
)

catch_discover_tests(Krystal.Booey.Tests)

target_sources(Krystal.Booey.Tests
  PRIVATE
    ${CMAKE_SOURCE_DIR}/tests/Krystal.Gfx.Tests/src/Golden.cpp

    tests/Accessibility.cpp
    tests/Benchmark.cpp
    tests/BidiEditing.cpp
    tests/Canvas2D.cpp
    tests/ColorSpaces.cpp
    tests/Compositing.cpp
    tests/DragAndDrop.cpp
    tests/EditorPageBenchmark.cpp
    tests/FragmentPainting/BoxLayoutInViews.cpp
    tests/FragmentPainting/Boxes.cpp
    tests/FragmentPainting/Columns.cpp
    tests/FragmentPainting/Containers.cpp
    tests/FragmentPainting/Effects.cpp
    tests/FragmentPainting/FormControls.cpp
    tests/FragmentPainting/FragmentSceneTestUtils.cpp
    tests/FragmentPainting/Layers.cpp
    tests/FragmentPainting/SVG.cpp
    tests/FragmentPainting/Selection.cpp
    tests/FragmentPainting/Skipping.cpp
    tests/FragmentPainting/Text.cpp
    tests/InputMethod.cpp
    tests/GamepadNavigation.cpp
    tests/Golden.cpp
    tests/GraphicsContextRender2D.cpp
    tests/LayerAnimation.cpp
    tests/NativeImageTextures.cpp
    tests/View.cpp
    tests/Repaint.cpp
    tests/SystemClipboard.cpp
    tests/WebKitPerformanceTests.cpp
    tests/WebPlatformTests.cpp
    tests/BoxLayoutSettingListener.cpp
    tests/LayoutBenchmark.cpp
)
