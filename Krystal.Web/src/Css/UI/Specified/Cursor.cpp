#include "Krystal.Web/Css/UI/Specified/Cursor.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css
{
  void Serialiser<specified::Cursor>::operator()(StringBuilder &builder,
                                                 const specified::Cursor &value) noexcept
  {
    for (const auto &image : value.Images)
    {
      Serialise(builder, image);
      builder.Append(u8", ");
    }
    Serialise(builder, value.Predefined);
  }

  template struct SpecifiedType<specified::Cursor>;
}
