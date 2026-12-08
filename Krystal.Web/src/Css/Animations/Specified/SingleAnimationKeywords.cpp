#include "Krystal.Web/Css/Animations/Specified/SingleAnimationKeywords.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationComposition>>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationDirection>>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationFillMode>>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationPlayState>>;
}
