#include "Krystal.Web/Css/Modules/CounterStyles/Specified/CounterStyleDescriptors.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css
{
  void Serialiser<specified::AdditiveSymbol>::operator()(StringBuilder &builder,
                                                         const SerialisationContext &context,
                                                         const specified::AdditiveSymbol &value) noexcept
  {
    Serialise(builder, context, value.Weight);
    builder.Append(u8' ');
    builder.Append(value.Symbol->CssText(context));
  }

  template class TypedValue<specified::CounterStyleSystemDescriptor>;
  template class TypedValue<specified::CounterStyleRangeDescriptor>;
  template class TypedValue<specified::AdditiveSymbols>;
}
