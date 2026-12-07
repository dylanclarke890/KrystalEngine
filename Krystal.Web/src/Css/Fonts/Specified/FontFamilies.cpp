#include "Krystal.Web/Css/Fonts/Specified/FontFamilies.hpp"
#include "Krystal.Web/Css/CSSOM/Markup.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  void Serialiser<specified::FontFamilyName>::operator()(StringBuilder &builder,
                                                         const specified::FontFamilyName &value) noexcept
  {
    builder.Append(SerialiseFontFamily(value.Value.ToString()));
  }

  template struct SpecifiedType<specified::FontFamilies>;
}
