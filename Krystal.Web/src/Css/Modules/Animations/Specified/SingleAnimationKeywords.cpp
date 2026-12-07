#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationKeywords.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::SingleAnimationComposition>;
  template class TypedValue<CommaSeparatedList<specified::SingleAnimationComposition>>;
  template class TypedValue<specified::SingleAnimationDirection>;
  template class TypedValue<CommaSeparatedList<specified::SingleAnimationDirection>>;
  template class TypedValue<specified::SingleAnimationFillMode>;
  template class TypedValue<CommaSeparatedList<specified::SingleAnimationFillMode>>;
  template class TypedValue<specified::SingleAnimationPlayState>;
  template class TypedValue<CommaSeparatedList<specified::SingleAnimationPlayState>>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value>
    ConsumeTypedValue<css::specified::SingleAnimationComposition>(TokenRange &,
                                                                  PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValue<css::specified::SingleAnimationDirection>(TokenRange &, PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValue<css::specified::SingleAnimationFillMode>(TokenRange &, PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValue<css::specified::SingleAnimationPlayState>(TokenRange &, PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValueList<css::specified::SingleAnimationComposition>(TokenRange &,
                                                                      PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValueList<css::specified::SingleAnimationDirection>(TokenRange &,
                                                                    PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValueList<css::specified::SingleAnimationFillMode>(TokenRange &,
                                                                   PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValueList<css::specified::SingleAnimationPlayState>(TokenRange &,
                                                                    PropertyParserState &) noexcept;
}
