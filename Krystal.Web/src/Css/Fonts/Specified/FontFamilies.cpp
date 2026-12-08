#include "Krystal.Web/Css/Fonts/Specified/FontFamilies.hpp"
#include "Krystal.Web/Css/CSSOM/Markup.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  void
    traits::Serialise<specified::FontFamilyName>::operator()(StringBuilder &builder,
                                                             const specified::FontFamilyName &value) noexcept
  {
    builder.Append(SerialiseFontFamily(value.Value.ToString()));
  }

  template struct SpecifiedType<specified::FontFamilies>;
}
