#include "Krystal.Web/Css/Masking/Specified/MaskLayerKeywords.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparatedList<specified::MaskComposite>>;
  template struct SpecifiedType<CommaSeparatedList<specified::MaskMode>>;

  template Maybe<css::specified::MaskComposite>
    Parse<css::specified::MaskComposite>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::MaskMode> Parse<css::specified::MaskMode>(TokenRange &,
                                                                           PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::MaskComposite>>
    ParseList<css::specified::MaskComposite>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::MaskMode>>
    ParseList<css::specified::MaskMode>(TokenRange &, PropertyParserState &) noexcept;
}
