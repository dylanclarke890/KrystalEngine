#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Generic/SharedFixedList.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web::css::specified
{
  struct Quotes;
}

namespace krys::web::css::computed
{
  /// @see https://www.w3.org/TR/css-content-3/#propdef-quotes
  struct Quotes
  {
    using Data = SpaceSeparated<SharedFixedList<CSSOMString>>;

  private:
    Variant<keywords::Auto, keywords::None, Data> _value;

  public:
    Quotes(keywords::Auto keyword) noexcept : _value {keyword}
    {
    }

    Quotes(keywords::None keyword) noexcept : _value {keyword}
    {
    }

    Quotes(Data &&data) noexcept : _value {krys::move(data)}
    {
    }

    KRYS_NODISCARD bool IsAuto() const noexcept
    {
      return krys::HoldsAlternative<keywords::Auto>(_value);
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return krys::HoldsAlternative<keywords::None>(_value);
    }

    KRYS_NODISCARD bool IsQuotes() const noexcept
    {
      return krys::HoldsAlternative<Data>(_value);
    }

    KRYS_NODISCARD const CSSOMString &OpenQuote(unsigned index) const noexcept;

    KRYS_NODISCARD const CSSOMString &CloseQuote(unsigned index) const noexcept;

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(_value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const Quotes &) const noexcept = default;
  };

  KRYS_NODISCARD inline Quotes InitialQuotes() noexcept
  {
    return keywords::Auto {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::Quotes>
  {
    KRYS_NODISCARD computed::Quotes operator()(const specified::Quotes &) noexcept;
  };

  template <>
  struct Shape<computed::Quotes> : VariantShape
  {
  };
}
