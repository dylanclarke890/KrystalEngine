#pragma once

#include "Krystal.Core/Numeric.hpp"

namespace krys::web::css
{
  /// @brief The unit of a numeric CSS value. Each unit's facts are in `UnitInfoFor`.
  /// @see https://drafts.csswg.org/css-values-4/#numeric-types
  enum class UnitType : uint8
  {
    // An unrecognised unit, or none.
    Unknown,

    Number,
    Integer,
    Percentage,

    // Absolute lengths.
    px,
    cm,
    mm,
    Q,
    in,
    pt,
    pc,

    // Font-relative lengths.
    em,
    ex,
    cap,
    ch,
    ic,
    lh,
    // `em` in quirks mode, written `__qem` and only in the user agent style sheet.
    QuirkyEm,

    // Root-font-relative lengths.
    rem,
    rex,
    rcap,
    rch,
    ric,
    rlh,

    // Viewport-relative lengths: the default, small, large and dynamic viewports.
    vw,
    vh,
    vi,
    vb,
    vmin,
    vmax,
    svw,
    svh,
    svi,
    svb,
    svmin,
    svmax,
    lvw,
    lvh,
    lvi,
    lvb,
    lvmin,
    lvmax,
    dvw,
    dvh,
    dvi,
    dvb,
    dvmin,
    dvmax,

    // Container-relative lengths.
    cqw,
    cqh,
    cqi,
    cqb,
    cqmin,
    cqmax,

    deg,
    rad,
    grad,
    turn,

    s,
    ms,

    hz,
    khz,

    dppx,
    x,
    dpi,
    dpcm,

    fr,
  };

  consteval UnitType MaxEnumValue(UnitType) noexcept
  {
    return UnitType::fr;
  }
}
