#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/Layers/PositionedFragments.hpp"

namespace krys::web::painting
{
  /// @brief What EnterFragmentTransform gives, before it's flattened.
  KRYS_NODISCARD Maybe<TransformationMatrix> EnterFragmentTransform3D(const PositionedFragment &positioned,
                                                                      LayoutRect &borderBox,
                                                                      const FragmentPaintScope &scope,
                                                                      float deviceScaleFactor) noexcept;

  /// @brief What takes the space that @p positioned is painted in to the one it's in, if it has a
  /// transform: it's about its origin in its reference box, its border box or content box. Moves @p
  /// borderBox, its border box, to where it is in the former: at a whole device pixel, but for what's left
  /// of its position.
  /// @see https://drafts.csswg.org/css-transforms-1/#transform-rendering
  KRYS_NODISCARD Maybe<AffineTransform> EnterFragmentTransform(const PositionedFragment &positioned,
                                                               LayoutRect &borderBox,
                                                               const FragmentPaintScope &scope,
                                                               float deviceScaleFactor) noexcept;

  /// @brief Paints what's under @p fragment, which is at @p offset, as a stacking context: the layers with
  /// negative z-indices, then the block flow, then the other layers, from the lowest z-index up, and in
  /// tree order for the same z-index. For an inline box @p inlineBox on its lines, only what's in that.
  /// @see https://www.w3.org/TR/CSS2/zindex.html#painting-order
  void PaintStackingContext(GraphicsContext &context, const layout::BoxFragment &fragment, LayoutPoint offset,
                            const FragmentPaintScope &scope, float deviceScaleFactor,
                            const layout::Box *inlineBox = nullptr) noexcept;

  /// @brief A fragment that others are in, and where its border box is.
  struct FragmentAncestor
  {
    const layout::BoxFragment *Fragment;
    LayoutPoint Offset;
  };

  using FragmentAncestors = SmallList<FragmentAncestor, 16>;

  /// @brief Records in @p motionPaths where the boxes under the last of @p ancestors that move along paths
  /// are in their containing blocks, the ones that the paths depend on.
  /// @see https://drafts.csswg.org/motion-1/#offset-path-property
  void CollectMotionPaths(FragmentAncestors &ancestors,
                          HashMap<const layout::BoxFragment *, MotionPathData> &motionPaths,
                          float deviceScaleFactor) noexcept;

  /// @brief Adds the boxes that isolate what blends under @p fragment, or on its lines: for each box with
  /// a blend mode, the one whose stacking context it's in, and the outermost `<svg>`s with some in them.
  void FindIsolatedBoxes(const layout::BoxFragment &fragment,
                         HashSet<const layout::Box *> &isolatedBoxes) noexcept;
}
