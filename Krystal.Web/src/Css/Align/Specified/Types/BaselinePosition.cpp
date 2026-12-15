#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"

namespace krys::web::css::traits
{
  void Serialise<specified::BaselinePosition>::operator()(StringBuilder &builder,
                                                          const specified::BaselinePosition &value) noexcept
  {
    // `first baseline` serialises as `baseline`, its shortest form.
    if (value.Preference() && HoldsAlternative<keywords::Last>(*value.Preference()))
    {
      builder.Append(u8"last ");
    }
    builder.Append(u8"baseline");
  }
}
