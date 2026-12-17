#include "Krystal.Web/CSS/CSS2/Used/Float.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"

namespace krys::web::css::used
{
  FloatSide Float(const RenderElement &renderer) noexcept
  {
    auto writingMode = renderer.ContainingBlock()->Style().GetWritingMode();
    bool lineLeft = writingMode.IsLogicalLeftLineLeft();
    bool inlineStart = writingMode.IsLogicalLeftInlineStart();
    switch (renderer.Style().UsedFloat())
    {
      case computed::Float::None:        return FloatSide::None;
      case computed::Float::Left:        return lineLeft ? FloatSide::Left : FloatSide::Right;
      case computed::Float::Right:       return lineLeft ? FloatSide::Right : FloatSide::Left;
      case computed::Float::InlineStart: return inlineStart ? FloatSide::Left : FloatSide::Right;
      case computed::Float::InlineEnd:   return inlineStart ? FloatSide::Right : FloatSide::Left;
    }
    krys_unreachable();
  }
}
