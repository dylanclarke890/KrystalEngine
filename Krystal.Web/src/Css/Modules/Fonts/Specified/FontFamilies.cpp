#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFamilies.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Markup.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  void Serialiser<specified::FontFamilyName>::operator()(StringBuilder &builder, const SerialisationContext &,
                                                         const specified::FontFamilyName &value) noexcept
  {
    builder.Append(SerialiseFontFamily(value.Value.ToString()));
  }

  template struct SpecifiedType<specified::FontFamilies>;
}
