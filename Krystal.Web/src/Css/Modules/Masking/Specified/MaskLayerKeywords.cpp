#include "Krystal.Web/Css/Modules/Masking/Specified/MaskLayerKeywords.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::MaskComposite>;
  template struct SpecifiedType<CommaSeparatedList<specified::MaskComposite>>;
  template struct SpecifiedType<specified::MaskMode>;
  template struct SpecifiedType<CommaSeparatedList<specified::MaskMode>>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::MaskComposite>
    ConsumeSpecified<css::specified::MaskComposite>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::MaskMode>
    ConsumeSpecified<css::specified::MaskMode>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::MaskComposite>>
    ConsumeSpecifiedList<css::specified::MaskComposite>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::MaskMode>>
    ConsumeSpecifiedList<css::specified::MaskMode>(TokenRange &, PropertyParserState &) noexcept;
}
