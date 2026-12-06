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

#include "Krystal.Web/Css/Modules/Values/Computed/Position.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Css/Values/PositionValue.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  namespace
  {
    // MARK: Core Keyword Resolution

    KRYS_NODISCARD css::computed::LengthPercentage<> ResolveKeyword(css::keywords::Top,
                                                                    const BuilderState &) noexcept
    {
      return 0_css_percentage;
    }

    KRYS_NODISCARD css::computed::LengthPercentage<>
      ResolveKeyword(css::keywords::Top, const BuilderState &state,
                     const css::specified::LengthPercentage<> &length) noexcept
    {
      return ConvertToStyle(length, state);
    }

    KRYS_NODISCARD css::computed::LengthPercentage<> ResolveKeyword(css::keywords::Right,
                                                                    const BuilderState &) noexcept
    {
      return 100_css_percentage;
    }

    KRYS_NODISCARD css::computed::LengthPercentage<>
      ResolveKeyword(css::keywords::Right, const BuilderState &state,
                     const css::specified::LengthPercentage<> &length) noexcept
    {
      return Reflect(ConvertToStyle(length, state));
    }

    KRYS_NODISCARD css::computed::LengthPercentage<> ResolveKeyword(css::keywords::Bottom,
                                                                    const BuilderState &) noexcept
    {
      return 100_css_percentage;
    }

    KRYS_NODISCARD css::computed::LengthPercentage<>
      ResolveKeyword(css::keywords::Bottom, const BuilderState &state,
                     const css::specified::LengthPercentage<> &length) noexcept
    {
      return Reflect(ConvertToStyle(length, state));
    }

    KRYS_NODISCARD css::computed::LengthPercentage<> ResolveKeyword(css::keywords::Left,
                                                                    const BuilderState &) noexcept
    {
      return 0_css_percentage;
    }

    KRYS_NODISCARD css::computed::LengthPercentage<>
      ResolveKeyword(css::keywords::Left, const BuilderState &state,
                     const css::specified::LengthPercentage<> &length) noexcept
    {
      return ConvertToStyle(length, state);
    }

    KRYS_NODISCARD css::computed::LengthPercentage<> ResolveKeyword(css::keywords::Center,
                                                                    const BuilderState &) noexcept
    {
      return 50_css_percentage;
    }

    // MARK: Mapped value resolution

    template <typename... Args>
    KRYS_NODISCARD css::computed::LengthPercentage<>
      ResolveKeyword(css::keywords::XStart, const BuilderState &state, Args &&...args) noexcept
    {
      return state.Style().GetWritingMode().IsAnyLeftToRight()
               ? ResolveKeyword(css::keywords::Left {}, state, std::forward<Args>(args)...)
               : ResolveKeyword(css::keywords::Right {}, state, std::forward<Args>(args)...);
    }

    template <typename... Args>
    KRYS_NODISCARD css::computed::LengthPercentage<>
      ResolveKeyword(css::keywords::XEnd, const BuilderState &state, Args &&...args) noexcept
    {
      return state.Style().GetWritingMode().IsAnyLeftToRight()
               ? ResolveKeyword(css::keywords::Right {}, state, std::forward<Args>(args)...)
               : ResolveKeyword(css::keywords::Left {}, state, std::forward<Args>(args)...);
    }

    template <typename... Args>
    KRYS_NODISCARD css::computed::LengthPercentage<>
      ResolveKeyword(css::keywords::YStart, const BuilderState &state, Args &&...args) noexcept
    {
      return state.Style().GetWritingMode().IsAnyTopToBottom()
               ? ResolveKeyword(css::keywords::Top {}, state, std::forward<Args>(args)...)
               : ResolveKeyword(css::keywords::Bottom {}, state, std::forward<Args>(args)...);
    }

    template <typename... Args>
    KRYS_NODISCARD css::computed::LengthPercentage<>
      ResolveKeyword(css::keywords::YEnd, const BuilderState &state, Args &&...args) noexcept
    {
      return state.Style().GetWritingMode().IsAnyTopToBottom()
               ? ResolveKeyword(css::keywords::Bottom {}, state, std::forward<Args>(args)...)
               : ResolveKeyword(css::keywords::Top {}, state, std::forward<Args>(args)...);
    }

    // MARK: Horizontal/Vertical

    KRYS_NODISCARD css::computed::LengthPercentage<>
      Resolve(const css::specified::TwoComponentPositionHorizontal &value, const BuilderState &state) noexcept
    {
      return krys::SwitchOn(
        value.Offset, [&](auto keyword) { return ResolveKeyword(keyword, state); },
        [&](const css::specified::LengthPercentage<> &value) { return ConvertToStyle(value, state); });
    }

    KRYS_NODISCARD css::computed::LengthPercentage<>
      Resolve(const css::specified::TwoComponentPositionVertical &value, const BuilderState &state) noexcept
    {
      return krys::SwitchOn(
        value.Offset, [&](auto keyword) { return ResolveKeyword(keyword, state); },
        [&](const css::specified::LengthPercentage<> &value) { return ConvertToStyle(value, state); });
    }

    KRYS_NODISCARD css::computed::LengthPercentage<>
      Resolve(const css::specified::ThreeComponentPositionHorizontal &value,
              const BuilderState &state) noexcept
    {
      return krys::SwitchOn(value.Offset, [&](auto keyword) { return ResolveKeyword(keyword, state); });
    }

    KRYS_NODISCARD css::computed::LengthPercentage<>
      Resolve(const css::specified::ThreeComponentPositionVertical &value, const BuilderState &state) noexcept
    {
      return krys::SwitchOn(value.Offset, [&](auto keyword) { return ResolveKeyword(keyword, state); });
    }

    KRYS_NODISCARD css::computed::LengthPercentage<>
      Resolve(const css::specified::FourComponentPositionHorizontal &value,
              const BuilderState &state) noexcept
    {
      return krys::SwitchOn(get<0>(value.Offset), [&](auto keyword)
                            { return ResolveKeyword(keyword, state, get<1>(value.Offset)); });
    }

    KRYS_NODISCARD css::computed::LengthPercentage<>
      Resolve(const css::specified::FourComponentPositionVertical &value, const BuilderState &state) noexcept
    {
      return krys::SwitchOn(get<0>(value.Offset), [&](auto keyword)
                            { return ResolveKeyword(keyword, state, get<1>(value.Offset)); });
    }
  }

  css::specified::TwoComponentPositionHorizontal
    ToCSS<css::computed::TwoComponentPositionHorizontal>::operator()(
      const css::computed::TwoComponentPositionHorizontal &value, const RenderStyle &style) noexcept
  {
    return krys::SwitchOn(value.Offset,
                          [&](const auto &value)
                          {
                            return css::specified::TwoComponentPositionHorizontal {
                              ConvertToCSS(css::computed::LengthPercentage<> {value}, style)};
                          });
  }

  css::computed::TwoComponentPositionHorizontal
    ToStyle<css::specified::TwoComponentPositionHorizontal>::operator()(
      const css::specified::TwoComponentPositionHorizontal &value, const BuilderState &state) noexcept
  {
    return {css::computed::PositionX {Resolve(value, state)}};
  }

  css::specified::TwoComponentPositionVertical ToCSS<css::computed::TwoComponentPositionVertical>::operator()(
    const css::computed::TwoComponentPositionVertical &value, const RenderStyle &style) noexcept
  {
    return krys::SwitchOn(value.Offset,
                          [&](const auto &value)
                          {
                            return css::specified::TwoComponentPositionVertical {
                              ConvertToCSS(css::computed::LengthPercentage<> {value}, style)};
                          });
  }

  css::computed::TwoComponentPositionVertical
    ToStyle<css::specified::TwoComponentPositionVertical>::operator()(
      const css::specified::TwoComponentPositionVertical &value, const BuilderState &state) noexcept
  {
    return {css::computed::PositionY {Resolve(value, state)}};
  }

  // MARK: <position> conversion

  css::specified::Position ToCSS<css::computed::Position>::operator()(const css::computed::Position &value,
                                                                      const RenderStyle &style) noexcept
  {
    return css::specified::TwoComponentPositionHorizontalVertical {
      krys::SwitchOn(value.X,
                     [&](const auto &value)
                     {
                       return css::specified::TwoComponentPositionHorizontal {
                         ConvertToCSS(css::computed::LengthPercentage<> {value}, style)};
                     }),
      krys::SwitchOn(value.Y,
                     [&](const auto &value)
                     {
                       return css::specified::TwoComponentPositionVertical {
                         ConvertToCSS(css::computed::LengthPercentage<> {value}, style)};
                     })};
  }

  css::computed::Position
    ToStyle<css::specified::Position>::operator()(const css::specified::Position &position,
                                                  const BuilderState &state) noexcept
  {
    return krys::SwitchOn(position.Value,
                          [&](const auto &components)
                          {
                            return css::computed::Position {
                              css::computed::PositionX {Resolve(get<0>(components), state)},
                              css::computed::PositionY {Resolve(get<1>(components), state)},
                            };
                          });
  }

  // MARK: <position-x> conversion

  css::specified::PositionX ToCSS<css::computed::PositionX>::operator()(const css::computed::PositionX &value,
                                                                        const RenderStyle &style) noexcept
  {
    return krys::SwitchOn(value,
                          [&](const auto &value) -> css::specified::PositionX
                          {
                            return css::specified::TwoComponentPositionHorizontal {
                              ConvertToCSS(css::computed::LengthPercentage<> {value}, style)};
                          });
  }

  css::computed::PositionX
    ToStyle<css::specified::PositionX>::operator()(const css::specified::PositionX &positionX,
                                                   const BuilderState &state) noexcept
  {
    return krys::SwitchOn(positionX.Value, [&](const auto &value)
                          { return css::computed::PositionX {Resolve(value, state)}; });
  }

  // MARK: <position-y> conversion

  css::specified::PositionY ToCSS<css::computed::PositionY>::operator()(const css::computed::PositionY &value,
                                                                        const RenderStyle &style) noexcept
  {
    return krys::SwitchOn(value,
                          [&](const auto &value) -> css::specified::PositionY
                          {
                            return css::specified::TwoComponentPositionVertical {
                              ConvertToCSS(css::computed::LengthPercentage<> {value}, style)};
                          });
  }

  css::computed::PositionY
    ToStyle<css::specified::PositionY>::operator()(const css::specified::PositionY &positionY,
                                                   const BuilderState &state) noexcept
  {
    return krys::SwitchOn(positionY.Value, [&](const auto &value)
                          { return css::computed::PositionY {Resolve(value, state)}; });
  }

  css::computed::Position
    CSSValueConversion<css::computed::Position>::operator()(BuilderState &state,
                                                            const css::Value &value) noexcept
  {
    auto *positionValue = RequiredDowncast<css::PositionValue>(state, value);
    if (!positionValue)
    {
      return {0_css_px, 0_css_px};
    }
    return ConvertToStyle(positionValue->GetPosition(), state);
  }

  css::computed::PositionX
    CSSValueConversion<css::computed::PositionX>::operator()(BuilderState &state,
                                                             const css::Value &value) noexcept
  {
    auto *positionXValue = RequiredDowncast<css::PositionXValue>(state, value);
    if (!positionXValue)
    {
      return 0_css_px;
    }
    return ConvertToStyle(positionXValue->GetPosition(), state);
  }

  css::computed::PositionY
    CSSValueConversion<css::computed::PositionY>::operator()(BuilderState &state,
                                                             const css::Value &value) noexcept
  {
    auto *positionYValue = RequiredDowncast<css::PositionYValue>(state, value);
    if (!positionYValue)
    {
      return 0_css_px;
    }
    return ConvertToStyle(positionYValue->GetPosition(), state);
  }

  // MARK: - Evaluation

  PointF Evaluation<css::computed::Position, PointF>::operator()(const css::computed::Position &position,
                                                                 SizeF referenceBox,
                                                                 ZoomNeeded token) noexcept
  {
    return {Evaluate<float>(position.X, referenceBox.Width(), token),
            Evaluate<float>(position.Y, referenceBox.Height(), token)};
  }
}
