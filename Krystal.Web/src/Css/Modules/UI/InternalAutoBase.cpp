#include "Krystal.Web/Css/Modules/UI/InternalAutoBase.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"

namespace krys::web::css
{
  CSSOMString InternalAutoBase::CssText(const SerialisationContext &context) const noexcept
  {
    StringBuilder builder;
    builder.Append(u8"-internal-auto-base(", _auto.CssText(context), u8", ", _base.CssText(context), u8')');
    return krys::move(builder).ToString();
  }
}
