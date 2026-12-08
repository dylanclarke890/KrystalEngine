#include "Krystal.Web/Css/Contain/Specified/ContainerNames.hpp"
#include "Krystal.Web/Css/Contain/ContainParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::ContainerNames>
    Parse<specified::ContainerNames>::operator()(TokenRange &tokens, PropertyParserState &,
                                                 const NumberParsingOptions &) noexcept
  {
    using specified::ContainerNames;

    if (parse_property::ConsumeIdent<ValueId::None>(tokens))
    {
      return ContainerNames {keywords::None {}};
    }

    SpaceSeparated<SmallList<CustomIdentifier, 0>> names;
    while (auto name = parse_property::ConsumeSingleContainerName(tokens))
    {
      names->push_back(krys::move(*name));
    }
    if (names.empty())
    {
      return null;
    }
    return ContainerNames {krys::move(names)};
  }
}
