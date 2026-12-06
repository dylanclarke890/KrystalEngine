#include "Krystal.Web/Css/Modules/Sizing/SizingParsing.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/AspectRatio.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ratio.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeAspectRatio(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    css::specified::AspectRatio aspectRatio;
    while (!tokens.IsAtEnd())
    {
      if (!aspectRatio.Auto && ConsumeIdentRaw<ValueId::Auto>(tokens))
      {
        aspectRatio.Auto = keywords::Auto {};
        continue;
      }
      if (!aspectRatio.Ratio && (aspectRatio.Ratio = ConsumeUnresolvedRatio(tokens, state)))
      {
        continue;
      }
      break;
    }
    if (!aspectRatio.Auto && !aspectRatio.Ratio)
    {
      return nullptr;
    }
    return TypedValue<css::specified::AspectRatio>::Create(krys::move(aspectRatio));
  }
}
