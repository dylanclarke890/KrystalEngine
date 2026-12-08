#include "Krystal.Web/Css/Masking/Specified/MaskLayerKeywords.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparated<SmallList<specified::MaskComposite, 0>>>;
  template struct SpecifiedType<CommaSeparated<SmallList<specified::MaskMode, 0>>>;
}
