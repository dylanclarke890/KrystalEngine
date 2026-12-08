/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css::specified
{
  bool IsCenterPosition(const Position &position) noexcept
  {
    auto isCenter = [](const auto &component)
    {
      return krys::SwitchOn(
        component.Offset, [](auto) { return false; }, [](keywords::Center) { return true; },
        [](const LengthPercentage<> &value)
        {
          return krys::SwitchOn(
            value, [](const LengthPercentage<>::Literal &literal) { return literal == 50_css_percentage; },
            [](const LengthPercentage<>::Calc &) { return false; });
        });
    };

    return position.SwitchOn([&](const TwoComponentPositionHorizontalVertical &components)
                             { return isCenter(get<0>(components)) && isCenter(get<1>(components)); },
                             [&](const auto &) { return false; });
  }
}

namespace krys::web::css::specified
{
  namespace
  {
    css::specified::TwoComponentPositionHorizontal
      ToTwoComponent(const css::specified::ThreeComponentPositionHorizontal &component) noexcept
    {
      return krys::SwitchOn(component.Offset,
                            [](auto keyword) -> css::specified::TwoComponentPositionHorizontal
                            { return {keyword}; });
    }

    css::specified::TwoComponentPositionVertical
      ToTwoComponent(const css::specified::ThreeComponentPositionVertical &component) noexcept
    {
      return krys::SwitchOn(component.Offset, [](auto keyword) -> css::specified::TwoComponentPositionVertical
                            { return {keyword}; });
    }
  }

  Pair<css::specified::PositionX, css::specified::PositionY> Split(css::specified::Position position) noexcept
  {
    // PositionX and PositionY don't utilize the three component variants, so the non-length containing item
    // must be converted to its two component variant.

    return krys::SwitchOn(
      krys::move(position.Value),
      [&](const auto &components) -> Pair<css::specified::PositionX, css::specified::PositionY>
      {
        return {css::specified::PositionX(get<0>(components)), css::specified::PositionY(get<1>(components))};
      },
      [&](const css::specified::ThreeComponentPositionHorizontalVerticalLengthFirst &components)
        -> Pair<css::specified::PositionX, css::specified::PositionY>
      {
        return {css::specified::PositionX(get<0>(components)),
                css::specified::PositionY(ToTwoComponent(get<1>(components)))};
      },
      [&](const css::specified::ThreeComponentPositionHorizontalVerticalLengthSecond &components)
        -> Pair<css::specified::PositionX, css::specified::PositionY>
      {
        return {css::specified::PositionX(ToTwoComponent(get<0>(components))),
                css::specified::PositionY(get<1>(components))};
      });
  }
}

namespace krys::web::css
{
  template struct SpecifiedType<specified::Position>;
  template struct SpecifiedType<specified::PositionX>;
  template struct SpecifiedType<CommaSeparated<SmallList<specified::PositionX, 0>>>;
  template struct SpecifiedType<specified::PositionY>;
  template struct SpecifiedType<CommaSeparated<SmallList<specified::PositionY, 0>>>;
}
