#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationTiming.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::SingleAnimationDuration>;
  template class TypedValue<CommaSeparatedList<specified::SingleAnimationDuration>>;
  template class TypedValue<specified::SingleAnimationIterationCount>;
  template class TypedValue<CommaSeparatedList<specified::SingleAnimationIterationCount>>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value>
    ConsumeTypedValue<css::specified::SingleAnimationDuration>(TokenRange &, PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValue<css::specified::SingleAnimationIterationCount>(TokenRange &,
                                                                     PropertyParserState &) noexcept;
  template RefPtr<Value>
    ConsumeTypedValueList<css::specified::SingleAnimationDuration>(TokenRange &,
                                                                   PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValueList<css::specified::SingleAnimationIterationCount>(TokenRange &,
                                                                         PropertyParserState &) noexcept;
}
