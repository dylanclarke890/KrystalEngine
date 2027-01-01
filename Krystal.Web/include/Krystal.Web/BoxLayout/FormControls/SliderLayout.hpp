#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/LayoutUnits.hpp"

namespace krys::web
{
  class Element;
  class HTMLInputElement;
  class HTMLProgressElement;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::layout
{
  /// @brief @p element as a slider, if it's a range `input`: it's a flex container, whatever its display,
  /// whose one item, its container part, lays out its track, with the thumb in that.
  /// @see https://html.spec.whatwg.org/multipage/rendering.html#the-input-element-as-a-range-control
  KRYS_NODISCARD const HTMLInputElement *SliderOf(const Element *element) noexcept;

  /// @brief How long the track of a slider with @p style, its own, is by itself.
  KRYS_NODISCARD LayoutUnit SliderTrackLength(const css::ComputedStyle &style) noexcept;

  /// @brief The height a horizontal @p slider with a datalist's ticks needs to fit them, in @p style, its
  /// own; none without them.
  KRYS_NODISCARD Maybe<LayoutUnit> SliderTicksHeight(const HTMLInputElement &slider,
                                                     const css::ComputedStyle &style) noexcept;

  /// @brief How far @p slider's thumb is along its track, from 0 to 1.
  KRYS_NODISCARD double SliderThumbFraction(const HTMLInputElement &slider) noexcept;

  /// @brief @p element as a progress bar the theme draws, if it's a `progress` with a native appearance in
  /// @p style, its own: its parts generate no boxes, and it's as high as the theme's bar.
  /// @see https://html.spec.whatwg.org/multipage/rendering.html#the-progress-element-2
  KRYS_NODISCARD const HTMLProgressElement *ThemedProgressBarOf(const Element *element,
                                                                const css::ComputedStyle &style) noexcept;
}
