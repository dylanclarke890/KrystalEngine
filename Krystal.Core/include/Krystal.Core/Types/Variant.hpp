/*
 * Copyright (C) 2008-2024 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
 * Copyright (C) 2013 Patrick Gansterer <paroga@paroga.com>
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include <tuple>
#include <utility>
#include <variant>

namespace krys
{
  template <typename... Types>
  using Variant = std::variant<Types...>;

  template <typename... Types>
  using VariantOrSingle =
    conditional_t<(sizeof...(Types) == 1), std::tuple_element_t<0, Tuple<Types...>>, Variant<Types...>>;

  namespace detail_variant
  {
    template <typename... Ts>
    Variant<Ts...> VariantBaseOf(const Variant<Ts...> &);
  }

  /// @brief Whether @p T is a `Variant`, or a class derived from one (a strong type that is one of several
  /// alternatives).
  template <typename T>
  concept VariantOrDerived = requires(const T &value) { detail_variant::VariantBaseOf(value); };

  /// @brief The `Variant` that @p T is, or derives from.
  template <VariantOrDerived T>
  using VariantBase = decltype(detail_variant::VariantBaseOf(std::declval<const T &>()));

  /// @brief Whether @p T is a class derived from a `Variant`, which the variant helpers handle as that
  /// `Variant`.
  template <typename T>
  concept DerivedFromVariant = VariantOrDerived<T> && !SameType<T, VariantBase<T>>;

  // `HoldsAlternative<T/I>` are namespaced versions of `std::holds_alternative<T/I>` that work with any
  // "variant-like".

  // Default implementation expects "variant-like" to have "HoldsAlternative" member functions.
  template <typename V>
  struct HoldsAlternativeDispatcher
  {
    template <typename T>
    KRYS_NODISCARD constexpr static bool HoldsAlternative(const V &v) noexcept
    {
      return v.template HoldsAlternative<T>();
    }

    template <size_t I>
    KRYS_NODISCARD constexpr static bool HoldsAlternative(const V &v) noexcept
    {
      return v.template HoldsAlternative<I>();
    }
  };

  // Specialization for `Variant`.
  template <typename... Ts>
  struct HoldsAlternativeDispatcher<Variant<Ts...>>
  {
    template <typename T>
    KRYS_NODISCARD constexpr static bool HoldsAlternative(const Variant<Ts...> &v) noexcept
    {
      return std::holds_alternative<T>(v);
    }

    template <size_t I>
    KRYS_NODISCARD constexpr static bool HoldsAlternative(const Variant<Ts...> &v) noexcept
    {
      return std::holds_alternative<I>(v);
    }
  };

  template <DerivedFromVariant V>
  struct HoldsAlternativeDispatcher<V> : HoldsAlternativeDispatcher<VariantBase<V>>
  {
  };

  template <typename T, typename V>
  KRYS_NODISCARD constexpr bool HoldsAlternative(const V &v) noexcept
  {
    return HoldsAlternativeDispatcher<V>::template HoldsAlternative<T>(v);
  }

  template <size_t I, typename V>
  KRYS_NODISCARD constexpr bool HoldsAlternative(const V &v) noexcept
  {
    return HoldsAlternativeDispatcher<V>::template HoldsAlternative<I>(v);
  }

  /// @brief The index of `T` in the variant `V`. `T` must appear exactly once.
  template <typename T, typename V>
  struct AlternativeIndex;

  template <typename T, typename... Ts>
  struct AlternativeIndex<T, Variant<Ts...>>
  {
  private:
    constexpr static size_t Find() noexcept
    {
      constexpr bool matches[] = {SameType<T, Ts>...};
      size_t index = sizeof...(Ts);
      size_t count = 0;
      for (size_t i = 0; i < sizeof...(Ts); ++i)
      {
        if (matches[i])
        {
          index = i;
          ++count;
        }
      }
      return count == 1 ? index : sizeof...(Ts);
    }

  public:
    constexpr static size_t Value = Find();
    static_assert(Value < sizeof...(Ts), "T must appear exactly once in the variant.");
  };

  template <typename T, DerivedFromVariant V>
  struct AlternativeIndex<T, V> : AlternativeIndex<T, VariantBase<V>>
  {
  };

  template <typename T, typename V>
  constexpr size_t AlternativeIndexV = AlternativeIndex<T, V>::Value;

  namespace detail_variant
  {
    template <typename V, size_t I, typename F>
    constexpr decltype(auto) TypeForIndexImpl(size_t index, F &f)
    {
      if constexpr (I + 1 == std::variant_size_v<V>)
      {
        return f.template operator()<std::variant_alternative_t<I, V>>();
      }
      else
      {
        if (index == I)
        {
          return f.template operator()<std::variant_alternative_t<I, V>>();
        }

        return TypeForIndexImpl<V, I + 1>(index, f);
      }
    }
  }

  /// @brief Calls a zero argument functor with a template argument corresponding to the index's alternative.
  ///
  /// e.g.
  ///   using V = Variant<int, float>;
  ///   TypeForIndex<V>(1, []<typename T>() { /* T is float */ });
  template <typename V, typename F>
  constexpr decltype(auto) TypeForIndex(size_t index, F f)
  {
    using Plain = remove_cvref_t<V>;
    if constexpr (DerivedFromVariant<Plain>)
    {
      return detail_variant::TypeForIndexImpl<VariantBase<Plain>, 0>(index, f);
    }
    else
    {
      return detail_variant::TypeForIndexImpl<Plain, 0>(index, f);
    }
  }

  // `VariantBestMatch` picks the type `T` from `Ts...` in `Variant<Ts...>` that will be used when the
  // `Variant<Ts...>` is constructed from type `Arg`. Implementation based off of libc++.
  namespace detail_variant
  {
    struct NoNarrowingCheck
    {
      template <typename D, typename S>
      using Apply = std::type_identity_t<D>;
    };

    struct NarrowingCheck
    {
      template <typename D>
      static auto Test(D (&&)[1]) -> std::type_identity_t<D>;

      template <typename D, typename S>
      using Apply = decltype(Test<D>({std::declval<S>()}));
    };

    template <typename D, typename S>
    using CheckForNarrowing =
      typename conditional_t<Number<D>, NarrowingCheck, NoNarrowingCheck>::template Apply<D, S>;

    template <typename T, size_t I>
    struct Overload
    {
      template <typename U>
      auto operator()(T, U &&) const -> CheckForNarrowing<T, U>;
    };

    template <typename... Bases>
    struct AllOverloads : Bases...
    {
      void operator()() const;

      using Bases::operator()...;
    };

    template <typename Seq>
    struct MakeOverloadsImpl;

    template <size_t... I>
    struct MakeOverloadsImpl<std::index_sequence<I...>>
    {
      template <typename... Ts>
      using Apply = AllOverloads<Overload<Ts, I>...>;
    };

    template <typename... Ts>
    using MakeOverloads =
      typename MakeOverloadsImpl<std::make_index_sequence<sizeof...(Ts)>>::template Apply<Ts...>;

    template <typename T, typename... Ts>
    using BestMatchImpl = invoke_result_t<MakeOverloads<Ts...>, T, T>;
  }

  template <typename V, typename Arg>
  struct VariantBestMatch;

  template <typename Arg, typename... Ts>
  struct VariantBestMatch<Variant<Ts...>, Arg>
  {
    using type = detail_variant::BestMatchImpl<Arg, Ts...>;
  };

  template <DerivedFromVariant V, typename Arg>
  struct VariantBestMatch<V, Arg> : VariantBestMatch<VariantBase<V>, Arg>
  {
  };

  template <typename T>
  constexpr bool IsInPlaceType = false;

  template <typename T>
  constexpr bool IsInPlaceType<std::in_place_type_t<T>> = true;

  template <typename T>
  constexpr bool IsInPlaceIndex = false;

  template <size_t I>
  constexpr bool IsInPlaceIndex<std::in_place_index_t<I>> = true;

  /// @brief Utility macro for wrapping a variant in a struct
#define KRYS_FORWARD_VARIANT_FUNCTIONS(Self, name)                                                           \
  KRYS_NODISCARD size_t index() const noexcept                                                               \
  {                                                                                                          \
    return name.index();                                                                                     \
  }                                                                                                          \
                                                                                                             \
  template <typename... F>                                                                                   \
  KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept                                            \
  {                                                                                                          \
    return krys::SwitchOn(name, std::forward<F>(f)...);                                                      \
  }                                                                                                          \
                                                                                                             \
  template <typename... F>                                                                                   \
  KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) noexcept                                                  \
  {                                                                                                          \
    return krys::SwitchOn(name, std::forward<F>(f)...);                                                      \
  }                                                                                                          \
                                                                                                             \
  template <typename T>                                                                                      \
  KRYS_NODISCARD bool HoldsAlternative() const noexcept                                                      \
  {                                                                                                          \
    return krys::HoldsAlternative<T>(name);                                                                  \
  }                                                                                                          \
                                                                                                             \
  template <typename T>                                                                                      \
  KRYS_NODISCARD friend T &get(Self &self) noexcept                                                          \
  {                                                                                                          \
    return std::get<T>(self.name);                                                                           \
  }                                                                                                          \
  template <typename T>                                                                                      \
  KRYS_NODISCARD friend T &&get(Self &&self) noexcept                                                        \
  {                                                                                                          \
    return std::get<T>(krys::move(self.name));                                                               \
  }                                                                                                          \
                                                                                                             \
  template <typename T>                                                                                      \
  KRYS_NODISCARD friend const T &get(const Self &self) noexcept                                              \
  {                                                                                                          \
    return std::get<T>(self.name);                                                                           \
  }                                                                                                          \
                                                                                                             \
  template <typename T>                                                                                      \
  KRYS_NODISCARD friend add_ptr_t<T> get_if(Self *self) noexcept                                             \
  {                                                                                                          \
    return std::get_if<T>(&self->name);                                                                      \
  }                                                                                                          \
                                                                                                             \
  template <typename T>                                                                                      \
  KRYS_NODISCARD friend add_ptr_t<const T> get_if(const Self *self) noexcept                                 \
  {                                                                                                          \
    return std::get_if<T>(&self->name);                                                                      \
  }
}
