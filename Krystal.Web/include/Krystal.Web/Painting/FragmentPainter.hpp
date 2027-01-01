#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web
{
  class GraphicsContext;
}

namespace krys::web::layout
{
  class Box;
  struct BoxFragment;
  struct SVGText;
  class BoxTree;
}

namespace krys::web::painting
{
  struct LayeredScrollers;
  class FragmentPieceRecorder;
  class KnownStackingContexts;

  /// @brief A scroll container's scrolling, which the painter's caller keeps.
  struct FragmentScrollState
  {
    /// @brief How far its content has moved up and to the left from where layout put it, which is its
    /// start: negative across for right-to-left content scrolled towards its end.
    ScrollPosition Position;

    /// @brief How far its overlay scrollbars have faded in, from 0 to 1.
    float OverlayScrollbarOpacity {1};

    friend bool operator==(const FragmentScrollState &, const FragmentScrollState &) noexcept = default;
  };

  /// @brief The scrolling of the scroll containers that have moved or whose overlay scrollbars have faded,
  /// by their boxes.
  using FragmentScrollStates = HashMap<const layout::Box *, FragmentScrollState>;

  /// @brief A caret, painted with the content of a fragment or with SVG text.
  struct FragmentCaret
  {
    const layout::BoxFragment *Container {nullptr};
    const layout::SVGText *SVGText {nullptr};

    /// @brief Where it is from the fragment's border box's top left, or in the SVG text's user space.
    RectF Rect;

    Colour Colour;

    friend bool operator==(const FragmentCaret &, const FragmentCaret &) noexcept = default;
  };

  /// @brief The carets in the fragment tree @p Root is the root of.
  struct FragmentCarets
  {
    const layout::BoxFragment *Root {nullptr};
    List<FragmentCaret> Carets;
  };

  /// @brief The part of a fragment tree that a picture shows, wherever it is: nothing is cut to the viewport.
  /// What's around it still clips, transforms and blends it.
  struct PaintedPart
  {
    /// @brief The box that only it and what's in it are painted of, or null for all of them.
    const layout::Box *Within {nullptr};

    /// @brief Whether only the text and images that are selected are painted, as they are unselected.
    bool IsSelectionOnly {false};

    /// @brief Whether everything is painted as if nothing were selected.
    bool IsWithoutSelection {false};
  };

  /// @brief Paints a fragment tree, from the initial containing block's fragment @p root laid out from
  /// @p tree, into @p context, snapping to the pixels of a device with @p deviceScaleFactor.
  /// @p toView takes the scrolled document to the view, if the page is scaled. @p base is what's been painted
  /// under it, which shows through `backdrop-filter`. @p carets are painted over the content they're in.
  /// @p pieces, if it's given, cuts what's painted into @p context, also around the content of @p scrollers.
  /// @p knownSticky is what StickyOffsetsIn gives for these, if that's known. Only @p part is painted, if
  /// it's given, without the viewport's scrollbars.
  /// @note In the order CSS 2's Appendix E gives: the canvas background (the root element's, or the body's),
  /// then each stacking context's layers with negative z-indices, its block flow (in-flow blocks'
  /// backgrounds and borders, floats whole, then each line's inline content), the boxes clipping their
  /// overflow, and its other layers, each layer within its clips, transform, clip path, filter and mask.
  /// @see https://www.w3.org/TR/CSS2/zindex.html
  void PaintFragmentTree(const layout::BoxTree &tree, const layout::BoxFragment &root,
                         GraphicsContext &context, const FragmentScrollStates &scrollStates = {},
                         float deviceScaleFactor = 1, const AffineTransform &toView = {},
                         const Colour &base = {}, FragmentCarets carets = {},
                         FragmentPieceRecorder *pieces = nullptr, const LayeredScrollers *scrollers = nullptr,
                         KnownStackingContexts *known = nullptr,
                         const Maybe<HashMap<const layout::BoxFragment *, LayoutSize>> *knownSticky = nullptr,
                         const PaintedPart *part = nullptr) noexcept;
}
