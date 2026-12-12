#include "Krystal.Web/Css/CSS2/Used/Clear.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"

namespace krys::web::css::used
{
  ClearSide Clear(const RenderElement &renderer) noexcept
  {
    auto writingMode = renderer.ContainingBlock()->Style().GetWritingMode();
    bool lineLeft = writingMode.IsLogicalLeftLineLeft();
    bool inlineStart = writingMode.IsLogicalLeftInlineStart();
    switch (renderer.Style().Clear())
    {
      case computed::Clear::None:        return ClearSide::None;
      case computed::Clear::Both:        return ClearSide::Both;
      case computed::Clear::Left:        return lineLeft ? ClearSide::Left : ClearSide::Right;
      case computed::Clear::Right:       return lineLeft ? ClearSide::Right : ClearSide::Left;
      case computed::Clear::InlineStart: return inlineStart ? ClearSide::Left : ClearSide::Right;
      case computed::Clear::InlineEnd:   return inlineStart ? ClearSide::Right : ClearSide::Left;
    }
    krys_unreachable();
  }
}
