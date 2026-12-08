#include "Krystal.Web/Css/UI/Specified/Cursor.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css::traits
{
  void Serialise<specified::Cursor>::operator()(StringBuilder &builder,
                                                const specified::Cursor &value) noexcept
  {
    for (const auto &image : value.Images)
    {
      css::Serialise(builder, image);
      builder.Append(u8", ");
    }
    css::Serialise(builder, value.Predefined);
  }
}

namespace krys::web::css
{
  template struct SpecifiedType<specified::Cursor>;
}
