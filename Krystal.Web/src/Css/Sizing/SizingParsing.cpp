#include "Krystal.Web/Css/Sizing/SizingParsing.hpp"
#include "Krystal.Web/Css/Sizing/Specified/AspectRatio.hpp"
#include "Krystal.Web/Css/Sizing/Specified/ContainIntrinsicSize.hpp"
#include "Krystal.Web/Css/Sizing/Specified/MaximumSize.hpp"
#include "Krystal.Web/Css/Sizing/Specified/PreferredSize.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsingOptions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ratio.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::parse_property
{
  Maybe<css::specified::PreferredSize> ConsumePreferredSize(TokenRange &tokens,
                                                            PropertyParserState &state) noexcept
  {
    return Parse<css::specified::PreferredSize>(tokens, state, {.AllowAnchorSize = true});
  }

  Maybe<css::specified::MaximumSize> ConsumeMaximumSize(TokenRange &tokens,
                                                        PropertyParserState &state) noexcept
  {
    return Parse<css::specified::MaximumSize>(tokens, state, {.AllowAnchorSize = true});
  }

  Maybe<css::specified::AspectRatio> ConsumeAspectRatio(TokenRange &tokens,
                                                        PropertyParserState &state) noexcept
  {
    css::specified::AspectRatio aspectRatio;
    while (!tokens.IsAtEnd())
    {
      if (!aspectRatio.Auto && ConsumeIdent<ValueId::Auto>(tokens))
      {
        aspectRatio.Auto = keywords::Auto {};
        continue;
      }
      if (!aspectRatio.Ratio && (aspectRatio.Ratio = ConsumeRatio(tokens, state)))
      {
        continue;
      }
      break;
    }
    if (!aspectRatio.Auto && !aspectRatio.Ratio)
    {
      return null;
    }
    return krys::move(aspectRatio);
  }

  Maybe<css::specified::ContainIntrinsicSize> ConsumeContainIntrinsicSize(TokenRange &tokens,
                                                                          PropertyParserState &state) noexcept
  {
    using css::specified::ContainIntrinsicSize;
    Maybe<keywords::Auto> autoKeyword;
    if (ConsumeIdent<ValueId::Auto>(tokens))
    {
      autoKeyword = keywords::Auto {};
    }
    auto size = Parse<keywords::None, css::specified::Length<NonNegative>>(tokens, state);
    if (!size)
    {
      return null;
    }
    return ContainIntrinsicSize {.Auto = autoKeyword, .Size = krys::move(*size)};
  }
}
