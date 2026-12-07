#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumbers.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::Number<>>;
  template class TypedValue<specified::Number<NonNegative, float>>;
  template class TypedValue<specified::Integer<>>;
  template class TypedValue<specified::Time<>>;
  template class TypedValue<CommaSeparatedList<specified::Time<>>>;
  template class TypedValue<specified::Time<NonNegative>>;
  template class TypedValue<CommaSeparatedList<specified::Time<NonNegative>>>;
  template class TypedValue<specified::CountOrAuto>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::Number<>>(TokenRange &,
                                                                     PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValue<css::specified::Number<NonNegative, float>>(TokenRange &,
                                                                  PropertyParserState &) noexcept;

  template RefPtr<Value> ConsumeTypedValue<css::specified::Integer<>>(TokenRange &,
                                                                      PropertyParserState &) noexcept;

  template RefPtr<Value> ConsumeTypedValue<css::specified::Time<>>(TokenRange &,
                                                                   PropertyParserState &) noexcept;

  template RefPtr<Value> ConsumeTypedValue<css::specified::Time<NonNegative>>(TokenRange &,
                                                                              PropertyParserState &) noexcept;

  template RefPtr<Value> ConsumeTypedValue<css::specified::CountOrAuto>(TokenRange &,
                                                                        PropertyParserState &) noexcept;
  template RefPtr<Value> ConsumeTypedValueList<css::specified::Time<>>(TokenRange &,
                                                                       PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValueList<css::specified::Time<NonNegative>>(TokenRange &, PropertyParserState &) noexcept;
}
