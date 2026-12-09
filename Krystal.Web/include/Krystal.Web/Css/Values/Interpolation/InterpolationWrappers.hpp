/*
 * Copyright (C) 2007-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2012, 2013 Adobe Systems Incorporated. All rights reserved.
 * Copyright (C) 2025 Sam Weinig. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 * 3.  Neither the name of Apple Inc. ("Apple") nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#ifndef KRYS_STYLE_INTERPOLATION_GENERATED_INCLUDE_TRAP
  #error "Please do not include this file anywhere except from generated code."
#endif

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/Css/Values/Computed/CoordinatedValueListValue.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationWrapperBase.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Rendering/Style/CounterDirectives.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"
#include <algorithm>
#include <numeric>
#include <ranges>

namespace krys::web::css::lerp
{
  // MARK: - Typed Wrappers

  template <typename T, typename TGetter = T, typename TSetter = T>
  class StyleTypeWrapper : public WrapperBase
  {
  private:
    TGetter (web::style::ComputedStyleProperties::*_getter)() const noexcept;
    void (web::style::ComputedStyleProperties::*_setter)(TSetter) noexcept;

  public:
    StyleTypeWrapper(css::PropertyId property,
                     TGetter (web::style::ComputedStyleProperties::*getter)() const noexcept,
                     void (web::style::ComputedStyleProperties::*setter)(TSetter) noexcept) noexcept
        : WrapperBase(property), _getter(getter), _setter(setter)
    {
    }

    KRYS_NODISCARD bool Equals(const RenderStyle &from, const RenderStyle &to) const noexcept override
    {
      if (&from == &to)
      {
        return true;
      }
      return css::EqualsForBlending(this->Value(from), this->Value(to), Context {from, to});
    }

    KRYS_NODISCARD bool CanInterpolate(const RenderStyle &from, const RenderStyle &to,
                                       CompositeOperation operation) const noexcept override
    {
      return css::CanBlend(this->Value(from), this->Value(to),
                           Context {from, to, BlendingContext {0, false, operation}});
    }

    KRYS_NODISCARD bool
      RequiresInterpolationForAccumulativeIteration(const RenderStyle &from,
                                                    const RenderStyle &to) const noexcept override
    {
      return css::RequiresInterpolationForAccumulativeIteration(this->Value(from), this->Value(to),
                                                                Context {from, to});
    }

    void Interpolate(RenderStyle &destination, const RenderStyle &from, const RenderStyle &to,
                     const Context &context) const noexcept override
    {
      (destination.*_setter)(css::Blend(this->Value(from), this->Value(to), context));
    }

  private:
    KRYS_NODISCARD TGetter Value(const RenderStyle &style) const noexcept
    {
      return (style.*_getter)();
    }
  };

  // Deduction guide for getter/setters that return and take values.
  template <typename T, typename TGetterStyle, typename TSetterStyle>
  StyleTypeWrapper(css::PropertyId, T (TGetterStyle::*getter)() const noexcept,
                   void (TSetterStyle::*setter)(T) noexcept) -> StyleTypeWrapper<T, T, T>;

  // Deduction guide for getter/setters that return const references and take values.
  template <typename T, typename TGetterStyle, typename TSetterStyle>
  StyleTypeWrapper(css::PropertyId, const T &(TGetterStyle::*getter)() const noexcept,
                   void (TSetterStyle::*setter)(T) noexcept) -> StyleTypeWrapper<T, const T &, T>;

  // Deduction guide for getter/setters that return const references and take r-value references.
  template <typename T, typename TGetterStyle, typename TSetterStyle>
  StyleTypeWrapper(css::PropertyId, const T &(TGetterStyle::*getter)() const noexcept,
                   void (TSetterStyle::*setter)(T &&) noexcept) -> StyleTypeWrapper<T, const T &, T &&>;

  // Deduction guide for getter/setters that return values and take r-value references.
  template <typename T, typename TGetterStyle, typename TSetterStyle>
  StyleTypeWrapper(css::PropertyId, T (TGetterStyle::*getter)() const noexcept,
                   void (TSetterStyle::*setter)(T &&) noexcept) -> StyleTypeWrapper<T, T, T &&>;

  // MARK: - Discrete Wrappers

  template <typename T, typename TGetter = T, typename TSetter = T>
  class DiscreteWrapper : public WrapperBase
  {
  private:
    TGetter (web::style::ComputedStyleProperties::*_getter)() const noexcept;
    void (web::style::ComputedStyleProperties::*_setter)(TSetter) noexcept;

  public:
    DiscreteWrapper(css::PropertyId property,
                    TGetter (web::style::ComputedStyleProperties::*getter)() const noexcept,
                    void (web::style::ComputedStyleProperties::*setter)(TSetter) noexcept) noexcept
        : WrapperBase(property), _getter(getter), _setter(setter)
    {
    }

    KRYS_NODISCARD bool Equals(const RenderStyle &a, const RenderStyle &b) const noexcept override
    {
      return &a == &b || Value(a) == Value(b);
    }

    KRYS_NODISCARD bool CanInterpolate(const RenderStyle &, const RenderStyle &,
                                       CompositeOperation) const noexcept final
    {
      return false;
    }

    void Interpolate(RenderStyle &destination, const RenderStyle &from, const RenderStyle &to,
                     const Context &context) const noexcept override
    {
      krys_debug_assert(!context.Progress || context.Progress == 1.0);
      (destination.*_setter)(T {Value(context.Progress ? to : from)});
    }

  private:
    KRYS_NODISCARD TGetter Value(const RenderStyle &style) const noexcept
    {
      return (style.*_getter)();
    }
  };

  // Deduction guide for getter/setters that return and take values.
  template <typename T, typename TGetterStyle, typename TSetterStyle>
  DiscreteWrapper(css::PropertyId, T (TGetterStyle::*getter)() const noexcept,
                  void (TSetterStyle::*setter)(T) noexcept) -> DiscreteWrapper<T, T, T>;

  // Deduction guide for getter/setters that return values and take const references.
  template <typename T, typename TGetterStyle, typename TSetterStyle>
  DiscreteWrapper(css::PropertyId, T (TGetterStyle::*getter)() const noexcept,
                  void (TSetterStyle::*setter)(const T &) noexcept) -> DiscreteWrapper<T, T, const T &>;

  // Deduction guide for getter/setters that return const references and take r-value references.
  template <typename T, typename TGetterStyle, typename TSetterStyle>
  DiscreteWrapper(css::PropertyId, const T &(TGetterStyle::*getter)() const noexcept,
                  void (TSetterStyle::*setter)(T &&) noexcept) -> DiscreteWrapper<T, const T &, T &&>;

  // Deduction guide for getter/setters that return values and take r-value references.
  template <typename T, typename TGetterStyle, typename TSetterStyle>
  DiscreteWrapper(css::PropertyId, T (TGetterStyle::*getter)() const noexcept,
                  void (TSetterStyle::*setter)(T &&) noexcept) -> DiscreteWrapper<T, T, T &&>;

  // MARK: - Font Property Wrappers

  /// @brief Blends the computed font size, but compares the specified one.
  class FontSizeWrapper final : public WrapperBase
  {
  public:
    FontSizeWrapper() noexcept : WrapperBase(css::PropertyId::FontSize)
    {
    }

    KRYS_NODISCARD bool Equals(const RenderStyle &a, const RenderStyle &b) const noexcept final
    {
      return a.SpecifiedFontSize() == b.SpecifiedFontSize();
    }

    void Interpolate(RenderStyle &destination, const RenderStyle &fromStyle, const RenderStyle &toStyle,
                     const Context &context) const noexcept final
    {
      destination.SetFontSize(Blend(fromStyle.ComputedFontSize(), toStyle.ComputedFontSize(), context));
    }

  private:
    KRYS_NODISCARD static float Blend(float from, float to, const Context &context) noexcept
    {
      if (context.IterationCompositeOperation == IterationCompositeOperation::Accumulate
          && context.CurrentIteration)
      {
        auto iterationIncrement = static_cast<float>(context.CurrentIteration * to);
        from += iterationIncrement;
        to += iterationIncrement;
      }

      if (context.CompositeOperation == CompositeOperation::Replace)
      {
        return static_cast<float>(from + (to - from) * context.Progress);
      }

      return static_cast<float>(from + from + (to - from) * context.Progress);
    }
  };

  // MARK: - Color Property Wrappers

  class ColorWrapper final : public WrapperBase
  {
  private:
    const Colour &(web::style::ComputedStyleProperties::*_getter)() const noexcept;
    void (web::style::ComputedStyleProperties::*_setter)(Colour &&) noexcept;

  public:
    ColorWrapper(css::PropertyId property,
                 const Colour &(web::style::ComputedStyleProperties::*getter)() const noexcept,
                 void (web::style::ComputedStyleProperties::*setter)(Colour &&) noexcept) noexcept
        : WrapperBase(property), _getter(getter), _setter(setter)
    {
    }

    KRYS_NODISCARD bool Equals(const RenderStyle &a, const RenderStyle &b) const noexcept final
    {
      return &a == &b || (a.*_getter)() == (b.*_getter)();
    }

    KRYS_NODISCARD bool
      RequiresInterpolationForAccumulativeIteration(const RenderStyle &,
                                                    const RenderStyle &) const noexcept final
    {
      return true;
    }

    void Interpolate(RenderStyle &destination, const RenderStyle &from, const RenderStyle &to,
                     const Context &context) const noexcept final
    {
      (destination.*_setter)(web::Blend((from.*_getter)(), (to.*_getter)(), context));
    }
  };

  // MARK: - Other Custom Wrappers

  class CounterWrapper final : public WrapperBase
  {
  private:
    List<CounterDirective> CounterDirectiveLists::*_list;

  public:
    CounterWrapper(css::PropertyId property, List<CounterDirective> CounterDirectiveLists::*list) noexcept
        : WrapperBase(property), _list(list)
    {
    }

    KRYS_NODISCARD bool CanInterpolate(const RenderStyle &, const RenderStyle &,
                                       CompositeOperation) const noexcept final
    {
      return false;
    }

    KRYS_NODISCARD bool Equals(const RenderStyle &a, const RenderStyle &b) const noexcept final
    {
      return a.GetCounterDirectives().*_list == b.GetCounterDirectives().*_list;
    }

    void Interpolate(RenderStyle &destination, const RenderStyle &from, const RenderStyle &to,
                     const Context &context) const noexcept final
    {
      krys_debug_assert(context.IsDiscrete);
      krys_debug_assert(!context.Progress || context.Progress == 1);

      auto list = (context.Progress ? to : from).GetCounterDirectives().*_list;
      destination.AccessCounterDirectives().*_list = krys::move(list);
    }
  };

  // MARK: - CoordinatedValueList Wrappers

  /// @brief Interpolates a coordinating list property, such as `background-size`, whose values are in the
  /// items of a list that other properties share. Each property has its own number of values: the rest of
  /// the items are filled with them, repeated.
  /// @see https://drafts.csswg.org/css-values-4/#linked-properties
  template <css::PropertyId propertyId, typename TList, bool isDiscrete = false>
  class CoordinatedValueListPropertyWrapper final : public WrapperBase
  {
  private:
    using ListValue = typename TList::value_type;
    using Accessor = style::CoordinatedValueListPropertyAccessor<propertyId>;
    using ConstAccessor = style::CoordinatedValueListPropertyConstAccessor<propertyId>;
    using Value = typename ConstAccessor::Type;

    using ListGetter = const TList &(web::style::ComputedStyleBase::*)() const noexcept;
    using ListAccessor = TList &(web::style::ComputedStyleBase::*)() noexcept;

    /// @brief Whether the property decides how many of the list's items are used.
    constexpr static bool IsBaseProperty = propertyId == ListValue::BaseProperty.value;

    ListGetter _listGetter;
    ListAccessor _listAccessor;

  public:
    CoordinatedValueListPropertyWrapper(ListGetter getter, ListAccessor accessor) noexcept
        : WrapperBase(propertyId), _listGetter(getter), _listAccessor(accessor)
    {
    }

    KRYS_NODISCARD bool Equals(const RenderStyle &from, const RenderStyle &to) const noexcept final
    {
      if (&from == &to)
      {
        return true;
      }

      return AllOfPairs((from.*_listGetter)(), (to.*_listGetter)(),
                        [](const Value &a, const Value &b)
                        {
                          if constexpr (isDiscrete)
                          {
                            return a == b;
                          }
                          else
                          {
                            return css::EqualsForBlending(a, b);
                          }
                        });
    }

    KRYS_NODISCARD bool CanInterpolate(const RenderStyle &from, const RenderStyle &to,
                                       CompositeOperation) const noexcept final
    {
      if constexpr (isDiscrete)
      {
        return false;
      }
      else
      {
        return AllOfPairs((from.*_listGetter)(), (to.*_listGetter)(),
                          [](const Value &a, const Value &b) { return css::CanBlend(a, b); });
      }
    }

    void Interpolate(RenderStyle &destination, const RenderStyle &from, const RenderStyle &to,
                     const Context &context) const noexcept final
    {
      // The destination may be one of the other styles, so it's only changed once they've been read.
      auto values = InterpolatedValues((from.*_listGetter)(), (to.*_listGetter)(), context);

      auto &list = (destination.*_listAccessor)();
      while (list.ComputedLength() < values.size())
      {
        list.Append(ListValue {});
      }
      for (size_t i = 0; i < list.ComputedLength(); ++i)
      {
        if (i < values.size())
        {
          Accessor {list[i]}.Set(krys::move(values[i]));
        }
        else
        {
          Accessor {list[i]}.Clear();
        }
      }
      list.PrepareForUse();
    }

  private:
    /// @brief How many values the property has; one, the initial value, if it isn't set.
    KRYS_NODISCARD static size_t Length(const TList &list) noexcept
    {
      size_t length = 0;
      while (length < list.ComputedLength() && ConstAccessor {list[length]}.IsSet())
      {
        ++length;
      }
      return std::max<size_t>(length, 1);
    }

    /// @brief Whether @p predicate holds for each pair of values, with the lists repeated until they end
    /// together. Lists of the base property aren't repeated, so ones with different lengths have no pairs.
    template <typename TPredicate>
    KRYS_NODISCARD static bool AllOfPairs(const TList &from, const TList &to,
                                          const TPredicate &predicate) noexcept
    {
      const auto fromLength = Length(from);
      const auto toLength = Length(to);
      if (IsBaseProperty && fromLength != toLength)
      {
        return false;
      }

      return std::ranges::all_of(std::views::iota(size_t {0}, std::lcm(fromLength, toLength)),
                                 [&](size_t i)
                                 {
                                   return predicate(ConstAccessor {from[i % fromLength]}.Get(),
                                                    ConstAccessor {to[i % toLength]}.Get());
                                 });
    }

    KRYS_NODISCARD static List<Value> InterpolatedValues(const TList &from, const TList &to,
                                                         const Context &context) noexcept
    {
      List<Value> values;
      if (isDiscrete || context.IsDiscrete)
      {
        const auto &list = context.Progress < 0.5 ? from : to;
        const auto length = Length(list);
        values.reserve(length);
        for (size_t i = 0; i < length; ++i)
        {
          values.push_back(ConstAccessor {list[i]}.Get());
        }
        return values;
      }

      if constexpr (!isDiscrete)
      {
        // https://drafts.csswg.org/web-animations-1/#repeatable-list
        // Repeatable lists are repeated to the least common multiple of their lengths.
        const auto fromLength = Length(from);
        const auto toLength = Length(to);
        const auto length = std::lcm(fromLength, toLength);
        values.reserve(length);
        for (size_t i = 0; i < length; ++i)
        {
          values.push_back(css::Blend(ConstAccessor {from[i % fromLength]}.Get(),
                                      ConstAccessor {to[i % toLength]}.Get(), context));
        }
      }
      return values;
    }
  };

  template <css::PropertyId propertyId, typename TList>
  using DiscreteCoordinatedValueListPropertyWrapper =
    CoordinatedValueListPropertyWrapper<propertyId, TList, true>;

  // MARK: - Shorthand Wrapper

  class ShorthandWrapper final : public WrapperBase
  {
  private:
    List<WrapperBase *> _longhandWrappers;

  public:
    ShorthandWrapper(css::PropertyId property, List<WrapperBase *> &&longhandWrappers) noexcept
        : WrapperBase(property), _longhandWrappers(krys::move(longhandWrappers))
    {
    }

    KRYS_NODISCARD bool Equals(const RenderStyle &a, const RenderStyle &b) const noexcept final
    {
      if (&a == &b)
      {
        return true;
      }

      return std::ranges::all_of(_longhandWrappers,
                                 [&](WrapperBase *wrapper) { return wrapper->Equals(a, b); });
    }

    void Interpolate(RenderStyle &destination, const RenderStyle &from, const RenderStyle &to,
                     const Context &context) const noexcept final
    {
      for (auto *wrapper : _longhandWrappers)
      {
        wrapper->Interpolate(destination, from, to, context);
      }
    }
  };
}
