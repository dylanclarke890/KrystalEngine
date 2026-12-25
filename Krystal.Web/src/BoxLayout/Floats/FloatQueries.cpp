#include "Krystal.Web/BoxLayout/Floats/FloatQueries.hpp"
#include "Krystal.Web/BoxLayout/FormattingContext.hpp"

namespace krys::web::layout
{
  KRYS_NODISCARD UniquePtr<PlacedFloats> CreateBlockLayoutFloats(const ElementBox &root) noexcept
  {
    return CreateUnique<PlacedFloats>(root, true);
  }

  KRYS_NODISCARD bool FloatsToLineLeft(const Box &box) noexcept
  {
    auto side = box.Style().UsedFloat();
    auto isLeftToRight = FormattingContext::ContainingBlock(box).Style().GetWritingMode().IsBidiLTR();
    return side == css::computed::Float::Left
           || side == (isLeftToRight ? css::computed::Float::InlineStart : css::computed::Float::InlineEnd);
  }

  KRYS_NODISCARD Maybe<css::computed::Clear> ClearedFloats(const Box &box) noexcept
  {
    auto isLeftToRight = FormattingContext::ContainingBlock(box).Style().GetWritingMode().IsBidiLTR();
    switch (box.Style().Clear())
    {
      case css::computed::Clear::Left:  return css::computed::Clear::InlineStart;
      case css::computed::Clear::Right: return css::computed::Clear::InlineEnd;
      case css::computed::Clear::InlineStart:
        return isLeftToRight ? css::computed::Clear::InlineStart : css::computed::Clear::InlineEnd;
      case css::computed::Clear::InlineEnd:
        return isLeftToRight ? css::computed::Clear::InlineEnd : css::computed::Clear::InlineStart;
      case css::computed::Clear::Both: return css::computed::Clear::Both;
      default:                         return null;
    }
  }
}
