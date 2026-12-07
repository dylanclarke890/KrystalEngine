#include "Krystal.Web/Css/Modules/Masking/Specified/MaskLayerKeywords.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::MaskComposite>;
  template class TypedValue<CommaSeparatedList<specified::MaskComposite>>;
  template class TypedValue<specified::MaskMode>;
  template class TypedValue<CommaSeparatedList<specified::MaskMode>>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::MaskComposite>(TokenRange &,
                                                                          PropertyParserState &) noexcept;

  template RefPtr<Value> ConsumeTypedValue<css::specified::MaskMode>(TokenRange &,
                                                                     PropertyParserState &) noexcept;

  template RefPtr<Value> ConsumeTypedValueList<css::specified::MaskComposite>(TokenRange &,
                                                                              PropertyParserState &) noexcept;

  template RefPtr<Value> ConsumeTypedValueList<css::specified::MaskMode>(TokenRange &,
                                                                         PropertyParserState &) noexcept;
}
