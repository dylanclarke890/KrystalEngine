#include "Krystal.Web/CSS/UI/InternalAutoBase.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/UI/Computed/Appearance.hpp"

namespace krys::web::css
{
  const Property &InternalAutoBase::For(computed::Appearance appearance) const noexcept
  {
    bool isBase = appearance == computed::Appearance::Base || appearance == computed::Appearance::BaseSelect;
    return isBase ? _base : _auto;
  }

  CSSOMString InternalAutoBase::CssText() const noexcept
  {
    StringBuilder builder;
    builder.Append(u8"-internal-auto-base(", _auto.CssText(), u8", ", _base.CssText(), u8')');
    return krys::move(builder).ToString();
  }
}
