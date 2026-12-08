#include "Krystal.Web/Css/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css::traits
{
  void Serialise<specified::GridLineNames>::operator()(StringBuilder &builder,
                                                       const specified::GridLineNames &value) noexcept
  {
    builder.Append(u8'[');
    css::Serialise(builder, value.Names);
    builder.Append(u8']');
  }
}
