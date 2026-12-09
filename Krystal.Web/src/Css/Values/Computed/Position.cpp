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

#include "Krystal.Web/Css/Values/Computed/Position.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

namespace krys::web::css
{
  using namespace css::literals;

  PointF Evaluation<css::computed::Position, PointF>::operator()(const css::computed::Position &position,
                                                                 SizeF referenceBox,
                                                                 ZoomNeeded token) noexcept
  {
    return {Evaluate<float>(position.X, referenceBox.Width(), token),
            Evaluate<float>(position.Y, referenceBox.Height(), token)};
  }
}

namespace krys::web::css
{
  namespace
  {
    // MARK: Core Keyword Resolution

    KRYS_NODISCARD computed::LengthPercentage<> ResolveKeyword(keywords::Top,
                                                               const css::StyleBuilderState &) noexcept
    {
      return 0_css_percentage;
    }

    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::Top, const css::StyleBuilderState &state,
                     const specified::LengthPercentage<> &length) noexcept
    {
      return ToComputed(length, state);
    }

    KRYS_NODISCARD computed::LengthPercentage<> ResolveKeyword(keywords::Right,
                                                               const css::StyleBuilderState &) noexcept
    {
      return 100_css_percentage;
    }

    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::Right, const css::StyleBuilderState &state,
                     const specified::LengthPercentage<> &length) noexcept
    {
      return css::Reflect(ToComputed(length, state));
    }

    KRYS_NODISCARD computed::LengthPercentage<> ResolveKeyword(keywords::Bottom,
                                                               const css::StyleBuilderState &) noexcept
    {
      return 100_css_percentage;
    }

    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::Bottom, const css::StyleBuilderState &state,
                     const specified::LengthPercentage<> &length) noexcept
    {
      return css::Reflect(ToComputed(length, state));
    }

    KRYS_NODISCARD computed::LengthPercentage<> ResolveKeyword(keywords::Left,
                                                               const css::StyleBuilderState &) noexcept
    {
      return 0_css_percentage;
    }

    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::Left, const css::StyleBuilderState &state,
                     const specified::LengthPercentage<> &length) noexcept
    {
      return ToComputed(length, state);
    }

    KRYS_NODISCARD computed::LengthPercentage<> ResolveKeyword(keywords::Center,
                                                               const css::StyleBuilderState &) noexcept
    {
      return 50_css_percentage;
    }

    // MARK: Mapped value resolution

    template <typename... Args>
    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::XStart, const css::StyleBuilderState &state, Args &&...args) noexcept
    {
      return state.Style().GetWritingMode().IsAnyLeftToRight()
               ? ResolveKeyword(keywords::Left {}, state, std::forward<Args>(args)...)
               : ResolveKeyword(keywords::Right {}, state, std::forward<Args>(args)...);
    }

    template <typename... Args>
    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::XEnd, const css::StyleBuilderState &state, Args &&...args) noexcept
    {
      return state.Style().GetWritingMode().IsAnyLeftToRight()
               ? ResolveKeyword(keywords::Right {}, state, std::forward<Args>(args)...)
               : ResolveKeyword(keywords::Left {}, state, std::forward<Args>(args)...);
    }

    template <typename... Args>
    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::YStart, const css::StyleBuilderState &state, Args &&...args) noexcept
    {
      return state.Style().GetWritingMode().IsAnyTopToBottom()
               ? ResolveKeyword(keywords::Top {}, state, std::forward<Args>(args)...)
               : ResolveKeyword(keywords::Bottom {}, state, std::forward<Args>(args)...);
    }

    template <typename... Args>
    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::YEnd, const css::StyleBuilderState &state, Args &&...args) noexcept
    {
      return state.Style().GetWritingMode().IsAnyTopToBottom()
               ? ResolveKeyword(keywords::Bottom {}, state, std::forward<Args>(args)...)
               : ResolveKeyword(keywords::Top {}, state, std::forward<Args>(args)...);
    }

    // MARK: Horizontal/Vertical

    KRYS_NODISCARD computed::LengthPercentage<>
      Resolve(const specified::TwoComponentPositionHorizontal &value,
              const css::StyleBuilderState &state) noexcept
    {
      return krys::SwitchOn(
        value.Offset, [&](auto keyword) { return ResolveKeyword(keyword, state); },
        [&](const specified::LengthPercentage<> &value) { return ToComputed(value, state); });
    }

    KRYS_NODISCARD computed::LengthPercentage<> Resolve(const specified::TwoComponentPositionVertical &value,
                                                        const css::StyleBuilderState &state) noexcept
    {
      return krys::SwitchOn(
        value.Offset, [&](auto keyword) { return ResolveKeyword(keyword, state); },
        [&](const specified::LengthPercentage<> &value) { return ToComputed(value, state); });
    }

    KRYS_NODISCARD computed::LengthPercentage<>
      Resolve(const specified::ThreeComponentPositionHorizontal &value,
              const css::StyleBuilderState &state) noexcept
    {
      return krys::SwitchOn(value.Offset, [&](auto keyword) { return ResolveKeyword(keyword, state); });
    }

    KRYS_NODISCARD computed::LengthPercentage<>
      Resolve(const specified::ThreeComponentPositionVertical &value,
              const css::StyleBuilderState &state) noexcept
    {
      return krys::SwitchOn(value.Offset, [&](auto keyword) { return ResolveKeyword(keyword, state); });
    }

    KRYS_NODISCARD computed::LengthPercentage<>
      Resolve(const specified::FourComponentPositionHorizontal &value,
              const css::StyleBuilderState &state) noexcept
    {
      return krys::SwitchOn(get<0>(value.Offset), [&](auto keyword)
                            { return ResolveKeyword(keyword, state, get<1>(value.Offset)); });
    }

    KRYS_NODISCARD computed::LengthPercentage<> Resolve(const specified::FourComponentPositionVertical &value,
                                                        const css::StyleBuilderState &state) noexcept
    {
      return krys::SwitchOn(get<0>(value.Offset), [&](auto keyword)
                            { return ResolveKeyword(keyword, state, get<1>(value.Offset)); });
    }
  }
}

namespace krys::web::css::traits
{
  specified::TwoComponentPositionHorizontal
    ToSpecified<specified::TwoComponentPositionHorizontal>::operator()(
      const computed::TwoComponentPositionHorizontal &value, const RenderStyle &style) noexcept
  {
    return krys::SwitchOn(value.Offset,
                          [&](const auto &value)
                          {
                            return specified::TwoComponentPositionHorizontal {
                              css::ToSpecified(computed::LengthPercentage<> {value}, style)};
                          });
  }

  computed::TwoComponentPositionHorizontal ToComputed<computed::TwoComponentPositionHorizontal>::operator()(
    const specified::TwoComponentPositionHorizontal &value, const css::StyleBuilderState &state) noexcept
  {
    return {computed::PositionX {Resolve(value, state)}};
  }

  specified::TwoComponentPositionVertical ToSpecified<specified::TwoComponentPositionVertical>::operator()(
    const computed::TwoComponentPositionVertical &value, const RenderStyle &style) noexcept
  {
    return krys::SwitchOn(value.Offset,
                          [&](const auto &value)
                          {
                            return specified::TwoComponentPositionVertical {
                              css::ToSpecified(computed::LengthPercentage<> {value}, style)};
                          });
  }

  computed::TwoComponentPositionVertical ToComputed<computed::TwoComponentPositionVertical>::operator()(
    const specified::TwoComponentPositionVertical &value, const css::StyleBuilderState &state) noexcept
  {
    return {computed::PositionY {Resolve(value, state)}};
  }

  // MARK: <position> conversion
  specified::Position ToSpecified<specified::Position>::operator()(const computed::Position &value,
                                                                   const RenderStyle &style) noexcept
  {
    return specified::TwoComponentPositionHorizontalVertical {
      krys::SwitchOn(value.X,
                     [&](const auto &value)
                     {
                       return specified::TwoComponentPositionHorizontal {
                         css::ToSpecified(computed::LengthPercentage<> {value}, style)};
                     }),
      krys::SwitchOn(value.Y,
                     [&](const auto &value)
                     {
                       return specified::TwoComponentPositionVertical {
                         css::ToSpecified(computed::LengthPercentage<> {value}, style)};
                     })};
  }

  computed::Position ToComputed<computed::Position>::operator()(const specified::Position &position,
                                                                const css::StyleBuilderState &state) noexcept
  {
    return krys::SwitchOn(position.Value,
                          [&](const auto &components)
                          {
                            return computed::Position {
                              computed::PositionX {Resolve(get<0>(components), state)},
                              computed::PositionY {Resolve(get<1>(components), state)},
                            };
                          });
  }

  // MARK: <position-x> conversion
  specified::PositionX ToSpecified<specified::PositionX>::operator()(const computed::PositionX &value,
                                                                     const RenderStyle &style) noexcept
  {
    return krys::SwitchOn(value,
                          [&](const auto &value) -> specified::PositionX
                          {
                            return specified::TwoComponentPositionHorizontal {
                              css::ToSpecified(computed::LengthPercentage<> {value}, style)};
                          });
  }

  computed::PositionX
    ToComputed<computed::PositionX>::operator()(const specified::PositionX &positionX,
                                                const css::StyleBuilderState &state) noexcept
  {
    return krys::SwitchOn(positionX.Value,
                          [&](const auto &value) { return computed::PositionX {Resolve(value, state)}; });
  }

  // MARK: <position-y> conversion
  specified::PositionY ToSpecified<specified::PositionY>::operator()(const computed::PositionY &value,
                                                                     const RenderStyle &style) noexcept
  {
    return krys::SwitchOn(value,
                          [&](const auto &value) -> specified::PositionY
                          {
                            return specified::TwoComponentPositionVertical {
                              css::ToSpecified(computed::LengthPercentage<> {value}, style)};
                          });
  }

  computed::PositionY
    ToComputed<computed::PositionY>::operator()(const specified::PositionY &positionY,
                                                const css::StyleBuilderState &state) noexcept
  {
    return krys::SwitchOn(positionY.Value,
                          [&](const auto &value) { return computed::PositionY {Resolve(value, state)}; });
  }
}
