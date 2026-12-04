add_library(Krystal.Booey STATIC)

target_link_libraries(Krystal.Booey
  PUBLIC
    Krystal.Core
    Krystal.Colour
    Krystal.Maths
    Krystal.Paint
    Krystal.Web
    Krystal.Gfx
    Krystal.PAL
)

set_target_properties(Krystal.Booey
  PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    COMPILE_WARNING_AS_ERROR ON
)

target_compile_features(Krystal.Booey
  PUBLIC
    cxx_std_23
)

target_compile_options(Krystal.Booey
  PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /MP /utf-8 /bigobj>
)

target_sources(Krystal.Booey
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS
      include
    FILES
      include/Krystal.Booey/Compositing/BitmapTexture.hpp
      include/Krystal.Booey/Compositing/BitmapTexturePool.hpp
      include/Krystal.Booey/Compositing/CompositedLayer.hpp
      include/Krystal.Booey/Compositing/EngineTextureLayer.hpp
      include/Krystal.Booey/Compositing/ImageContents.hpp
      include/Krystal.Booey/Compositing/LayerAnimation.hpp
      include/Krystal.Booey/Compositing/LayerBackingStore.hpp
      include/Krystal.Booey/Compositing/LayerContents.hpp
      include/Krystal.Booey/Compositing/LayerTile.hpp
      include/Krystal.Booey/Compositing/PlatformLayerDisplayDelegate.hpp
      include/Krystal.Booey/Compositing/TextureMapper.hpp
      include/Krystal.Booey/EditorClient.hpp
      include/Krystal.Booey/FileLoaderStrategy.hpp
      include/Krystal.Booey/GraphicsContextRender2D.hpp
      include/Krystal.Booey/EngineTexture.hpp
      include/Krystal.Booey/ImageBufferRender2DBackend.hpp
      include/Krystal.Booey/TextureImage.hpp
      include/Krystal.Booey/ImageBufferTextures.hpp
      include/Krystal.Booey/Input.hpp
      include/Krystal.Booey/NativeImageTextures.hpp
      include/Krystal.Booey/ColorChooserOverlay.hpp
      include/Krystal.Booey/DataListSuggestionsOverlay.hpp
      include/Krystal.Booey/DateTimeChooserOverlay.hpp
      include/Krystal.Booey/Overlay.hpp
      include/Krystal.Booey/PopupMenuOverlay.hpp
      include/Krystal.Booey/SystemClipboard.hpp
      include/Krystal.Booey/ValidationMessageOverlay.hpp
      include/Krystal.Booey/View.hpp
      include/Krystal.Booey/ViewAccessibility.hpp

  PRIVATE
    src/Compositing/BitmapTexture.cpp
    src/Compositing/BitmapTexturePool.cpp
    src/Compositing/CompositedLayer.cpp
    src/Compositing/CompositedLayerDrawing.cpp
    src/Compositing/ImageContents.cpp
    src/Compositing/LayerAnimation.cpp
    src/Compositing/LayerBackingStore.cpp
    src/Compositing/LayerTile.cpp
    src/Compositing/TextureMapper.cpp
    src/EditorClient.cpp
    src/FileLoaderStrategy.cpp
    src/GraphicsContextRender2D.cpp
    src/EngineTexture.cpp
    src/ImageBufferRender2DBackend.cpp
    src/ImageBufferTextures.cpp
    src/Input.cpp
    src/NativeImageTextures.cpp
    src/ColorChooserOverlay.cpp
    src/DataListSuggestionsOverlay.cpp
    src/DateTimeChooserOverlay.cpp
    src/Overlay.cpp
    src/PopupMenuOverlay.cpp
    src/ValidationMessageOverlay.cpp
    src/SystemClipboard.cpp
    src/View.cpp
    src/ViewAccessibility.cpp
)
