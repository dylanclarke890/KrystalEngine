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

#include "Krystal.Web/CSS/Values/Computed/Position.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageReflection.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Specified/Position.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"

namespace krys::web::css
{
  using namespace literals;

  namespace traits
  {
    PointF ToUsed<computed::Position, PointF>::operator()(const computed::Position &position,
                                                          SizeF referenceBox, ZoomFactor token) noexcept
    {
      return {css::ToUsed<float>(position.X, referenceBox.Width(), token),
              css::ToUsed<float>(position.Y, referenceBox.Height(), token)};
    }
  }
}

namespace krys::web::css
{
  namespace
  {
    // MARK: Core Keyword Resolution

    KRYS_NODISCARD computed::LengthPercentage<> ResolveKeyword(keywords::Top,
                                                               const ComputationContext &) noexcept
    {
      return 0_css_percentage;
    }

    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::Top, const ComputationContext &context,
                     const specified::LengthPercentage<> &length) noexcept
    {
      return ToComputed(length, context);
    }

    KRYS_NODISCARD computed::LengthPercentage<> ResolveKeyword(keywords::Right,
                                                               const ComputationContext &) noexcept
    {
      return 100_css_percentage;
    }

    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::Right, const ComputationContext &context,
                     const specified::LengthPercentage<> &length) noexcept
    {
      return css::Reflect(ToComputed(length, context));
    }

    KRYS_NODISCARD computed::LengthPercentage<> ResolveKeyword(keywords::Bottom,
                                                               const ComputationContext &) noexcept
    {
      return 100_css_percentage;
    }

    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::Bottom, const ComputationContext &context,
                     const specified::LengthPercentage<> &length) noexcept
    {
      return css::Reflect(ToComputed(length, context));
    }

    KRYS_NODISCARD computed::LengthPercentage<> ResolveKeyword(keywords::Left,
                                                               const ComputationContext &) noexcept
    {
      return 0_css_percentage;
    }

    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::Left, const ComputationContext &context,
                     const specified::LengthPercentage<> &length) noexcept
    {
      return ToComputed(length, context);
    }

    KRYS_NODISCARD computed::LengthPercentage<> ResolveKeyword(keywords::Center,
                                                               const ComputationContext &) noexcept
    {
      return 50_css_percentage;
    }

    // MARK: Mapped value resolution

    template <typename... Args>
    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::XStart, const ComputationContext &context, Args &&...args) noexcept
    {
      return context.Style().GetWritingMode().IsAnyLeftToRight()
               ? ResolveKeyword(keywords::Left {}, context, std::forward<Args>(args)...)
               : ResolveKeyword(keywords::Right {}, context, std::forward<Args>(args)...);
    }

    template <typename... Args>
    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::XEnd, const ComputationContext &context, Args &&...args) noexcept
    {
      return context.Style().GetWritingMode().IsAnyLeftToRight()
               ? ResolveKeyword(keywords::Right {}, context, std::forward<Args>(args)...)
               : ResolveKeyword(keywords::Left {}, context, std::forward<Args>(args)...);
    }

    template <typename... Args>
    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::YStart, const ComputationContext &context, Args &&...args) noexcept
    {
      return context.Style().GetWritingMode().IsAnyTopToBottom()
               ? ResolveKeyword(keywords::Top {}, context, std::forward<Args>(args)...)
               : ResolveKeyword(keywords::Bottom {}, context, std::forward<Args>(args)...);
    }

    template <typename... Args>
    KRYS_NODISCARD computed::LengthPercentage<>
      ResolveKeyword(keywords::YEnd, const ComputationContext &context, Args &&...args) noexcept
    {
      return context.Style().GetWritingMode().IsAnyTopToBottom()
               ? ResolveKeyword(keywords::Bottom {}, context, std::forward<Args>(args)...)
               : ResolveKeyword(keywords::Top {}, context, std::forward<Args>(args)...);
    }

    // MARK: Horizontal/Vertical

    KRYS_NODISCARD computed::LengthPercentage<>
      Resolve(const specified::TwoComponentPositionHorizontal &value,
              const ComputationContext &context) noexcept
    {
      return krys::SwitchOn(
        value, [&](auto keyword) { return ResolveKeyword(keyword, context); },
        [&](const specified::LengthPercentage<> &value) { return ToComputed(value, context); });
    }

    KRYS_NODISCARD computed::LengthPercentage<> Resolve(const specified::TwoComponentPositionVertical &value,
                                                        const ComputationContext &context) noexcept
    {
      return krys::SwitchOn(
        value, [&](auto keyword) { return ResolveKeyword(keyword, context); },
        [&](const specified::LengthPercentage<> &value) { return ToComputed(value, context); });
    }

    KRYS_NODISCARD computed::LengthPercentage<>
      Resolve(const specified::FourComponentPositionHorizontal &value,
              const ComputationContext &context) noexcept
    {
      return krys::SwitchOn(value.template Get<0>(), [&](auto keyword)
                            { return ResolveKeyword(keyword, context, value.template Get<1>()); });
    }

    KRYS_NODISCARD computed::LengthPercentage<> Resolve(const specified::FourComponentPositionVertical &value,
                                                        const ComputationContext &context) noexcept
    {
      return krys::SwitchOn(value.template Get<0>(), [&](auto keyword)
                            { return ResolveKeyword(keyword, context, value.template Get<1>()); });
    }
  }
}

namespace krys::web::css::traits
{
  specified::TwoComponentPositionHorizontal
    ToSpecified<specified::TwoComponentPositionHorizontal>::operator()(
      const computed::TwoComponentPositionHorizontal &value) noexcept
  {
    return krys::SwitchOn(value.Offset,
                          [&](const auto &value)
                          {
                            return specified::TwoComponentPositionHorizontal {
                              css::ToSpecified(computed::LengthPercentage<> {value})};
                          });
  }

  computed::TwoComponentPositionHorizontal ToComputed<computed::TwoComponentPositionHorizontal>::operator()(
    const specified::TwoComponentPositionHorizontal &value, const ComputationContext &context) noexcept
  {
    return {computed::PositionX {Resolve(value, context)}};
  }

  specified::TwoComponentPositionVertical ToSpecified<specified::TwoComponentPositionVertical>::operator()(
    const computed::TwoComponentPositionVertical &value) noexcept
  {
    return krys::SwitchOn(value.Offset,
                          [&](const auto &value)
                          {
                            return specified::TwoComponentPositionVertical {
                              css::ToSpecified(computed::LengthPercentage<> {value})};
                          });
  }

  computed::TwoComponentPositionVertical ToComputed<computed::TwoComponentPositionVertical>::operator()(
    const specified::TwoComponentPositionVertical &value, const ComputationContext &context) noexcept
  {
    return {computed::PositionY {Resolve(value, context)}};
  }

  specified::Position ToSpecified<specified::Position>::operator()(const computed::Position &value) noexcept
  {
    return specified::PositionTwo {krys::SwitchOn(value.X,
                                                  [&](const auto &value)
                                                  {
                                                    return specified::TwoComponentPositionHorizontal {
                                                      css::ToSpecified(computed::LengthPercentage<> {value})};
                                                  }),
                                   krys::SwitchOn(value.Y,
                                                  [&](const auto &value)
                                                  {
                                                    return specified::TwoComponentPositionVertical {
                                                      css::ToSpecified(computed::LengthPercentage<> {value})};
                                                  })};
  }

  computed::Position ToComputed<computed::Position>::operator()(const specified::Position &position,
                                                                const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(position,
                          [&](const auto &components)
                          {
                            return computed::Position {
                              computed::PositionX {Resolve(GetPart<0>(components), context)},
                              computed::PositionY {Resolve(GetPart<1>(components), context)},
                            };
                          });
  }

  specified::PositionX
    ToSpecified<specified::PositionX>::operator()(const computed::PositionX &value) noexcept
  {
    return krys::SwitchOn(value,
                          [&](const auto &value)
                          {
                            return specified::PositionX {specified::TwoComponentPositionHorizontal {
                              css::ToSpecified(computed::LengthPercentage<> {value})}};
                          });
  }

  computed::PositionX ToComputed<computed::PositionX>::operator()(const specified::PositionX &positionX,
                                                                  const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(positionX,
                          [&](const auto &value) { return computed::PositionX {Resolve(value, context)}; });
  }

  specified::PositionY
    ToSpecified<specified::PositionY>::operator()(const computed::PositionY &value) noexcept
  {
    return krys::SwitchOn(value,
                          [&](const auto &value)
                          {
                            return specified::PositionY {specified::TwoComponentPositionVertical {
                              css::ToSpecified(computed::LengthPercentage<> {value})}};
                          });
  }

  computed::PositionY ToComputed<computed::PositionY>::operator()(const specified::PositionY &positionY,
                                                                  const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(positionY,
                          [&](const auto &value) { return computed::PositionY {Resolve(value, context)}; });
  }
}
