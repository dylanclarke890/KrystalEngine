#include "Krystal.Web/Css/Modules/CounterStyles/Specified/CounterStyleDescriptors.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::CounterStyleSystemDescriptor>;
  template class TypedValue<specified::CounterStyleRangeDescriptor>;
  template class TypedValue<specified::AdditiveSymbols>;
  template class TypedValue<specified::CounterStyleSymbol>;
  template class TypedValue<specified::CounterStyleSymbols>;
  template class TypedValue<specified::CounterStyleNegative>;
  template class TypedValue<specified::CounterStylePad>;
  template class TypedValue<specified::CounterStyleFallback>;
  template class TypedValue<specified::CounterStyleSpeakAs>;
}
