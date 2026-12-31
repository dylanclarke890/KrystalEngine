#pragma once

#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/Rendering/RenderTreeAsText.hpp"

namespace krys::web
{
  class RenderBlock;
}

namespace krys::web::layout
{
  class ElementBox;
}

namespace krys::web::layout::tests
{
  /// @brief Registers the Ahem test font, whose glyphs are 1em squares (0.8em above the baseline, 0.2em
  /// below).
  void RegisterAhem();

  /// @brief A document whose body has no margin and uses 10px Ahem, so every character is 10px wide and a
  /// line is 10px tall, with @p style appended to its style sheet and @p body as its body's content.
  KRYS_NODISCARD utf8_string AhemDocument(utf8_stringview style, utf8_stringview body);

  /// @brief The render tree dump of the document in @p fixture, with element ids and classes.
  KRYS_NODISCARD utf8_string DumpWithIds(css::tests::ResolverFixture &fixture) noexcept;

  /// @brief Lays @p document out with the render tree and with the new pipeline, in an 800x600 viewport, and
  /// checks that they match.
  void CheckDocumentLayoutMatchesRenderTree(Document &document) noexcept;

  /// @brief Releases the line layout a block container got from layout, which tears down its layout boxes.
  void DetachLineLayout(RenderBlock &renderer) noexcept;

  /// @brief Releases the line layouts of every block container of the document laid out in @p fixture.
  void DetachLineLayouts(css::tests::ResolverFixture &fixture) noexcept;

  /// @brief Builds the layout tree of @p renderer, after releasing the one its line layout built.
  KRYS_NODISCARD ElementBox &BuildBoxTree(RenderBlock &renderer) noexcept;

  /// @brief Builds the layout tree of the block flow with id @p id and returns its root box.
  KRYS_NODISCARD const ElementBox &RootBoxOf(css::tests::ResolverFixture &fixture, DOMStringView id) noexcept;
}
