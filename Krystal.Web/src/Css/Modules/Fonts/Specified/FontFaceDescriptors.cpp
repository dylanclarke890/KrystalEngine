#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFaceDescriptors.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::FontDisplay>
    ConsumeSpecified<css::specified::FontDisplay>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::FontSizeAdjustPercentage>
    ConsumeSpecified<css::specified::FontSizeAdjustPercentage>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::BasePalette>
    ConsumeSpecified<css::specified::BasePalette>(TokenRange &, PropertyParserState &) noexcept;
}
