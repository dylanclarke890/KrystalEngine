#include "Krystal.Web/Css/Borders/Used/BorderImageOutset.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberEvaluation.hpp"

namespace krys::web::css::used
{
  namespace
  {
    // An outset is a length, or a multiple of the border width.
    template <typename TOutset>
    KRYS_NODISCARD LayoutUnit Outset(const TOutset &outset, LayoutUnit borderWidth, ZoomFactor zoom) noexcept
    {
      return krys::SwitchOn(
        outset,
        [&](const typename TOutset::Number &number) { return LayoutUnit(number.Value * borderWidth); },
        [&](const typename TOutset::Length &length) { return LayoutUnit(length.ResolveZoom(zoom)); });
    }

    template <typename TImage>
    KRYS_NODISCARD LayoutBoxExtent ImageOutsetsFor(const ComputedStyle &style, const TImage &image) noexcept
    {
      auto zoom = style.UsedZoomForLength();
      auto width = [&](const auto &lineWidth)
      {
        return css::ToUsed<LayoutUnit>(lineWidth, zoom);
      };
      const auto &outsets = image.Outset.Values;
      return {
        Outset(outsets->Top(), width(style.BorderTopWidth()), zoom),
        Outset(outsets->Right(), width(style.BorderRightWidth()), zoom),
        Outset(outsets->Bottom(), width(style.BorderBottomWidth()), zoom),
        Outset(outsets->Left(), width(style.BorderLeftWidth()), zoom),
      };
    }
  }

  LayoutBoxExtent BorderImageOutsets(const ComputedStyle &style) noexcept
  {
    return ImageOutsetsFor(style, style.BorderImage());
  }

  LayoutBoxExtent MaskBorderOutsets(const ComputedStyle &style) noexcept
  {
    return ImageOutsetsFor(style, style.MaskBorder());
  }

  LayoutBoxExtent ImageOutsets(const ComputedStyle &style, const computed::BorderImage &image) noexcept
  {
    return ImageOutsetsFor(style, image);
  }

  LayoutBoxExtent ImageOutsets(const ComputedStyle &style, const computed::MaskBorder &image) noexcept
  {
    return ImageOutsetsFor(style, image);
  }
}
