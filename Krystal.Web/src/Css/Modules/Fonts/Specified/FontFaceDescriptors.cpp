#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFaceDescriptors.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"

namespace krys::web::css
{
  template class TypedValue<specified::FontFamilyName>;
  template class TypedValue<specified::FontDisplay>;
  template class TypedValue<specified::FontFaceWeight>;
  template class TypedValue<specified::FontFaceWidth>;
  template class TypedValue<specified::FontFaceStyle>;
  template class TypedValue<specified::FontSizeAdjustPercentage>;
  template class TypedValue<specified::FontPaletteFamilies>;
  template class TypedValue<specified::BasePalette>;
}

namespace krys::web::css::parse_property
{
  template RefPtr<Value> ConsumeTypedValue<css::specified::FontDisplay>(TokenRange &,
                                                                        PropertyParserState &) noexcept;

  template RefPtr<Value>
    ConsumeTypedValue<css::specified::FontSizeAdjustPercentage>(TokenRange &, PropertyParserState &) noexcept;

  template RefPtr<Value> ConsumeTypedValue<css::specified::BasePalette>(TokenRange &,
                                                                        PropertyParserState &) noexcept;
}
