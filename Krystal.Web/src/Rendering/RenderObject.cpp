/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 *           (C) 2004 Allan Sandfeld Jensen (kde@carewolf.com)
 * Copyright (C) 2004-2024 Apple Inc. All rights reserved.
 * Copyright (C) 2009 Google Inc. All rights reserved.
 * Copyright (C) 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#include "Krystal.Web/Rendering/RenderObject.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/Transforms/Used/Perspective.hpp"
#include "Krystal.Web/CSS/UI/Used/Outline.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Ranges/SimpleRange.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/VisiblePosition.hpp"
#include "Krystal.Web/Graphics/Controls/ControlPart.hpp"
#include "Krystal.Web/Graphics/Transforms/LayoutTransforms.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformState.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFieldSetElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHRElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLLegendElement.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/FrameViewLayoutContext.hpp"
#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollAnchoringController.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderTextControl.hpp"
#include "Krystal.Web/Rendering/Fragmentation/RenderFragmentedFlow.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestSource.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/MultiColumn/RenderMultiColumnSet.hpp"
#include "Krystal.Web/Rendering/MultiColumn/RenderMultiColumnSpannerPlaceholder.hpp"
#include "Krystal.Web/Rendering/ReferencedSVGResources.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderBoxModelObject.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderLayerModelObject.hpp"
#include "Krystal.Web/Rendering/RenderLineBreak.hpp"
#include "Krystal.Web/Rendering/RenderPtr.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGRoot.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderSupport.hpp"

namespace krys::web
{
  RenderObject::RenderObject(Type type, Node &node, EnumSet<TypeFlag> typeFlags,
                             TypeSpecificFlags typeSpecificFlags) noexcept
      : _node(node), _typeFlags(Is<Document>(node) ? (typeFlags | TypeFlag::IsAnonymous) : typeFlags),
        _type(type), _typeSpecificFlags(typeSpecificFlags)
  {
    krys_debug_assert(!typeFlags.contains(TypeFlag::IsAnonymous));
    if (auto *renderView = node.NodeDocument().GetRenderView())
    {
      renderView->DidCreateRenderer();
    }
  }

  RenderObject::~RenderObject() noexcept
  {
    ClearLayoutBox();
  }

  layout::Box *RenderObject::LayoutBox() noexcept
  {
    return _layoutBox.get();
  }

  const layout::Box *RenderObject::LayoutBox() const noexcept
  {
    return _layoutBox.get();
  }

  void RenderObject::SetLayoutBox(layout::Box &box) noexcept
  {
    _layoutBox = ShareCheckedPtr(&box);
    _layoutBox->SetRendererForIntegration(this);
  }

  void RenderObject::ClearLayoutBox() noexcept
  {
    if (!_layoutBox)
    {
      return;
    }

    krys_debug_assert(_layoutBox->RendererForIntegration() == this);

    _layoutBox->SetRendererForIntegration(nullptr);
    _layoutBox = nullptr;
  }

  void RenderObjectDeleter::operator()(RenderObject *renderer) const noexcept
  {
    renderer->Destroy();
  }

  bool RenderObject::IsDescendantOf(const RenderObject *ancestor) const noexcept
  {
    for (auto *renderer = this; renderer; renderer = renderer->_parent)
    {
      if (renderer == ancestor)
      {
        return true;
      }
    }
    return false;
  }

  RenderObject *RenderObject::PreviousInFlowSibling() const noexcept
  {
    auto *previousSibling = PreviousSibling();
    while (previousSibling && !previousSibling->IsInFlow())
    {
      previousSibling = previousSibling->PreviousSibling();
    }
    return previousSibling;
  }

  RenderObject *RenderObject::NextInFlowSibling() const noexcept
  {
    auto *nextSibling = NextSibling();
    while (nextSibling && !nextSibling->IsInFlow())
    {
      nextSibling = nextSibling->NextSibling();
    }
    return nextSibling;
  }

  bool RenderObject::UseDarkAppearance() const noexcept
  {
    return GetDocument().UseDarkAppearance(&Style());
  }

  css::ColorOptions RenderObject::StyleColorOptions() const noexcept
  {
    return GetDocument().StyleColorOptions(&Style());
  }

  bool RenderObject::IsAtomicInlineLevelBox() const noexcept
  {
    return css::computed::IsInlineType(Style().Display())
           && !(Style().Display() == css::computed::Display::Inline && !IsBlockLevelReplacedOrAtomicInline());
  }

  bool RenderObject::IsNonReplacedAtomicInlineLevelBox() const noexcept
  {
    return !IsRenderReplaced() && IsAtomicInlineLevelBox();
  }

  void RenderObject::SetParent(RenderElement *parent) noexcept
  {
    _parent = parent;
  }

  RenderObject *RenderObject::NextInPreOrder() const noexcept
  {
    if (auto *o = FirstChildSlow())
    {
      return o;
    }

    return NextInPreOrderAfterChildren();
  }

  RenderObject *RenderObject::NextInPreOrderAfterChildren() const noexcept
  {
    RenderObject *o = NextSibling();
    if (!o)
    {
      o = Parent();
      while (o && !o->NextSibling())
      {
        o = o->Parent();
      }
      if (o)
      {
        o = o->NextSibling();
      }
    }

    return o;
  }

  RenderObject *RenderObject::NextInPreOrder(const RenderObject *stayWithin) const noexcept
  {
    if (auto *o = FirstChildSlow())
    {
      return o;
    }

    return NextInPreOrderAfterChildren(stayWithin);
  }

  RenderObject *RenderObject::NextInPreOrderAfterChildren(const RenderObject *stayWithin) const noexcept
  {
    if (this == stayWithin)
    {
      return nullptr;
    }

    const RenderObject *current = this;
    RenderObject *next = nullptr;
    while (!(next = current->NextSibling()))
    {
      current = current->Parent();
      if (!current || current == stayWithin)
      {
        return nullptr;
      }
    }
    return next;
  }

  RenderObject *RenderObject::PreviousInPreOrder() const noexcept
  {
    if (auto *o = PreviousSibling())
    {
      while (auto *last = o->LastChildSlow())
      {
        o = last;
      }
      return o;
    }

    return Parent();
  }

  RenderObject *RenderObject::PreviousInPreOrder(const RenderObject *stayWithin) const noexcept
  {
    if (this == stayWithin)
    {
      return nullptr;
    }

    return PreviousInPreOrder();
  }

  RenderObject *RenderObject::ChildAt(uint32 index) const noexcept
  {
    auto *child = FirstChildSlow();
    for (uint32 i = 0; child && i < index; i++)
    {
      child = child->NextSibling();
    }
    return child;
  }

  RenderObject *RenderObject::FirstLeafChild() const noexcept
  {
    auto *r = FirstChildSlow();
    while (r)
    {
      auto *n = r->FirstChildSlow();
      if (!n)
      {
        break;
      }
      r = n;
    }
    return r;
  }

  RenderObject *RenderObject::LastLeafChild() const noexcept
  {
    auto *r = LastChildSlow();
    while (r)
    {
      auto *n = r->LastChildSlow();
      if (!n)
      {
        break;
      }
      r = n;
    }
    return r;
  }

  bool RenderObject::CanHaveGeneratedChildren() const noexcept
  {
    return CanHaveChildren();
  }

  void RenderObject::SetNeedsBoundariesUpdate() noexcept
  {
  }

  void RenderObject::InvalidateCachedBoundaries() noexcept
  {
    for (auto *renderer = this; renderer && renderer->IsSVGRenderer(); renderer = renderer->Parent())
    {
      if (renderer->UsesBoundaryCaching())
      {
        renderer->SetNeedsBoundariesUpdate();
        break;
      }
    }
  }

  bool RenderObject::UsesBoundaryCaching() const noexcept
  {
    return (_typeSpecificFlags.GetKind() == TypeSpecificFlags::Kind::Replaced
            && _typeSpecificFlags.ReplacedFlags().contains(ReplacedFlag::UsesBoundaryCaching))
           || (_typeSpecificFlags.GetKind() == TypeSpecificFlags::Kind::SVGModelObject
               && _typeSpecificFlags.SVGFlags().contains(SVGModelObjectFlag::UsesBoundaryCaching));
  }

  RectF RenderObject::ObjectBoundingBox() const noexcept
  {
    krys_debug_assert(false);
    return {};
  }

  RectF RenderObject::StrokeBoundingBox() const noexcept
  {
    krys_debug_assert(false);
    return {};
  }

  // Returns the smallest rectangle enclosing all of the painted content
  // respecting clipping, masking, filters, opacity, stroke-width and markers
  RectF RenderObject::RepaintRectInLocalCoordinates(RepaintRectCalculation) const noexcept
  {
    krys_debug_assert(false);
    return {};
  }

  RectF RenderObject::DecoratedBoundingBox() const noexcept
  {
    krys_debug_assert(false);
    return {};
  }

  AffineTransform RenderObject::LocalTransform() const noexcept
  {
    return {};
  }

  const AffineTransform &RenderObject::LocalToParentTransform() const noexcept
  {
    return AffineTransform::Identity;
  }

  bool RenderObject::NodeAtPointF(const HitTestRequest &, HitTestResult &, const PointF &,
                                  HitTestAction) noexcept
  {
    krys_debug_assert(false);
    return false;
  }

  bool RenderObject::IsDocumentElementRenderer() const noexcept
  {
    return GetDocument().DocumentElement().get() == &_node;
  }

  bool RenderObject::IsFieldset() const noexcept
  {
    auto *element = DynamicDowncast<HTMLElement>(GetNode());
    return element && Is<HTMLFieldSetElement>(*element);
  }

  RenderBox *RenderObject::EnclosingScrollableContainer() const noexcept
  {
    // Walk up the container chain to find the scrollable container that contains
    // this RenderObject. The important thing here is that `container()` respects
    // the containing block chain for positioned elements. This is important because
    // scrollable overflow does not establish a new containing block for children.
    for (auto *candidate = Container(); candidate; candidate = candidate->Container())
    {
      // Currently the RenderView can look like it has scrollable overflow, but we never
      // want to return this as our container. Instead we should use the root element.
      if (candidate->IsRenderView())
      {
        break;
      }
      if (candidate->HasPotentiallyScrollableOverflow())
      {
        return Downcast<RenderBox>(candidate);
      }
    }

    // If we reach the root, then the root element is the scrolling container.
    return GetDocument().DocumentElement() ? GetDocument().DocumentElement()->GetRenderBox() : nullptr;
  }

  RenderBox &RenderObject::EnclosingBox() const noexcept
  {
    for (const RenderObject *renderer = this; renderer; renderer = renderer->Parent())
    {
      if (auto *box = DynamicDowncast<RenderBox>(*renderer))
      {
        return const_cast<RenderBox &>(*box);
      }
    }
    // The render view is a box, so every renderer in the tree has one.
    krys_assert(false);
    std::unreachable();
  }

  RenderLayer *RenderObject::EnclosingLayer() const noexcept
  {
    for (const RenderObject *renderer = this; renderer; renderer = renderer->Parent())
    {
      if (auto *layerModelObject = DynamicDowncast<RenderLayerModelObject>(*renderer);
          layerModelObject && layerModelObject->HasLayer())
      {
        return layerModelObject->Layer();
      }
    }
    return nullptr;
  }

  ScrollAnchoringController *
    RenderObject::SearchParentChainForScrollAnchoringController(const RenderObject &renderer) noexcept
  {
    for (auto *layer = renderer.EnclosingLayer(); layer; layer = layer->Parent())
    {
      if (auto *scrollableArea = layer->GetScrollableArea())
      {
        auto *controller = scrollableArea->GetScrollAnchoringController();
        const auto *element = layer->Renderer().GetElement();
        if (const auto *scroller = !controller && element ? element->ExistingScroller() : nullptr)
        {
          controller = scroller->GetScrollAnchoringController();
        }
        if (controller && controller->ChosenAnchorElement())
        {
          return controller;
        }
      }
    }
    return renderer.View().FrameView().GetScrollAnchoringController();
  }

  bool RenderObject::IsComposited() const noexcept
  {
    return HasLayer() && Downcast<RenderLayerModelObject>(*this).Layer()->IsComposited();
  }

  bool RenderObject::IsSkippedContent() const noexcept
  {
    if (Is<RenderText>(*this))
    {
      return Style().UsedContentVisibility() != css::computed::ContentVisibility::Visible;
    }

    if (auto *renderBox = DynamicDowncast<RenderBox>(*this); renderBox && renderBox->IsColumnSpanner())
    {
      // Checking if parent is root or part of a skipped tree does not work in cases when the renderer is
      // moved out of its original position (e.g. column spanners).
      auto *element = renderBox->GetElement();
      return renderBox->Style().UsedContentVisibility() != css::computed::ContentVisibility::Visible
             && !(element && css::used::IsSkippedContentRoot(renderBox->Style(), *element));
    }
    return Parent() && Parent()->Style().UsedContentVisibility() != css::computed::ContentVisibility::Visible;
  }

  bool RenderObject::IsTransformed() const noexcept
  {
    return HasTransformRelatedProperty() && css::computed::AffectsTransform(Style());
  }

  bool RenderObject::HasTransformOrPerspective() const noexcept
  {
    return HasTransformRelatedProperty() && (IsTransformed() || !Style().Perspective().IsNone());
  }

  bool RenderObject::IsLegend() const noexcept
  {
    auto *element = DynamicDowncast<HTMLElement>(GetNode());
    return element && Is<HTMLLegendElement>(*element);
  }

  const css::ComputedStyle &RenderObject::FirstLineStyle() const noexcept
  {
    if (IsRenderText())
    {
      return Parent()->FirstLineStyle();
    }
    return Downcast<RenderElement>(*this).FirstLineStyle();
  }

  const css::ComputedStyle &RenderObject::OutlineStyleForRepaint() const noexcept
  {
    return Style();
  }

  bool RenderObject::IsBody() const noexcept
  {
    auto *node = GetNode();
    if (!node)
    {
      return false;
    }
    auto *element = DynamicDowncast<HTMLElement>(node);
    return element && Is<HTMLBodyElement>(*element);
  }

  bool RenderObject::IsPseudoElement() const noexcept
  {
    return GetNode() && Is<PseudoElement>(*GetNode());
  }

  Node *RenderObject::NonPseudoNode() const noexcept
  {
    return IsPseudoElement() ? nullptr : GetNode();
  }

  Element *RenderObject::NonPseudoElement() const noexcept
  {
    return DynamicDowncast<Element>(NonPseudoNode());
  }

  bool RenderObject::IsSelectionBorder() const noexcept
  {
    HighlightState st = SelectionState();
    return st == HighlightState::Start || st == HighlightState::End || st == HighlightState::Both
           || View().Selection().Start() == this || View().Selection().End() == this;
  }

  void RenderObject::SetSelectionState(HighlightState state) noexcept
  {
    _selectionState = state;
  }

  bool RenderObject::CanUpdateSelectionOnRootLineBoxes() const noexcept
  {
    if (NeedsLayout())
    {
      return false;
    }

    auto *containingBlock = ContainingBlock();
    return containingBlock ? !containingBlock->NeedsLayout() : true;
  }

  bool RenderObject::IsHR() const noexcept
  {
    auto *element = DynamicDowncast<HTMLElement>(GetNode());
    return element && Is<HTMLHRElement>(*element);
  }

#pragma region Editing

  PositionWithAffinity RenderObject::PositionForPoint(const LayoutPoint &, HitTestSource,
                                                      const RenderFragmentContainer *) noexcept
  {
    return CreatePositionWithAffinity(CaretMinOffset(), Affinity::Downstream);
  }

  VisiblePosition RenderObject::VisiblePositionForPoint(const LayoutPoint &point, HitTestSource source,
                                                        const RenderFragmentContainer * /*fragment*/) noexcept
  {
    auto positionWithAffinity = PositionForPoint(point, source);
    return VisiblePosition(positionWithAffinity.GetPosition(), positionWithAffinity.GetAffinity());
  }

  int32 RenderObject::CaretMinOffset() const noexcept
  {
    return 0;
  }

  int32 RenderObject::CaretMaxOffset() const noexcept
  {
    if (IsBlockLevelReplacedOrAtomicInline())
    {
      return GetNode() ? static_cast<int32>(std::max(1uz, dom::TreeQueries::CountChildNodes(*GetNode()))) : 1;
    }
    if (IsHR())
    {
      return 1;
    }
    return 0;
  }

  int32 RenderObject::PreviousOffset(int32 current) const noexcept
  {
    return current - 1;
  }

  int32 RenderObject::PreviousOffsetForBackwardDeletion(int32 current) const noexcept
  {
    return current - 1;
  }

  int32 RenderObject::NextOffset(int32 current) const noexcept
  {
    return current + 1;
  }

  PositionWithAffinity RenderObject::CreatePositionWithAffinity(int32 offset,
                                                                Affinity affinity) const noexcept
  {
    // If this is a non-anonymous renderer in an editable area, then it's simple.
    if (auto *node = NonPseudoNode())
    {
      if (!node->HasEditableStyle())
      {
        // If it can be found, we prefer a visually equivalent position that is editable.
        auto position = CreateDeprecatedLegacyPosition(ShareRefPtr(node), static_cast<uint32>(offset));
        auto candidate = position.Downstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary);
        if (candidate.DeprecatedNode()->HasEditableStyle())
        {
          return PositionWithAffinity(candidate, affinity);
        }
        candidate = position.Upstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary);
        if (candidate.DeprecatedNode()->HasEditableStyle())
        {
          return PositionWithAffinity(candidate, affinity);
        }
      }
      // FIXME: Eliminate legacy editing positions
      return PositionWithAffinity(
        CreateDeprecatedLegacyPosition(ShareRefPtr(node), static_cast<uint32>(offset)), affinity);
    }

    // We don't want to cross the boundary between editable and non-editable
    // regions of the document, but that is either impossible or at least
    // extremely unlikely in any normal case because we stop as soon as we
    // find a single non-anonymous renderer.

    // Find a nearby non-anonymous renderer.
    const RenderObject *child = this;
    while (const RenderObject *parent = child->Parent())
    {
      // Find non-anonymous content after.
      const RenderObject *renderer = child;
      while ((renderer = renderer->NextInPreOrder(parent)))
      {
        if (auto *node = renderer->NonPseudoNode())
        {
          return PositionWithAffinity(FirstPositionInOrBeforeNode(node));
        }
      }

      // Find non-anonymous content before.
      renderer = child;
      while ((renderer = renderer->PreviousInPreOrder()))
      {
        if (renderer == parent)
        {
          break;
        }
        if (auto *node = renderer->NonPseudoNode())
        {
          return PositionWithAffinity(LastPositionInOrAfterNode(node));
        }
      }

      // Use the parent itself unless it too is anonymous.
      if (auto *element = parent->NonPseudoElement())
      {
        return PositionWithAffinity(FirstPositionInOrBeforeNode(element));
      }

      // Repeat at the next level up.
      child = parent;
    }

    // Everything was anonymous. Give up.
    return {};
  }

  PositionWithAffinity RenderObject::CreatePositionWithAffinity(const Position &position) const noexcept
  {
    if (position.IsNotNull())
    {
      return PositionWithAffinity(position);
    }

    krys_debug_assert(!GetNode());
    return CreatePositionWithAffinity(0, Affinity::Downstream);
  }

#pragma endregion

  void RenderObject::SetPositionState(css::computed::PositionType position) noexcept
  {
    krys_debug_assert(
      (position != css::computed::PositionType::Absolute && position != css::computed::PositionType::Fixed)
      || IsRenderBox());
    // This mask maps PositionType::Fixed and PositionType::Absolute to IsOutOfFlowPositioned, saving one bit.
    _positionedState = static_cast<PositionedState>(static_cast<uint8>(position) & 0x3);
  }

  void RenderObject::SetHasVisibleBoxDecorations(bool b) noexcept
  {
    if (!b)
    {
      _boxDecorationState = BoxDecorationState::None;
      return;
    }
    if (HasVisibleBoxDecorations())
    {
      return;
    }
    _boxDecorationState = BoxDecorationState::InvalidObscurationStatus;
  }

  KRYS_NODISCARD static RenderBlock *
    NearestNonAnonymousContainingBlockIncludingSelf(RenderElement *renderer) noexcept
  {
    while (renderer && (!Is<RenderBlock>(*renderer) || renderer->IsAnonymousBlock()))
    {
      renderer = renderer->ContainingBlock();
    }
    return static_cast<RenderBlock *>(renderer);
  }

  RenderBlock *RenderObject::ContainingBlockForPositionType(css::computed::PositionType positionType,
                                                            const RenderObject &renderer) noexcept
  {
    if (positionType == css::computed::PositionType::Static
        || positionType == css::computed::PositionType::Relative
        || positionType == css::computed::PositionType::Sticky)
    {
      auto containingBlockForObjectInFlow = [&]
      {
        auto *ancestor = renderer.Parent();
        while (ancestor
               && ((ancestor->IsInline() && !ancestor->IsBlockLevelReplacedOrAtomicInline())
                   || !ancestor->IsRenderBlock()))
        {
          ancestor = ancestor->Parent();
        }
        return static_cast<RenderBlock *>(ancestor);
      };
      return containingBlockForObjectInFlow();
    }

    if (positionType == css::computed::PositionType::Absolute)
    {
      auto containingBlockForAbsolutePosition = [&]
      {
        if (auto *renderInline = DynamicDowncast<RenderInline>(renderer);
            renderInline && renderInline->Style().Position() == css::computed::PositionType::Relative)
        {
          // A relatively positioned RenderInline forwards its absolute positioned descendants to
          // its nearest non-anonymous containing block (to avoid having positioned objects list in
          // RenderInlines).
          return NearestNonAnonymousContainingBlockIncludingSelf(renderer.Parent());
        }
        auto *ancestor = renderer.Parent();
        while (ancestor && !ancestor->CanContainAbsolutelyPositionedObjects())
        {
          ancestor = ancestor->Parent();
        }
        // Make sure we only return non-anonymous RenderBlock as containing block.
        return NearestNonAnonymousContainingBlockIncludingSelf(ancestor);
      };
      return containingBlockForAbsolutePosition();
    }

    if (positionType == css::computed::PositionType::Fixed)
    {
      auto containingBlockForFixedPosition = [&]() -> RenderBlock *
      {
        auto *ancestor = renderer.Parent();
        while (ancestor && !ancestor->CanContainFixedPositionObjects())
        {
          if (dom::IsInTopLayerOrBackdrop(ancestor->Style(), ancestor->GetElement()))
          {
            return &renderer.View();
          }
          ancestor = ancestor->Parent();
        }
        return NearestNonAnonymousContainingBlockIncludingSelf(ancestor);
      };
      return containingBlockForFixedPosition();
    }

    krys_debug_assert(false);
    return nullptr;
  }

  RenderBlock *RenderObject::ContainingBlock() const noexcept
  {
    // FIXME: See https://bugs.webkit.org/show_bug.cgi?id=270977 for RenderLineBreak special treatment.
    if (IsRenderText() || IsRenderLineBreak())
    {
      return ContainingBlockForPositionType(css::computed::PositionType::Static, *this);
    }

    auto containingBlockForRenderer = [](const RenderElement &renderer) -> RenderBlock *
    {
      if (dom::IsInTopLayerOrBackdrop(renderer.Style(), renderer.GetElement()))
      {
        return &renderer.View();
      }
      return ContainingBlockForPositionType(renderer.Style().Position(), renderer);
    };

    return containingBlockForRenderer(static_cast<const RenderElement &>(*this));
  }

  // This method is extremely similar to containingBlock(), but with a few notable
  // exceptions.
  // (1) For normal flow elements, it just returns the parent.
  // (2) For absolute positioned elements, it will return a relative positioned inline, while
  // containingBlock() skips to the non-anonymous containing block.
  // This does mean that computeOutOfFlowPositionedLogicalWidth and computeOutOfFlowPositionedLogicalHeight
  // have to use container().
  // FIXME: The repaint container variant (container(repaintContainer, repaintContainerSkipped)).
  namespace
  {
    RenderElement *ContainerForElement(const RenderObject &renderer,
                                       const RenderLayerModelObject *repaintContainer,
                                       bool *repaintContainerSkipped) noexcept
    {
      // This method is extremely similar to ContainingBlock(), but with a few notable
      // exceptions.
      // (1) For normal flow elements, it just returns the parent.
      // (2) For absolute positioned elements, it will return a relative positioned inline, while
      // ContainingBlock() skips to the non-anonymous containing block.
      // This does mean that ComputeOutOfFlowPositionedLogicalWidth and
      // ComputeOutOfFlowPositionedLogicalHeight have to use Container().
      // FIXME: See https://bugs.webkit.org/show_bug.cgi?id=270977 for RenderLineBreak special treatment.
      if (!renderer.IsRenderElement() || renderer.IsRenderText() || renderer.IsRenderLineBreak())
      {
        return renderer.Parent();
      }

      auto &renderElement = static_cast<const RenderElement &>(renderer);
      auto updateRepaintContainerSkippedFlagIfApplicable = [&]
      {
        if (!repaintContainerSkipped)
        {
          return;
        }
        *repaintContainerSkipped = false;
        if (repaintContainer == &renderElement.View())
        {
          return;
        }
        for (auto *ancestor = renderElement.Parent(); ancestor; ancestor = ancestor->Parent())
        {
          if (repaintContainer == ancestor)
          {
            *repaintContainerSkipped = true;
            break;
          }
        }
      };
      if (dom::IsInTopLayerOrBackdrop(renderElement.Style(), renderElement.GetElement()))
      {
        updateRepaintContainerSkippedFlagIfApplicable();
        return &renderElement.View();
      }
      auto position = renderElement.Style().Position();
      if (position == css::computed::PositionType::Static || position == css::computed::PositionType::Relative
          || position == css::computed::PositionType::Sticky)
      {
        return renderElement.Parent();
      }
      auto *parent = renderElement.Parent();
      if (position == css::computed::PositionType::Absolute)
      {
        for (; parent && !parent->CanContainAbsolutelyPositionedObjects(); parent = parent->Parent())
        {
          if (repaintContainerSkipped && repaintContainer == parent)
          {
            *repaintContainerSkipped = true;
          }
        }
        return parent;
      }
      for (; parent && !parent->CanContainFixedPositionObjects(); parent = parent->Parent())
      {
        if (dom::IsInTopLayerOrBackdrop(parent->Style(), parent->GetElement()))
        {
          updateRepaintContainerSkippedFlagIfApplicable();
          return &renderElement.View();
        }
        if (repaintContainerSkipped && repaintContainer == parent)
        {
          *repaintContainerSkipped = true;
        }
      }
      return parent;
    }
  }

  RenderElement *RenderObject::Container() const noexcept
  {
    return ContainerForElement(*this, nullptr, nullptr);
  }

  RenderElement *RenderObject::Container(const RenderLayerModelObject *repaintContainer,
                                         bool &repaintContainerSkipped) const noexcept
  {
    repaintContainerSkipped = false;
    return ContainerForElement(*this, repaintContainer, &repaintContainerSkipped);
  }

  PointF RenderObject::LocalToAbsolute(const PointF &localPoint, EnumSet<MapCoordinatesMode> mode,
                                       bool *wasFixed) const noexcept
  {
    TransformState transformState(TransformState::TransformDirection::ApplyTransform, localPoint);
    mode.Add(MapCoordinatesMode::ApplyContainerFlip);
    MapLocalToContainer(nullptr, transformState, mode, wasFixed);

    return transformState.MappedPoint();
  }

  PointF RenderObject::LocalToAbsolute() const noexcept
  {
    return LocalToAbsolute(PointF());
  }

  // FIXME: Should this exist? It is lossy but not obvious when called.
  PointF RenderObject::AbsoluteToLocal(const PointF &containerPoint,
                                       EnumSet<MapCoordinatesMode> mode) const noexcept
  {
    TransformState transformState(TransformState::TransformDirection::UnapplyInverseTransform,
                                  containerPoint);
    MapAbsoluteToLocalPoint(mode, transformState);

    return transformState.MappedPoint();
  }

  QuadF RenderObject::AbsoluteToLocalQuad(const QuadF &quad, EnumSet<MapCoordinatesMode> mode) const noexcept
  {
    TransformState transformState(TransformState::TransformDirection::UnapplyInverseTransform,
                                  quad.BoundingBox().Center(), quad);
    MapAbsoluteToLocalPoint(mode, transformState);
    return transformState.MappedQuad();
  }

  void RenderObject::MapLocalToContainer(const RenderLayerModelObject *ancestorContainer,
                                         TransformState &transformState, EnumSet<MapCoordinatesMode> mode,
                                         bool *wasFixed) const noexcept
  {
    if (ancestorContainer == this)
    {
      return;
    }

    auto *parent = Parent();
    if (!parent)
    {
      return;
    }

    // FIXME: this should call OffsetFromContainer to share code, but I'm not sure it's ever called.
    auto centerPoint = LayoutPoint(transformState.MappedPoint());
    if (auto *parentAsBox = DynamicDowncast<RenderBox>(*parent))
    {
      if (mode.contains(MapCoordinatesMode::ApplyContainerFlip))
      {
        if (parentAsBox->GetWritingMode().IsBlockFlipped())
        {
          transformState.Move(parentAsBox->FlipForWritingMode(LayoutPoint(transformState.MappedPoint()))
                              - centerPoint);
        }
        mode.Remove(MapCoordinatesMode::ApplyContainerFlip);
      }
      transformState.Move(-ToLayoutSize(LayoutPoint(parentAsBox->GetScrollPosition())));
    }

    parent->MapLocalToContainer(ancestorContainer, transformState, mode, wasFixed);
  }

  void RenderObject::MapAbsoluteToLocalPoint(EnumSet<MapCoordinatesMode> mode,
                                             TransformState &transformState) const noexcept
  {
    if (auto *parent = Parent())
    {
      parent->MapAbsoluteToLocalPoint(mode, transformState);
      if (auto *box = DynamicDowncast<RenderBox>(*parent))
      {
        transformState.Move(ToLayoutSize(LayoutPoint(box->GetScrollPosition())));
      }
    }
  }

  bool RenderObject::ShouldUseTransformFromContainer(const RenderElement *containerObject) const noexcept
  {
    if (IsTransformed())
    {
      return true;
    }
    if (HasLayer() && Downcast<RenderLayerModelObject>(*this).Layer()->AnchorScrollAdjustment())
    {
      return true;
    }
    if (containerObject && !containerObject->Style().Perspective().IsNone())
    {
      return containerObject == Parent();
    }
    return false;
  }

  // FIXME: Now that it's no longer passed a container maybe this should be renamed?
  void RenderObject::GetTransformFromContainer(const LayoutSize &offsetInContainer,
                                               TransformationMatrix &transform) const noexcept
  {
    transform.MakeIdentity();
    transform.Translate(offsetInContainer.Width().ToDouble(), offsetInContainer.Height().ToDouble());
    RenderLayer *layer = nullptr;
    if (HasLayer() && (layer = static_cast<const RenderLayerModelObject &>(*this).Layer())
        && layer->Transform())
    {
      transform *= layer->CurrentTransform();
    }

    auto *perspectiveObject = Parent();

    if (perspectiveObject && perspectiveObject->HasLayer()
        && !perspectiveObject->Style().Perspective().IsNone())
    {
      // Perpsective on the container affects us, so we have to factor it in here.
      auto perspectiveOrigin =
        static_cast<const RenderLayerModelObject &>(*perspectiveObject).Layer()->PerspectiveOrigin();

      TransformationMatrix perspectiveMatrix;
      perspectiveMatrix.ApplyPerspective(css::used::Perspective(perspectiveObject->Style()));

      transform.TranslateRight3d(-perspectiveOrigin.X(), -perspectiveOrigin.Y(), 0);
      transform = perspectiveMatrix * transform;
      transform.TranslateRight3d(perspectiveOrigin.X(), perspectiveOrigin.Y(), 0);
    }
  }

  void RenderObject::PushOntoTransformState(TransformState &transformState, EnumSet<MapCoordinatesMode> mode,
                                            const RenderLayerModelObject *repaintContainer,
                                            const RenderElement *container,
                                            const LayoutSize &offsetInContainer,
                                            bool containerSkipped) const noexcept
  {
    bool preserve3D = mode.contains(MapCoordinatesMode::UseTransforms) && ParticipatesInPreserve3D();
    auto accumulation = preserve3D ? TransformState::TransformAccumulation::AccumulateTransform
                                   : TransformState::TransformAccumulation::FlattenTransform;
    if (mode.contains(MapCoordinatesMode::UseTransforms) && ShouldUseTransformFromContainer(container))
    {
      TransformationMatrix matrix;
      GetTransformFromContainer(offsetInContainer, matrix);
      transformState.ApplyTransform(matrix, accumulation);
    }
    else
    {
      transformState.Move(offsetInContainer.Width(), offsetInContainer.Height(), accumulation);
    }

    if (containerSkipped)
    {
      // There can't be a transform between repaintContainer and container, because transforms create
      // containers, so it should be safe to just subtract the delta between the repaintContainer and
      // container.
      auto containerOffset = repaintContainer->OffsetFromAncestorContainer(*container);
      transformState.Move(-containerOffset.Width(), -containerOffset.Height(), accumulation);
    }
  }

  QuadF RenderObject::LocalToAbsoluteQuad(const QuadF &quad, EnumSet<MapCoordinatesMode> mode,
                                          bool *wasFixed) const noexcept
  {
    return LocalToContainerQuad(quad, nullptr, mode, wasFixed);
  }

  QuadF RenderObject::LocalToContainerQuad(const QuadF &localQuad, const RenderLayerModelObject *container,
                                           EnumSet<MapCoordinatesMode> mode, bool *wasFixed) const noexcept
  {
    // Track the point at the center of the quad's bounding box. As MapLocalToContainer() calls
    // OffsetFromContainer(), it will use that point as the reference point to decide which column's transform
    // to apply in multiple-column blocks.
    TransformState transformState(TransformState::TransformDirection::ApplyTransform,
                                  localQuad.BoundingBox().Center(), localQuad);
    mode.Add(MapCoordinatesMode::ApplyContainerFlip);
    MapLocalToContainer(container, transformState, mode, wasFixed);

    return transformState.MappedQuad();
  }

  PointF RenderObject::LocalToContainerPoint(const PointF &localPoint,
                                             const RenderLayerModelObject *container,
                                             EnumSet<MapCoordinatesMode> mode, bool *wasFixed) const noexcept
  {
    TransformState transformState(TransformState::TransformDirection::ApplyTransform, localPoint);
    mode.Add(MapCoordinatesMode::ApplyContainerFlip);
    MapLocalToContainer(container, transformState, mode, wasFixed);

    return transformState.MappedPoint();
  }

  LayoutSize RenderObject::OffsetFromContainer(KRYS_MAYBE_UNUSED const RenderElement &container,
                                               const LayoutPoint &, bool *offsetDependsOnPoint) const noexcept
  {
    krys_debug_assert(&container == Container());

    LayoutSize offset;
    if (auto *box = DynamicDowncast<RenderBox>(container))
    {
      offset -= ToLayoutSize(LayoutPoint(box->GetScrollPosition()));
    }

    if (offsetDependsOnPoint)
    {
      *offsetDependsOnPoint = Is<RenderFragmentedFlow>(container);
    }

    return offset;
  }

  LayoutSize RenderObject::OffsetFromAncestorContainer(const RenderElement &container) const noexcept
  {
    LayoutSize offset;
    LayoutPoint referencePoint;
    const RenderObject *currentContainer = this;
    do
    {
      auto *nextContainer = currentContainer->Container();
      krys_debug_assert(nextContainer); // This means we reached the top without finding container.
      if (!nextContainer)
      {
        break;
      }
      krys_debug_assert(!currentContainer->IsTransformed());
      auto currentOffset = currentContainer->OffsetFromContainer(*nextContainer, referencePoint);
      offset += currentOffset;
      referencePoint.Move(currentOffset);
      currentContainer = nextContainer;
    } while (currentContainer != &container);

    return offset;
  }

  bool RenderObject::ParticipatesInPreserve3D() const noexcept
  {
    return HasLayer()
           && static_cast<const RenderLayerModelObject &>(*this).Layer()->ParticipatesInPreserve3D();
  }

  namespace
  {
    KRYS_NODISCARD List<RectF>
      AbsoluteRectsForRangeInText(const dom::SimpleRange &range, Text &node,
                                  EnumSet<RenderObject::BoundingRectBehavior> behavior) noexcept
    {
      auto *renderer = node.Renderer();
      if (!renderer)
      {
        return {};
      }

      auto offsetRange = dom::CharacterDataOffsetRange(range, node);
      auto textQuads = renderer->AbsoluteQuadsForRange(static_cast<uint32>(offsetRange.Start),
                                                       static_cast<uint32>(offsetRange.End), behavior);

      if (behavior.contains(RenderObject::BoundingRectBehavior::RespectClipping))
      {
        auto absoluteClippedOverflowRect = RectF(renderer->AbsoluteClippedOverflowRectForRepaint());
        List<RectF> rects;
        for (auto &quad : textQuads)
        {
          auto clippedRect = Intersection(quad.BoundingBox(), absoluteClippedOverflowRect);
          if (!clippedRect.IsEmpty())
          {
            rects.push_back(clippedRect);
          }
        }
        return rects;
      }

      return BoundingBoxes(textQuads);
    }

    KRYS_NODISCARD RefPtr<Node> NodeAfter(const dom::BoundaryPoint &point) noexcept
    {
      if (auto node = dom::TreeTraversal::ChildAt(*point.Container, static_cast<uint32>(point.Offset + 1)))
      {
        return ShareRefPtr(node);
      }
      return ShareRefPtr(point.Container.get());
    }

    enum class CoordinateSpace : uint8
    {
      Client,
      Absolute,
    };

    KRYS_NODISCARD List<RectF>
      BorderAndTextRects(const dom::SimpleRange &range, CoordinateSpace space,
                         EnumSet<RenderObject::BoundingRectBehavior> behavior) noexcept
    {
      List<RectF> rects;

      (void)range.Start.GetDocument().UpdateLayoutIgnorePendingStylesheets();

      bool useVisibleBounds = behavior.contains(RenderObject::BoundingRectBehavior::UseVisibleBounds);
      auto *view = range.Start.GetDocument().View();
      // FIXME: The other behaviours, for editing.
      const auto *placement =
        view && space == CoordinateSpace::Client && behavior.empty() ? view->Placement() : nullptr;
      auto addPlaced = [&](const Node &node, const List<QuadF> &quads)
      {
        if (quads.empty())
        {
          return;
        }
        // SVG text is placed as its element.
        auto fragments = placement->FragmentsOf(node);
        const auto &placed =
          fragments.empty() ? placement->FragmentsOf(*node.ParentElement()).front() : fragments.front();
        const auto scale = view->AbsoluteToDocumentScaleFactor(placed.GeneratingBox().Style().UsedZoom());
        for (const auto &quad : quads)
        {
          auto rect = quad.BoundingBox();
          rect.Scale(scale);
          rects.push_back(rect);
        }
      };

      HashSet<const Element *> selectedElementsSet;
      for (auto &node : dom::IntersectingNodesWithDeprecatedZeroOffsetStartQuirk(range))
      {
        if (auto *element = DynamicDowncast<Element>(node))
        {
          selectedElementsSet.insert(element);
        }
      }

      // Don't include elements at the end of the range that are only partially selected.
      // FIXME: What about the start of the range? The asymmetry here does not make sense. Seems likely this
      // logic is not quite right in other respects, too.
      if (auto lastNode = NodeAfter(range.End))
      {
        auto *ancestor = DynamicDowncast<Element>(*lastNode);
        if (!ancestor)
        {
          ancestor = lastNode->ParentElement();
        }
        for (; ancestor; ancestor = ancestor->ParentElement())
        {
          selectedElementsSet.erase(ancestor);
        }
      }

      for (auto &node : dom::IntersectingNodesWithDeprecatedZeroOffsetStartQuirk(range))
      {
        auto *element = DynamicDowncast<Element>(node);
        if (element && selectedElementsSet.contains(element)
            && (useVisibleBounds || !node.ParentElement()
                || !selectedElementsSet.contains(node.ParentElement())))
        {
          if (placement)
          {
            addPlaced(node, placement->QuadsOf(node));
            continue;
          }
          auto *renderer = DynamicDowncast<RenderBoxModelObject>(element->Renderer());
          if (!renderer)
          {
            continue;
          }
          if (useVisibleBounds)
          {
            auto localBounds = renderer->BorderBoundingBox();
            auto rootClippedBounds = renderer->ComputeVisibleRectsInContainer(
              RenderObject::RepaintRects(localBounds), &renderer->View(),
              {.Options = {VisibleRectContext::Option::UseEdgeInclusiveIntersection,
                           VisibleRectContext::Option::ApplyCompositedClips,
                           VisibleRectContext::Option::ApplyCompositedContainerScrolls}});
            if (!rootClippedBounds)
            {
              continue;
            }
            auto snappedBounds = SnapRectToDevicePixels(rootClippedBounds->ClippedOverflowRect,
                                                        node.NodeDocument().DeviceScaleFactor());
            if (space == CoordinateSpace::Client)
            {
              node.NodeDocument().ConvertAbsoluteToClientRect(snappedBounds, renderer->Style());
            }
            rects.push_back(snappedBounds);
            continue;
          }

          List<QuadF> elementQuads;
          renderer->AbsoluteQuads(elementQuads);
          if (space == CoordinateSpace::Client)
          {
            node.NodeDocument().ConvertAbsoluteToClientQuads(elementQuads, renderer->Style());
          }
          auto boxes = BoundingBoxes(elementQuads);
          rects.insert(rects.end(), boxes.begin(), boxes.end());
        }
        else if (auto *textNode = DynamicDowncast<Text>(node))
        {
          if (placement)
          {
            auto offsets = dom::CharacterDataOffsetRange(range, node);
            addPlaced(node, placement->QuadsOfText(*textNode, offsets.Start, offsets.End));
          }
          else if (auto *renderer = textNode->Renderer())
          {
            auto clippedRects = AbsoluteRectsForRangeInText(range, *textNode, behavior);
            if (space == CoordinateSpace::Client)
            {
              node.NodeDocument().ConvertAbsoluteToClientRects(clippedRects, renderer->Style());
            }
            rects.insert(rects.end(), clippedRects.begin(), clippedRects.end());
          }
        }
      }

      if (behavior.contains(RenderObject::BoundingRectBehavior::IgnoreTinyRects))
      {
        std::erase_if(rects, [](const RectF &rect) { return rect.Area() <= 1; });
      }

      return rects;
    }
  }

  List<RectF> RenderObject::AbsoluteBorderAndTextRects(const dom::SimpleRange &range,
                                                       EnumSet<BoundingRectBehavior> behavior) noexcept
  {
    return BorderAndTextRects(range, CoordinateSpace::Absolute, behavior);
  }

  List<RectF> RenderObject::ClientBorderAndTextRects(const dom::SimpleRange &range) noexcept
  {
    return BorderAndTextRects(range, CoordinateSpace::Client, {});
  }

  List<QuadF> RenderObject::AbsoluteTextQuads(const dom::SimpleRange &range,
                                              EnumSet<BoundingRectBehavior> behavior) noexcept
  {
    List<QuadF> quads;
    for (auto &node : dom::IntersectingNodes(range))
    {
      auto *renderer = node.Renderer();
      if (!renderer)
      {
        continue;
      }
      if (auto *lineBreakRenderer = DynamicDowncast<RenderLineBreak>(*renderer);
          lineBreakRenderer && lineBreakRenderer->IsBR())
      {
        lineBreakRenderer->AbsoluteQuads(quads);
      }
      else if (auto *renderText = DynamicDowncast<RenderText>(*renderer))
      {
        auto offsetRange = dom::CharacterDataOffsetRange(range, node);
        auto textQuads = renderText->AbsoluteQuadsForRange(static_cast<uint32>(offsetRange.Start),
                                                           static_cast<uint32>(offsetRange.End), behavior);
        quads.insert(quads.end(), textQuads.begin(), textQuads.end());
      }
    }
    return quads;
  }

  RectI RenderObject::AbsoluteBoundingBoxRect(bool useTransforms, bool *wasFixed) const noexcept
  {
    if (useTransforms)
    {
      List<QuadF> quads;
      AbsoluteQuads(quads, wasFixed);
      return EnclosingRectI(UnitedBoundingBoxes(quads)).ToRectWithExtentsClippedToNumericLimits();
    }

    auto absPos = LocalToAbsolute(PointF(), {} /* ignore transforms */, wasFixed);
    List<LayoutRect> rects;
    BoundingRects(rects, FlooredLayoutPoint(absPos));

    if (rects.empty())
    {
      return RectI();
    }

    auto result = UnionRect(rects);
    return SnappedRectI(result).ToRectWithExtentsClippedToNumericLimits();
  }

  RectI RenderObject::AbsoluteBoundingBoxRectIgnoringTransforms() const noexcept
  {
    return AbsoluteBoundingBoxRect(false);
  }

  void RenderObject::AddAbsoluteRectForLayer(LayoutRect &result) noexcept
  {
    if (HasLayer())
    {
      result.Unite(LayoutRect(AbsoluteBoundingBoxRectIgnoringTransforms()));
    }

    auto *renderElement = DynamicDowncast<RenderElement>(*this);
    if (!renderElement)
    {
      return;
    }

    for (auto &child : ChildrenOfType<RenderObject>(*renderElement))
    {
      child.AddAbsoluteRectForLayer(result);
    }
  }

  LayoutRect RenderObject::PaintingRootRect(LayoutRect &topLevelRect) noexcept
  {
    LayoutRect result(AbsoluteBoundingBoxRectIgnoringTransforms());
    topLevelRect = result;
    if (auto *renderElement = DynamicDowncast<RenderElement>(*this))
    {
      for (auto &child : ChildrenOfType<RenderObject>(*renderElement))
      {
        child.AddAbsoluteRectForLayer(result);
      }
    }
    return result;
  }

  RenderView &RenderObject::View() const noexcept
  {
    return *GetDocument().GetRenderView();
  }

  FrameViewLayoutContext &RenderObject::LayoutContext() const noexcept
  {
    return View().FrameView().LayoutContext();
  }

  RenderElement *RenderObject::FirstNonAnonymousAncestor() const noexcept
  {
    auto *ancestor = Parent();
    while (ancestor && ancestor->IsAnonymous())
    {
      ancestor = ancestor->Parent();
    }
    return ancestor;
  }

  bool RenderObject::IsRooted() const noexcept
  {
    return IsDescendantOf(&View());
  }

  bool RenderObject::RenderTreeBeingDestroyed() const noexcept
  {
    return GetDocument().RenderTreeBeingDestroyed();
  }

  CachedImageClient &RenderObject::GetCachedImageClient() const noexcept
  {
    if (!_cachedImageClient)
    {
      _cachedImageClient = CreateUnique<CachedImageListener>(*const_cast<RenderObject *>(this));
    }
    return *_cachedImageClient;
  }

  void RenderObject::CachedImageListener::NotifyFinished(CachedResource &resource) noexcept
  {
    _renderer.NotifyFinished(resource);
  }

  void RenderObject::CachedImageListener::ImageChanged(CachedImage *image, const RectI *rect) noexcept
  {
    _renderer.ImageChanged(static_cast<WrappedImagePtr>(image), rect);
  }

  bool RenderObject::CachedImageListener::AllowsAnimation() const noexcept
  {
    return _renderer.AllowsAnimation();
  }

  bool RenderObject::CachedImageListener::CanDestroyDecodedData() const noexcept
  {
    return _renderer.CanDestroyDecodedData();
  }

  VisibleInViewportState RenderObject::CachedImageListener::ImageFrameAvailable(CachedImage &image,
                                                                                ImageAnimatingState state,
                                                                                const RectI *rect) noexcept
  {
    return _renderer.ImageFrameAvailable(image, state, rect);
  }

  void RenderObject::CachedImageListener::DidRemoveCachedImageClient(CachedImage &image) noexcept
  {
    _renderer.DidRemoveCachedImageClient(image);
  }

  void RenderObject::CachedImageListener::ImageContentChanged(CachedImage &image) noexcept
  {
    _renderer.ImageContentChanged(image);
  }

  void RenderObject::CachedImageListener::ScheduleRenderingUpdateForImage(CachedImage &image) noexcept
  {
    _renderer.ScheduleRenderingUpdateForImage(image);
  }

  bool RenderObject::CachedImageListener::UseSystemDarkAppearance() const noexcept
  {
    auto *frame = _renderer.GetDocument().Frame();
    return frame && frame->UseDarkAppearance();
  }

  void RenderObject::ScheduleRenderingUpdateForImage(CachedImage &) noexcept
  {
    if (auto *frame = GetDocument().Frame())
    {
      frame->ScheduleRenderingUpdate({RenderingUpdateStep::Images});
    }
  }

  VisibleInViewportState RenderObject::ImageFrameAvailable(CachedImage &image, ImageAnimatingState,
                                                           const RectI *changeRect) noexcept
  {
    ImageChanged(static_cast<WrappedImagePtr>(&image), changeRect);
    return VisibleInViewportState::No;
  }

#pragma region Repaint

  namespace
  {
    KRYS_NODISCARD bool CanRelyOnAncestorLayerFullRepaint(const RenderObject &rendererToRepaint,
                                                          const RenderLayer &ancestorLayer) noexcept
    {
      auto *renderElement = DynamicDowncast<RenderElement>(rendererToRepaint);
      if (!renderElement || !renderElement->HasSelfPaintingLayer())
      {
        return true;
      }
      return ancestorLayer.Renderer().HasNonVisibleOverflow();
    }

    KRYS_NODISCARD bool FullRepaintIsScheduled(const RenderObject &renderer) noexcept
    {
      if (!renderer.View().UsesCompositing())
      {
        return false;
      }
      for (auto *ancestorLayer = renderer.EnclosingLayer(); ancestorLayer;
           ancestorLayer = ancestorLayer->PaintOrderParent())
      {
        if (ancestorLayer->NeedsFullRepaint())
        {
          return CanRelyOnAncestorLayerFullRepaint(renderer, *ancestorLayer);
        }
      }
      return false;
    }
  }

  auto RenderObject::ContainerForRepaint() const noexcept -> RepaintContainerStatus
  {
    const RenderLayerModelObject *repaintContainer = nullptr;
    auto fullRepaintAlreadyScheduled = false;

    if (View().UsesCompositing())
    {
      if (auto *enclosingLayer = EnclosingLayer())
      {
        auto compLayerStatus = enclosingLayer->EnclosingCompositingLayerForRepaint();
        if (compLayerStatus.Layer)
        {
          repaintContainer = &compLayerStatus.Layer->Renderer();
          fullRepaintAlreadyScheduled = compLayerStatus.FullRepaintAlreadyScheduled
                                        && CanRelyOnAncestorLayerFullRepaint(*this, *compLayerStatus.Layer);
        }
      }
    }

    // If we have a flow thread, then we need to do individual repaints within the RenderFragmentContainers
    // instead. If we have already found a repaint container then we will repaint into that container only if
    // it is part of the same flow thread. Otherwise we will need to catch the repaint call and send it to the
    // flow thread.
    if (auto *parentRenderFragmentedFlow = EnclosingFragmentedFlow())
    {
      auto *repaintContainerFragmentedFlow =
        repaintContainer ? repaintContainer->EnclosingFragmentedFlow() : nullptr;
      if (!repaintContainerFragmentedFlow || repaintContainerFragmentedFlow != parentRenderFragmentedFlow)
      {
        repaintContainer = parentRenderFragmentedFlow;
      }
    }
    // Layers with filters aren't repaint containers: repaints inside them grow to what the filter paints
    // (RepaintUsingContainer).
    return {fullRepaintAlreadyScheduled, repaintContainer};
  }

  void RenderObject::PropagateRepaintToParentWithOutlineAutoIfNeeded(
    const RenderLayerModelObject &repaintContainer, const LayoutRect &repaintRect) const noexcept
  {
    if (!HasOutlineAutoAncestor())
    {
      return;
    }

    // FIXME: We should really propagate only when the child renderer sticks out.
    bool repaintRectNeedsConverting = false;
    // Issue repaint on the renderer with outline: auto.
    for (const auto *renderer = this; renderer; renderer = renderer->Parent())
    {
      // A spanner continues up from its placeholder, where it is in the flow.
      const auto *originalRenderer = renderer;
      if (auto *previousMultiColumnSet = DynamicDowncast<RenderMultiColumnSet>(renderer->PreviousSibling());
          previousMultiColumnSet && !renderer->IsRenderMultiColumnSet() && !renderer->IsLegend())
      {
        auto *placeholder = previousMultiColumnSet->MultiColumnFlow()->FindColumnSpannerPlaceholder(
          Downcast<RenderBox>(*renderer));
        krys_debug_assert(placeholder);
        renderer = placeholder;
      }

      bool rendererHasOutlineAutoAncestor =
        renderer->HasOutlineAutoAncestor() || originalRenderer->HasOutlineAutoAncestor();
      krys_debug_assert(rendererHasOutlineAutoAncestor
                        || originalRenderer->OutlineStyleForRepaint().OutlineStyle()
                             == css::computed::OutlineStyle::Auto);
      if (originalRenderer == &repaintContainer && rendererHasOutlineAutoAncestor)
      {
        repaintRectNeedsConverting = true;
      }
      if (rendererHasOutlineAutoAncestor)
      {
        continue;
      }
      // Issue repaint on the correct repaint container.
      LayoutRect adjustedRepaintRect = repaintRect;
      adjustedRepaintRect.Inflate(
        LayoutUnit {css::used::OutlineSize(originalRenderer->OutlineStyleForRepaint())});
      if (!repaintRectNeedsConverting)
      {
        repaintContainer.RepaintRectangle(adjustedRepaintRect);
      }
      else if (auto *rendererWithOutline = DynamicDowncast<RenderLayerModelObject>(*originalRenderer))
      {
        adjustedRepaintRect = LayoutRect(
          repaintContainer.LocalToContainerQuad(QuadF(RectF(adjustedRepaintRect)), rendererWithOutline)
            .BoundingBox());
        rendererWithOutline->RepaintRectangle(adjustedRepaintRect);
      }
      return;
    }
    krys_debug_assert(false);
  }

  void RenderObject::RepaintUsingContainer(const RenderLayerModelObject *repaintContainer,
                                           const LayoutRect &rect, bool shouldClipToLayer) const noexcept
  {
    if (rect.IsEmpty())
    {
      return;
    }

    if (!repaintContainer)
    {
      repaintContainer = &View();
    }

    if (auto *fragmentedFlow = DynamicDowncast<RenderFragmentedFlow>(*repaintContainer))
    {
      fragmentedFlow->RepaintRectangleInFragments(rect);
      return;
    }

    PropagateRepaintToParentWithOutlineAutoIfNeeded(*repaintContainer, rect);

    if (repaintContainer->IsRenderView() && !View().IsComposited())
    {
      krys_debug_assert(repaintContainer == &View());
      // A filter that moves pixels paints from all it filters, so a change inside it repaints all of it.
      auto repaintRect = rect;
      for (auto *layer = EnclosingLayer(); layer; layer = layer->Parent())
      {
        if (layer->FilterMovesPixels())
        {
          repaintRect.Unite(layer->AbsoluteFilterRepaintRect());
        }
      }
      View().RepaintViewRectangle(repaintRect);
      return;
    }

    if (View().UsesCompositing())
    {
      krys_debug_assert(repaintContainer->IsComposited());
      if (auto *layer = repaintContainer->Layer())
      {
        layer->SetBackingNeedsRepaintInRect(rect, shouldClipToLayer
                                                    ? GraphicsLayerShouldClipToLayer::Clip
                                                    : GraphicsLayerShouldClipToLayer::DoNotClip);
      }
    }
  }

  void RenderObject::IssueRepaint(Maybe<LayoutRect> partialRepaintRect,
                                  KRYS_MAYBE_UNUSED ClipRepaintToLayer clipRepaintToLayer,
                                  ForceRepaint forceRepaint,
                                  Maybe<LayoutBoxExtent> additionalRepaintOutsets) const noexcept
  {
    auto repaintContainer = ContainerForRepaint();
    if (!repaintContainer.Renderer)
    {
      repaintContainer = {FullRepaintIsScheduled(*this), &View()};
    }

    if (repaintContainer.FullRepaintIsScheduled && forceRepaint == ForceRepaint::No)
    {
      return;
    }

    LayoutRect repaintRect;

    if (partialRepaintRect)
    {
      repaintRect = ComputeRectForRepaint(*partialRepaintRect, repaintContainer.Renderer);
      if (additionalRepaintOutsets)
      {
        Expand(repaintRect, *additionalRepaintOutsets);
      }
    }
    else
    {
      repaintRect = ClippedOverflowRectForRepaint(repaintContainer.Renderer);
    }

    RepaintUsingContainer(repaintContainer.Renderer, repaintRect,
                          clipRepaintToLayer == ClipRepaintToLayer::Yes);
  }

  void RenderObject::Repaint(ForceRepaint forceRepaint) const noexcept
  {
    // Don't repaint if we're unrooted (note that view() still returns the view when unrooted)
    if (!IsRooted())
    {
      return;
    }

    IssueRepaint(null, ClipRepaintToLayer::No, forceRepaint);
  }

  void RenderObject::RepaintRectangle(const LayoutRect &repaintRect, bool shouldClipToLayer) const noexcept
  {
    RepaintRectangle(repaintRect, shouldClipToLayer ? ClipRepaintToLayer::Yes : ClipRepaintToLayer::No,
                     ForceRepaint::No);
  }

  void RenderObject::RepaintRectangle(const LayoutRect &repaintRect, ClipRepaintToLayer shouldClipToLayer,
                                      ForceRepaint forceRepaint,
                                      Maybe<LayoutBoxExtent> additionalRepaintOutsets) const noexcept
  {
    if (!IsRooted())
    {
      return;
    }

    // FIXME: layoutDelta needs to be applied in parts before/after transforms and
    // repaint containers. https://bugs.webkit.org/show_bug.cgi?id=23308
    auto dirtyRect = repaintRect;
    dirtyRect.Move(View().FrameView().LayoutContext().LayoutDelta());
    IssueRepaint(dirtyRect, shouldClipToLayer, forceRepaint, additionalRepaintOutsets);
  }

  void RenderObject::RepaintSlowRepaintObject() const noexcept
  {
    if (!IsRooted())
    {
      return;
    }

    const auto *repaintContainer = ContainerForRepaint().Renderer;

    bool shouldClipToLayer = true;
    RectI repaintRect;
    // If this is the root background, we need to check if there is an extended background rect. If
    // there is, then we should not allow painting to clip to the layer size.
    if (IsDocumentElementRenderer() || IsBody())
    {
      shouldClipToLayer = !View().FrameView().HasExtendedBackgroundRectForPainting();
      repaintRect = SnappedRectI(View().BackgroundRect());
    }
    else
    {
      repaintRect = SnappedRectI(ClippedOverflowRectForRepaint(repaintContainer));
    }

    RepaintUsingContainer(repaintContainer, LayoutRect(repaintRect), shouldClipToLayer);
  }

  LayoutRect RenderObject::AbsoluteClippedOverflowRectForRepaint() const noexcept
  {
    return ClippedOverflowRect(nullptr, VisibleRectContextForRepaint());
  }

  LayoutRect RenderObject::AbsoluteClippedOverflowRectForSpatialNavigation() const noexcept
  {
    return ClippedOverflowRect(nullptr, VisibleRectContextForSpatialNavigation());
  }

  LayoutRect RenderObject::AbsoluteClippedOverflowRectForRenderTreeAsText() const noexcept
  {
    return ClippedOverflowRect(nullptr, VisibleRectContextForRenderTreeAsText());
  }

  RectI RenderObject::PixelSnappedAbsoluteClippedOverflowRect() const noexcept
  {
    return SnappedRectI(AbsoluteClippedOverflowRectForRepaint());
  }

  LayoutRect
    RenderObject::ClippedOverflowRectForRepaint(const RenderLayerModelObject *repaintContainer) const noexcept
  {
    return ClippedOverflowRect(repaintContainer, VisibleRectContextForRepaint());
  }

  LayoutRect RenderObject::RectWithOutlineForRepaint(const RenderLayerModelObject *repaintContainer,
                                                     LayoutUnit outlineWidth) const noexcept
  {
    LayoutRect r(ClippedOverflowRectForRepaint(repaintContainer));
    r.Inflate(outlineWidth);
    return r;
  }

  LayoutRect RenderObject::OutlineBoundsForRepaint(const RenderLayerModelObject *) const noexcept
  {
    return {};
  }

  auto RenderObject::LocalRectsForRepaint(RepaintOutlineBounds) const noexcept -> RepaintRects
  {
    krys_debug_assert(false);
    return {};
  }

  auto RenderObject::RectsForRepaintingAfterLayout(const RenderLayerModelObject *repaintContainer,
                                                   RepaintOutlineBounds repaintOutlineBounds) const noexcept
    -> RepaintRects
  {
    auto localRects = LocalRectsForRepaint(repaintOutlineBounds);
    if (localRects.ClippedOverflowRect.IsEmpty())
    {
      return {};
    }

    auto result = ComputeRects(localRects, repaintContainer, VisibleRectContextForRepaint());
    if (result.OutlineBoundsRect)
    {
      result.OutlineBoundsRect =
        LayoutRect(SnapRectToDevicePixels(*result.OutlineBoundsRect, GetDocument().DeviceScaleFactor()));
    }

    return result;
  }

  LayoutRect RenderObject::ClippedOverflowRect(const RenderLayerModelObject *repaintContainer,
                                               VisibleRectContext context) const noexcept
  {
    auto repaintRects = LocalRectsForRepaint(RepaintOutlineBounds::No);
    if (repaintRects.ClippedOverflowRect.IsEmpty())
    {
      return {};
    }

    return ComputeRects(repaintRects, repaintContainer, krys::move(context)).ClippedOverflowRect;
  }

  auto RenderObject::ComputeRects(const RepaintRects &rects, const RenderLayerModelObject *repaintContainer,
                                  VisibleRectContext context) const noexcept -> RepaintRects
  {
    auto result = ComputeVisibleRectsInContainer(rects, repaintContainer, krys::move(context));
    krys_assert(result.has_value());
    return *result;
  }

  LayoutRect
    RenderObject::ComputeRectForRepaint(const LayoutRect &rect,
                                        const RenderLayerModelObject *repaintContainer) const noexcept
  {
    return ComputeRects(RepaintRects {rect}, repaintContainer, VisibleRectContextForRepaint())
      .ClippedOverflowRect;
  }

  RectF RenderObject::ComputeRectFForRepaint(const RectF &rect,
                                             const RenderLayerModelObject *repaintContainer) const noexcept
  {
    auto result = ComputeFloatVisibleRectInContainer(rect, repaintContainer, VisibleRectContextForRepaint());
    krys_assert(result.has_value());
    return *result;
  }

  auto RenderObject::ComputeVisibleRectsInContainer(
    const RepaintRects &rects, const RenderLayerModelObject *container,
    // NOLINTNEXTLINE(performance-unnecessary-value-param): overrides change their copy.
    VisibleRectContext context) const noexcept -> Maybe<RepaintRects>
  {
    if (container == this)
    {
      return rects;
    }

    auto *parent = Parent();
    if (!parent)
    {
      return rects;
    }

    auto adjustedRects = rects;
    if (parent->HasNonVisibleOverflow())
    {
      bool isEmpty = !Downcast<RenderLayerModelObject>(*parent).ApplyCachedClipAndScrollPosition(
        adjustedRects, container, context);
      if (isEmpty)
      {
        if (context.Options.contains(VisibleRectContext::Option::UseEdgeInclusiveIntersection))
        {
          return null;
        }
        return adjustedRects;
      }
    }
    return parent->ComputeVisibleRectsInContainer(adjustedRects, container, context);
  }

  Maybe<RectF> RenderObject::ComputeFloatVisibleRectInContainer(
    const RectF &, const RenderLayerModelObject *,
    // NOLINTNEXTLINE(performance-unnecessary-value-param): overrides change their copy.
    VisibleRectContext) const noexcept
  {
    krys_debug_assert(false);
    return RectF();
  }

  VisibleRectContext RenderObject::VisibleRectContextForRepaint() noexcept
  {
    return {.HasPositionFixedDescendant = false,
            .DirtyRectIsFlipped = false,
            .DescendantNeedsEnclosingRectI = false,
            .Options = {VisibleRectContext::Option::ApplyContainerClip,
                        VisibleRectContext::Option::ApplyCompositedContainerScrolls}};
  }

  VisibleRectContext RenderObject::VisibleRectContextForSpatialNavigation() noexcept
  {
    return {.HasPositionFixedDescendant = false,
            .DirtyRectIsFlipped = false,
            .DescendantNeedsEnclosingRectI = false,
            .Options = {VisibleRectContext::Option::ApplyContainerClip,
                        VisibleRectContext::Option::ApplyCompositedContainerScrolls,
                        VisibleRectContext::Option::ApplyCompositedClips}};
  }

  VisibleRectContext RenderObject::VisibleRectContextForRenderTreeAsText() noexcept
  {
    return {.HasPositionFixedDescendant = false,
            .DirtyRectIsFlipped = false,
            .DescendantNeedsEnclosingRectI = false,
            .Options = {VisibleRectContext::Option::ApplyContainerClip,
                        VisibleRectContext::Option::ApplyCompositedContainerScrolls,
                        VisibleRectContext::Option::ApplyCompositedClips,
                        VisibleRectContext::Option::CalculateAccurateRepaintRect}};
  }

  bool RenderObject::HasSelfPaintingLayer() const noexcept
  {
    if (!HasLayer())
    {
      return false;
    }
    auto *layer = Downcast<RenderLayerModelObject>(*this).Layer();
    return layer && layer->IsSelfPaintingLayer();
  }

  bool RenderObject::HasOutlineAutoAncestor() const noexcept
  {
    return HasRareData() && GetRareData().HasOutlineAutoAncestor;
  }

  void RenderObject::SetHasOutlineAutoAncestor(bool hasOutlineAutoAncestor) noexcept
  {
    if (hasOutlineAutoAncestor || HasRareData())
    {
      EnsureRareData().HasOutlineAutoAncestor = hasOutlineAutoAncestor;
    }
  }

  void RenderObject::SetLayerNeedsFullRepaint() noexcept
  {
    krys_debug_assert(HasLayer());
    Downcast<RenderLayerModelObject>(*this).Layer()->SetRepaintStatus(RepaintStatus::NeedsFullRepaint);
  }

  void RenderObject::SetLayerNeedsFullRepaintForOutOfFlowMovementLayout() noexcept
  {
    krys_debug_assert(HasLayer());
    Downcast<RenderLayerModelObject>(*this).Layer()->SetRepaintStatus(
      RepaintStatus::NeedsFullRepaintForOutOfFlowMovementLayout);
  }

  void RenderObject::RepaintRects::EncloseToRectsI() noexcept
  {
    ClippedOverflowRect = LayoutRect(EnclosingRectI(ClippedOverflowRect));
    if (OutlineBoundsRect)
    {
      *OutlineBoundsRect = LayoutRect(EnclosingRectI(*OutlineBoundsRect));
    }
  }

  void RenderObject::RepaintRects::FlipForWritingMode(LayoutSize containerSize,
                                                      bool isHorizontalWritingMode) noexcept
  {
    if (isHorizontalWritingMode)
    {
      ClippedOverflowRect.SetY(containerSize.Height() - ClippedOverflowRect.MaxY());
      if (OutlineBoundsRect)
      {
        OutlineBoundsRect->SetY(containerSize.Height() - OutlineBoundsRect->MaxY());
      }
    }
    else
    {
      ClippedOverflowRect.SetX(containerSize.Width() - ClippedOverflowRect.MaxX());
      if (OutlineBoundsRect)
      {
        OutlineBoundsRect->SetX(containerSize.Width() - OutlineBoundsRect->MaxX());
      }
    }
  }

  void RenderObject::RepaintRects::Transform(const TransformationMatrix &matrix) noexcept
  {
    ClippedOverflowRect = MapRect(matrix, ClippedOverflowRect);
    if (OutlineBoundsRect)
    {
      *OutlineBoundsRect = MapRect(matrix, *OutlineBoundsRect);
    }
  }

  void RenderObject::RepaintRects::Transform(const TransformationMatrix &matrix,
                                             float deviceScaleFactor) noexcept
  {
    bool identicalRects = OutlineBoundsRect && *OutlineBoundsRect == ClippedOverflowRect;
    ClippedOverflowRect =
      LayoutRect(EncloseRectToDevicePixels(MapRect(matrix, ClippedOverflowRect), deviceScaleFactor));
    if (identicalRects)
    {
      *OutlineBoundsRect = ClippedOverflowRect;
    }
    else if (OutlineBoundsRect)
    {
      *OutlineBoundsRect =
        LayoutRect(EncloseRectToDevicePixels(MapRect(matrix, *OutlineBoundsRect), deviceScaleFactor));
    }
  }

#pragma endregion

  void RenderObject::WillBeDestroyed() noexcept
  {
    krys_debug_assert(!_parent);

    if (auto *cache = GetDocument().ExistingAXObjectCache())
    {
      cache->Remove(*this);
    }

    RemoveRareData();

    if (auto *node = GetNode())
    {
      krys_debug_assert(!node->Renderer() || node->Renderer() == this);
      if (node->Renderer() == this)
      {
        node->SetRenderer(nullptr);
      }
    }

    View().WillDestroyRenderer();
  }

  void RenderObject::SetFragmentedFlowStateIncludingDescendants(
    FragmentedFlowState state, SkipDescendentFragmentedFlow skipDescendentFragmentedFlow) noexcept
  {
    SetFragmentedFlowState(state);

    auto *renderElement = DynamicDowncast<RenderElement>(*this);
    if (!renderElement)
    {
      return;
    }

    for (auto &child : ChildrenOfType<RenderObject>(*renderElement))
    {
      // If the child is a fragmentation context it already updated the descendants flag accordingly.
      if (child.IsRenderFragmentedFlow() && skipDescendentFragmentedFlow == SkipDescendentFragmentedFlow::Yes)
      {
        continue;
      }
      if (child.IsOutOfFlowPositioned())
      {
        // Fragmented status propagation stops at out-of-flow boundary.
        auto *containingBlock = child.ContainingBlock();
        krys_debug_assert(containingBlock);
        if (!containingBlock || containingBlock->GetFragmentedFlowState() != FragmentedFlowState::InsideFlow)
        {
          continue;
        }
      }
      krys_debug_assert(skipDescendentFragmentedFlow == SkipDescendentFragmentedFlow::No
                        || state != child.GetFragmentedFlowState());
      child.SetFragmentedFlowStateIncludingDescendants(state, skipDescendentFragmentedFlow);
    }
  }

  RenderObject::FragmentedFlowState
    RenderObject::ComputedFragmentedFlowState(const RenderObject &renderer) noexcept
  {
    if (!renderer.Parent())
    {
      return renderer.GetFragmentedFlowState();
    }

    if (renderer.IsRenderMultiColumnFlow())
    {
      // Multicolumn flows do not inherit the flow state.
      return FragmentedFlowState::InsideFlow;
    }

    if (renderer.IsRenderText())
    {
      return renderer.Parent()->GetFragmentedFlowState();
    }
    if (renderer.IsRenderSVGBlock() || renderer.IsRenderSVGInline()
        || renderer.IsLegacyRenderSVGModelObject())
    {
      // ContainingBlock() skips svg boundary (SVG root is a RenderReplaced).
      if (const auto *svgRoot = SVGRenderSupport::FindTreeRootObject(Downcast<RenderElement>(renderer)))
      {
        return svgRoot->GetFragmentedFlowState();
      }
      return FragmentedFlowState::NotInsideFlow;
    }
    if (auto *container = renderer.Container())
    {
      return container->GetFragmentedFlowState();
    }
    // Splitting lines or doing continuation, so just keep the current state.
    return renderer.GetFragmentedFlowState();
  }

  void RenderObject::InitializeFragmentedFlowStateOnInsertion() noexcept
  {
    krys_debug_assert(Parent());

    // A RenderFragmentedFlow is always considered to be inside itself, so it never has to change its state in
    // response to parent changes.
    if (IsRenderFragmentedFlow())
    {
      return;
    }

    auto computedState = ComputedFragmentedFlowState(*this);
    if (GetFragmentedFlowState() == computedState)
    {
      return;
    }

    SetFragmentedFlowStateIncludingDescendants(computedState, SkipDescendentFragmentedFlow::No);
  }

  void RenderObject::ResetFragmentedFlowStateOnRemoval() noexcept
  {
    krys_debug_assert(!RenderTreeBeingDestroyed());

    if (GetFragmentedFlowState() == FragmentedFlowState::NotInsideFlow)
    {
      return;
    }

    if (auto *renderElement = DynamicDowncast<RenderElement>(*this))
    {
      renderElement->RemoveFromRenderFragmentedFlow();
      return;
    }

    SetFragmentedFlowStateIncludingDescendants(FragmentedFlowState::NotInsideFlow);
  }

  RenderFragmentedFlow *RenderObject::LocateEnclosingFragmentedFlow() const noexcept
  {
    auto *containingBlock = ContainingBlock();
    return containingBlock ? containingBlock->EnclosingFragmentedFlow() : nullptr;
  }

  void RenderObject::WillBeRemovedFromTree() noexcept
  {
    // FIXME: We should ASSERT(isRooted()) but we have some out-of-order removals which would need to be fixed
    // first.
    // Update cached boundaries in SVG renderers, if a child is removed.
    Parent()->InvalidateCachedBoundaries();
  }

  void RenderObject::Destroy() noexcept
  {
    krys_assert(!_parent);
    krys_assert(!_next);
    krys_assert(!_previous);
    krys_assert(!_isBeingDestroyed);

    _isBeingDestroyed = true;

    WillBeDestroyed();

    // FIXME: Widget renderers are reference counted, once there are any.
    delete this;
  }

  Document &RenderObject::GetDocument() const noexcept
  {
    return _node.NodeDocument();
  }

  DocumentOrShadowRoot &RenderObject::TreeScopeForSVGReferences() const noexcept
  {
    return _node.TreeScopeForSVGReferences();
  }

  WritingMode RenderObject::GetWritingMode() const noexcept
  {
    return Style().GetWritingMode();
  }

  const css::ComputedStyle &RenderObject::Style() const noexcept
  {
    if (IsRenderText())
    {
      krys_debug_assert(_parent);
      return _parent->Style();
    }
    return static_cast<const RenderElement &>(*this).Style();
  }

#pragma region Layout bits

  static bool IsLayoutBoundary(const RenderElement &renderer) noexcept
  {
    // FIXME: In future it may be possible to broaden these conditions in order to improve performance.
    if (renderer.IsRenderView())
    {
      return true;
    }

    const auto &style = renderer.Style();
    if (auto *textControl = DynamicDowncast<RenderTextControl>(renderer))
    {
      if (!textControl->IsFlexItem() && !textControl->IsGridItem()
          && style.FieldSizing() != css::computed::FieldSizing::Content)
      {
        // Flexing type of layout systems may compute different size than what input's preferred width is
        // which won't happen unless they run their layout as well.
        return true;
      }
    }

    if (renderer.ShouldApplyLayoutContainment() && renderer.ShouldApplySizeContainment())
    {
      return true;
    }

    if (renderer.IsLegacyRenderSVGRoot())
    {
      return true;
    }

    if (!renderer.HasNonVisibleOverflow())
    {
      // While createsNewFormattingContext (a few lines below) covers this case, overflow visible is a super
      // common value so we should be able to bail out here fast.
      return false;
    }

    if (style.Width().IsIntrinsicOrAuto() || style.Height().IsIntrinsicOrAuto()
        || style.Height().IsPercentOrCalculated())
    {
      return false;
    }

    // Table parts can't be relayout roots since the table is responsible for layouting all the parts.
    if (renderer.IsTablePart())
    {
      return false;
    }

    if (auto *renderBlock = DynamicDowncast<RenderBlock>(renderer);
        !renderBlock || !renderBlock->CreatesNewFormattingContext())
    {
      return false;
    }

    return true;
  }

  void RenderObject::ClearNeedsLayout(HadSkippedLayout hadSkippedLayout) noexcept
  {
    // FIXME: Consider not setting the "ever had layout" bit to true when "hadSkippedLayout"
    SetEverHadLayout();
    SetHadSkippedLayout(hadSkippedLayout == HadSkippedLayout::Yes);

    if (HasLayer())
    {
      Downcast<RenderLayerModelObject>(*this).Layer()->SetSelfAndChildrenNeedPositionUpdate();
    }
    _stateFlags.Remove(StateFlag::NeedsLayout);
    SetOutOfFlowChildNeedsLayoutBit(false);
    SetNeedsSimplifiedNormalFlowLayoutBit(false);
    SetNormalChildNeedsLayoutBit(false);
    SetOutOfFlowChildNeedsStaticPositionLayoutBit(false);
    SetNeedsOutOfFlowMovementLayoutBit(false);
#if KRYS_DEBUG
    auto checkIfOutOfFlowDescendantsNeedLayout = [&](auto &renderBlock)
    {
      if (auto *outOfFlowDescendants = renderBlock.OutOfFlowBoxes())
      {
        for (auto *renderer : *outOfFlowDescendants)
        {
          krys_debug_assert(!renderer->NeedsLayout());
        }
      }
    };
    if (auto *renderBlock = DynamicDowncast<RenderBlock>(*this))
    {
      checkIfOutOfFlowDescendantsNeedLayout(*renderBlock);
    }
#endif
  }

  void RenderObject::ScheduleLayout(RenderElement *layoutRoot) noexcept
  {
    if (auto *renderView = DynamicDowncast<RenderView>(layoutRoot))
    {
      renderView->FrameView().LayoutContext().ScheduleLayout();
      return;
    }

    if (layoutRoot && layoutRoot->IsRooted())
    {
      layoutRoot->View().FrameView().LayoutContext().ScheduleSubtreeLayout(*layoutRoot);
    }
  }

  void RenderObject::MarkNodeForLayout(dom::LayoutMark mark) const noexcept
  {
    for (const auto *renderer = this; renderer; renderer = renderer->Parent())
    {
      if (auto *node = renderer->GetNode())
      {
        // An anonymous one's node only knows that its boxes are different.
        node->MarkForLayout(renderer == this ? mark : dom::LayoutMark::NeedsBoxes);
        return;
      }
    }
  }

  void RenderObject::SetNeedsLayout(MarkingBehavior markParents) noexcept
  {
    krys_debug_assert(!IsSetNeedsLayoutForbidden());
    if (SelfNeedsLayout())
    {
      return;
    }
    _stateFlags.Add(StateFlag::NeedsLayout);
    if (markParents == MarkingBehavior::MarkContainingBlockChain)
    {
      ScheduleLayout(MarkContainingBlocksForLayout());
    }
    if (HasLayer())
    {
      SetLayerNeedsFullRepaint();
    }
  }

  RenderElement *RenderObject::MarkContainingBlocksForLayout(RenderElement *layoutRoot) noexcept
  {
    krys_debug_assert(!IsSetNeedsLayoutForbidden());
    if (Is<RenderView>(*this))
    {
      return Downcast<RenderElement>(this);
    }

    RenderElement *ancestor = Container();

    bool simplifiedNormalFlowLayout =
      NeedsSimplifiedNormalFlowLayout() && !SelfNeedsLayout() && !NormalChildNeedsLayout();
    bool hasOutOfFlowPosition = IsOutOfFlowPositioned();

    while (ancestor)
    {
      // FIXME: Remove this once we remove the special cases for counters, quotes and mathml calling
      // setNeedsLayout during preferred width computation.
      SetLayoutNeededForbiddenScope layoutForbiddenScope(*ancestor, IsSetNeedsLayoutForbidden());

      // Don't mark the outermost object of an unrooted subtree. That object will be
      // marked when the subtree is added to the document.
      RenderElement *container = ancestor->Container();
      if (!container && !ancestor->IsRenderView())
      {
        // Internal render tree shuffle.
        return nullptr;
      }

      if (simplifiedNormalFlowLayout && ancestor->OverflowChangesMayAffectLayout())
      {
        simplifiedNormalFlowLayout = false;
      }

      if (hasOutOfFlowPosition)
      {
        bool willSkipRelativelyPositionedInlines = !ancestor->IsRenderBlock() || ancestor->IsAnonymousBlock();
        // Skip relatively positioned inlines and anonymous blocks to get to the enclosing RenderBlock.
        while (ancestor && (!ancestor->IsRenderBlock() || ancestor->IsAnonymousBlock()))
        {
          ancestor = ancestor->Container();
        }
        if (!ancestor || ancestor->OutOfFlowChildNeedsLayout())
        {
          return nullptr;
        }
        if (willSkipRelativelyPositionedInlines)
        {
          container = ancestor->Container();
        }
        ancestor->SetOutOfFlowChildNeedsLayoutBit(true);
        simplifiedNormalFlowLayout = true;
      }
      else if (simplifiedNormalFlowLayout)
      {
        if (ancestor->NeedsSimplifiedNormalFlowLayout())
        {
          return nullptr;
        }
        ancestor->SetNeedsSimplifiedNormalFlowLayoutBit(true);
      }
      else
      {
        if (ancestor->NormalChildNeedsLayout())
        {
          return nullptr;
        }
        ancestor->SetNormalChildNeedsLayoutBit(true);
      }
      krys_debug_assert(!ancestor->IsSetNeedsLayoutForbidden());

      if (layoutRoot)
      {
        // Having a valid layout root also mean we should not stop at layout boundaries.
        if (ancestor == layoutRoot)
        {
          return layoutRoot;
        }
      }
      else if (IsLayoutBoundary(*ancestor))
      {
        return ancestor;
      }

      if (auto *renderGrid = DynamicDowncast<RenderGrid>(container);
          renderGrid && renderGrid->IsExtrinsicallySized())
      {
        simplifiedNormalFlowLayout = true;
      }

      hasOutOfFlowPosition = ancestor->IsOutOfFlowPositioned();
      ancestor = container;
    }
    return nullptr;
  }

  void RenderObject::SetNeedsPreferredWidthsUpdate(MarkingBehavior markParents) noexcept
  {
    if (NeedsPreferredLogicalWidthsUpdate()
        && (!HasRareData() || !GetRareData().PreferredLogicalWidthsNeedUpdateIsMarkOnlyThis))
    {
      // Both this and our ancestor chain are already marked dirty.
      return;
    }

    _stateFlags.Add(StateFlag::PreferredLogicalWidthsNeedUpdate);
    if (IsOutOfFlowPositioned())
    {
      // A positioned object has no effect on the min/max width of its containing block ever. No need to mark
      // ancestor chain.
      return;
    }

    if (markParents == MarkingBehavior::MarkOnlyThis)
    {
      EnsureRareData().PreferredLogicalWidthsNeedUpdateIsMarkOnlyThis = true;
      return;
    }

    InvalidateContainerPreferredLogicalWidths();
    if (HasRareData())
    {
      EnsureRareData().PreferredLogicalWidthsNeedUpdateIsMarkOnlyThis = false;
    }
  }

  void RenderObject::InvalidateContainerPreferredLogicalWidths() noexcept
  {
    // In order to avoid pathological behavior when inlines are deeply nested, we do include them
    // in the chain that we mark dirty (even though they're kind of irrelevant).
    RenderElement *ancestor = IsRenderTableCell() ? ContainingBlock() : Container();
    while (ancestor)
    {
      if (ancestor->NeedsPreferredLogicalWidthsUpdate()
          && (!ancestor->HasRareData()
              || !ancestor->GetRareData().PreferredLogicalWidthsNeedUpdateIsMarkOnlyThis))
      {
        break;
      }
      // Don't invalidate the outermost object of an unrooted subtree. That object will be
      // invalidated when the subtree is added to the document.
      RenderElement *container =
        ancestor->IsRenderTableCell() ? ancestor->ContainingBlock() : ancestor->Container();
      if (!container && !ancestor->IsRenderView())
      {
        break;
      }

      ancestor->_stateFlags.Add(StateFlag::PreferredLogicalWidthsNeedUpdate);
      if (css::computed::IsOutOfFlow(ancestor->Style().Position()))
      {
        // A positioned object has no effect on the min/max width of its containing block ever.
        // We can optimize this case and not go up any further.
        break;
      }
      ancestor = container;
    }
  }

  auto RenderObject::GetRareDataMap() noexcept -> RareDataMap &
  {
    static RareDataMap map;
    return map;
  }

  auto RenderObject::GetRareData() const noexcept -> const RareData &
  {
    krys_debug_assert(HasRareData());
    return *GetRareDataMap().find(this)->second;
  }

  auto RenderObject::EnsureRareData() noexcept -> RareData &
  {
    _stateFlags.Add(StateFlag::HasRareData);
    auto &data = GetRareDataMap()[this];
    if (!data)
    {
      data = CreateUnique<RareData>();
    }
    return *data;
  }

  void RenderObject::RemoveRareData() noexcept
  {
    GetRareDataMap().erase(this);
    _stateFlags.Remove(StateFlag::HasRareData);
  }

  RenderObject::SetLayoutNeededForbiddenScope::SetLayoutNeededForbiddenScope(const RenderObject &renderObject,
                                                                             bool isForbidden) noexcept
      : _renderObject(renderObject), _preexistingForbidden(renderObject.IsSetNeedsLayoutForbidden())
  {
    _renderObject.SetNeedsLayoutIsForbidden(isForbidden);
  }

  RenderObject::SetLayoutNeededForbiddenScope::~SetLayoutNeededForbiddenScope() noexcept
  {
    _renderObject.SetNeedsLayoutIsForbidden(_preexistingForbidden);
  }

#pragma endregion

  bool RenderObject::HitTest(const HitTestRequest &request, HitTestResult &result,
                             const HitTestLocation &locationInContainer, const LayoutPoint &accumulatedOffset,
                             HitTestFilter hitTestFilter) noexcept
  {
    bool inside = false;
    if (hitTestFilter != HitTestSelf)
    {
      // First test the foreground layer (lines and inlines).
      inside = NodeAtPoint(request, result, locationInContainer, accumulatedOffset, HitTestForeground);

      // Test floats next.
      if (!inside)
      {
        inside = NodeAtPoint(request, result, locationInContainer, accumulatedOffset, HitTestFloat);
      }

      // Finally test to see if the mouse is in the background (within a child block's background).
      if (!inside)
      {
        inside =
          NodeAtPoint(request, result, locationInContainer, accumulatedOffset, HitTestChildBlockBackgrounds);
      }
    }

    // See if the mouse is inside us but not any of our descendants
    if (hitTestFilter != HitTestDescendants && !inside)
    {
      inside = NodeAtPoint(request, result, locationInContainer, accumulatedOffset, HitTestBlockBackground);
    }

    return inside;
  }

  Node *RenderObject::NodeForHitTest() const noexcept
  {
    auto *node = GetNode();
    // If we hit the anonymous renderers inside generated content we should
    // actually hit the generated content so walk up to the PseudoElement.
    if (!node && Parent() && Parent()->IsBeforeOrAfterContent())
    {
      for (auto *renderer = Parent(); renderer && !node; renderer = renderer->Parent())
      {
        node = renderer->GetElement();
      }
    }
    return node;
  }

  void RenderObject::UpdateHitTestResult(HitTestResult &result, const LayoutPoint &point) const noexcept
  {
    if (result.InnerNode())
    {
      return;
    }

    if (auto *node = NodeForHitTest())
    {
      result.SetInnerNode(node);
      if (!result.InnerNonSharedNode())
      {
        result.SetInnerNonSharedNode(node);
      }
      result.SetPseudoElementIdentifier(Style().GetPseudoElementIdentifier());
      result.SetLocalPoint(point);
    }
  }

  bool RenderObject::NodeAtPoint(const HitTestRequest &, HitTestResult &, const HitTestLocation &,
                                 const LayoutPoint &, HitTestAction) noexcept
  {
    return false;
  }
}
