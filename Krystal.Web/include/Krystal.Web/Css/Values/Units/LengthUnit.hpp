/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Units/NumericKind.hpp"
#include "Krystal.Web/Css/Values/Units/UnitConstant.hpp"
#include "Krystal.Web/Css/Values/Units/UnitTraits.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"
#include <iterator>

namespace krys::web::css
{
  // <length>

  enum class LengthUnit : uint8
  {
    Px,
    Cm,
    Mm,
    Q,
    In,
    Pt,
    Pc,

    // "font dependent" length units
    Em,
    QuirkyEm,
    Ex,
    Lh,
    Cap,
    Ch,
    Ic,

    // "root font dependent" length units
    Rcap,
    Rch,
    Rem,
    Rex,
    Ric,
    Rlh,

    // "viewport-percentage" length units
    Vw,
    Vh,
    Vmin,
    Vmax,
    Vb,
    Vi,
    Svw,
    Svh,
    Svmin,
    Svmax,
    Svb,
    Svi,
    Lvw,
    Lvh,
    Lvmin,
    Lvmax,
    Lvb,
    Lvi,
    Dvw,
    Dvh,
    Dvmin,
    Dvmax,
    Dvb,
    Dvi,

    // "container-percentage" length units
    Cqw,
    Cqh,
    Cqi,
    Cqb,
    Cqmin,
    Cqmax,
  };

  template <>
  struct UnitTraits<LengthUnit>
  {
    constexpr static UnitType UnitTypes[] = {
      UnitType::px,    UnitType::cm,   UnitType::mm,       UnitType::Q,   UnitType::in,    UnitType::pt,
      UnitType::pc,    UnitType::em,   UnitType::QuirkyEm, UnitType::ex,  UnitType::lh,    UnitType::cap,
      UnitType::ch,    UnitType::ic,   UnitType::rcap,     UnitType::rch, UnitType::rem,   UnitType::rex,
      UnitType::ric,   UnitType::rlh,  UnitType::vw,       UnitType::vh,  UnitType::vmin,  UnitType::vmax,
      UnitType::vb,    UnitType::vi,   UnitType::svw,      UnitType::svh, UnitType::svmin, UnitType::svmax,
      UnitType::svb,   UnitType::svi,  UnitType::lvw,      UnitType::lvh, UnitType::lvmin, UnitType::lvmax,
      UnitType::lvb,   UnitType::lvi,  UnitType::dvw,      UnitType::dvh, UnitType::dvmin, UnitType::dvmax,
      UnitType::dvb,   UnitType::dvi,  UnitType::cqw,      UnitType::cqh, UnitType::cqi,   UnitType::cqb,
      UnitType::cqmin, UnitType::cqmax};
    constexpr static auto Count = std::size(UnitTypes);
    constexpr static auto Canonical = LengthUnit::Px;
    constexpr static auto Kind = css::NumericKind::Length;

    KRYS_NODISCARD consteval static bool IsValidRangeForKind(NumericRange) noexcept
    {
      return true;
    }
  };

  static_assert(UnitTraits<LengthUnit>::Count == ToUnderlying(LengthUnit::Cqmax) + 1uz);
  static_assert(detail::TraitsAgreeWithUnits<LengthUnit>());

  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Px, px)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Cm, cm)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Mm, mm)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Q, q)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::In, in)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Pt, pt)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Pc, pc)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Em, em)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::QuirkyEm, quirky_em)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Ex, ex)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Lh, lh)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Cap, cap)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Ch, ch)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Ic, ic)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Rcap, rcap)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Rch, rch)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Rem, rem)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Rex, rex)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Ric, ric)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Rlh, rlh)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Vw, vw)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Vh, vh)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Vmin, vmin)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Vmax, vmax)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Vb, vb)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Vi, vi)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Svw, svw)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Svh, svh)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Svmin, svmin)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Svmax, svmax)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Svb, svb)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Svi, svi)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Lvw, lvw)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Lvh, lvh)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Lvmin, lvmin)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Lvmax, lvmax)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Lvb, lvb)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Lvi, lvi)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Dvw, dvw)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Dvh, dvh)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Dvmin, dvmin)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Dvmax, dvmax)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Dvb, dvb)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Dvi, dvi)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Cqw, cqw)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Cqh, cqh)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Cqi, cqi)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Cqb, cqb)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Cqmin, cqmin)
  KRYS_DEFINE_CSS_UNIT_LITERAL(LengthUnit::Cqmax, cqmax)
}
