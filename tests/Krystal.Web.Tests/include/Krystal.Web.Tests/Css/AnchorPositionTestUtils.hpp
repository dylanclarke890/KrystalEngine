#pragma once

#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"

namespace krys::web::css::tests
{
  /// @brief @p element's box's frame rect, after layout.
  KRYS_NODISCARD inline LayoutRect FrameRectOf(web::Element &element)
  {
    (void)element.NodeDocument().UpdateLayout();
    auto *box = DynamicDowncast<RenderBox>(element.Renderer());
    REQUIRE(box);
    return box->FrameRect();
  }

  /// @brief Sets @p element's `style` attribute.
  inline void SetStyle(web::Element &element, DOMStringView style)
  {
    REQUIRE_FALSE(element.SetAttribute(u8"style", DOMString(style)).HasException());
  }
}
