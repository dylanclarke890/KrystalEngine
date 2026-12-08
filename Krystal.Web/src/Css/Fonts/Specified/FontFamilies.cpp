#include "Krystal.Web/Css/Fonts/Specified/FontFamilies.hpp"
#include "Krystal.Web/Css/CSSOM/Markup.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css::traits
{
  void Serialise<specified::FontFamilyName>::operator()(StringBuilder &builder,
                                                        const specified::FontFamilyName &value) noexcept
  {
    builder.Append(SerialiseFontFamily(value.Value.ToString()));
  }
}

namespace krys::web::css
{
  template struct SpecifiedType<specified::FontFamilies>;
}
