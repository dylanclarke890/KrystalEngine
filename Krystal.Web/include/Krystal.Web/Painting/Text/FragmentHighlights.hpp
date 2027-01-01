#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Strings/StringAtom.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Painting/Text/MarkedText.hpp"
#include <algorithm>

namespace krys::web
{
  class Element;
  class Node;
  class Position;
}

namespace krys::web::css
{
  class PseudoElementRequest;
}

namespace krys::web::dom
{
  struct BoundaryPoint;
}

namespace krys::web::layout
{
  class Box;
  class BoxTree;
  struct InlineFragment;
}

namespace krys::web::painting
{
  struct FragmentPaintScope;

  /// @brief The custom highlights over a text fragment: the ranges of its text each covers, by offsets into
  /// what it shows, in paint order, and the styles their `::highlight()` pseudo-elements give them.
  struct FragmentHighlights
  {
    List<MarkedText> Texts;
    List<Pair<StringAtom, UniquePtr<css::ComputedStyle>>> Styles;
    /// @brief Whether a highlight over it decorates it.
    bool HasDecoration {false};

    KRYS_NODISCARD const css::ComputedStyle *StyleOf(const StringAtom &name) const noexcept
    {
      auto it = std::ranges::find_if(Styles, [&](const auto &entry) { return entry.first == name; });
      return it != Styles.end() ? it->second.get() : nullptr;
    }
  };

  /// @brief The selection over a text fragment: the range of its text it covers, by offsets into what it
  /// shows, and the colours and `::selection` style it's painted in there.
  struct FragmentSelection
  {
    MarkedText Text;
    Colour BackgroundColor;
    Colour ForegroundColor;
    Colour EmphasisMarkColor;
    UniquePtr<css::ComputedStyle> PseudoStyle;
  };

  /// @brief The text node @p box, a text box, shows text of: its own, or a first letter's, its letter
  /// box's.
  KRYS_NODISCARD Node *FragmentTextNode(const layout::BoxTree &tree, const layout::Box &box) noexcept;

  /// @brief @p position as a boundary point: its container and its offset in it.
  KRYS_NODISCARD dom::BoundaryPoint FragmentBoundaryPoint(const Position &position) noexcept;

  /// @brief The style of @p element's pseudo-element @p request asks for, or null if none applies to it.
  KRYS_NODISCARD UniquePtr<css::ComputedStyle>
    FragmentPseudoElementStyle(Element &element, const css::PseudoElementRequest &request) noexcept;

  /// @brief The style of @p element's `::selection`, or else of its host's if it's in a user agent shadow
  /// tree, as the text of a form control is; null if neither has one.
  KRYS_NODISCARD UniquePtr<css::ComputedStyle> FragmentSelectionStyle(Element &element) noexcept;

  /// @brief The selection over @p item, a text fragment showing @p runLength code units, of which it paints
  /// those from @p visibleStart to @p visibleEnd, styled by its parent element's `::selection`, or else
  /// in the theme's selection colours, as the
  /// render tree's renderers style it; nothing if it covers none of it.
  /// @see https://drafts.csswg.org/css-pseudo-4/#selectordef-selection
  KRYS_NODISCARD Maybe<FragmentSelection> CollectFragmentSelection(const layout::InlineFragment &item,
                                                                   uint32 runLength, uint32 visibleStart,
                                                                   uint32 visibleEnd,
                                                                   const FragmentPaintScope &scope) noexcept;

  /// @brief The custom highlights over @p item, a text fragment showing @p runLength code units, of which
  /// it paints those from @p visibleStart to @p visibleEnd, as the render tree's marked text collects them.
  /// @see https://drafts.csswg.org/css-highlight-api-1/
  KRYS_NODISCARD FragmentHighlights CollectFragmentHighlights(const layout::BoxTree &tree,
                                                              const layout::InlineFragment &item,
                                                              uint32 runLength, uint32 visibleStart,
                                                              uint32 visibleEnd) noexcept;

  /// @brief Where @p offset, into the text node of @p item, a text fragment showing @p runLength code units
  /// of which it paints those from @p visibleStart to @p visibleEnd, falls in what it shows.
  KRYS_NODISCARD uint32 FragmentTextOffset(const layout::BoxTree &tree, const layout::InlineFragment &item,
                                           uint64 offset, uint32 runLength, uint32 visibleStart,
                                           uint32 visibleEnd) noexcept;
}
