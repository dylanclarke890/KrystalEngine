#pragma once

#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

namespace krys::web::tests
{
  /// @brief The renderer of the element of @p fixture's document with the id @p id.
  KRYS_NODISCARD inline RenderElement &RendererOf(css::tests::ResolverFixture &fixture,
                                                  DOMStringView id) noexcept
  {
    return *fixture.ById(id).Renderer();
  }

  /// @brief The renderer of the element of @p fixture's document with the id @p id, after laying the document
  /// out.
  KRYS_NODISCARD inline RenderElement &LaidOutRendererOf(css::tests::ResolverFixture &fixture,
                                                         DOMStringView id) noexcept
  {
    (void)fixture.Document->UpdateLayout();
    return RendererOf(fixture, id);
  }

  /// @brief The box of the element of @p fixture's document with the id @p id.
  KRYS_NODISCARD inline RenderBox &BoxOf(css::tests::ResolverFixture &fixture, DOMStringView id) noexcept
  {
    return Downcast<RenderBox>(RendererOf(fixture, id));
  }

  /// @brief The box of the element of @p fixture's document with the id @p id, after laying the document out.
  KRYS_NODISCARD inline RenderBox &LaidOutBoxOf(css::tests::ResolverFixture &fixture,
                                                DOMStringView id) noexcept
  {
    (void)fixture.Document->UpdateLayout();
    return BoxOf(fixture, id);
  }

  /// @brief The frame rect of the box of the element of @p fixture's document with the id @p id, after laying
  /// the document out.
  KRYS_NODISCARD inline LayoutRect FrameRectOf(css::tests::ResolverFixture &fixture,
                                               DOMStringView id) noexcept
  {
    return LaidOutBoxOf(fixture, id).FrameRect();
  }

  /// @brief What scrolls @p element's box, which must be a scroll container: its scroller if its box layout
  /// is in use, or else its layer's.
  KRYS_NODISCARD inline ScrollableArea &ScrollableAreaOf(Element &element) noexcept
  {
    if (auto *scroller = element.NodeDocument().View()->ScrollerOf(element))
    {
      return *scroller;
    }
    auto *area = Downcast<RenderBox>(*element.Renderer()).Layer()->GetScrollableArea();
    REQUIRE(area);
    return *area;
  }
}
