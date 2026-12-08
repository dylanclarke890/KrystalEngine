#include "Krystal.Web/Css/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  void traits::Serialise<specified::GridLineNames>::operator()(StringBuilder &builder,
                                                               const specified::GridLineNames &value) noexcept
  {
    builder.Append(u8'[');
    css::Serialise(builder, value.Names);
    builder.Append(u8']');
  }

  template struct SpecifiedType<specified::GridTemplateList>;
}
