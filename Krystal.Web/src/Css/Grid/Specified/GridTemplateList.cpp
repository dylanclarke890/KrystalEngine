#include "Krystal.Web/Css/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  void Serialiser<specified::GridLineNames>::operator()(StringBuilder &builder,
                                                        const specified::GridLineNames &value) noexcept
  {
    builder.Append(u8'[');
    Serialise(builder, value.Names);
    builder.Append(u8']');
  }

  template struct SpecifiedType<specified::GridTemplateList>;
}
