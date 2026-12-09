#include "Krystal.Web/Css/Contain/Specified/ContainerName.hpp"
#include "Krystal.Web/Css/Contain/ContainParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::ContainerName>
    Parse<specified::ContainerName>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                const NumberParsingOptions &) noexcept
  {
    using specified::ContainerName;

    if (parse_property::ConsumeIdent<ValueId::None>(tokens))
    {
      return ContainerName {keywords::None {}};
    }

    SpaceSeparated<SmallList<CustomIdentifier, 0>> names;
    while (auto name = parse_property::ConsumeSingleContainerName(tokens, state))
    {
      names->push_back(krys::move(*name));
    }
    if (names.empty())
    {
      return null;
    }
    return ContainerName {krys::move(names)};
  }
}
