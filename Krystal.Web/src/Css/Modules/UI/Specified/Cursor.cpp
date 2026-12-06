#include "Krystal.Web/Css/Modules/UI/Specified/Cursor.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css
{
  void Serialiser<specified::Cursor>::operator()(StringBuilder &builder, const SerialisationContext &context,
                                                 const specified::Cursor &value) noexcept
  {
    for (const auto &image : value.Images)
    {
      Serialise(builder, context, image);
      builder.Append(u8", ");
    }
    Serialise(builder, context, value.Predefined);
  }

  template class TypedValue<specified::Cursor>;
}
