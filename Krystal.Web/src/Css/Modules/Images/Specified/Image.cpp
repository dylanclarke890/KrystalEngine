#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css::specified
{
  Image ImageAtUrl(net::Url url, CSSOMStringAtom initiatorType) noexcept
  {
    CSSOMString text {url.String()};
    return Image {
      ImageUrl {.Location = Url {.Specified = krys::move(text), .Resolved = krys::move(url), .Modifiers = {}},
                .InitiatorType = krys::move(initiatorType)}};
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

  template struct SpecifiedType<specified::Image>;
}
