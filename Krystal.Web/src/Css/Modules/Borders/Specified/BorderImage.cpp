#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImage.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css
{
  void Serialiser<specified::BorderImage>::operator()(StringBuilder &builder,
                                                      const SerialisationContext &context,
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
      Serialise(builder, context, *value.Source);
    }
    if (value.Slice)
    {
      separator();
      Serialise(builder, context, *value.Slice);
      if (value.Width || value.Outset)
      {
        builder.Append(u8" /");
        if (value.Width)
        {
          builder.Append(u8' ');
          Serialise(builder, context, *value.Width);
        }
        if (value.Outset)
        {
          builder.Append(u8" / ");
          Serialise(builder, context, *value.Outset);
        }
      }
    }
    if (value.Repeat)
    {
      separator();
      Serialise(builder, context, *value.Repeat);
    }
  }

  template class TypedValue<specified::BorderImage>;
}
