#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/MixBlendMode.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Painting/Boxes/BorderEdge.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"
#include "Krystal.Web/Painting/Text/TextPainting.hpp"

namespace krys::web::painting
{
  bool IsInTopLayer(const layout::Box &box) noexcept
  {
    return !Is<layout::InitialContainingBlock>(box) && !box.IsDocumentBox()
           && Is<layout::InitialContainingBlock>(box.Parent()) && box.IsOutOfFlowPositioned();
  }

  bool EstablishesStackingContextByStyle(const layout::Box &box) noexcept
  {
    if (auto known = box.KnownStackingContextFromStyle())
    {
      return *known;
    }
    const auto &style = box.Style();
    const auto establishes =
      !style.Opacity().IsOpaque() || (!box.IsInlineBox() && css::computed::HasTransformRelatedProperty(style))
      || !style.Filter().IsNone() || !style.BackdropFilter().IsNone() || !style.ClipPath().IsNone()
      || css::computed::HasMask(style) || style.MixBlendMode() != css::computed::MixBlendMode::Normal
      || style.Isolation() != css::computed::Isolation::Auto || box.IsLayoutContainmentBox()
      || box.IsPaintContainmentBox() || style.WillChange().CanCreateStackingContext();
    box.SetKnownStackingContextFromStyle(establishes);
    return establishes;
  }

  bool EstablishesStackingContext(const layout::Box &box) noexcept
  {
    // A flex or grid item's z-index applies though it isn't positioned, and what's animated is given one if
    // that makes it a stacking context, whatever its style is on the way.
    // @see https://drafts.csswg.org/web-animations-1/#side-effects-section
    return box.IsDocumentBox() || IsInTopLayer(box)
           || ((box.IsPositioned() || !box.IsInlineBox()) && !box.Style().UsedZIndex().IsAuto())
           || EstablishesStackingContextByStyle(box);
  }

  bool IsBackdropRoot(const layout::Box &box) noexcept
  {
    const auto &style = box.Style();
    return !style.Opacity().IsOpaque() || !style.Filter().IsNone() || !style.BackdropFilter().IsNone()
           || !style.ClipPath().IsNone() || css::computed::HasMask(style)
           || style.MixBlendMode() != css::computed::MixBlendMode::Normal
           || style.WillChange().CanBeBackdropRoot();
  }

  namespace
  {
    /// @brief Whether @p box is painted in its stacking context's z-order rather than with the flow it's in:
    /// a positioned box, or one establishing a stacking context, which sits at z-index 0 if it has none.
    /// @see https://drafts.csswg.org/css2/#painting-order
    KRYS_NODISCARD bool IsLayerBox(const layout::Box &box) noexcept
    {
      return box.IsPositioned() || EstablishesStackingContext(box);
    }
  }

  bool IsLayerFragment(const layout::BoxFragment &fragment) noexcept
  {
    return IsLayerBox(*fragment.GeneratingBox);
  }

  const layout::Box *OutermostLayerInlineBox(const layout::Box &box, const layout::Box &container,
                                             const layout::Box *within) noexcept
  {
    const layout::Box *outermost = nullptr;
    for (const auto *ancestor = &box;
         ancestor != &container && ancestor != within && !Is<layout::InitialContainingBlock>(*ancestor);
         ancestor = &ancestor->Parent())
    {
      if (ancestor->IsInlineBox() && IsLayerBox(*ancestor))
      {
        outermost = ancestor;
      }
    }
    return outermost;
  }

  bool SkipsFlowChild(const layout::BoxFragment &fragment, const layout::BoxFragment &child,
                      const layout::Box *layer) noexcept
  {
    const auto &box = *child.GeneratingBox;
    return (layer && !IsInInlineBox(box, *layer))
           || (!child.RareData().IsColumnSpanner
               && OutermostLayerInlineBox(box, *fragment.GeneratingBox, layer));
  }

  bool IsFixedToViewport(const layout::Box &box) noexcept
  {
    return box.IsFixedPositioned() && Is<layout::InitialContainingBlock>(box.OutOfFlowContainingBlock());
  }

  bool IsInFixedBox(const layout::Box &box) noexcept
  {
    for (const auto *around = &box; around->HasParent(); around = &around->Parent())
    {
      if (IsFixedToViewport(*around))
      {
        return true;
      }
    }
    return false;
  }

  bool ClipsOverflowInFlow(const layout::BoxFragment &fragment) noexcept
  {
    return fragment.GeneratingBox->ClipsOverflow() && !IsLayerFragment(fragment);
  }

  bool IsFloatFragment(const layout::BoxFragment &fragment) noexcept
  {
    return fragment.GeneratingBox->IsFloatingPositioned() && !IsLayerFragment(fragment);
  }

  bool IsAtomicFragment(const layout::BoxFragment &fragment) noexcept
  {
    return (fragment.GeneratingBox->IsAtomicInlineBox() || fragment.GeneratingBox->IsFlexItem()
            || fragment.GeneratingBox->IsGridItem())
           && !IsLayerFragment(fragment);
  }

  bool IsPaintedSeparately(const layout::BoxFragment &fragment) noexcept
  {
    return IsFloatFragment(fragment) || IsLayerFragment(fragment) || IsAtomicFragment(fragment)
           || fragment.GeneratingBox->IsRenderedLegend();
  }

  Maybe<css::Styleable> StyleableOf(const layout::Box &box) noexcept
  {
    if (const auto *pseudoElement = DynamicDowncast<PseudoElement>(box.GeneratingNode()))
    {
      auto *host = pseudoElement->HostElement();
      return host ? Maybe<css::Styleable>(css::Styleable(
                      *host, css::PseudoElementIdentifier {pseudoElement->GetPseudoElementType()}))
                  : null;
    }
    if (auto *element = DynamicDowncast<Element>(box.GeneratingNode()))
    {
      return css::Styleable(*element, null);
    }
    // A backdrop comes right before the box that it's behind.
    const auto *behind =
      box.Style().GetPseudoElementType() == css::PseudoElementType::Backdrop ? box.NextSibling() : nullptr;
    auto *element = behind ? DynamicDowncast<Element>(behind->GeneratingNode()) : nullptr;
    return element ? Maybe<css::Styleable>(css::Styleable(
                       *element, css::PseudoElementIdentifier {css::PseudoElementType::Backdrop}))
                   : null;
  }
}
