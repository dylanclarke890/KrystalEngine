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

#include "Krystal.Web/Animation/Timelines/TimelineRangeValue.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/SingleAnimationRangeName.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapper.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::computed
{
  // <single-animation-range-[start|end]> = [ normal | <length-percentage> | <timeline-range-name>
  //   <length-percentage>? ]
  // https://drafts.csswg.org/scroll-animations-1/#propdef-animation-range-start
  // https://drafts.csswg.org/scroll-animations-1/#propdef-animation-range-end

  enum class SingleAnimationRangeType : bool
  {
    Start,
    End,
  };

  struct SingleAnimationRangeLength : css::computed::LengthWrapperBase<css::computed::LengthPercentage<>>
  {
    using Base::Base;

    KRYS_NODISCARD static SingleAnimationRangeLength DefaultValue(SingleAnimationRangeType) noexcept;

    KRYS_NODISCARD bool IsDefault(SingleAnimationRangeType) const noexcept;
  };

  template <SingleAnimationRangeType type>
  struct SingleAnimationRangeEdge
  {
    using Base = SingleAnimationRangeEdge<type>;
    using Name = SingleAnimationRangeName;
    using Offset = SingleAnimationRangeLength;

    SingleAnimationRangeEdge(Offset &&offset) noexcept
        : SingleAnimationRangeEdge {Name::Omitted, krys::move(offset)}
    {
    }

    SingleAnimationRangeEdge(css::keywords::Normal) noexcept
        : SingleAnimationRangeEdge {Name::Normal, Maybe<Offset> {}}
    {
    }

    SingleAnimationRangeEdge(css::keywords::Cover, Maybe<Offset> &&offset = std::nullopt) noexcept
        : SingleAnimationRangeEdge {Name::Cover, krys::move(offset)}
    {
    }

    SingleAnimationRangeEdge(css::keywords::Contain, Maybe<Offset> &&offset = std::nullopt) noexcept
        : SingleAnimationRangeEdge {Name::Contain, krys::move(offset)}
    {
    }

    SingleAnimationRangeEdge(css::keywords::Entry, Maybe<Offset> &&offset = std::nullopt) noexcept
        : SingleAnimationRangeEdge {Name::Entry, krys::move(offset)}
    {
    }

    SingleAnimationRangeEdge(css::keywords::Exit, Maybe<Offset> &&offset = std::nullopt) noexcept
        : SingleAnimationRangeEdge {Name::Exit, krys::move(offset)}
    {
    }

    SingleAnimationRangeEdge(css::keywords::EntryCrossing, Maybe<Offset> &&offset = std::nullopt) noexcept
        : SingleAnimationRangeEdge {Name::EntryCrossing, krys::move(offset)}
    {
    }

    SingleAnimationRangeEdge(css::keywords::ExitCrossing, Maybe<Offset> &&offset = std::nullopt) noexcept
        : SingleAnimationRangeEdge {Name::ExitCrossing, krys::move(offset)}
    {
    }

    KRYS_NODISCARD bool IsNormal() const noexcept
    {
      return _name == Name::Normal;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      auto visitPredefinedNamedRange = [&](auto keyword)
      {
        if (_offset.IsDefault(type))
        {
          return visitor(keyword);
        }
        return visitor(css::SpaceSeparatedTuple {keyword, _offset});
      };

      switch (_name)
      {
        case Name::Normal:        return visitor(css::keywords::Normal {});
        case Name::Omitted:       return visitor(_offset);
        case Name::Cover:         return visitPredefinedNamedRange(css::keywords::Cover {});
        case Name::Contain:       return visitPredefinedNamedRange(css::keywords::Contain {});
        case Name::Entry:         return visitPredefinedNamedRange(css::keywords::Entry {});
        case Name::Exit:          return visitPredefinedNamedRange(css::keywords::Exit {});
        case Name::EntryCrossing: return visitPredefinedNamedRange(css::keywords::EntryCrossing {});
        case Name::ExitCrossing:  return visitPredefinedNamedRange(css::keywords::ExitCrossing {});
      }
      krys_unreachable();
    }

    KRYS_NODISCARD Name GetName() const noexcept
    {
      return _name;
    }

    KRYS_NODISCARD const Offset &GetOffset() const noexcept
    {
      return _offset;
    }

    KRYS_NODISCARD bool HasDefaultOffset() const noexcept
    {
      return _offset.IsDefault(type);
    }

    KRYS_NODISCARD bool operator==(const SingleAnimationRangeEdge<type> &) const noexcept = default;

  protected:
    SingleAnimationRangeEdge(Name name, Offset &&offset) noexcept : _name {name}, _offset {krys::move(offset)}
    {
    }

    SingleAnimationRangeEdge(Name name, Maybe<Offset> offset) noexcept
        : _name {name}, _offset {offset ? krys::move(*offset) : Offset::DefaultValue(type)}
    {
    }

    Name _name {Name::Normal};
    Offset _offset;
  };

  struct SingleAnimationRangeStart : SingleAnimationRangeEdge<SingleAnimationRangeType::Start>
  {
    using Base::Base;

    KRYS_NODISCARD TimelineRangeValue ToTimelineRangeValue() const noexcept;
  };

  struct SingleAnimationRangeEnd : SingleAnimationRangeEdge<SingleAnimationRangeType::End>
  {
    using Base::Base;

    KRYS_NODISCARD TimelineRangeValue ToTimelineRangeValue() const noexcept;
  };

  struct SingleAnimationRange
  {
    SingleAnimationRangeStart Start;
    SingleAnimationRangeEnd End;

    KRYS_NODISCARD bool operator==(const SingleAnimationRange &) const noexcept = default;

    KRYS_NODISCARD static SingleAnimationRange DefaultForScrollTimeline() noexcept;

    KRYS_NODISCARD static SingleAnimationRange DefaultForViewTimeline() noexcept;

    KRYS_NODISCARD bool IsDefault() const noexcept
    {
      return Start.IsNormal() && End.IsNormal();
    }
  };
}

namespace krys::web::style
{
  template <>
  struct DeprecatedCSSValueConversion<css::computed::SingleAnimationRangeStart>
  {
    KRYS_NODISCARD Maybe<css::computed::SingleAnimationRangeStart> operator()(const RefPtr<Element> &,
                                                                              const css::Value &) noexcept;
  };

  template <>
  struct DeprecatedCSSValueConversion<css::computed::SingleAnimationRangeEnd>
  {
    KRYS_NODISCARD Maybe<css::computed::SingleAnimationRangeEnd> operator()(const RefPtr<Element> &,
                                                                            const css::Value &) noexcept;
  };

  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::SingleAnimationRangeStart>
  {
    KRYS_NODISCARD css::computed::SingleAnimationRangeStart operator()(BuilderState &,
                                                                       const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::SingleAnimationRangeStart>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::SingleAnimationRangeStart &) noexcept;
  };

  template <>
  struct CSSValueConversion<css::computed::SingleAnimationRangeEnd>
  {
    KRYS_NODISCARD css::computed::SingleAnimationRangeEnd operator()(BuilderState &,
                                                                     const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::SingleAnimationRangeEnd>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::SingleAnimationRangeEnd &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::SingleAnimationRangeLength)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::SingleAnimationRangeStart)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::SingleAnimationRangeEnd)
