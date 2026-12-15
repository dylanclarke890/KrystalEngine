#include "Krystal.Web/CSS/Borders/Specified/Internals/BorderImage.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"

namespace krys::web::css::traits
{
  void Serialise<specified::BorderImage>::operator()(StringBuilder &builder,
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
      css::Serialise(builder, *value.Source);
    }
    if (value.Slice)
    {
      separator();
      css::Serialise(builder, *value.Slice);
      if (value.Width || value.Outset)
      {
        builder.Append(u8" /");
        if (value.Width)
        {
          builder.Append(u8' ');
          css::Serialise(builder, *value.Width);
        }
        if (value.Outset)
        {
          builder.Append(u8" / ");
          css::Serialise(builder, *value.Outset);
        }
      }
    }
    if (value.Repeat)
    {
      separator();
      css::Serialise(builder, *value.Repeat);
    }
  }
}
