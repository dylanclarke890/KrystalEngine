#include "Krystal.Web/Css/Fonts/Specified/FontFaceDescriptors.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template Maybe<css::specified::FontDisplay>
    Parse<css::specified::FontDisplay>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::FontSizeAdjustPercentage>
    Parse<css::specified::FontSizeAdjustPercentage>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::BasePalette>
    Parse<css::specified::BasePalette>(TokenRange &, PropertyParserState &) noexcept;
}
