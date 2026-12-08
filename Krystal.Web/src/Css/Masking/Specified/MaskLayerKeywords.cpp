#include "Krystal.Web/Css/Masking/Specified/MaskLayerKeywords.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparatedList<specified::MaskComposite>>;
  template struct SpecifiedType<CommaSeparatedList<specified::MaskMode>>;
}
