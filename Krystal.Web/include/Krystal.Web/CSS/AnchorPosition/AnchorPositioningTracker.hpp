#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorGeometry.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorResolution.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"

namespace krys::web
{
  class Element;
  class RenderBoxModelObject;
  class RenderObject;
  class RenderView;
}

namespace krys::web::css
{
  struct Styleable;

  /// @brief What a document's anchor positioning keeps between style updates and layouts: the anchors each
  /// anchor-positioned element uses, where those anchors were laid out, and the position option each box
  /// last chose.
  class AnchorPositioningTracker
  {
    KRYS_NON_COPY_MOVABLE(AnchorPositioningTracker);

    /// @brief Where an anchor was laid out, and the sizes of the containing blocks its insets can be against.
    struct AnchorPosition
    {
      LayoutRect AbsoluteRect;
      List<LayoutSize> ContainingBlockSizes;

      KRYS_NODISCARD bool operator==(const AnchorPosition &) const noexcept = default;
    };

  private:
    css::AnchorPositionedToAnchorMap _anchorPositionedToAnchorMap;
    /// @brief Each anchor's position at the last layout, by address; the weak pointer tells a destroyed
    /// renderer from a new one at the same address.
    HashMap<const RenderBoxModelObject *, Pair<WeakPtr<const RenderObject>, AnchorPosition>> _anchorPositions;
    /// @brief The same of the box layout's.
    HashMap<const Element *, Pair<WeakPtr<const Element>, AnchorPlace>> _anchorPlaces;
    HashMap<AnchorPositionedKey, size_t, AnchorPositionedKeyHash> _lastSuccessfulPositionOptionIndexes;

  public:
    AnchorPositioningTracker() noexcept;

    ~AnchorPositioningTracker() noexcept;

    /// @brief The anchors each anchor-positioned element was last resolved against.
    KRYS_NODISCARD css::AnchorPositionedToAnchorMap &AnchorPositionedToAnchorMap() noexcept
    {
      return _anchorPositionedToAnchorMap;
    }

    KRYS_NODISCARD const css::AnchorPositionedToAnchorMap &AnchorPositionedToAnchorMap() const noexcept
    {
      return _anchorPositionedToAnchorMap;
    }

    /// @brief Invalidates the elements positioned against an anchor that moved or resized since the last
    /// call, and notes them in @p invalidated; one already in it isn't invalidated again.
    /// @return Whether any was invalidated.
    bool InvalidateForMovedAnchors(RenderView &renderView, HashSet<const Element *> &invalidated) noexcept;

    /// @brief Invalidates the boxes with position options that overflow their containing block, so another
    /// option is tried, and notes them in @p invalidated.
    /// @return Whether any was invalidated.
    static bool InvalidateForOverflowingBoxes(RenderView &renderView,
                                              HashSet<const Element *> &invalidated) noexcept;

    /// @brief Notes where the anchors of @p anchored are, once they're found, so that those that move from
    /// there are known.
    void NoteAnchorPlaces(const Element &anchored) noexcept;

    /// @brief InvalidateForMovedAnchors and InvalidateForOverflowingBoxes, going by the box layout.
    bool InvalidateAnchored(const Document &document, HashSet<const Element *> &invalidated) noexcept;

    /// @brief Updates the scroll adjustments, and forgets the elements that no longer use anchors.
    void DidResolveStyle(RenderView *renderView) noexcept;

    /// @brief The index of the position option @p styleable last chose, from the last rendering update.
    /// @see https://drafts.csswg.org/css-anchor-position-1/#last-successful-position-option
    KRYS_NODISCARD Maybe<size_t>
      LastSuccessfulPositionOptionIndexFor(const Styleable &styleable) const noexcept;

    void SetLastSuccessfulPositionOptionIndexes(
      HashMap<AnchorPositionedKey, size_t, AnchorPositionedKeyHash> indexes) noexcept;

    void ForgetLastSuccessfulPositionOptionIndex(const Styleable &styleable) noexcept;
  };
}
