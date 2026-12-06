#include "Krystal.Web/Css/Modules/Content/Specified/ContentWithAltText.hpp"

namespace krys::web::css
{
  void
    Serialiser<specified::ContentWithAltText>::operator()(StringBuilder &builder,
                                                          const SerialisationContext &context,
                                                          const specified::ContentWithAltText &value) noexcept
  {
    builder.Append(value.Content->CssText(context));
    builder.Append(u8" / ");
    builder.Append(value.AltText->CssText(context));
  }

  template class TypedValue<specified::ContentWithAltText>;
}
