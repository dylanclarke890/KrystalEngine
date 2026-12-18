#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Text/Computed/HyphenateLimitEdge.hpp"
#include "Krystal.Web/CSS/Text/Specified/HyphenateLimitChars.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-text-4/#propdef-hyphenate-limit-chars
  struct HyphenateLimitChars
  {
    /// @brief The minimum length of a word that can be hyphenated.
    HyphenateLimitEdge Word {keywords::Auto {}};
    /// @brief The minimum number of characters before the hyphen.
    HyphenateLimitEdge Before {keywords::Auto {}};
    /// @brief The minimum number of characters after the hyphen.
    HyphenateLimitEdge After {keywords::Auto {}};

    constexpr HyphenateLimitChars(keywords::Auto) noexcept
    {
    }

    constexpr HyphenateLimitChars(HyphenateLimitEdge word, HyphenateLimitEdge before,
                                  HyphenateLimitEdge after) noexcept
        : Word {word}, Before {before}, After {after}
    {
    }

    /// @brief Calls the visitor with the shortest form: a missing third value is the same as the second, and
    /// a missing second value is `auto`.
    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (After == Before)
      {
        if (Before.IsAuto())
        {
          return visitor(Word);
        }
        return visitor(css::CreateSpaceSeparated(Word, Before));
      }
      return visitor(css::CreateSpaceSeparated(Word, Before, After));
    }

    KRYS_NODISCARD constexpr bool operator==(const HyphenateLimitChars &) const noexcept = default;
  };

  KRYS_NODISCARD constexpr HyphenateLimitChars InitialHyphenateLimitChars() noexcept
  {
    return keywords::Auto {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::HyphenateLimitChars>
  {
    KRYS_NODISCARD computed::HyphenateLimitChars operator()(const specified::HyphenateLimitChars &,
                                                            const ComputationContext &) noexcept;
  };

  template <>
  struct Shape<computed::HyphenateLimitChars> : VariantShape
  {
  };
}
