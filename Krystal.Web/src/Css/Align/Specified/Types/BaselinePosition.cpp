#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::BaselinePosition>
    Parse<specified::BaselinePosition>::operator()(TokenRange &tokens, PropertyParserState &,
                                                   const NumberParsingOptions &) noexcept
  {
    auto copy = tokens;
    specified::BaselinePosition position;
    if (parse_property::ConsumeIdent<KeywordId::First>(copy))
    {
      position.Preference = keywords::First {};
    }
    else if (parse_property::ConsumeIdent<KeywordId::Last>(copy))
    {
      position.Preference = keywords::Last {};
    }
    if (!parse_property::ConsumeIdent<KeywordId::Baseline>(copy))
    {
      return null;
    }
    tokens = copy;
    return position;
  }

  void Serialise<specified::BaselinePosition>::operator()(StringBuilder &builder,
                                                          const specified::BaselinePosition &value) noexcept
  {
    // `first baseline` serialises as `baseline`, its shortest form.
    if (value.Preference && HoldsAlternative<keywords::Last>(*value.Preference))
    {
      builder.Append(u8"last ");
    }
    builder.Append(u8"baseline");
  }
}
