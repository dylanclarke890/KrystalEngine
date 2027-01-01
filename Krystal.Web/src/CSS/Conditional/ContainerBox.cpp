#include "Krystal.Web/CSS/Conditional/ContainerBox.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/ElementMetrics.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"

namespace krys::web::css
{
  namespace
  {
    /// @brief Whether @p container, whose style is @p style, has the containment its type asks for.
    KRYS_NODISCARD bool HasContainmentForSizeQueries(const Element &container,
                                                     const ComputedStyle &style) noexcept
    {
      switch (style.ContainerType())
      {
        case computed::ContainerType::InlineSize:
          return used::ShouldApplyInlineSizeContainment(style, container);
        case computed::ContainerType::Size:   return used::ShouldApplySizeContainment(style, container);
        case computed::ContainerType::Normal: return true;
      }
      krys_unreachable();
    }
  }

  Maybe<ContainerBox> ContainerBoxOf(const Element &container) noexcept
  {
    const auto *style = container.BoxStyle();
    if (!style || !HasContainmentForSizeQueries(container, *style))
    {
      return null;
    }
    const auto &document = container.NodeDocument();
    if (document.GetSettings().UsesBoxLayout)
    {
      auto *view = document.View();
      const auto *placement = view ? view->LastPlacement() : nullptr;
      const auto size = placement ? painting::ContentSizeOf(*placement, container) : null;
      return size ? Maybe<ContainerBox>(ContainerBox {*size, style}) : null;
    }
    const auto *box = container.GetRenderBox();
    return box ? Maybe<ContainerBox>(ContainerBox {box->ContentBoxSize(), style}) : null;
  }
}
