#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css::specified
{
  Image ImageAtUrl(net::Url url, CSSOMStringAtom initiatorType) noexcept
  {
    CSSOMString text {url.String()};
    return Image {
      ImageUrl {.Location = Url {.Specified = krys::move(text), .Resolved = krys::move(url), .Modifiers = {}},
                .InitiatorType = krys::move(initiatorType)}};
  }

  bool IsImage(const css::Value &value) noexcept
  {
    return Is<TypedValue<Image>>(value);
  }
}

namespace krys::web::css
{
  void Serialiser<specified::ImageUrl>::operator()(StringBuilder &builder,
                                                   const SerialisationContext &context,
                                                   const specified::ImageUrl &value) noexcept
  {
    if (!value.IsInvalid())
    {
      Serialise(builder, context, value.Location);
    }
  }

  template class TypedValue<specified::Image>;
}
