#include "Krystal.Web/Css/Modules/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  void Serialiser<specified::GridLineNames>::operator()(StringBuilder &builder,
                                                        const SerialisationContext &context,
                                                        const specified::GridLineNames &value) noexcept
  {
    builder.Append(u8'[');
    Serialise(builder, context, value.Names);
    builder.Append(u8']');
  }

  template class TypedValue<specified::GridTemplateList>;
}
