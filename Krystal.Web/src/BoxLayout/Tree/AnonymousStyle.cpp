#include "Krystal.Web/BoxLayout/Tree/AnonymousStyle.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"

namespace krys::web
{
  namespace
  {
    /// @brief The initial style with @p display, whose data all anonymous boxes with that share: setting it
    /// on each would have it copy all that isn't inherited.
    KRYS_NODISCARD const css::ComputedStyle &InitialStyleWithDisplay(css::computed::Display display) noexcept
    {
      using Display = css::computed::Display;
      static NeverDestroyed<HashMap<Display, UniquePtr<css::ComputedStyle>>> styles;
      auto &style = (*styles)[display];
      if (!style)
      {
        style = css::ComputedStyle::CreatePtr();
        style->SetDisplay(display);
      }
      return *style;
    }
  }

  css::ComputedStyle CreateAnonymousStyleWithDisplay(const css::ComputedStyle &parentStyle,
                                                     css::computed::Display display) noexcept
  {
    auto style = css::ComputedStyle::Clone(InitialStyleWithDisplay(display));
    css::Inheritance::Inherit(style, parentStyle);
    css::Inheritance::InheritUnicodeBidi(style, parentStyle);
    return style;
  }

  css::ComputedStyle CreateStyleInheritingFromPseudoStyle(const css::ComputedStyle &pseudoStyle) noexcept
  {
    krys_debug_assert(pseudoStyle.GetPseudoElementType() == css::PseudoElementType::Before
                      || pseudoStyle.GetPseudoElementType() == css::PseudoElementType::After);
    auto style = css::ComputedStyle::Create();
    css::Inheritance::Inherit(style, pseudoStyle);
    return style;
  }
}
