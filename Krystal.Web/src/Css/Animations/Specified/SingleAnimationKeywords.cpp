#include "Krystal.Web/Css/Animations/Specified/SingleAnimationKeywords.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparated<SmallList<specified::SingleAnimationComposition, 0>>>;
  template struct SpecifiedType<CommaSeparated<SmallList<specified::SingleAnimationDirection, 0>>>;
  template struct SpecifiedType<CommaSeparated<SmallList<specified::SingleAnimationFillMode, 0>>>;
  template struct SpecifiedType<CommaSeparated<SmallList<specified::SingleAnimationPlayState, 0>>>;
}
