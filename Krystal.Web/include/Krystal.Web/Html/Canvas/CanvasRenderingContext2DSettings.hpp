#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Html/Canvas/PredefinedColorSpace.hpp"

namespace krys::web::html
{
  /// @see https://html.spec.whatwg.org/multipage/canvas.html#canvastonemappingmode
  enum class CanvasToneMappingMode : bool
  {
    Standard,
    Extended,
  };

  /// @brief How a canvas's colours beyond standard dynamic range are shown.
  /// @see https://html.spec.whatwg.org/multipage/canvas.html#canvastonemapping
  /// @see https://html.spec.whatwg.org/multipage/canvas.html#canvas-tone-mapping
  struct CanvasToneMapping
  {
    /// @see https://html.spec.whatwg.org/multipage/canvas.html#dom-canvastonemapping-mode
    CanvasToneMappingMode Mode {CanvasToneMappingMode::Standard};

    KRYS_NODISCARD constexpr bool operator==(const CanvasToneMapping &) const noexcept = default;
  };

  /// @brief What a 2D context is made with.
  /// @see https://html.spec.whatwg.org/multipage/canvas.html#canvasrenderingcontext2dsettings
  struct CanvasRenderingContext2DSettings
  {
    // FIXME: An opaque backing store; the context is always transparent, as without the setting.
    bool Alpha {true};
    bool Desynchronized {false};
    bool WillReadFrequently {false};
    PredefinedColorSpace ColorSpace {PredefinedColorSpace::SRGB};

    /// @see https://html.spec.whatwg.org/multipage/canvas.html#canvascolortype
    enum class ColorType : bool
    {
      Unorm8,
      Float16,
    };

    // FIXME: Half-float backing stores; the context draws in 8 bits a channel whichever is chosen.
    ColorType ColourType {ColorType::Unorm8};

    /// @brief Kept as given (get a canvas tone mapping copies it).
    /// @see https://html.spec.whatwg.org/multipage/canvas.html#get-a-canvas-tone-mapping
    // FIXME: Extended tone mapping; the context draws in standard dynamic range whichever is chosen.
    CanvasToneMapping ToneMapping;
  };
}
