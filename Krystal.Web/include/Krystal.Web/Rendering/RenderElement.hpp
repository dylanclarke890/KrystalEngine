/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2003-2022 Apple Inc. All rights reserved.
 * Copyright (C) 2010, 2012 Google Inc. All rights reserved.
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
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Time/MonotonicTime.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Image/ImageOrientation.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/StyleDifference.hpp"
#include "Krystal.Web/Rendering/RenderObject.hpp"
#include "Krystal.Web/Rendering/RenderPtr.hpp"

namespace krys::web::layout
{
  class ElementBox;
}

namespace krys::web::css
{
  struct PseudoElementIdentifier;
  class PseudoElementRequest;
}

namespace krys::web
{
  class BlendingKeyframes;
  class ContainerNode;
  class Element;
  struct GraphicsLayerAnimation;
  class RenderBlock;
  class RenderBoxModelObject;
  class RenderLayer;
  class StyleImage;

  struct PaintInfo;

  enum class RenderElementConstructBlockLevelRendererFor : uint8
  {
    Inline,
    ListItem,
    TableOrTablePart,
  };

  consteval RenderElementConstructBlockLevelRendererFor
    MaxEnumValue(RenderElementConstructBlockLevelRendererFor) noexcept
  {
    return RenderElementConstructBlockLevelRendererFor::TableOrTablePart;
  }

  /// @brief A renderer with its own style: an element's, or an anonymous box's.
  class RenderElement : public RenderObject
  {
    friend class RenderTreeBuilder;
    KRYS_NON_COPY_MOVABLE(RenderElement);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(RenderElement);

  private:
    css::ComputedStyle _style;
    RenderObject *_firstChild {nullptr};
    RenderObject *_lastChild {nullptr};
    bool _hasInitializedStyle {false};
    bool _hasCounterNodeMap {false};
    bool _isFirstLetter {false};
    bool _renderBlockHasMarginBeforeQuirk {false};
    bool _renderBlockHasMarginAfterQuirk {false};
    bool _renderBlockShouldForceRelayoutChildren {false};
    bool _renderBoxHasShapeOutsideInfo {false};
    bool _hasPausedImageAnimations {false};
    bool _hasCachedSVGResource {false};

  public:
    /// @brief Displays that get a block flow instead of their usual renderer.
    using ConstructBlockLevelRendererFor = RenderElementConstructBlockLevelRendererFor;

    ~RenderElement() noexcept override;

    /// @brief The renderer @p element gets with @p style, or null if @p style's display doesn't generate a
    /// box.
    /// @param rendererTypeOverride The displays that get a block flow instead.
    KRYS_NODISCARD static RenderPtr<RenderElement>
      CreateFor(Element &element, css::ComputedStyle &&style,
                EnumSet<ConstructBlockLevelRendererFor> rendererTypeOverride = {}) noexcept;

    /// @brief Whether @p content replaces an element's content with an image: it's exactly one image.
    KRYS_NODISCARD static bool IsContentDataSupported(const css::computed::Content &content) noexcept;

    KRYS_NODISCARD const css::ComputedStyle &Style() const noexcept
    {
      return _style;
    }

    KRYS_NODISCARD css::ComputedStyle &MutableStyle() noexcept
    {
      return _style;
    }

    KRYS_NODISCARD const css::ComputedStyle *ParentStyle() const noexcept
    {
      return !Parent() ? nullptr : &Parent()->Style();
    }

    KRYS_NODISCARD bool HasInitializedStyle() const noexcept
    {
      return _hasInitializedStyle;
    }

    KRYS_NODISCARD bool HasCounterNodeMap() const noexcept
    {
      return _hasCounterNodeMap;
    }

    void SetHasCounterNodeMap(bool f) noexcept
    {
      _hasCounterNodeMap = f;
    }

    /// @brief Whether this renders the `::first-letter` of a block.
    KRYS_NODISCARD bool IsFirstLetter() const noexcept
    {
      return _isFirstLetter;
    }

    void SetIsFirstLetter() noexcept
    {
      _isFirstLetter = true;
    }

    /// @brief Takes the style the renderer was created with as its first style.
    void InitializeStyle() noexcept;

    /// @brief Replaces the renderer's style, doing at least @p minimalStyleDifference of the work a style
    /// change needs.
    void SetStyle(css::ComputedStyle &&style, css::StyleDifferenceResult minimalStyleDifference =
                                                css::StyleDifferenceResult::Equal) noexcept;

    /// @brief The element rendered, or null for an anonymous box.
    KRYS_NODISCARD Element *GetElement() const noexcept;

    KRYS_NODISCARD layout::ElementBox *LayoutBox() noexcept;

    KRYS_NODISCARD const layout::ElementBox *LayoutBox() const noexcept;

    KRYS_NODISCARD RenderObject *FirstChild() const noexcept
    {
      return _firstChild;
    }

    KRYS_NODISCARD RenderObject *LastChild() const noexcept
    {
      return _lastChild;
    }

    KRYS_NODISCARD RenderObject *FirstInFlowChild() const noexcept;

    KRYS_NODISCARD RenderObject *LastInFlowChild() const noexcept;

    KRYS_NODISCARD RenderObject *FirstChildSlow() const noexcept final
    {
      return FirstChild();
    }

    KRYS_NODISCARD RenderObject *LastChildSlow() const noexcept final
    {
      return LastChild();
    }

    /// @brief Whether @p child, with @p style, may be a child of this renderer.
    KRYS_NODISCARD virtual bool IsChildAllowed(const RenderObject &,
                                               const css::ComputedStyle &) const noexcept
    {
      return true;
    }

    static void DidAttachChild(RenderObject &child, RenderObject *beforeChild) noexcept;

    void InsertedIntoTree() noexcept override;

    void WillBeRemovedFromTree() noexcept override;

    /// @brief Takes the element and its descendants out of their fragmented flows.
    void RemoveFromRenderFragmentedFlow() noexcept;

    /// @brief Drops the box info @p fragmentedFlow keeps for the element and its descendants, and the blocks'
    /// cached enclosing flows.
    virtual void ResetEnclosingFragmentedFlowAndChildInfoIncludingDescendants(
      RenderFragmentedFlow *fragmentedFlow) noexcept;

    KRYS_NODISCARD bool IsFixedPositioned() const noexcept;

    KRYS_NODISCARD bool IsAbsolutelyPositioned() const noexcept;

    KRYS_NODISCARD bool IsWritingModeRoot() const noexcept;

    KRYS_NODISCARD bool IsAnonymousForPercentageResolution() const noexcept
    {
      return IsAnonymous();
    }

    /// @see https://drafts.csswg.org/cssom-view/#dom-htmlelement-offsetparent
    KRYS_NODISCARD RenderBoxModelObject *OffsetParent() const noexcept;

    /// @brief Pushes the mapping from this renderer to its container (or @p ancestorToStopAt) onto
    /// @p geometryMap.
    /// @return The renderer the mapping is to, or null at the render view.
    virtual const RenderElement *PushMappingToContainer(const RenderLayerModelObject *ancestorToStopAt,
                                                        RenderGeometryMap &geometryMap) const noexcept;

    KRYS_NODISCARD bool IsHTMLMarquee() const noexcept;

    /// @brief How images drawn for the renderer are oriented: its `image-orientation`.
    // FIXME: An image element that doesn't allow the orientation to be overridden draws its image's
    // (allowsOrientationOverride, G7c).
    KRYS_NODISCARD img::ImageOrientation GetImageOrientation() const noexcept;

    /// @brief Whether the renderer can be seen at all: it's visible and its document's frame is on screen.
    KRYS_NODISCARD bool IsVisibleIgnoringGeometry() const noexcept;

    /// @brief Whether the renderer can be seen in @p documentRect, in document coordinates.
    KRYS_NODISCARD bool IsVisibleInDocumentRect(const RectI &documentRect) const noexcept;

    /// @brief Whether the renderer can be seen in its frame's visible content.
    KRYS_NODISCARD bool IsVisibleInViewport() const noexcept;

    /// @brief Whether the images of the renderer may animate.
    KRYS_NODISCARD bool AllowsAnimation() const noexcept override;

    /// @brief The renderer's style with its animations applied at their current time.
    KRYS_NODISCARD UniquePtr<css::ComputedStyle> AnimatedStyle() const noexcept;

    /// @brief Starts @p keyframes' animation on the renderer's composited layer, @p timeOffset seconds in.
    /// @return Whether the layer runs it.
    virtual bool StartAnimation(double /*timeOffset*/, const GraphicsLayerAnimation &,
                                const BlendingKeyframes &) noexcept
    {
      return false;
    }

    virtual void AnimationPaused(double /*timeOffset*/, const BlendingKeyframes &) noexcept
    {
    }

    virtual void AnimationFinished(const BlendingKeyframes &) noexcept
    {
    }

    virtual void TransformRelatedPropertyDidChange() noexcept
    {
    }

    virtual void SuspendAnimations(MonotonicTime::duration = {}) noexcept
    {
    }

    /// @brief Repaints the renderer and starts its paused @p cachedImage's animation if it's now visible in
    /// @p visibleRect.
    /// @return Whether it resumed.
    bool RepaintForPausedImageAnimationsIfNeeded(const RectI &visibleRect, CachedImage &cachedImage) noexcept;

    KRYS_NODISCARD bool HasPausedImageAnimations() const noexcept
    {
      return _hasPausedImageAnimations;
    }

    void SetHasPausedImageAnimations(bool b) noexcept
    {
      _hasPausedImageAnimations = b;
    }

    void SetHasCachedSVGResource(bool b) noexcept
    {
      _hasCachedSVGResource = b;
    }

    KRYS_NODISCARD bool HasCachedSVGResource() const noexcept
    {
      return _hasCachedSVGResource;
    }

    /// @brief Repaints only if the old and new rects differ: what changed between them, or both whole.
    /// @return Whether it repainted (or nothing needed it).
    bool RepaintAfterLayoutIfNeeded(const RenderLayerModelObject *repaintContainer,
                                    RequiresFullRepaint requiresFullRepaint, const RepaintRects &oldRects,
                                    const RepaintRects &newRects) noexcept;

    /// @brief Whether layout checks if the renderer needs repainting (a `LayoutRepainter`), rather than
    /// leaving it to its layer or a full repaint.
    KRYS_NODISCARD bool CheckForRepaintDuringLayout() const noexcept;

    /// @brief Whether the renderer is invisible and so is everything in its enclosing layer.
    KRYS_NODISCARD bool IsInsideEntirelyHiddenLayer() const noexcept;

    VisibleInViewportState ImageFrameAvailable(CachedImage &, ImageAnimatingState,
                                               const RectI *) noexcept override;

    void DidRemoveCachedImageClient(CachedImage &) noexcept override;

    KRYS_NODISCARD const css::ComputedStyle &FirstLineStyle() const noexcept;

    /// @brief Paints this renderer's @p paintInfo phase, at @p paintOffset (its container's position in the
    /// painting coordinates).
    virtual void Paint(PaintInfo &, const LayoutPoint &paintOffset) noexcept = 0;

    /// @brief Paints every phase at once, as though this renderer established its own stacking context (as
    /// inline blocks, flex items and grid items paint).
    void PaintOutline(PaintInfo &, const LayoutRect &) noexcept;

    void PaintAsInlineBlock(PaintInfo &, const LayoutPoint &childPoint) noexcept;

    /// @brief Lays out this renderer and its descendants that need layout.
    virtual void Layout() noexcept;

    void LayoutIfNeeded() noexcept;

    /// @brief Clears the layout bits of this renderer and its descendants, whose layout content-visibility
    /// skips.
    void ClearNeedsLayoutForSkippedContent() noexcept;

    void
      SetChildNeedsLayout(MarkingBehavior markParents = MarkingBehavior::MarkContainingBlockChain) noexcept;

    void ClearChildNeedsLayout() noexcept;

    void SetNeedsOutOfFlowMovementLayout(const css::ComputedStyle *oldStyle) noexcept;

    void SetNeedsLayoutForStyleDifference(css::StyleDifference diff,
                                          const css::ComputedStyle *oldStyle) noexcept;

    void SetNeedsLayoutForOverflowChange() noexcept;

    void SetOutOfFlowChildNeedsStaticPositionLayout() noexcept;

    KRYS_NODISCARD virtual bool OverflowChangesMayAffectLayout() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD bool IsInFlowFlexChild() const noexcept
    {
      return !IsInline() && !IsFloatingOrOutOfFlowPositioned() && Parent() && Parent()->IsRenderFlexibleBox();
    }

    // block-level boxes are boxes that participate in a block formatting context.
    KRYS_NODISCARD bool IsBlockLevelBox() const noexcept;

    KRYS_NODISCARD bool IsAnonymousBlock() const noexcept;

    KRYS_NODISCARD bool IsBlockContainer() const noexcept;

    // A block-level box that is also a block container.
    KRYS_NODISCARD bool IsBlockBox() const noexcept;

    KRYS_NODISCARD bool IsBeforeContent() const noexcept;

    KRYS_NODISCARD bool IsAfterContent() const noexcept;

    KRYS_NODISCARD bool IsBeforeOrAfterContent() const noexcept;

    KRYS_NODISCARD static bool IsBeforeContent(const RenderObject *renderer) noexcept;

    KRYS_NODISCARD static bool IsAfterContent(const RenderObject *renderer) noexcept;

    /// @brief The style of the pseudo-element @p pseudoElementIdentifier of this renderer's element,
    /// resolving and caching it if it isn't cached yet.
    KRYS_NODISCARD const css::ComputedStyle *
      GetCachedPseudoStyle(const css::PseudoElementIdentifier &pseudoElementIdentifier,
                           const css::ComputedStyle *parentStyle = nullptr) const noexcept;

    KRYS_NODISCARD UniquePtr<css::ComputedStyle>
      GetUncachedPseudoStyle(const css::PseudoElementRequest &pseudoElementRequest,
                             const css::ComputedStyle *parentStyle = nullptr,
                             const css::ComputedStyle *ownStyle = nullptr) const noexcept;

    /// @brief The element whose content this renderer renders: the host of a pseudo-element.
    KRYS_NODISCARD Element *GeneratingElement() const noexcept;

    KRYS_NODISCARD Colour SelectionColor(css::PropertyId colorProperty) const noexcept;

    KRYS_NODISCARD UniquePtr<css::ComputedStyle> SelectionPseudoStyle() const noexcept;

    /// @brief The style of the element's `::target-text`, or its shadow host's; null if there's none.
    KRYS_NODISCARD const css::ComputedStyle *TargetTextPseudoStyle() const noexcept;

    /// @brief The style of a pseudo-element of text segments (`::target-text`, `::spelling-error`,
    /// `::grammar-error`) of @p pseudoElementType, or its shadow host's.
    KRYS_NODISCARD const css::ComputedStyle *
      TextSegmentPseudoStyle(css::PseudoElementType pseudoElementType) const noexcept;

    /// @brief The renderer of the shadow host (or its nearest ancestor that isn't `display: contents`) of a
    /// user agent shadow tree the element is in, whose pseudo-element styles apply; null outside one.
    KRYS_NODISCARD RenderElement *RendererForPseudoStyleAcrossShadowBoundary() const noexcept;

    // Obtains the selection colors that should be used when painting a selection.
    KRYS_NODISCARD Colour SelectionBackgroundColor() const noexcept;

    KRYS_NODISCARD Colour SelectionForegroundColor() const noexcept;

    KRYS_NODISCARD Colour SelectionEmphasisMarkColor() const noexcept;

    KRYS_NODISCARD css::computed::Overflow EffectiveOverflowX() const noexcept;

    KRYS_NODISCARD css::computed::Overflow EffectiveOverflowY() const noexcept;

    KRYS_NODISCARD css::computed::Overflow EffectiveOverflowBlockDirection() const noexcept;

    KRYS_NODISCARD css::computed::Overflow EffectiveOverflowInlineDirection() const noexcept;

    KRYS_NODISCARD bool HasPotentiallyScrollableOverflow() const noexcept;

    /// @brief The absolute rect a fragment link or scrollIntoView() scrolls to: from the leading corner of
    /// the renderer to its trailing corner.
    KRYS_NODISCARD LayoutRect AbsoluteAnchorRect(bool *insideFixed = nullptr) const noexcept;

    /// @brief The anchor rect expanded by the scroll margin, and the anchor rect.
    KRYS_NODISCARD Pair<LayoutRect, LayoutRect>
      AbsoluteAnchorRectWithScrollMargin(bool *insideFixed = nullptr) const noexcept;

    KRYS_NODISCARD bool HasBackground() const noexcept;

    KRYS_NODISCARD bool BorderImageIsLoadedAndCanBeRendered() const noexcept;

    KRYS_NODISCARD bool HasOutline() const noexcept;

    /// @brief Whether hit tests (@p request's, or user-triggered ones) can hit the renderer: visible, not
    /// skipped, and taking pointer events.
    KRYS_NODISCARD bool VisibleToHitTesting(const HitTestRequest *request = nullptr) const noexcept;

    /// @brief Whether a link's outline carries its URL as an annotation (painting PDFs).
    KRYS_NODISCARD bool HasOutlineAnnotation() const noexcept;

    /// @brief The rect cut out of the border when painting it: a fieldset's legend.
    KRYS_NODISCARD virtual LayoutRect PaintRectToClipOutFromBorder(const LayoutRect &) noexcept
    {
      return {};
    }

    KRYS_NODISCARD bool HasClip() const noexcept;

    KRYS_NODISCARD bool HasClipOrNonVisibleOverflow() const noexcept;

    KRYS_NODISCARD bool HasClipPath() const noexcept;

    KRYS_NODISCARD bool HasFilter() const noexcept;

    KRYS_NODISCARD bool HasMask() const noexcept;

    KRYS_NODISCARD bool HasShapeOutside() const noexcept;

    KRYS_NODISCARD bool HasBackdropFilter() const noexcept;

    KRYS_NODISCARD bool HasBlendMode() const noexcept;

    KRYS_NODISCARD bool IsTransparent() const noexcept;

    KRYS_NODISCARD bool HasHiddenBackface() const noexcept;

    KRYS_NODISCARD static bool CreatesGroupForStyle(const css::ComputedStyle &style) noexcept;

    KRYS_NODISCARD bool CreatesGroup() const noexcept
    {
      return CreatesGroupForStyle(Style());
    }

    KRYS_NODISCARD RectF TransformReferenceBoxRect() const noexcept;

    KRYS_NODISCARD RectF TransformReferenceBoxRect(const css::ComputedStyle &style) const noexcept;

    KRYS_NODISCARD virtual RectF ReferenceBoxRect(css::computed::GeometryBox boxType) const noexcept;

    KRYS_NODISCARD RenderLayer *LayerParent() const noexcept;

    KRYS_NODISCARD RenderLayer *LayerNextSibling(RenderLayer &parentLayer) const noexcept;

    /// @brief The renderer of the element's `::backdrop`, while the element is in the top layer.
    KRYS_NODISCARD RenderBlockFlow *BackdropRenderer() const noexcept;

    void SetBackdropRenderer(RenderBlockFlow &renderer) noexcept;

    KRYS_NODISCARD ReferencedSVGResources &EnsureReferencedSVGResources() noexcept;

    void RemoveLayers() noexcept;

    void MoveLayers(RenderLayer &newParent) noexcept;

    KRYS_NODISCARD bool CanEstablishContainingBlockWithTransform() const noexcept;

    /// @brief The position @p style gives it: a table's rows and row groups can't be relatively positioned
    /// here.
    KRYS_NODISCARD css::computed::PositionType PositionIn(const css::ComputedStyle &style) const noexcept;

    KRYS_NODISCARD bool
      MayContainOutOfFlowPositionedObjects(const css::ComputedStyle *styleToUse = nullptr) const noexcept;

    KRYS_NODISCARD bool
      CanContainFixedPositionObjects(const css::ComputedStyle *styleToUse = nullptr) const noexcept;

    KRYS_NODISCARD bool
      CanContainAbsolutelyPositionedObjects(const css::ComputedStyle *styleToUse = nullptr) const noexcept;

    KRYS_NODISCARD bool ShouldApplyAnyContainment() const noexcept;

    KRYS_NODISCARD bool ShouldApplySizeOrInlineSizeContainment() const noexcept;

    KRYS_NODISCARD bool
      ShouldApplyLayoutContainment(const css::ComputedStyle *styleToUse = nullptr) const noexcept;

    KRYS_NODISCARD bool ShouldApplySizeContainment() const noexcept;

    KRYS_NODISCARD bool ShouldApplyInlineSizeContainment() const noexcept;

    KRYS_NODISCARD bool ShouldApplyStyleContainment() const noexcept;

    KRYS_NODISCARD bool
      ShouldApplyPaintContainment(const css::ComputedStyle *styleToUse = nullptr) const noexcept;

    KRYS_NODISCARD bool HasEligibleContainmentForSizeQuery() const noexcept;

  protected:
    void PushOntoGeometryMap(RenderGeometryMap &geometryMap, const RenderLayerModelObject *repaintContainer,
                             RenderElement *container, bool containerSkipped) const noexcept;

    RenderElement(Type type, Element &element, css::ComputedStyle &&style, EnumSet<TypeFlag> baseTypeFlags,
                  TypeSpecificFlags typeSpecificFlags) noexcept;

    RenderElement(Type type, Document &document, css::ComputedStyle &&style, EnumSet<TypeFlag> baseTypeFlags,
                  TypeSpecificFlags typeSpecificFlags) noexcept;

    void WillBeDestroyed() noexcept override;

    /// @brief Updates the fragmented flow state of the element's subtree when a style change can give its
    /// descendants another containing block.
    void
      AdjustFragmentedFlowStateOnContainingBlockChangeIfNeeded(const css::ComputedStyle &oldStyle,
                                                               const css::ComputedStyle &newStyle) noexcept;

    virtual void StyleWillChange(css::StyleDifference diff, const css::ComputedStyle &newStyle) noexcept;

    virtual void StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept;

    template <typename TFillLayers>
    void UpdateFillImages(const TFillLayers *oldLayers, const TFillLayers *newLayers) noexcept;

    void UpdateImage(StyleImage *oldImage, StyleImage *newImage) noexcept;

    void UpdateShapeImage(const css::computed::ShapeOutside *oldShapeValue,
                          const css::computed::ShapeOutside *newShapeValue) noexcept;

    enum class StylePropagationType
    {
      AllChildren,
      BlockAndRubyChildren,
    };

    void PropagateStyleToAnonymousChildren(StylePropagationType propagationType) noexcept;

    virtual void UpdateAnonymousChildStyle(css::ComputedStyle &) const noexcept
    {
    }

    void SetRenderBlockHasMarginBeforeQuirk(bool b) noexcept
    {
      _renderBlockHasMarginBeforeQuirk = b;
    }

    void SetRenderBlockHasMarginAfterQuirk(bool b) noexcept
    {
      _renderBlockHasMarginAfterQuirk = b;
    }

    void SetRenderBlockShouldForceRelayoutChildren(bool b) noexcept
    {
      _renderBlockShouldForceRelayoutChildren = b;
    }

    KRYS_NODISCARD bool RenderBlockHasMarginBeforeQuirk() const noexcept
    {
      return _renderBlockHasMarginBeforeQuirk;
    }

    KRYS_NODISCARD bool RenderBlockHasMarginAfterQuirk() const noexcept
    {
      return _renderBlockHasMarginAfterQuirk;
    }

    KRYS_NODISCARD bool RenderBlockShouldForceRelayoutChildren() const noexcept
    {
      return _renderBlockShouldForceRelayoutChildren;
    }

    void SetRenderBoxHasShapeOutsideInfo(bool b) noexcept
    {
      _renderBoxHasShapeOutsideInfo = b;
    }

    KRYS_NODISCARD bool RenderBoxHasShapeOutsideInfo() const noexcept
    {
      return _renderBoxHasShapeOutsideInfo;
    }

  private:
    RenderElement(Type type, ContainerNode &elementOrDocument, css::ComputedStyle &&style,
                  EnumSet<TypeFlag> flags, TypeSpecificFlags typeSpecificFlags) noexcept;

    void RemoveFromRenderFragmentedFlowIncludingDescendants(bool shouldUpdateState) noexcept;

    // Called by RenderTreeBuilder: they take and give up ownership of the child.
    RenderObject *AttachRendererInternal(RenderPtr<RenderObject> child, RenderObject *beforeChild) noexcept;

    KRYS_NODISCARD static RenderPtr<RenderObject> DetachRendererInternal(RenderObject &renderer) noexcept;

    KRYS_NODISCARD css::StyleDifference AdjustStyleDifference(css::StyleDifference diff) const noexcept;

    /// @brief Repaints, before @p newStyle replaces @p oldStyle, what the change will move or hide.
    /// @return Whether it repainted.
    bool RepaintBeforeStyleChange(css::StyleDifference diff, const css::ComputedStyle &oldStyle,
                                  const css::ComputedStyle &newStyle) noexcept;

    KRYS_NODISCARD bool ShouldRepaintForStyleDifference(css::StyleDifference diff) const noexcept;

    void UpdateReferencedSVGResources() noexcept;

    void ClearReferencedSVGResources() noexcept;

    void UpdateOutlineAutoAncestor(bool hasOutlineAuto) noexcept;

    void IssueRepaintForOutlineAuto(float outlineSize) noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::RenderElement)
  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsRenderElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
