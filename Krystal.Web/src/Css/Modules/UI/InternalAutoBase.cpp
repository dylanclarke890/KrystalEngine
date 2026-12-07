#include "Krystal.Web/Css/Modules/UI/InternalAutoBase.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"

namespace krys::web::css
{
  CSSOMString InternalAutoBase::CssText() const noexcept
  {
    StringBuilder builder;
    builder.Append(u8"-internal-auto-base(", _auto.CssText(), u8", ", _base.CssText(), u8')');
    return krys::move(builder).ToString();
  }
}
