#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/Keyword.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Concepts.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web::css
{
  /// @brief A custom identifier that isn't one of the keywords @p TKeywords: a grammar's "<custom-ident>,
  /// excluding" the keywords it gives a meaning of their own.
  /// @see https://drafts.csswg.org/css-values-4/#custom-idents
  template <specified::PrimitiveKeyword... TKeywords>
  struct CustomIdentifierExcluding : CustomIdentifier
  {
    KRYS_NODISCARD bool operator==(const CustomIdentifierExcluding &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <specified::PrimitiveKeyword... TKeywords>
  struct Parse<CustomIdentifierExcluding<TKeywords...>>
  {
    KRYS_NODISCARD Maybe<CustomIdentifierExcluding<TKeywords...>>
      operator()(TokenRange &tokens, PropertyParserState &state, const NumberParsingOptions &options) noexcept
    {
      const auto keyword = tokens.Peek().KeywordId();
      if (((keyword == TKeywords::Value) || ...))
      {
        return null;
      }
      auto identifier = css::Parse<CustomIdentifier>(tokens, state, options);
      return identifier ? Maybe<CustomIdentifierExcluding<TKeywords...>> {{krys::move(*identifier)}} : null;
    }
  };

  template <specified::PrimitiveKeyword... TKeywords>
  struct Serialise<CustomIdentifierExcluding<TKeywords...>> : Serialise<CustomIdentifier>
  {
  };

  template <specified::PrimitiveKeyword... TKeywords>
  struct CollectDependencies<CustomIdentifierExcluding<TKeywords...>> : CollectDependencies<CustomIdentifier>
  {
  };
}

namespace krys
{
  /// @brief As a custom identifier's.
  template <web::css::specified::PrimitiveKeyword... TKeywords>
  struct MarkableTraits<web::css::CustomIdentifierExcluding<TKeywords...>>
  {
    KRYS_NODISCARD static bool
      IsEmptyValue(const web::css::CustomIdentifierExcluding<TKeywords...> &identifier) noexcept
    {
      return identifier.Value == null;
    }

    KRYS_NODISCARD static web::css::CustomIdentifierExcluding<TKeywords...> EmptyValue() noexcept
    {
      return {{null}};
    }
  };
}
