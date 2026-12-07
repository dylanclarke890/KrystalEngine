#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImage.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css
{
  void Serialiser<specified::BorderImage>::operator()(StringBuilder &builder,
                                                      const specified::BorderImage &value) noexcept
  {
    auto separator = [&, first = true]() mutable
    {
      if (!first)
      {
        builder.Append(u8' ');
      }
      first = false;
    };

    if (value.Source)
    {
      separator();
      Serialise(builder, *value.Source);
    }
    if (value.Slice)
    {
      separator();
      Serialise(builder, *value.Slice);
      if (value.Width || value.Outset)
      {
        builder.Append(u8" /");
        if (value.Width)
        {
          builder.Append(u8' ');
          Serialise(builder, *value.Width);
        }
        if (value.Outset)
        {
          builder.Append(u8" / ");
          Serialise(builder, *value.Outset);
        }
      }
    }
    if (value.Repeat)
    {
      separator();
      Serialise(builder, *value.Repeat);
    }
  }
}
