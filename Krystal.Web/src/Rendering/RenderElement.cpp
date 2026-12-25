/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 *           (C) 2005 Allan Sandfeld Jensen (kde@carewolf.com)
 *           (C) 2005, 2006 Samuel Weinig (sam.weinig@gmail.com)
 * Copyright (C) 2005-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2010-2018 Google Inc. All rights reserved.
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

#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/BoxLayout/Tree/AnonymousStyle.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorScrollAdjuster.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundsQueries.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/Contain/ContentVisibilityDocumentState.hpp"
#include "Krystal.Web/CSS/Contain/Used/Contain.hpp"
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/CSS/Images/StyleImage.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementRequest.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/PendingResources.hpp"
#include "Krystal.Web/CSS/Resolution/ResolvedStyle.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/Resolution/StyleDifference.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollMargin.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/CSS/UI/Used/Outline.hpp"
#include "Krystal.Web/CSS/UI/Used/PointerEvents.hpp"
#include "Krystal.Web/CSS/UI/Used/UserSelect.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/HTML/Elements/HTMLMarqueeElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableCellElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableElement.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLineBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorTextBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/LayoutIntegrationLineLayout.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollAnchoringController.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/Boxes/OutlinePainter.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Rendering/Fragmentation/RenderFragmentedFlow.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderCounter.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListItem.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestRequest.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderDescendantIterator.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Line/InlineWalker.hpp"
#include "Krystal.Web/Rendering/MultiColumn/RenderMultiColumnSpannerPlaceholder.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/Painting/RenderOutlinePainter.hpp"
#include "Krystal.Web/Rendering/ReferencedSVGResources.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderFlexibleBox.hpp"
#include "Krystal.Web/Rendering/RenderGeometryMap.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderImage.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderSupport.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTable.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableCaption.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableCell.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableCol.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableRow.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableSection.hpp"
#include "Krystal.Web/Rendering/Updating/RenderTreeBuilderRuby.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"

namespace krys::web
{
  RenderElement::RenderElement(Type type, ContainerNode &elementOrDocument, css::ComputedStyle &&style,
                               EnumSet<TypeFlag> flags, TypeSpecificFlags typeSpecificFlags) noexcept
      : RenderObject(type, elementOrDocument, flags, typeSpecificFlags), _style(krys::move(style))
  {
  }

  RenderElement::RenderElement(Type type, Element &element, css::ComputedStyle &&style,
                               EnumSet<TypeFlag> baseTypeFlags, TypeSpecificFlags typeSpecificFlags) noexcept
      : RenderElement(type, static_cast<ContainerNode &>(element), krys::move(style), baseTypeFlags,
                      typeSpecificFlags)
  {
  }

  RenderElement::RenderElement(Type type, Document &document, css::ComputedStyle &&style,
                               EnumSet<TypeFlag> baseTypeFlags, TypeSpecificFlags typeSpecificFlags) noexcept
      : RenderElement(type, static_cast<ContainerNode &>(document), krys::move(style), baseTypeFlags,
                      typeSpecificFlags)
  {
  }

  RenderElement::~RenderElement() noexcept
  {
    // Do not add any code here. Add it to willBeDestroyed() instead.
    krys_debug_assert(!_firstChild);
  }

  static RefPtr<StyleImage> MinimallySupportedContentDataImage(const css::computed::Content &content) noexcept
  {
    // Minimal support for content properties replacing an entire element.
    // Works only if we have exactly one piece of content and it's a URL.
    // Otherwise acts as if we didn't support this feature.
    auto *data = content.TryData();
    if (!data)
    {
      return nullptr;
    }
    if (data->List.size() != 1)
    {
      return nullptr;
    }
    auto *image = std::get_if<css::computed::Content::Image>(&data->List[0]);
    if (!image)
    {
      return nullptr;
    }
    return ShareRefPtr(image->Value.Value.get());
  }

  bool RenderElement::IsContentDataSupported(const css::computed::Content &content) noexcept
  {
    return MinimallySupportedContentDataImage(content) != nullptr;
  }

  RenderPtr<RenderElement>
    RenderElement::CreateFor(Element &element, css::ComputedStyle &&style,
                             EnumSet<ConstructBlockLevelRendererFor> rendererTypeOverride) noexcept
  {
    if (rendererTypeOverride.empty())
    {
      if (RefPtr styleImage = MinimallySupportedContentDataImage(style.Content());
          styleImage && !Is<PseudoElement>(element))
      {
        css::LoadPendingResources(style, element.NodeDocument());
        auto image = CreateRenderer<RenderImage>(Type::Image, element, krys::move(style), styleImage.get());
        image->SetIsGeneratedContent();
        image->UpdateAltText();
        return image;
      }
    }

    switch (style.Display())
    {
      case css::computed::Display::None:
      case css::computed::Display::Contents: return nullptr;
      case css::computed::Display::Inline:
        if (rendererTypeOverride.contains(ConstructBlockLevelRendererFor::Inline))
        {
          return CreateRenderer<RenderBlockFlow>(Type::BlockFlow, element, krys::move(style));
        }
        return CreateRenderer<RenderInline>(Type::Inline, element, krys::move(style));
      case css::computed::Display::Block:
      case css::computed::Display::FlowRoot:
      case css::computed::Display::InlineBlock:
        return CreateRenderer<RenderBlockFlow>(Type::BlockFlow, element, krys::move(style));
      case css::computed::Display::ListItem:
        if (rendererTypeOverride.contains(ConstructBlockLevelRendererFor::ListItem))
        {
          return CreateRenderer<RenderBlockFlow>(Type::BlockFlow, element, krys::move(style));
        }
        return CreateRenderer<RenderListItem>(element, krys::move(style));
      case css::computed::Display::Flex:
      case css::computed::Display::InlineFlex:
        return CreateRenderer<RenderFlexibleBox>(Type::FlexibleBox, element, krys::move(style));
      case css::computed::Display::Grid:
      case css::computed::Display::InlineGrid:
      case css::computed::Display::GridLanes:
      case css::computed::Display::InlineGridLanes:
        return CreateRenderer<RenderGrid>(element, krys::move(style));
      case css::computed::Display::RubyBase:
        return CreateRenderer<RenderInline>(Type::Inline, element, krys::move(style));
      case css::computed::Display::RubyAnnotation:
        return CreateRenderer<RenderBlockFlow>(Type::BlockFlow, element, krys::move(style));
      case css::computed::Display::Ruby:
        return CreateRenderer<RenderInline>(Type::Inline, element, krys::move(style));
      case css::computed::Display::RubyBlock:
        return CreateRenderer<RenderBlockFlow>(Type::BlockFlow, element, krys::move(style));
      default: break;
    }

    if (css::computed::IsTableOrTablePart(style.Display())
        && rendererTypeOverride.contains(ConstructBlockLevelRendererFor::TableOrTablePart))
    {
      return CreateRenderer<RenderBlockFlow>(Type::BlockFlow, element, krys::move(style));
    }

    switch (style.Display())
    {
      case css::computed::Display::Table:
      case css::computed::Display::InlineTable:
        return CreateRenderer<RenderTable>(Type::Table, element, krys::move(style));
      case css::computed::Display::TableCell:
        return CreateRenderer<RenderTableCell>(element, krys::move(style));
      case css::computed::Display::TableCaption:
        return CreateRenderer<RenderTableCaption>(element, krys::move(style));
      case css::computed::Display::TableRowGroup:
      case css::computed::Display::TableHeaderGroup:
      case css::computed::Display::TableFooterGroup:
        return CreateRenderer<RenderTableSection>(element, krys::move(style));
      case css::computed::Display::TableRow:
        return CreateRenderer<RenderTableRow>(element, krys::move(style));
      case css::computed::Display::TableColumnGroup:
      case css::computed::Display::TableColumn:
        return CreateRenderer<RenderTableCol>(element, krys::move(style));
      default: break;
    }
    krys_debug_assert(false);
    return nullptr;
  }

  css::StyleDifference RenderElement::AdjustStyleDifference(css::StyleDifference diff) const noexcept
  {
    auto *layer = HasLayer() ? Downcast<RenderLayerModelObject>(*this).Layer() : nullptr;
    bool isComposited = layer && layer->IsComposited();

    // If transform changed, and we are not composited, need to do a layout.
    if (diff.ContextSensitiveProperties.contains(css::StyleDifferenceContextSensitiveProperty::Transform))
    {
      // FIXME: when transforms are taken into account for overflow, we will need to do a layout.
      if (!isComposited)
      {
        diff.Result = std::max(diff.Result, css::StyleDifferenceResult::Layout);
      }
      else
      {
        diff.Result = std::max(diff.Result, css::StyleDifferenceResult::RecompositeLayer);
      }
    }

    if (diff.ContextSensitiveProperties.contains(css::StyleDifferenceContextSensitiveProperty::Opacity))
    {
      if (!isComposited)
      {
        diff.Result = std::max(diff.Result, css::StyleDifferenceResult::RepaintLayer);
      }
      else
      {
        diff.Result = std::max(diff.Result, css::StyleDifferenceResult::RecompositeLayer);
      }
    }

    if (diff.ContextSensitiveProperties.contains(css::StyleDifferenceContextSensitiveProperty::ClipPath))
    {
      diff.Result = std::max(diff.Result, css::StyleDifferenceResult::Repaint);
    }

    if (diff.ContextSensitiveProperties.contains(css::StyleDifferenceContextSensitiveProperty::WillChange))
    {
      if (Style().WillChange().CanTriggerCompositing())
      {
        diff.Result = std::max(diff.Result, css::StyleDifferenceResult::RecompositeLayer);
      }
    }

    if (diff.ContextSensitiveProperties.contains(css::StyleDifferenceContextSensitiveProperty::Filter)
        && layer)
    {
      if (!isComposited || layer->ShouldPaintWithFilters())
      {
        diff.Result = std::max(diff.Result, css::StyleDifferenceResult::RepaintLayer);
      }
      else
      {
        diff.Result = std::max(diff.Result, css::StyleDifferenceResult::RecompositeLayer);
      }
    }

    if (IsHTMLMarquee())
    {
      diff.Result = std::max(diff.Result, css::StyleDifferenceResult::Layout);
    }

    // The answer to requiresLayer() for plugins, iframes, and canvas can change without the actual
    // style changing, since it depends on whether we decide to composite these elements. When the
    // layer status of one of these elements changes, we need to force a layout.
    if (diff < css::StyleDifferenceResult::Layout)
    {
      if (auto *modelObject = DynamicDowncast<RenderLayerModelObject>(*this))
      {
        if (HasLayer() != modelObject->RequiresLayer())
        {
          diff.Result = css::StyleDifferenceResult::Layout;
        }
      }
    }

    // If we have no layer(), just treat a RepaintLayer hint as a normal Repaint.
    if (diff == css::StyleDifferenceResult::RepaintLayer && !HasLayer())
    {
      diff.Result = css::StyleDifferenceResult::Repaint;
    }

    return diff;
  }

  UniquePtr<css::ComputedStyle> RenderElement::AnimatedStyle() const noexcept
  {
    UniquePtr<css::ComputedStyle> result;

    if (auto styleable = css::Styleable::FromRenderer(*this))
    {
      result = styleable->ComputeAnimatedStyle();
    }

    if (!result)
    {
      result = css::ComputedStyle::ClonePtr(Style());
    }

    return result;
  }

  bool RenderElement::IsHTMLMarquee() const noexcept
  {
    auto *element = GetElement();
    if (!element || element->Renderer() != this)
    {
      return false;
    }
    auto *htmlElement = DynamicDowncast<HTMLElement>(*element);
    return htmlElement && Is<HTMLMarqueeElement>(*htmlElement);
  }

  img::ImageOrientation RenderElement::GetImageOrientation() const noexcept
  {
    return css::ToPlatform<css::computed::ImageOrientation> {}(Style().ImageOrientation());
  }

  void RenderElement::InitializeStyle() noexcept
  {
    css::LoadPendingResources(_style, GetDocument());

    StyleWillChange(css::StyleDifferenceResult::NewStyle, Style());
    _hasInitializedStyle = true;
    StyleDidChange(css::StyleDifferenceResult::NewStyle, nullptr);

    // FIXME: We shouldn't have any text children that would need styleDidChange at this point, once there are
    // text renderers.
  }

  void RenderElement::SetStyle(css::ComputedStyle &&style,
                               css::StyleDifferenceResult minimalStyleDifference) noexcept
  {
    // FIXME: Should change RenderView so it can use initializeStyle too.
    // If we do that, we can assert m_hasInitializedStyle unconditionally,
    // and remove the check of m_hasInitializedStyle below too.
    krys_debug_assert(_hasInitializedStyle || IsRenderView());

    auto diff = css::StyleDifference {};
    if (_hasInitializedStyle)
    {
      diff = css::GetDifference(_style, style);
    }

    diff.Result = std::max(diff.Result, minimalStyleDifference);
    diff = AdjustStyleDifference(diff);

    css::LoadPendingResources(style, GetDocument());

    auto didRepaint = RepaintBeforeStyleChange(diff, _style, style);
    StyleWillChange(diff, style);
    auto oldStyle = krys::move(_style);
    _style = krys::move(style);
    bool detachedFromParent = !Parent();

    AdjustFragmentedFlowStateOnContainingBlockChangeIfNeeded(oldStyle, _style);

    StyleDidChange(diff, &oldStyle);

    // Text renderers use their parent style. Notify them about the change.
    for (auto &child : ChildrenOfType<RenderText>(*this))
    {
      child.StyleDidChange(diff, &oldStyle);
    }

    // FIXME: |this| might be destroyed here. This can currently happen for a RenderTextFragment when
    // its first-letter block gets an update in RenderTextFragment::styleDidChange. For RenderTextFragment(s),
    // we will safely bail out with the detachedFromParent flag. We might want to broaden this condition
    // in the future as we move renderer changes out of layout and into style changes.
    if (detachedFromParent)
    {
      return;
    }

    // Now that the layer (if any) has been updated, we need to adjust the diff again,
    // check whether we should layout now, and decide if we need to repaint.
    auto updatedDiff = AdjustStyleDifference(diff);

    if (diff <= css::StyleDifferenceResult::LayoutOutOfFlowMovementOnly)
    {
      SetNeedsLayoutForStyleDifference(updatedDiff, &oldStyle);
    }

    if (!didRepaint
        && (updatedDiff == css::StyleDifferenceResult::RepaintLayer
            || ShouldRepaintForStyleDifference(updatedDiff)))
    {
      // Do a repaint with the new style now, e.g., for example if we go from
      // not having an outline to having an outline.
      Repaint();
    }
  }

  namespace
  {
    bool HasNonWhitespaceTextContent(const RenderElement &renderer) noexcept
    {
      if (!renderer.ChildrenInline())
      {
        return false;
      }

      if (auto *blockContainer = DynamicDowncast<RenderBlockFlow>(renderer))
      {
        for (InlineWalker walker(*blockContainer); !walker.AtEnd(); walker.Advance())
        {
          if (auto *textRenderer = DynamicDowncast<RenderText>(*walker.Current());
              textRenderer && !textRenderer->ContainsOnlyCollapsibleWhitespace())
          {
            return true;
          }
        }
        return false;
      }

      for (auto &textRenderer : ChildrenOfType<RenderText>(renderer))
      {
        if (!textRenderer.ContainsOnlyCollapsibleWhitespace())
        {
          return true;
        }
      }
      return false;
    }

    template <typename FillLayers>
    bool MustRepaintFillLayers(const RenderElement &renderer, const FillLayers &layers) noexcept
    {
      // Nobody will use multiple layers without wanting fancy positioning.
      if (layers.UsedLength() > 1)
      {
        return true;
      }

      auto &layer = layers.UsedFirst();

      // Make sure we have a valid image.
      auto image = layer.GetImage().TryStyleImage();
      if (!image || !image->CanRender(&renderer, renderer.Style().UsedZoom()))
      {
        return false;
      }

      if (!layer.GetPositionX().IsKnownZero() || !layer.GetPositionY().IsKnownZero())
      {
        return true;
      }

      return krys::SwitchOn(
        layer.GetSize(), [](const css::keywords::Contain &) { return true; },
        [](const css::keywords::Cover &) { return true; },
        [&](const css::computed::BackgroundSize::LengthSize &size)
        {
          if (size->Width().IsPercentOrCalculated() || size->Height().IsPercentOrCalculated())
          {
            return true;
          }
          // If the image has neither an intrinsic width nor an intrinsic height, its size is determined as
          // for 'contain'.
          if ((size->Width().IsAuto() || size->Height().IsAuto()) && image->IsGeneratedImage())
          {
            return true;
          }
          return false;
        });
    }
  }

  bool RenderElement::ShouldRepaintForStyleDifference(css::StyleDifference diff) const noexcept
  {
    if (diff == css::StyleDifferenceResult::Repaint)
    {
      return true;
    }

    if (diff == css::StyleDifferenceResult::RepaintIfText)
    {
      if (HasNonWhitespaceTextContent(*this))
      {
        return true;
      }
      for (auto &blockChild : ChildrenOfType<RenderBlock>(*this))
      {
        if (blockChild.IsAnonymousBlock() && HasNonWhitespaceTextContent(blockChild))
        {
          return true;
        }
      }
    }

    return false;
  }

  bool RenderElement::RepaintBeforeStyleChange(css::StyleDifference diff, const css::ComputedStyle &oldStyle,
                                               const css::ComputedStyle &newStyle) noexcept
  {
    enum class RequiredRepaint
    {
      None,
      RendererOnly,
      RendererAndDescendantsRenderersWithLayers,
    };
    auto shouldRepaintBeforeStyleChange = [&]() -> RequiredRepaint
    {
      if (!Parent())
      {
        // Can't resolve absolute coordinates.
        return RequiredRepaint::None;
      }

      if (Is<RenderLayerModelObject>(*this) && HasLayer())
      {
        if (diff == css::StyleDifferenceResult::RepaintLayer)
        {
          return RequiredRepaint::RendererAndDescendantsRenderersWithLayers;
        }

        if (diff == css::StyleDifferenceResult::Layout || diff == css::StyleDifferenceResult::Overflow)
        {
          // Certain style changes require layer repaint, since the layer could end up being destroyed.
          auto layerMayGetDestroyed =
            oldStyle.Position() != newStyle.Position() || oldStyle.UsedZIndex() != newStyle.UsedZIndex()
            || oldStyle.Clip() != newStyle.Clip() || !oldStyle.Clip().IsAuto() != !newStyle.Clip().IsAuto()
            || !oldStyle.Opacity().IsOpaque() != !newStyle.Opacity().IsOpaque()
            || css::computed::HasTransform(oldStyle) != css::computed::HasTransform(newStyle)
            || !oldStyle.Filter().IsNone() != !newStyle.Filter().IsNone();
          if (layerMayGetDestroyed)
          {
            return RequiredRepaint::RendererAndDescendantsRenderersWithLayers;
          }
        }
      }

      if (ShouldRepaintForStyleDifference(diff))
      {
        return RequiredRepaint::RendererOnly;
      }

      if (css::used::OutlineSize(newStyle) < css::used::OutlineSize(oldStyle))
      {
        return RequiredRepaint::RendererOnly;
      }

      if (auto *modelObject = DynamicDowncast<RenderLayerModelObject>(*this))
      {
        // If we don't have a layer yet, but we are going to get one because of transform or opacity, then we
        // need to repaint the old position of the object.
        bool hasLayer = modelObject->HasLayer();
        bool willHaveLayer = css::computed::AffectsTransform(newStyle) || !newStyle.Opacity().IsOpaque()
                             || !newStyle.Filter().IsNone() || !newStyle.BackdropFilter().IsNone();
        if (!hasLayer && willHaveLayer)
        {
          return RequiredRepaint::RendererOnly;
        }
      }

      // Note that RenderObject::setNeedsLayout issues setLayerNeedsFullRepaint on renderers with layers.
      if (Is<RenderBox>(*this))
      {
        if (oldStyle.Position() != newStyle.Position()
            && oldStyle.Position() == css::computed::PositionType::Static)
        {
          krys_debug_assert(diff == css::StyleDifferenceResult::Layout);
          return RequiredRepaint::RendererOnly;
        }

        auto willBecomeHiddenSkippedContent =
          newStyle.UsedContentVisibility() == css::computed::ContentVisibility::Hidden
          && oldStyle.UsedContentVisibility() != css::computed::ContentVisibility::Hidden
          && css::used::Visibility(oldStyle) == css::computed::Visibility::Visible;
        if (willBecomeHiddenSkippedContent)
        {
          krys_debug_assert(diff == css::StyleDifferenceResult::Layout);
          return RequiredRepaint::RendererOnly;
        }
      }

      if (diff > css::StyleDifferenceResult::RepaintLayer
          && css::used::Visibility(oldStyle) != css::used::Visibility(newStyle))
      {
        if (auto *enclosingLayer = EnclosingLayer())
        {
          bool rendererWillBeHidden = css::used::Visibility(newStyle) != css::computed::Visibility::Visible;
          if (rendererWillBeHidden && enclosingLayer->HasVisibleContent()
              && (this == &enclosingLayer->Renderer()
                  || css::used::Visibility(enclosingLayer->Renderer().Style())
                       != css::computed::Visibility::Visible))
          {
            return RequiredRepaint::RendererOnly;
          }
        }
      }

      if (diff == css::StyleDifferenceResult::Layout && Parent()->GetWritingMode().IsBlockFlipped())
      {
        // FIXME: Repaint during (after) layout is currently broken for flipped writing modes in block
        // direction (mostly affecting vertical-rl) (see webkit.org/b/70762) This repaint call here ensures we
        // invalidate at least the current rect which should cover the non-moving type of cases.
        return RequiredRepaint::RendererOnly;
      }

      return RequiredRepaint::None;
    }();

    if (shouldRepaintBeforeStyleChange == RequiredRepaint::RendererAndDescendantsRenderersWithLayers)
    {
      krys_debug_assert(HasLayer());
      Downcast<RenderLayerModelObject>(*this).Layer()->RepaintIncludingDescendants();
      return true;
    }

    if (shouldRepaintBeforeStyleChange == RequiredRepaint::RendererOnly)
    {
      if (IsOutOfFlowPositioned() && Downcast<RenderLayerModelObject>(*this).Layer()->IsSelfPaintingLayer())
      {
        if (css::used::Visibility(oldStyle) == css::computed::Visibility::Hidden)
        {
          // Repaint on hidden renderer is a no-op.
          return false;
        }
        if (auto cachedClippedOverflowRect =
              Downcast<RenderLayerModelObject>(*this).Layer()->CachedClippedOverflowRect())
        {
          RepaintUsingContainer(ContainerForRepaint().Renderer, *cachedClippedOverflowRect);
          return true;
        }
      }
      Repaint();
      return true;
    }

    return false;
  }

  bool RenderElement::RepaintAfterLayoutIfNeeded(const RenderLayerModelObject *repaintContainer,
                                                 RequiresFullRepaint requiresFullRepaint,
                                                 const RepaintRects &oldRects,
                                                 const RepaintRects &newRects) noexcept
  {
    auto oldClippedOverflowRect = oldRects.ClippedOverflowRect;
    auto newClippedOverflowRect = newRects.ClippedOverflowRect;
    bool haveOutlinesBoundsRects = oldRects.OutlineBoundsRect && newRects.OutlineBoundsRect;

    if (oldClippedOverflowRect.IsEmpty() && newClippedOverflowRect.IsEmpty())
    {
      return true;
    }

    auto mustRepaintBackgroundOrBorderOnSizeChange =
      [&](LayoutRect oldOutlineBounds, LayoutRect newOutlineBounds)
    {
      if (HasMask() && MustRepaintFillLayers(*this, Style().MaskLayers()))
      {
        return true;
      }

      if (css::computed::HasBorderRadius(Style()))
      {
        // If the border radius changed, repaints at style change time will take care of that.
        // This code is attempting to detect whether border-radius constraining based on box size
        // affects the radii, using the outlineBoundsRect as a proxy for the border box.
        auto oldShapeApproximation = BorderShape::ShapeForBorderRect(Style(), oldOutlineBounds);
        auto newShapeApproximation = BorderShape::ShapeForBorderRect(Style(), newOutlineBounds);
        if (oldShapeApproximation.Radii() != newShapeApproximation.Radii())
        {
          return true;
        }
      }

      // If we don't have a background/border/mask, then nothing to do.
      if (!HasVisibleBoxDecorations())
      {
        return false;
      }

      if (MustRepaintFillLayers(*this, Style().BackgroundLayers()))
      {
        return true;
      }

      // Our fill layers are ok. Let's check border.
      if (css::computed::HasBorder(Style()) && BorderImageIsLoadedAndCanBeRendered())
      {
        return true;
      }

      return false;
    };

    auto fullRepaint = [&]()
    {
      if (requiresFullRepaint == RequiresFullRepaint::Yes)
      {
        return true;
      }

      if (oldClippedOverflowRect.IsEmpty() || newClippedOverflowRect.IsEmpty())
      {
        return true;
      }

      if (!oldClippedOverflowRect.Intersects(newClippedOverflowRect))
      {
        return true;
      }

      if (!haveOutlinesBoundsRects)
      {
        return false;
      }

      // If our outline bounds rect moved, we have to repaint everything.
      if (oldRects.OutlineBoundsRect->Location() != newRects.OutlineBoundsRect->Location())
      {
        return true;
      }

      // If our outline bounds rect resized (as a proxy for a border box resize),
      // we have to repaint if we paint content that scales with the size.
      if (oldRects.OutlineBoundsRect->Size() != newRects.OutlineBoundsRect->Size()
          && mustRepaintBackgroundOrBorderOnSizeChange(*oldRects.OutlineBoundsRect,
                                                       *newRects.OutlineBoundsRect))
      {
        return true;
      }

      return false;
    }();

    if (!repaintContainer)
    {
      repaintContainer = &View();
    }

    if (fullRepaint)
    {
      if (newClippedOverflowRect.Contains(oldClippedOverflowRect))
      {
        RepaintUsingContainer(repaintContainer, newClippedOverflowRect);
      }
      else if (oldClippedOverflowRect.Contains(newClippedOverflowRect))
      {
        RepaintUsingContainer(repaintContainer, oldClippedOverflowRect);
      }
      else
      {
        RepaintUsingContainer(repaintContainer, oldClippedOverflowRect);
        RepaintUsingContainer(repaintContainer, newClippedOverflowRect);
      }
      return true;
    }

    if (oldRects == newRects)
    {
      return false;
    }

    LayoutUnit deltaLeft = newClippedOverflowRect.X() - oldClippedOverflowRect.X();
    if (deltaLeft > 0)
    {
      RepaintUsingContainer(repaintContainer,
                            LayoutRect(oldClippedOverflowRect.X(), oldClippedOverflowRect.Y(), deltaLeft,
                                       oldClippedOverflowRect.Height()));
    }
    else if (deltaLeft < 0)
    {
      RepaintUsingContainer(repaintContainer,
                            LayoutRect(newClippedOverflowRect.X(), newClippedOverflowRect.Y(), -deltaLeft,
                                       newClippedOverflowRect.Height()));
    }

    LayoutUnit deltaRight = newClippedOverflowRect.MaxX() - oldClippedOverflowRect.MaxX();
    if (deltaRight > 0)
    {
      RepaintUsingContainer(repaintContainer,
                            LayoutRect(oldClippedOverflowRect.MaxX(), newClippedOverflowRect.Y(), deltaRight,
                                       newClippedOverflowRect.Height()));
    }
    else if (deltaRight < 0)
    {
      RepaintUsingContainer(repaintContainer,
                            LayoutRect(newClippedOverflowRect.MaxX(), oldClippedOverflowRect.Y(), -deltaRight,
                                       oldClippedOverflowRect.Height()));
    }

    LayoutUnit deltaTop = newClippedOverflowRect.Y() - oldClippedOverflowRect.Y();
    if (deltaTop > 0)
    {
      RepaintUsingContainer(repaintContainer,
                            LayoutRect(oldClippedOverflowRect.X(), oldClippedOverflowRect.Y(),
                                       oldClippedOverflowRect.Width(), deltaTop));
    }
    else if (deltaTop < 0)
    {
      RepaintUsingContainer(repaintContainer,
                            LayoutRect(newClippedOverflowRect.X(), newClippedOverflowRect.Y(),
                                       newClippedOverflowRect.Width(), -deltaTop));
    }

    LayoutUnit deltaBottom = newClippedOverflowRect.MaxY() - oldClippedOverflowRect.MaxY();
    if (deltaBottom > 0)
    {
      RepaintUsingContainer(repaintContainer,
                            LayoutRect(newClippedOverflowRect.X(), oldClippedOverflowRect.MaxY(),
                                       newClippedOverflowRect.Width(), deltaBottom));
    }
    else if (deltaBottom < 0)
    {
      RepaintUsingContainer(repaintContainer,
                            LayoutRect(oldClippedOverflowRect.X(), newClippedOverflowRect.MaxY(),
                                       oldClippedOverflowRect.Width(), -deltaBottom));
    }

    if (!haveOutlinesBoundsRects || *oldRects.OutlineBoundsRect == *newRects.OutlineBoundsRect)
    {
      return false;
    }

    auto oldOutlineBoundsRect = *oldRects.OutlineBoundsRect;
    auto newOutlineBoundsRect = *newRects.OutlineBoundsRect;

    // Repainting the delta of the old and new clipped overflow rects is not sufficient when the box has
    // outlines border and shadows, because a size change has to repaint those areas affected by such
    // decorations. It's not really correct to do math here with oldOutlineBoundsRect/newOutlineBoundsRect and
    // local shadow/radius values, since oldOutlineBoundsRect/newOutlineBoundsRect are in the coordinate space
    // of the repaint container, and have been mapped through ancestor transforms.

    const css::ComputedStyle &outlineStyle = OutlineStyleForRepaint();
    const auto &style = Style();
    auto outlineWidth = LayoutUnit {css::used::OutlineSize(outlineStyle)};
    auto insetShadowExtent = css::computed::ShadowInsetExtent(style.BoxShadow(), style.UsedZoomForLength());
    auto sizeDelta =
      LayoutSize {AbsoluteValue(newOutlineBoundsRect.Width() - oldOutlineBoundsRect.Width()),
                  AbsoluteValue(newOutlineBoundsRect.Height() - oldOutlineBoundsRect.Height())};
    if (sizeDelta.Width())
    {
      auto [shadowLeft, shadowRight] =
        css::computed::ShadowHorizontalExtent(style.BoxShadow(), style.UsedZoomForLength());

      auto insetExtent = [&]
      {
        // Inset "content" is inside the border box (e.g. border, negative outline and box shadow).
        auto borderRightExtent = [&]() -> LayoutUnit
        {
          auto *renderBox = DynamicDowncast<RenderBox>(*this);
          if (!renderBox)
          {
            return {};
          }
          auto borderBoxWidth = renderBox->Width();
          return std::max({
            renderBox->BorderRight(),
            css::ToUsed<LayoutUnit>(style.BorderRadii().TopRight()->Width(), borderBoxWidth,
                                    style.UsedZoomForLength()),
            css::ToUsed<LayoutUnit>(style.BorderRadii().BottomRight()->Width(), borderBoxWidth,
                                    style.UsedZoomForLength()),
          });
        };
        auto outlineRightInsetExtent = [&]() -> LayoutUnit
        {
          auto offset =
            css::ToUsed<LayoutUnit>(outlineStyle.OutlineOffset(), outlineStyle.UsedZoomForLength());
          return offset < 0 ? -offset : 0_lu;
        };
        auto boxShadowRightInsetExtent = [&]() -> LayoutUnit
        {
          // Turn negative box shadow offset into inset.
          auto inset = std::min(insetShadowExtent.Right(), shadowLeft);
          // Clip inset shadow at the clipped overflow rect. We would never paint outside.
          return inset < 0 ? std::min(-inset, std::min(newClippedOverflowRect.Width(),
                                                       oldClippedOverflowRect.Width()))
                           : 0_lu;
        };
        // Outline starts at the border box while box shadow starts at the padding box.
        return std::max(outlineRightInsetExtent(), borderRightExtent() + boxShadowRightInsetExtent());
      };
      auto outsetExtent = [&]
      {
        // Outset "content" is outside of the border box (e.g. regular outline and box shadow).
        return std::max(outlineWidth, shadowRight);
      };
      auto decorationRightExtent = insetExtent() + outsetExtent();
      // Both inset and outset "decorations" are within the "outline and box shadow" box.
      auto decorationLeft = newOutlineBoundsRect.X()
                            + std::min(newOutlineBoundsRect.Width(), oldOutlineBoundsRect.Width())
                            - decorationRightExtent;
      auto clippedBoundsRight = std::min(newClippedOverflowRect.MaxX(), oldClippedOverflowRect.MaxX());
      auto damageExtentWithinClippedOverflow = clippedBoundsRight - decorationLeft;
      if (damageExtentWithinClippedOverflow > 0)
      {
        damageExtentWithinClippedOverflow =
          std::min<LayoutUnit>(sizeDelta.Width() + decorationRightExtent, damageExtentWithinClippedOverflow);
        auto damagedRect =
          LayoutRect {decorationLeft, newOutlineBoundsRect.Y(), damageExtentWithinClippedOverflow,
                      std::max(newOutlineBoundsRect.Height(), oldOutlineBoundsRect.Height())};
        RepaintUsingContainer(repaintContainer, damagedRect);
      }
    }
    if (sizeDelta.Height())
    {
      auto [shadowTop, shadowBottom] =
        css::computed::ShadowVerticalExtent(style.BoxShadow(), style.UsedZoomForLength());

      auto insetExtent = [&]
      {
        // Inset "content" is inside the border box (e.g. border, negative outline and box shadow).
        auto borderBottomExtent = [&]() -> LayoutUnit
        {
          auto *renderBox = DynamicDowncast<RenderBox>(*this);
          if (!renderBox)
          {
            return {};
          }
          auto borderBoxHeight = renderBox->Height();
          return std::max({
            renderBox->BorderBottom(),
            css::ToUsed<LayoutUnit>(style.BorderRadii().BottomLeft()->Height(), borderBoxHeight,
                                    style.UsedZoomForLength()),
            css::ToUsed<LayoutUnit>(style.BorderRadii().BottomRight()->Height(), borderBoxHeight,
                                    style.UsedZoomForLength()),
          });
        };
        auto outlineBottomInsetExtent = [&]() -> LayoutUnit
        {
          auto offset =
            css::ToUsed<LayoutUnit>(outlineStyle.OutlineOffset(), outlineStyle.UsedZoomForLength());
          return offset < 0 ? -offset : 0_lu;
        };
        auto boxShadowBottomInsetExtent = [&]() -> LayoutUnit
        {
          // Turn negative box shadow offset into inset.
          auto inset = std::min(insetShadowExtent.Bottom(), shadowTop);
          // Clip inset shadow at the clipped overflow rect. We would never paint outside.
          return inset < 0 ? std::min(-inset, std::min(newClippedOverflowRect.Height(),
                                                       oldClippedOverflowRect.Height()))
                           : 0_lu;
        };
        // Outline starts at the border box while box shadow starts at the padding box.
        return std::max(outlineBottomInsetExtent(), borderBottomExtent() + boxShadowBottomInsetExtent());
      };
      auto outsetExtent = [&]
      {
        // Outset "content" is outside of the border box (e.g. regular outline and box shadow).
        return std::max(outlineWidth, shadowBottom);
      };
      auto decorationBottomExtent = insetExtent() + outsetExtent();
      // Both inset and outset "decorations" are within the "outline and box shadow" box.
      auto decorationTop =
        std::min(newOutlineBoundsRect.MaxY(), oldOutlineBoundsRect.MaxY()) - decorationBottomExtent;
      auto clippedBoundsBottom = std::min(newClippedOverflowRect.MaxY(), oldClippedOverflowRect.MaxY());
      auto damageExtentWithinClippedOverflow = clippedBoundsBottom - decorationTop;
      if (damageExtentWithinClippedOverflow > 0)
      {
        damageExtentWithinClippedOverflow = std::min<LayoutUnit>(sizeDelta.Height() + decorationBottomExtent,
                                                                 damageExtentWithinClippedOverflow);
        auto damagedRect = LayoutRect {newOutlineBoundsRect.X(), decorationTop,
                                       std::max(newOutlineBoundsRect.Width(), oldOutlineBoundsRect.Width()),
                                       damageExtentWithinClippedOverflow};
        RepaintUsingContainer(repaintContainer, damagedRect);
      }
    }
    return false;
  }

  bool RenderElement::IsInsideEntirelyHiddenLayer() const noexcept
  {
    return css::used::Visibility(Style()) != css::computed::Visibility::Visible
           && !EnclosingLayer()->HasVisibleContent();
  }

  bool RenderElement::CheckForRepaintDuringLayout() const noexcept
  {
    return EverHadLayout() && !HasSelfPaintingLayer()
           && !GetDocument().View()->LayoutContext().NeedsFullRepaint();
  }

  void RenderElement::IssueRepaintForOutlineAuto(float outlineSize) noexcept
  {
    auto focusRingRects =
      RenderOutlinePainter::CollectFocusRingRects(*this, LayoutPoint(), ContainerForRepaint().Renderer);

    LayoutRect repaintRect;
    for (auto rect : focusRingRects)
    {
      rect.Inflate(LayoutUnit {outlineSize});
      repaintRect.Unite(rect);
    }
    RepaintRectangle(repaintRect);
  }

  void RenderElement::UpdateOutlineAutoAncestor(bool hasOutlineAuto) noexcept
  {
    if (auto *placeholder = DynamicDowncast<RenderMultiColumnSpannerPlaceholder>(*this))
    {
      auto *spanner = placeholder->Spanner();
      spanner->SetHasOutlineAutoAncestor(hasOutlineAuto);
      spanner->UpdateOutlineAutoAncestor(hasOutlineAuto);
    }

    for (auto &child : ChildrenOfType<RenderObject>(*this))
    {
      if (hasOutlineAuto == child.HasOutlineAutoAncestor())
      {
        continue;
      }
      child.SetHasOutlineAutoAncestor(hasOutlineAuto);
      bool childHasOutlineAuto =
        child.OutlineStyleForRepaint().OutlineStyle() == css::computed::OutlineStyle::Auto;
      if (childHasOutlineAuto)
      {
        continue;
      }
      if (auto *element = DynamicDowncast<RenderElement>(child))
      {
        element->UpdateOutlineAutoAncestor(hasOutlineAuto);
      }
    }
  }

  void RenderElement::StyleWillChange(css::StyleDifference diff, const css::ComputedStyle &newStyle) noexcept
  {
    auto *oldStyle = HasInitializedStyle() ? &Style() : nullptr;

    auto updateContentVisibilityDocumentStateIfNeeded = [&]
    {
      if (!GetElement())
      {
        return;
      }
      bool contentVisibilityChanged =
        oldStyle && oldStyle->ContentVisibility() != newStyle.ContentVisibility();
      if (contentVisibilityChanged)
      {
        if (oldStyle->ContentVisibility() == css::computed::ContentVisibility::Auto)
        {
          css::ContentVisibilityDocumentState::Unobserve(*ShareRef(*GetElement()));
        }
        auto wasSkippedContent = oldStyle->ContentVisibility() == css::computed::ContentVisibility::Hidden
                                   ? css::IsSkippedContent::Yes
                                   : css::IsSkippedContent::No;
        auto isSkippedContent = newStyle.ContentVisibility() == css::computed::ContentVisibility::Hidden
                                  ? css::IsSkippedContent::Yes
                                  : css::IsSkippedContent::No;
        css::ContentVisibilityDocumentState::UpdateAnimations(*GetElement(), wasSkippedContent,
                                                              isSkippedContent);
      }
      if ((contentVisibilityChanged || !oldStyle)
          && newStyle.ContentVisibility() == css::computed::ContentVisibility::Auto)
      {
        css::ContentVisibilityDocumentState::Observe(*ShareRef(*GetElement()));
      }
    };
    if (oldStyle)
    {
      if (diff >= css::StyleDifferenceResult::Repaint && LayoutBox())
      {
        // FIXME: It is highly unlikely that a style mutation has effect on both the formatting context the
        // box lives in and the one it establishes but calling only one would require to come up with a list
        // of properties that only affects one or the other.
        if (auto *inlineFormattingContextRoot = DynamicDowncast<RenderBlockFlow>(*this);
            inlineFormattingContextRoot && inlineFormattingContextRoot->InlineLayout())
        {
          (void)inlineFormattingContextRoot->InlineLayout()->RootStyleWillChange(*inlineFormattingContextRoot,
                                                                                 newStyle);
        }
        if (auto *lineLayout = layout_integration::LineLayout::Containing(*this))
        {
          (void)lineLayout->StyleWillChange(*this, newStyle, diff);
        }
      }
      // FIXME: The stacking context's z-order lists, rendering-dependent regions and the enclosing layer's
      // visible content status and event region, once there are any.
      if (css::used::Visibility(_style) != css::used::Visibility(newStyle)
          || _style.EffectiveInert() != newStyle.EffectiveInert())
      {
        if (auto *cache = GetDocument().ExistingAXObjectCache())
        {
          cache->OnInertOrVisibilityChange(*this);
        }
      }

      if ((IsFloating() && _style.Floating() != newStyle.Floating())
          || (IsOutOfFlowPositioned() && _style.Position() != newStyle.Position()))
      {
        // For changes in float or positioning styles, we need to conceivably remove ourselves
        // from the floating or positioned objects list.
        Downcast<RenderBox>(*this).RemoveFloatingOrOutOfFlowChildFromBlockLists();
      }

      // A box whose new containing block is outside its fragmented flow leaves the flow's box info.
      if (GetFragmentedFlowState() == FragmentedFlowState::InsideFlow
          && _style.Position() != newStyle.Position())
      {
        auto *newContainingBlock = ContainingBlockForPositionType(newStyle.Position(), *this);
        if (newContainingBlock && ContainingBlock() != newContainingBlock)
        {
          if (auto *enclosingFragmentedFlow = LocateEnclosingFragmentedFlow();
              enclosingFragmentedFlow && !newContainingBlock->IsDescendantOf(enclosingFragmentedFlow))
          {
            enclosingFragmentedFlow->RemoveFlowChildInfo(*this);
          }
        }
      }

      // reset style flags
      if (diff == css::StyleDifferenceResult::Layout
          || diff == css::StyleDifferenceResult::LayoutOutOfFlowMovementOnly)
      {
        SetFloating(false);
        ClearPositionedState();
      }
      SetHorizontalWritingMode(true);
      SetHasVisibleBoxDecorations(false);
      SetHasNonVisibleOverflow(false);
      SetHasTransformRelatedProperty(false);
    }

    updateContentVisibilityDocumentStateIfNeeded();

    // FIXME: Outline counting, once there's any.

    // FIXME: A fixed root background composited on its own isn't slow.
    bool newStyleSlowScroll = css::HasImageWithAttachment(newStyle.BackgroundLayers(),
                                                          css::computed::FillAttachment::FixedBackground);

    auto &frameView = View().FrameView();
    if (frameView.HasSlowRepaintObject(*this))
    {
      if (!newStyleSlowScroll)
      {
        frameView.RemoveSlowRepaintObject(*this);
      }
    }
    else if (newStyleSlowScroll)
    {
      frameView.AddSlowRepaintObject(*this);
    }
  }

  const css::ComputedStyle *
    RenderElement::GetCachedPseudoStyle(const css::PseudoElementIdentifier &pseudoElementIdentifier,
                                        const css::ComputedStyle *parentStyle) const noexcept
  {
    if (css::AllPublicPseudoElementTypes.contains(pseudoElementIdentifier.Type)
        && !Style().HasPseudoStyle(pseudoElementIdentifier.Type))
    {
      return nullptr;
    }

    auto *cachedStyle = Style().GetCachedPseudoStyle(pseudoElementIdentifier);
    if (cachedStyle)
    {
      return cachedStyle;
    }

    auto result = GetUncachedPseudoStyle(css::PseudoElementRequest(pseudoElementIdentifier), parentStyle);
    if (result)
    {
      return const_cast<css::ComputedStyle &>(_style).AddCachedPseudoStyle(krys::move(result));
    }
    return nullptr;
  }

  UniquePtr<css::ComputedStyle>
    RenderElement::GetUncachedPseudoStyle(const css::PseudoElementRequest &pseudoElementRequest,
                                          const css::ComputedStyle *parentStyle,
                                          const css::ComputedStyle *ownStyle) const noexcept
  {
    if (css::AllPublicPseudoElementTypes.contains(pseudoElementRequest.GetType()) && !ownStyle
        && !Style().HasPseudoStyle(pseudoElementRequest.GetType()))
    {
      return nullptr;
    }

    if (!parentStyle)
    {
      krys_debug_assert(!ownStyle);
      parentStyle = &Style();
    }

    if (IsAnonymous())
    {
      return nullptr;
    }

    auto element = ShareRef(*GetElement());
    auto &styleResolver = element->StyleResolver();

    auto resolvedStyle = styleResolver.StyleForPseudoElement(*element, pseudoElementRequest, {parentStyle});
    if (!resolvedStyle)
    {
      return nullptr;
    }

    css::LoadPendingResources(*resolvedStyle->Style, GetDocument());

    return krys::move(resolvedStyle->Style);
  }

  template <typename TFillLayers>
  void RenderElement::UpdateFillImages(const TFillLayers *oldLayers, const TFillLayers *newLayers) noexcept
  {
    auto fillImagesAreIdentical = [](const TFillLayers *layers1, const TFillLayers *layers2) -> bool
    {
      if (layers1 == layers2)
      {
        return true;
      }
      if (!layers1 || !layers2)
      {
        return false;
      }
      if (layers1->UsedLength() != layers2->UsedLength())
      {
        return false;
      }

      auto values1 = layers1->UsedValues();
      auto values2 = layers2->UsedValues();
      auto it2 = values2.begin();
      for (auto it1 = values1.begin(); it1 != values1.end(); ++it1, ++it2)
      {
        if (it1->GetImage() != it2->GetImage())
        {
          return false;
        }
        if (auto image = it1->GetImage().TryStyleImage();
            image && (image->ErrorOccurred() || !image->HasImage() || image->UsesDataProtocol()))
        {
          return false;
        }
      }
      return true;
    };

    auto isRegisteredWithNewFillImages = [&]() -> bool
    {
      if (!newLayers)
      {
        return true;
      }
      for (auto &layer : newLayers->UsedValues())
      {
        if (auto image = layer.GetImage().TryStyleImage(); image && !image->HasClient(*this))
        {
          return false;
        }
      }
      return true;
    };

    // If images have the same characteristics and this element is already registered as a
    // client to the new images, there is nothing to do.
    if (fillImagesAreIdentical(oldLayers, newLayers) && isRegisteredWithNewFillImages())
    {
      return;
    }

    // Add before removing, to avoid removing all clients of an image that is in both sets.
    if (newLayers)
    {
      for (auto &layer : newLayers->UsedValues())
      {
        if (auto image = layer.GetImage().TryStyleImage())
        {
          image->AddClient(*this);
        }
      }
    }
    if (oldLayers)
    {
      for (auto &layer : oldLayers->UsedValues())
      {
        if (auto image = layer.GetImage().TryStyleImage())
        {
          image->RemoveClient(*this);
        }
      }
    }
  }

  void RenderElement::UpdateImage(StyleImage *oldImage, StyleImage *newImage) noexcept
  {
    if (oldImage == newImage)
    {
      return;
    }
    if (oldImage)
    {
      oldImage->RemoveClient(*this);
    }
    if (newImage)
    {
      newImage->AddClient(*this);
    }
  }

  void RenderElement::UpdateShapeImage(const css::computed::ShapeOutside *oldShapeValue,
                                       const css::computed::ShapeOutside *newShapeValue) noexcept
  {
    if (oldShapeValue || newShapeValue)
    {
      UpdateImage(oldShapeValue ? oldShapeValue->GetImage().get() : nullptr,
                  newShapeValue ? newShapeValue->GetImage().get() : nullptr);
    }
  }

  void RenderElement::StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept
  {
    auto registerImages = [this](const css::ComputedStyle *style, const css::ComputedStyle *oldStyle)
    {
      if (!style && !oldStyle)
      {
        return;
      }
      if ((style && css::HasImageInAnyLayer(style->BackgroundLayers()))
          || (oldStyle && css::HasImageInAnyLayer(oldStyle->BackgroundLayers())))
      {
        UpdateFillImages(oldStyle ? &oldStyle->BackgroundLayers() : nullptr,
                         style ? &style->BackgroundLayers() : nullptr);
      }
      if ((style && css::HasImageInAnyLayer(style->MaskLayers()))
          || (oldStyle && css::HasImageInAnyLayer(oldStyle->MaskLayers())))
      {
        UpdateFillImages(oldStyle ? &oldStyle->MaskLayers() : nullptr,
                         style ? &style->MaskLayers() : nullptr);
      }
      UpdateImage(oldStyle ? oldStyle->BorderImageSource().TryStyleImage().get() : nullptr,
                  style ? style->BorderImageSource().TryStyleImage().get() : nullptr);
      UpdateImage(oldStyle ? oldStyle->MaskBorderSource().TryStyleImage().get() : nullptr,
                  style ? style->MaskBorderSource().TryStyleImage().get() : nullptr);
      UpdateShapeImage(oldStyle ? &oldStyle->ShapeOutside() : nullptr,
                       style ? &style->ShapeOutside() : nullptr);
    };

    registerImages(&Style(), oldStyle);

    // Are there other pseudo-elements that need the resources to be registered?
    registerImages(Style().GetCachedPseudoStyle({css::PseudoElementType::FirstLine}),
                   oldStyle ? oldStyle->GetCachedPseudoStyle({css::PseudoElementType::FirstLine}) : nullptr);

    SVGRenderSupport::StyleChanged(*this, oldStyle);

    if (diff >= css::StyleDifferenceResult::Repaint)
    {
      UpdateReferencedSVGResources();
      // FIXME: Repainting the clients of the enclosing resource container
      // (repaintClientsOfReferencedSVGResources) belongs to the layer-based engine, which isn't ported.
    }

    if (!Parent())
    {
      return;
    }

    if (diff == css::StyleDifferenceResult::Layout || diff == css::StyleDifferenceResult::Overflow)
    {
      RenderCounter::RendererStyleChanged(*this, oldStyle, _style);

      // If the object already needs layout, then setNeedsLayout won't do
      // any work. But if the containing block has changed, then we may need
      // to mark the new containing blocks for layout. The change that can
      // directly affect the containing block of this object is a change to
      // the position style.
      if (NeedsLayout() && oldStyle && oldStyle->Position() != _style.Position())
      {
        ScheduleLayout(MarkContainingBlocksForLayout());
      }
    }

    SetNeedsLayoutForStyleDifference(diff, oldStyle);

    if (IsOutOfFlowPositioned() && oldStyle
        && css::computed::IsBlockType(oldStyle->OriginalDisplay())
             != css::computed::IsBlockType(Style().OriginalDisplay()))
    {
      if (auto *ancestor =
            RenderObject::ContainingBlockForPositionType(css::computed::PositionType::Static, *this))
      {
        ancestor->SetNeedsLayout();
        ancestor->SetOutOfFlowChildNeedsStaticPositionLayout();
      }
    }

    if (oldStyle && oldStyle->Cursor() != _style.Cursor())
    {
      if (auto *frame = GetDocument().Frame())
      {
        frame->GetEventHandler().ScheduleCursorUpdate();
      }
    }

    bool hadOutlineAuto = oldStyle && oldStyle->OutlineStyle() == css::computed::OutlineStyle::Auto;
    bool hasOutlineAuto = OutlineStyleForRepaint().OutlineStyle() == css::computed::OutlineStyle::Auto;
    if (hasOutlineAuto != hadOutlineAuto)
    {
      UpdateOutlineAutoAncestor(hasOutlineAuto);
      IssueRepaintForOutlineAuto(hasOutlineAuto ? css::used::OutlineSize(OutlineStyleForRepaint())
                                                : css::used::OutlineSize(*oldStyle));
    }

    // A suppression trigger on the anchor node or its ancestors, or something becoming or no longer being
    // out of flow anywhere in the scroller, stops the next adjustment.
    bool shouldCheckIfInAncestorChain = false;
    if (css::OutOfFlowPositionStyleDidChange(Style(), oldStyle)
        || (shouldCheckIfInAncestorChain = css::ScrollAnchoringSuppressionStyleDidChange(Style(), oldStyle)))
    {
      auto *controller = SearchParentChainForScrollAnchoringController(*this);
      if (controller
          && (!shouldCheckIfInAncestorChain || controller->IsInScrollAnchoringAncestorChain(*this)))
      {
        controller->NotifyChildHadSuppressingStyleChange();
      }
    }

    // FIXME: First line change on the block comes in as equal on inline boxes.
    auto needsLayoutBoxStyleUpdate = (diff >= css::StyleDifferenceResult::Repaint
                                      || (Is<RenderInline>(*this) && &Style() != &FirstLineStyle()))
                                     && LayoutBox();
    if (needsLayoutBoxStyleUpdate)
    {
      layout_integration::LineLayout::UpdateStyle(*this);
    }
  }

  void RenderElement::PropagateStyleToAnonymousChildren(StylePropagationType propagationType) noexcept
  {
    // FIXME: We could save this call when the change only affected non-inherited properties.
    for (auto &elementChild : ChildrenOfType<RenderElement>(*this))
    {
      if (!elementChild.IsAnonymous() || elementChild.Style().GetPseudoElementType())
      {
        continue;
      }

      bool isBlockOrRuby =
        Is<RenderBlock>(elementChild) || elementChild.Style().Display() == css::computed::Display::Ruby;
      if (propagationType == StylePropagationType::BlockAndRubyChildren && !isBlockOrRuby)
      {
        continue;
      }

      // RenderFragmentedFlows are updated through the RenderView::styleDidChange function.
      if (elementChild.IsRenderFragmentedFlow())
      {
        continue;
      }

      auto newStyle = [&]
      {
        auto display = elementChild.Style().Display();
        if (display == css::computed::Display::RubyBase || display == css::computed::Display::Ruby)
        {
          return CreateAnonymousStyleForRuby(Style(), display);
        }
        return CreateAnonymousStyleWithDisplay(Style(), display);
      }();

      if (css::computed::SpecifiesColumns(Style()))
      {
        if (css::computed::SpecifiesColumns(elementChild.Style()))
        {
          css::Inheritance::InheritColumnProperties(newStyle, Style());
        }
        if (elementChild.Style().ColumnSpan() == css::computed::ColumnSpan::All)
        {
          newStyle.SetColumnSpan(css::computed::ColumnSpan::All);
        }
      }

      UpdateAnonymousChildStyle(newStyle);

      elementChild.SetStyle(krys::move(newStyle));
    }
  }

  const css::ComputedStyle &RenderElement::FirstLineStyle() const noexcept
  {
    // FIXME: It would be better to just set anonymous block first-line styles correctly.
    if (IsAnonymousBlock())
    {
      if (!PreviousInFlowSibling())
      {
        if (auto *firstLineStyle =
              Parent()->Style().GetCachedPseudoStyle({css::PseudoElementType::FirstLine}))
        {
          return *firstLineStyle;
        }
      }
      return Style();
    }

    if (auto *firstLineStyle = Style().GetCachedPseudoStyle({css::PseudoElementType::FirstLine}))
    {
      return *firstLineStyle;
    }

    return Style();
  }

  void RenderElement::PushOntoGeometryMap(RenderGeometryMap &geometryMap,
                                          const RenderLayerModelObject *repaintContainer,
                                          RenderElement *container, bool containerSkipped) const noexcept
  {
    bool isFixedPos = IsFixedPositioned();
    LayoutSize adjustmentForSkippedAncestor;
    if (containerSkipped)
    {
      // There can't be a transform between repaintContainer and container, because transforms create
      // containers, so it should be safe to just subtract the delta between the ancestor and container.
      adjustmentForSkippedAncestor = -repaintContainer->OffsetFromAncestorContainer(*container);
    }

    bool offsetDependsOnPoint = false;
    LayoutSize containerOffset = OffsetFromContainer(*container, LayoutPoint(), &offsetDependsOnPoint);

    bool preserve3D = ParticipatesInPreserve3D();
    if (ShouldUseTransformFromContainer(container)
        && geometryMap.MapCoordinatesFlags().contains(MapCoordinatesMode::UseTransforms))
    {
      TransformationMatrix t;
      GetTransformFromContainer(containerOffset, t);
      t.TranslateRight(adjustmentForSkippedAncestor.Width(), adjustmentForSkippedAncestor.Height());

      geometryMap.Push(this, t, preserve3D, offsetDependsOnPoint, isFixedPos, IsTransformed());
    }
    else
    {
      containerOffset += adjustmentForSkippedAncestor;
      geometryMap.Push(this, containerOffset, preserve3D, offsetDependsOnPoint, isFixedPos, IsTransformed());
    }
  }

  const RenderElement *RenderElement::PushMappingToContainer(const RenderLayerModelObject *ancestorToStopAt,
                                                             RenderGeometryMap &geometryMap) const noexcept
  {
    krys_debug_assert(ancestorToStopAt != this);
    (void)ancestorToStopAt;

    auto *container = Parent();
    if (!container)
    {
      return nullptr;
    }

    // FIXME: this should call offsetFromContainer to share code, but I'm not sure it's ever called.
    LayoutSize offset;
    if (auto *box = DynamicDowncast<RenderBox>(*container))
    {
      offset = -ToLayoutSize(LayoutPoint(box->GetScrollPosition()));
    }

    geometryMap.Push(this, offset, false);

    return container;
  }

  RenderBoxModelObject *RenderElement::OffsetParent() const noexcept
  {
    // If any of the following holds true return null and stop this algorithm:
    // A is the root element.
    // A is the HTML body element.
    // The computed value of the position property for element A is fixed.
    if (IsDocumentElementRenderer() || IsBody() || (IsFixedPositioned() && Is<RenderView>(Container())))
    {
      return nullptr;
    }

    // If A is an area HTML element which has a map HTML element somewhere in the ancestor
    // chain return the nearest ancestor map HTML element and stop this algorithm.
    // FIXME: Implement!

    // Return the nearest ancestor element of A for which at least one of the following is
    // true and stop this algorithm if such an ancestor is found:
    //     * The element is a containing block of absolutely-positioned descendants (regardless
    //       of whether there are any absolutely-positioned descendants).
    //     * The element is a containing block of fixed-positioned descendants.
    //     * It is the HTML body element.
    //     * The computed value of the position property of A is static and the ancestor
    //       is one of the following HTML elements: td, th, or table.
    //     * Our own extension: if there is a difference in the effective zoom

    bool skipTables = IsPositioned();
    float currZoom = Style().UsedZoom();
    auto *current = Parent();
    while (current
           && (!current->GetElement()
               || (!current->IsBody()
                   && !(IsFixedPositioned() ? current->CanContainFixedPositionObjects()
                                            : current->CanContainAbsolutelyPositionedObjects()))))
    {
      auto *element = DynamicDowncast<HTMLElement>(current->GetElement());
      if (!skipTables && element && (Is<HTMLTableElement>(*element) || Is<HTMLTableCellElement>(*element)))
      {
        break;
      }

      float newZoom = current->Style().UsedZoom();
      if (currZoom != newZoom)
      {
        break;
      }
      currZoom = newZoom;
      current = current->Parent();
    }

    return DynamicDowncast<RenderBoxModelObject>(current);
  }

  bool RenderElement::IsWritingModeRoot() const noexcept
  {
    return !Parent()
           || Parent()->Style().GetWritingMode().ComputedWritingMode()
                != Style().GetWritingMode().ComputedWritingMode();
  }

  bool RenderElement::IsFixedPositioned() const noexcept
  {
    return IsOutOfFlowPositioned() && Style().Position() == css::computed::PositionType::Fixed;
  }

  bool RenderElement::IsAbsolutelyPositioned() const noexcept
  {
    return IsOutOfFlowPositioned() && Style().Position() == css::computed::PositionType::Absolute;
  }

  bool RenderElement::IsBlockLevelBox() const noexcept
  {
    // block-level boxes are boxes that participate in a block formatting context.
    auto *renderBox = DynamicDowncast<RenderBox>(*this);
    if (!renderBox)
    {
      return false;
    }
    if (renderBox->IsFlexItem() || renderBox->IsGridItem() || renderBox->IsRenderTableCell())
    {
      return false;
    }
    return css::computed::IsBlockType(Style().Display());
  }

  bool RenderElement::IsAnonymousBlock() const noexcept
  {
    return IsAnonymous() && Style().Display() == css::computed::Display::Block
           && !Style().GetPseudoElementType() && IsRenderBlock() && !IsRenderMathMLBlock()
           && !IsRenderListMarker() && !IsRenderFragmentedFlow() && !IsRenderMultiColumnSet()
           && !IsRenderView();
  }

  bool RenderElement::IsBlockContainer() const noexcept
  {
    auto display = Style().Display();
    return (display == css::computed::Display::Block || display == css::computed::Display::InlineBlock
            || display == css::computed::Display::FlowRoot || display == css::computed::Display::ListItem
            || display == css::computed::Display::TableCell
            || display == css::computed::Display::TableCaption)
           && !IsRenderReplaced();
  }

  bool RenderElement::IsBlockBox() const noexcept
  {
    // A block-level box that is also a block container.
    return IsBlockLevelBox() && IsBlockContainer();
  }

  bool RenderElement::IsBeforeContent() const noexcept
  {
    // Text nodes don't have their own styles, so ignore the style on a text node.
    // if (isRenderText())
    //     return false;
    if (Style().GetPseudoElementType() != css::PseudoElementType::Before)
    {
      return false;
    }
    return true;
  }

  bool RenderElement::IsAfterContent() const noexcept
  {
    // Text nodes don't have their own styles, so ignore the style on a text node.
    // if (isRenderText())
    //     return false;
    if (Style().GetPseudoElementType() != css::PseudoElementType::After)
    {
      return false;
    }
    return true;
  }

  bool RenderElement::IsBeforeContent(const RenderObject *renderer) noexcept
  {
    auto *element = DynamicDowncast<RenderElement>(renderer);
    return element && element->IsBeforeContent();
  }

  bool RenderElement::IsAfterContent(const RenderObject *renderer) noexcept
  {
    auto *element = DynamicDowncast<RenderElement>(renderer);
    return element && element->IsAfterContent();
  }

  RenderObject *RenderElement::FirstInFlowChild() const noexcept
  {
    if (auto *firstChild = FirstChild())
    {
      if (firstChild->IsInFlow())
      {
        return firstChild;
      }
      return firstChild->NextInFlowSibling();
    }
    return nullptr;
  }

  RenderObject *RenderElement::LastInFlowChild() const noexcept
  {
    if (auto *lastChild = LastChild())
    {
      if (lastChild->IsInFlow())
      {
        return lastChild;
      }
      return lastChild->PreviousInFlowSibling();
    }
    return nullptr;
  }

  bool RenderElement::IsBeforeOrAfterContent() const noexcept
  {
    return IsBeforeContent() || IsAfterContent();
  }

  Element *RenderElement::GeneratingElement() const noexcept
  {
    return IsPseudoElement() ? static_cast<PseudoElement &>(*GetElement()).HostElement() : GetElement();
  }

#pragma region Selection

  Colour RenderElement::SelectionColor(css::PropertyId colorProperty) const noexcept
  {
    // If the element is unselectable, or we are only painting the selection,
    // don't override the foreground color with the selection foreground color.
    if (css::used::UserSelect(Style()) == css::computed::UserSelect::None
        || (View().FrameView().GetPaintBehavior().ContainsAny(
          {PaintBehavior::SelectionOnly, PaintBehavior::SelectionAndBackgroundsOnly})))
    {
      return {};
    }

    if (auto pseudoStyle = SelectionPseudoStyle())
    {
      Colour color = pseudoStyle->ColorResolvingCurrentColor(colorProperty);
      if (!color.IsValid())
      {
        color = pseudoStyle->ColorResolvingCurrentColor(css::PropertyId::Color);
      }
      return color;
    }

    auto options = StyleColorOptions();
    if (GetDocument().Selection().IsFocusedAndActive())
    {
      return RenderTheme::Singleton().ActiveSelectionForegroundColor(options);
    }
    return RenderTheme::Singleton().InactiveSelectionForegroundColor(options);
  }

  RenderElement *RenderElement::RendererForPseudoStyleAcrossShadowBoundary() const noexcept
  {
    if (auto *root = dom::TreeTraversal::ContainingShadowRoot(*GetElement()))
    {
      if (root->Mode() == dom::ShadowRootMode::UserAgent)
      {
        auto *currentElement = dom::TreeTraversal::ShadowHost(*GetElement());
        // When an element has display: contents, this element doesn't have a renderer
        // and its children will render as children of the parent element.
        while (currentElement && currentElement->HasDisplayContents())
        {
          currentElement = currentElement->ParentElement();
        }
        if (currentElement)
        {
          return currentElement->Renderer();
        }
      }
    }

    return nullptr;
  }

  UniquePtr<css::ComputedStyle> RenderElement::SelectionPseudoStyle() const noexcept
  {
    if (IsAnonymous())
    {
      return nullptr;
    }

    if (auto selectionStyle =
          GetUncachedPseudoStyle(css::PseudoElementRequest(css::PseudoElementType::Selection)))
    {
      // We intentionally return the pseudo selection style here if it exists before ascending to
      // the shadow host element. This allows us to apply selection pseudo styles in user agent
      // shadow roots, instead of always deferring to the shadow host's selection pseudo style.
      return selectionStyle;
    }

    if (auto *renderer = RendererForPseudoStyleAcrossShadowBoundary())
    {
      return renderer->GetUncachedPseudoStyle(css::PseudoElementRequest(css::PseudoElementType::Selection));
    }

    return nullptr;
  }

  const css::ComputedStyle *
    RenderElement::TextSegmentPseudoStyle(css::PseudoElementType pseudoElementType) const noexcept
  {
    if (IsAnonymous())
    {
      return nullptr;
    }

    if (auto *pseudoStyle = GetCachedPseudoStyle({pseudoElementType}))
    {
      // We intentionally return the pseudo style here if it exists before ascending to the shadow host
      // element. This allows us to apply pseudo styles in user agent shadow roots, instead of always
      // deferring to the shadow host's selection pseudo style.
      return pseudoStyle;
    }

    if (auto *renderer = RendererForPseudoStyleAcrossShadowBoundary())
    {
      return renderer->GetCachedPseudoStyle({pseudoElementType});
    }

    return nullptr;
  }

  const css::ComputedStyle *RenderElement::TargetTextPseudoStyle() const noexcept
  {
    return TextSegmentPseudoStyle(css::PseudoElementType::TargetText);
  }

  Colour RenderElement::SelectionForegroundColor() const noexcept
  {
    return SelectionColor(css::PropertyId::Color);
  }

  Colour RenderElement::SelectionEmphasisMarkColor() const noexcept
  {
    return SelectionColor(css::PropertyId::TextEmphasisColor);
  }

  Colour RenderElement::SelectionBackgroundColor() const noexcept
  {
    if (css::used::UserSelect(Style()) == css::computed::UserSelect::None)
    {
      return {};
    }

    auto options = StyleColorOptions();
    auto &selection = GetDocument().Selection();
    if (selection.ShouldShowBlockCursor() && selection.IsCaret())
    {
      return RenderTheme::Singleton().TransformSelectionBackgroundColor(
        Style().ColorResolvingCurrentColor(css::PropertyId::Color), options);
    }

    const RenderElement *pseudoStyleCandidate = this;
    if (pseudoStyleCandidate->IsAnonymous())
    {
      pseudoStyleCandidate = pseudoStyleCandidate->FirstNonAnonymousAncestor();
    }

    if (pseudoStyleCandidate)
    {
      auto pseudoStyle = pseudoStyleCandidate->SelectionPseudoStyle();
      if (pseudoStyle && pseudoStyle->ColorResolvingCurrentColor(css::PropertyId::BackgroundColor).IsValid())
      {
        return RenderTheme::Singleton().TransformSelectionBackgroundColor(
          pseudoStyle->ColorResolvingCurrentColor(css::PropertyId::BackgroundColor), options);
      }
    }

    if (selection.IsFocusedAndActive())
    {
      return RenderTheme::Singleton().ActiveSelectionBackgroundColor(options);
    }
    return RenderTheme::Singleton().InactiveSelectionBackgroundColor(options);
  }

#pragma endregion

  css::computed::Overflow RenderElement::EffectiveOverflowX() const noexcept
  {
    auto overflowX = Style().OverflowX();
    if (PaintContainmentApplies() && overflowX == css::computed::Overflow::Visible)
    {
      return css::computed::Overflow::Clip;
    }
    return overflowX;
  }

  css::computed::Overflow RenderElement::EffectiveOverflowY() const noexcept
  {
    auto overflowY = Style().OverflowY();
    if (PaintContainmentApplies() && overflowY == css::computed::Overflow::Visible)
    {
      return css::computed::Overflow::Clip;
    }
    return overflowY;
  }

  css::computed::Overflow RenderElement::EffectiveOverflowBlockDirection() const noexcept
  {
    return Style().GetWritingMode().IsHorizontal() ? EffectiveOverflowY() : EffectiveOverflowX();
  }

  css::computed::Overflow RenderElement::EffectiveOverflowInlineDirection() const noexcept
  {
    return Style().GetWritingMode().IsHorizontal() ? EffectiveOverflowX() : EffectiveOverflowY();
  }

  bool RenderElement::HasPotentiallyScrollableOverflow() const noexcept
  {
    // We only need to test one overflow dimension since 'visible' and 'clip' always get accompanied
    // with 'clip' or 'visible' in the other dimension (see Style::Adjuster::adjust).
    return HasNonVisibleOverflow() && Style().OverflowX() != css::computed::Overflow::Clip
           && Style().OverflowX() != css::computed::Overflow::Visible;
  }

  bool RenderElement::HasBackground() const noexcept
  {
    return css::computed::HasBackground(Style());
  }

  bool RenderElement::BorderImageIsLoadedAndCanBeRendered() const noexcept
  {
    krys_debug_assert(css::computed::HasBorder(Style()));

    auto borderImage = Style().BorderImage().Source.TryStyleImage();
    return borderImage && borderImage->CanRender(this, Style().UsedZoom()) && borderImage->IsLoaded(this);
  }

  bool RenderElement::HasOutline() const noexcept
  {
    return css::computed::HasOutline(Style()) || HasOutlineAnnotation();
  }

  bool RenderElement::HasOutlineAnnotation() const noexcept
  {
    // Nothing prints: only an explicit request annotates links.
    const auto *element = GetElement();
    return element && css::IsLink(*element)
           && View().FrameView().GetPaintBehavior().contains(PaintBehavior::AnnotateLinks);
  }

  bool RenderElement::HasClip() const noexcept
  {
    return IsOutOfFlowPositioned() && !Style().Clip().IsAuto();
  }

  bool RenderElement::HasClipOrNonVisibleOverflow() const noexcept
  {
    return HasClip() || HasNonVisibleOverflow();
  }

  bool RenderElement::CanEstablishContainingBlockWithTransform() const noexcept
  {
    return IsRenderBlock() || (IsTablePart() && !IsRenderTableCol());
  }

  css::computed::PositionType RenderElement::PositionIn(const css::ComputedStyle &style) const noexcept
  {
    auto position = style.Position();
    return position == css::computed::PositionType::Relative && (IsRenderTableRow() || IsRenderTableSection())
             ? css::computed::PositionType::Static
             : position;
  }

  bool
    RenderElement::MayContainOutOfFlowPositionedObjects(const css::ComputedStyle *styleToUse) const noexcept
  {
    auto &style = styleToUse ? *styleToUse : Style();
    return IsRenderView()
           || (CanEstablishContainingBlockWithTransform()
               && (styleToUse ? css::computed::HasTransformRelatedProperty(*styleToUse)
                              : HasTransformRelatedProperty()))
           || (!style.BackdropFilter().IsNone() && !IsDocumentElementRenderer())
           || (!style.Filter().IsNone() && !IsDocumentElementRenderer()) || IsLegacyRenderSVGForeignObject()
           || ShouldApplyLayoutContainment(styleToUse) || ShouldApplyPaintContainment(styleToUse);
  }

  bool
    RenderElement::CanContainAbsolutelyPositionedObjects(const css::ComputedStyle *styleToUse) const noexcept
  {
    auto &style = styleToUse ? *styleToUse : Style();
    return MayContainOutOfFlowPositionedObjects(styleToUse)
           || PositionIn(style) != css::computed::PositionType::Static
           || (IsRenderBlock()
               && style.WillChange().CreatesContainingBlockForAbsolutelyPositioned(
                 IsDocumentElementRenderer()));
  }

  bool RenderElement::CanContainFixedPositionObjects(const css::ComputedStyle *styleToUse) const noexcept
  {
    auto &style = styleToUse ? *styleToUse : Style();
    return MayContainOutOfFlowPositionedObjects(styleToUse)
           || (IsRenderBlock()
               && style.WillChange().CreatesContainingBlockForOutOfFlowPositioned(
                 IsDocumentElementRenderer()));
  }

  bool RenderElement::ShouldApplyAnyContainment() const noexcept
  {
    return ShouldApplyLayoutContainment() || ShouldApplySizeContainment()
           || ShouldApplyInlineSizeContainment() || ShouldApplyStyleContainment()
           || ShouldApplyPaintContainment();
  }

  bool RenderElement::ShouldApplySizeOrInlineSizeContainment() const noexcept
  {
    return ShouldApplySizeContainment() || ShouldApplyInlineSizeContainment();
  }

  bool RenderElement::ShouldApplyLayoutContainment(const css::ComputedStyle *styleToUse) const noexcept
  {
    return GetElement()
           && css::used::ShouldApplyLayoutContainment(styleToUse ? *styleToUse : Style(), *GetElement());
  }

  bool RenderElement::ShouldApplySizeContainment() const noexcept
  {
    return GetElement() && css::used::ShouldApplySizeContainment(Style(), *GetElement());
  }

  bool RenderElement::ShouldApplyInlineSizeContainment() const noexcept
  {
    return GetElement() && css::used::ShouldApplyInlineSizeContainment(Style(), *GetElement());
  }

  bool RenderElement::ShouldApplyStyleContainment() const noexcept
  {
    return GetElement() && css::used::ShouldApplyStyleContainment(Style(), *GetElement());
  }

  bool RenderElement::ShouldApplyPaintContainment(const css::ComputedStyle *styleToUse) const noexcept
  {
    return GetElement()
           && css::used::ShouldApplyPaintContainment(styleToUse ? *styleToUse : Style(), *GetElement());
  }

  bool RenderElement::HasEligibleContainmentForSizeQuery() const noexcept
  {
    switch (Style().ContainerType())
    {
      case css::computed::ContainerType::InlineSize: return ShouldApplyInlineSizeContainment();
      case css::computed::ContainerType::Size:       return ShouldApplySizeContainment();
      case css::computed::ContainerType::Normal:     return true;
    }
    krys_debug_assert(false);
    return false;
  }

  Element *RenderElement::GetElement() const noexcept
  {
    return static_cast<Element *>(GetNode());
  }

  layout::ElementBox *RenderElement::LayoutBox() noexcept
  {
    return Downcast<layout::ElementBox>(RenderObject::LayoutBox());
  }

  const layout::ElementBox *RenderElement::LayoutBox() const noexcept
  {
    return Downcast<layout::ElementBox>(RenderObject::LayoutBox());
  }

  void RenderElement::DidAttachChild(RenderObject &child, RenderObject *) noexcept
  {
    if (auto *textRenderer = DynamicDowncast<RenderText>(child))
    {
      textRenderer->StyleDidChange(css::StyleDifferenceResult::Equal, nullptr);
    }
  }

  RenderObject *RenderElement::AttachRendererInternal(RenderPtr<RenderObject> child,
                                                      RenderObject *beforeChild) noexcept
  {
    child->SetParent(this);

    if (_firstChild == beforeChild)
    {
      _firstChild = child.get();
    }

    if (beforeChild)
    {
      auto *previousSibling = beforeChild->PreviousSibling();
      if (previousSibling)
      {
        previousSibling->SetNextSibling(child.get());
      }
      child->SetPreviousSibling(previousSibling);
      child->SetNextSibling(beforeChild);
      beforeChild->SetPreviousSibling(child.get());
      return child.release();
    }
    {
      auto *lastChild = _lastChild;
      if (lastChild)
      {
        lastChild->SetNextSibling(child.get());
      }
      child->SetPreviousSibling(lastChild);
    }
    _lastChild = child.get();
    return child.release();
  }

  RenderPtr<RenderObject> RenderElement::DetachRendererInternal(RenderObject &renderer) noexcept
  {
    auto *parent = renderer.Parent();
    krys_debug_assert(parent);
    auto *nextSibling = renderer.NextSibling();

    if (auto *previousSibling = renderer.PreviousSibling())
    {
      previousSibling->SetNextSibling(nextSibling);
    }
    if (nextSibling)
    {
      nextSibling->SetPreviousSibling(renderer.PreviousSibling());
    }

    if (parent->FirstChild() == &renderer)
    {
      parent->_firstChild = nextSibling;
    }
    if (parent->LastChild() == &renderer)
    {
      parent->_lastChild = renderer.PreviousSibling();
    }

    renderer.SetPreviousSibling(nullptr);
    renderer.SetNextSibling(nullptr);
    renderer.SetParent(nullptr);
    return RenderPtr<RenderObject>(&renderer);
  }

  bool RenderElement::HasClipPath() const noexcept
  {
    return !Style().ClipPath().IsNone();
  }

  bool RenderElement::HasFilter() const noexcept
  {
    return !Style().Filter().IsNone();
  }

  bool RenderElement::HasMask() const noexcept
  {
    return css::computed::HasMask(Style());
  }

  bool RenderElement::IsVisibleIgnoringGeometry() const noexcept
  {
    // FIXME: Documents whose active DOM objects are suspended, once they can be.
    if (css::used::Visibility(Style()) != css::computed::Visibility::Visible)
    {
      return false;
    }
    if (View().FrameView().IsOffscreen())
    {
      return false;
    }
    return true;
  }

  bool RenderElement::IsVisibleInDocumentRect(const RectI &documentRect) const noexcept
  {
    if (!IsVisibleIgnoringGeometry())
    {
      return false;
    }

    // Use background rect if we are the root or if we are the body and the background is propagated to the
    // root.
    // FIXME: This is overly conservative as the image may not be a background-image, in which case it will
    // not be propagated to the root. At this point, we unfortunately don't have access to the image anymore
    // so we can no longer check if it is a background image.
    auto rendererHasBackground = [](const RenderElement *renderer)
    {
      return renderer && renderer->HasBackground();
    };
    auto *documentElement = GetDocument().DocumentElement().get();
    auto backgroundIsPaintedByRoot =
      IsDocumentElementRenderer()
      || (IsBody() && !rendererHasBackground(documentElement ? documentElement->Renderer() : nullptr));

    LayoutRect backgroundPaintingRect;
    if (backgroundIsPaintedByRoot)
    {
      backgroundPaintingRect = View().BackgroundRect();
    }
    else if (auto *box = DynamicDowncast<RenderBox>(*this))
    {
      backgroundPaintingRect = box->AbsoluteClippedOverflowRectForRepaint();
    }
    else
    {
      backgroundPaintingRect = LayoutRect(AbsoluteBoundingBoxRect());
    }
    return documentRect.Intersects(EnclosingRectI(backgroundPaintingRect));
  }

  bool RenderElement::IsVisibleInViewport() const noexcept
  {
    return IsVisibleInDocumentRect(View().FrameView().VisibleContentRect());
  }

  VisibleInViewportState RenderElement::ImageFrameAvailable(CachedImage &image,
                                                            ImageAnimatingState animatingState,
                                                            const RectI *changeRect) noexcept
  {
    bool isVisible = IsVisibleInViewport();

    if (!isVisible && animatingState == ImageAnimatingState::Yes)
    {
      View().AddRendererWithPausedImageAnimations(*this, image);
    }

    // Static images should repaint even if they are outside the viewport rectangle
    // because they should be inside the TileCoverageRect.
    if (isVisible || animatingState == ImageAnimatingState::No)
    {
      ImageChanged(&image, changeRect);
    }

    return isVisible ? VisibleInViewportState::Yes : VisibleInViewportState::No;
  }

  bool RenderElement::AllowsAnimation() const noexcept
  {
    auto *frame = GetDocument().Frame();
    return !frame || frame->ImageAnimationEnabled();
  }

  void RenderElement::DidRemoveCachedImageClient(CachedImage &cachedImage) noexcept
  {
    if (HasPausedImageAnimations())
    {
      View().RemoveRendererWithPausedImageAnimations(*this, cachedImage);
    }
  }

  bool RenderElement::RepaintForPausedImageAnimationsIfNeeded(const RectI &visibleRect,
                                                              CachedImage &cachedImage) noexcept
  {
    krys_debug_assert(_hasPausedImageAnimations);
    if (!AllowsAnimation() || !IsVisibleInDocumentRect(visibleRect))
    {
      return false;
    }

    Repaint();

    if (RefPtr<Image> image = ShareRefPtr(cachedImage.GetImage()))
    {
      if (auto *svgImage = DynamicDowncast<SVGImage>(*image))
      {
        svgImage->ScheduleStartAnimation();
      }
      else
      {
        image->StartAnimation();
      }
    }

    // For directly-composited animated GIFs it does not suffice to call repaint() to resume animation. We
    // need to mark the image as changed.
    if (auto *modelObject = DynamicDowncast<RenderBoxModelObject>(*this))
    {
      modelObject->ContentChanged(ContentChangeType::Image);
    }

    return true;
  }

  bool RenderElement::HasShapeOutside() const noexcept
  {
    return !Style().ShapeOutside().IsNone();
  }

  bool RenderElement::HasBackdropFilter() const noexcept
  {
    return !Style().BackdropFilter().IsNone();
  }

  bool RenderElement::HasBlendMode() const noexcept
  {
    return Style().MixBlendMode() != css::computed::MixBlendMode::Normal;
  }

  bool RenderElement::IsTransparent() const noexcept
  {
    return !Style().Opacity().IsOpaque();
  }

  bool RenderElement::HasHiddenBackface() const noexcept
  {
    return Style().BackfaceVisibility() == css::computed::BackfaceVisibility::Hidden;
  }

  bool RenderElement::CreatesGroupForStyle(const css::ComputedStyle &style) noexcept
  {
    return !style.Opacity().IsOpaque() || css::computed::HasMask(style) || !style.ClipPath().IsNone()
           || !style.Filter().IsNone() || !style.BackdropFilter().IsNone()
           || style.MixBlendMode() != css::computed::MixBlendMode::Normal;
  }

  RectF RenderElement::TransformReferenceBoxRect() const noexcept
  {
    return TransformReferenceBoxRect(Style());
  }

  RectF RenderElement::TransformReferenceBoxRect(const css::ComputedStyle &style) const noexcept
  {
    return ReferenceBoxRect(css::computed::ToGeometryBox(style.TransformBox()));
  }

  RectF RenderElement::ReferenceBoxRect(css::computed::GeometryBox boxType) const noexcept
  {
    // CSS box model code is implemented in RenderBox::referenceBoxRect().
    if (GetElement() && !Is<SVGElement>(GetElement()))
    {
      return {};
    }

    auto determineSVGViewport = [&]
    {
      auto *viewportElement = Downcast<SVGElement>(GetElement());
      krys_assert(viewportElement);
      auto viewportSize = svg::LengthContext(viewportElement).ViewportSize().value_or(SizeF {});
      return RectF {{}, viewportSize};
    };

    switch (boxType)
    {
      case css::computed::GeometryBox::ContentBox:
      case css::computed::GeometryBox::PaddingBox:
      case css::computed::GeometryBox::FillBox:
      {
        return ObjectBoundingBox();
      }
      case css::computed::GeometryBox::BoxMissing:
      case css::computed::GeometryBox::BorderBox:
      case css::computed::GeometryBox::MarginBox:
      case css::computed::GeometryBox::StrokeBox:
      {
        return StrokeBoundingBox();
      }
      case css::computed::GeometryBox::ViewBox:
      {
        return determineSVGViewport();
      }
    }

    krys_unreachable();
  }

  namespace
  {
    KRYS_NODISCARD RenderLayer *FindNextLayer(const RenderElement &currRenderer,
                                              const RenderLayer &parentLayer,
                                              const RenderObject *siblingToTraverseFrom,
                                              bool checkParent = true) noexcept
    {
      // Step 1: If our layer is a child of the desired parent, then return our layer.
      auto *ourLayer =
        currRenderer.HasLayer() ? Downcast<RenderLayerModelObject>(currRenderer).Layer() : nullptr;
      if (ourLayer && ourLayer->Parent() == &parentLayer)
      {
        return ourLayer;
      }

      // Step 2: If we don't have a layer, or our layer is the desired parent, then descend
      // into our siblings trying to find the next layer whose parent is the desired parent.
      if (!ourLayer || ourLayer == &parentLayer)
      {
        for (auto *child = siblingToTraverseFrom ? siblingToTraverseFrom->NextSibling()
                                                 : currRenderer.FirstChild();
             child; child = child->NextSibling())
        {
          auto *element = DynamicDowncast<RenderElement>(*child);
          if (!element)
          {
            continue;
          }
          if (auto *nextLayer = FindNextLayer(*element, parentLayer, nullptr, false))
          {
            return nextLayer;
          }
        }
      }

      // Step 3: If our layer is the desired parent layer, then we're finished. We didn't
      // find anything.
      if (ourLayer == &parentLayer)
      {
        return nullptr;
      }

      // Step 4: If |checkParent| is set, climb up to our parent and check its siblings that
      // follow us to see if we can locate a layer.
      if (checkParent && currRenderer.Parent())
      {
        return FindNextLayer(*currRenderer.Parent(), parentLayer, &currRenderer, true);
      }

      return nullptr;
    }

    KRYS_NODISCARD RenderLayer *LayerNextSiblingRespectingTopLayer(const RenderElement &renderer,
                                                                   const RenderLayer &parentLayer) noexcept
    {
      krys_debug_assert(!dom::IsInTopLayerOrBackdrop(renderer.Style(), renderer.GetElement())
                        || renderer.HasLayer());

      if (auto *layerModelObject = DynamicDowncast<RenderLayerModelObject>(renderer);
          layerModelObject && dom::IsInTopLayerOrBackdrop(renderer.Style(), renderer.GetElement()))
      {
        krys_debug_assert(layerModelObject->HasLayer());
        auto topLayerLayers = RenderLayer::TopLayerRenderLayers(renderer.View());
        auto layerIndex = std::ranges::find(topLayerLayers, layerModelObject->Layer());
        if (layerIndex != topLayerLayers.end() && layerIndex + 1 != topLayerLayers.end())
        {
          return *(layerIndex + 1);
        }

        return nullptr;
      }

      return FindNextLayer(*renderer.Parent(), parentLayer, &renderer);
    }

    void AddLayers(const RenderElement &insertedRenderer, RenderElement &currentRenderer,
                   RenderLayer &parentLayer) noexcept
    {
      if (currentRenderer.HasLayer())
      {
        auto *layerToUse = &parentLayer;
        if (dom::IsInTopLayerOrBackdrop(currentRenderer.Style(), currentRenderer.GetElement()))
        {
          // The special handling of a toplayer/backdrop content may result in trying to insert the associated
          // layer twice as we connect subtrees.
          if (auto *currentParentLayer = Downcast<RenderLayerModelObject>(currentRenderer).Layer()->Parent())
          {
            krys_debug_assert(currentParentLayer == currentRenderer.View().Layer());
            return;
          }
          layerToUse = insertedRenderer.View().Layer();
        }
        auto *beforeChild = LayerNextSiblingRespectingTopLayer(insertedRenderer, *layerToUse);
        layerToUse->AddChild(*Downcast<RenderLayerModelObject>(currentRenderer).Layer(), beforeChild);
        return;
      }

      for (auto &child : ChildrenOfType<RenderElement>(currentRenderer))
      {
        AddLayers(insertedRenderer, child, parentLayer);
      }
    }
  }

  void RenderElement::RemoveLayers() noexcept
  {
    auto *parentLayer = LayerParent();
    if (!parentLayer)
    {
      return;
    }

    if (HasLayer())
    {
      parentLayer->RemoveChild(*Downcast<RenderLayerModelObject>(*this).Layer());
      return;
    }

    for (auto &child : ChildrenOfType<RenderElement>(*this))
    {
      child.RemoveLayers();
    }
  }

  void RenderElement::MoveLayers(RenderLayer &newParent) noexcept
  {
    if (HasLayer())
    {
      if (dom::IsInTopLayerOrBackdrop(Style(), GetElement()))
      {
        return;
      }
      auto *layer = Downcast<RenderLayerModelObject>(*this).Layer();
      if (auto *layerParent = layer->Parent())
      {
        layerParent->RemoveChild(*layer);
      }
      newParent.AddChild(*layer);
      return;
    }

    for (auto &child : ChildrenOfType<RenderElement>(*this))
    {
      child.MoveLayers(newParent);
    }
  }

  RenderLayer *RenderElement::LayerParent() const noexcept
  {
    krys_debug_assert(!dom::IsInTopLayerOrBackdrop(Style(), GetElement()) || HasLayer());

    if (HasLayer() && dom::IsInTopLayerOrBackdrop(Style(), GetElement()))
    {
      return View().Layer();
    }

    return Parent()->EnclosingLayer();
  }

  // This answers the question "if this renderer had a layer, what would its next sibling layer be".
  RenderLayer *RenderElement::LayerNextSibling(RenderLayer &parentLayer) const noexcept
  {
    return LayerNextSiblingRespectingTopLayer(*this, parentLayer);
  }

  RenderBlockFlow *RenderElement::BackdropRenderer() const noexcept
  {
    return HasRareData() ? GetRareData().BackdropRenderer.get() : nullptr;
  }

  void RenderElement::SetBackdropRenderer(RenderBlockFlow &renderer) noexcept
  {
    EnsureRareData().BackdropRenderer = CreateWeakPtr(&renderer);
  }

  ReferencedSVGResources &RenderElement::EnsureReferencedSVGResources() noexcept
  {
    auto &rareData = EnsureRareData();
    if (!rareData.ReferencedSVGResources)
    {
      rareData.ReferencedSVGResources = CreateUnique<ReferencedSVGResources>(*this);
    }

    return *rareData.ReferencedSVGResources;
  }

  void RenderElement::ClearReferencedSVGResources() noexcept
  {
    if (!HasRareData())
    {
      return;
    }

    EnsureRareData().ReferencedSVGResources = nullptr;
  }

  // This needs to run when the entire render tree has been constructed, so can't be called from
  // styleDidChange.
  void RenderElement::UpdateReferencedSVGResources() noexcept
  {
    auto referencedElementIDs = ReferencedSVGResources::ReferencedSVGResourceIDs(Style(), GetDocument());
    if (!referencedElementIDs.empty())
    {
      EnsureReferencedSVGResources().UpdateReferencedResources(TreeScopeForSVGReferences(),
                                                               referencedElementIDs);
    }
    else
    {
      ClearReferencedSVGResources();
    }
  }

  void RenderElement::AdjustFragmentedFlowStateOnContainingBlockChangeIfNeeded(
    const css::ComputedStyle &oldStyle, const css::ComputedStyle &newStyle) noexcept
  {
    if (GetFragmentedFlowState() == FragmentedFlowState::NotInsideFlow)
    {
      return;
    }

    // Make sure we invalidate the containing block cache for flows when the containing block context changes
    // so that StyleDidChange can safely use RenderBlock::LocateEnclosingFragmentedFlow().
    // FIXME: Share some code with RenderElement::CanContain*.
    auto mayNotBeContainingBlockForDescendantsAnymore =
      oldStyle.Position() != newStyle.Position()
      || css::computed::HasTransformRelatedProperty(oldStyle)
           != css::computed::HasTransformRelatedProperty(newStyle)
      || oldStyle.WillChange() != newStyle.WillChange()
      || !oldStyle.BackdropFilter().IsNone() != !newStyle.BackdropFilter().IsNone()
      || css::used::Contain(oldStyle).Contains(css::computed::ContainValue::Layout)
           != css::used::Contain(newStyle).Contains(css::computed::ContainValue::Layout)
      || css::used::Contain(oldStyle).Contains(css::computed::ContainValue::Size)
           != css::used::Contain(newStyle).Contains(css::computed::ContainValue::Size);
    if (!mayNotBeContainingBlockForDescendantsAnymore)
    {
      return;
    }

    // Invalidate the containing block caches.
    if (auto *block = DynamicDowncast<RenderBlock>(*this))
    {
      block->ResetEnclosingFragmentedFlowAndChildInfoIncludingDescendants(nullptr);
    }
    else
    {
      // Relatively positioned inline boxes can have absolutely positioned block descendants. We need to reset
      // them as well.
      for (auto &descendant : DescendantsOfType<RenderBlock>(*this))
      {
        descendant.ResetEnclosingFragmentedFlowAndChildInfoIncludingDescendants(nullptr);
      }
    }

    // Adjust the flow thread state on the subtree.
    SetFragmentedFlowState(ComputedFragmentedFlowState(*this));
    for (auto &descendant : DescendantsOfType<RenderObject>(*this))
    {
      descendant.SetFragmentedFlowState(ComputedFragmentedFlowState(descendant));
    }
  }

  void RenderElement::RemoveFromRenderFragmentedFlow() noexcept
  {
    krys_debug_assert(GetFragmentedFlowState() != FragmentedFlowState::NotInsideFlow);
    // Sometimes we remove the element from the flow, but it's not destroyed at that time.
    // It's only until later when we actually destroy it and remove all the children from it.
    // Currently, that happens for firstLetter elements and list markers.
    RemoveFromRenderFragmentedFlowIncludingDescendants(true);
  }

  void RenderElement::RemoveFromRenderFragmentedFlowIncludingDescendants(bool shouldUpdateState) noexcept
  {
    // Once we reach another flow thread we don't need to update the flow thread state
    // but we have to continue cleanup the flow thread info.
    if (IsRenderFragmentedFlow())
    {
      shouldUpdateState = false;
    }

    for (auto &child : ChildrenOfType<RenderObject>(*this))
    {
      if (auto *element = DynamicDowncast<RenderElement>(child))
      {
        element->RemoveFromRenderFragmentedFlowIncludingDescendants(shouldUpdateState);
        continue;
      }
      if (shouldUpdateState)
      {
        child.SetFragmentedFlowState(FragmentedFlowState::NotInsideFlow);
      }
    }

    // We have to ask for our containing flow thread as it may be above the removed sub-tree.
    auto *enclosingFragmentedFlow = EnclosingFragmentedFlow();
    while (enclosingFragmentedFlow)
    {
      enclosingFragmentedFlow->RemoveFlowChildInfo(*this);

      if (enclosingFragmentedFlow->GetFragmentedFlowState() == FragmentedFlowState::NotInsideFlow)
      {
        break;
      }
      auto *parent = enclosingFragmentedFlow->Parent();
      if (!parent)
      {
        break;
      }
      enclosingFragmentedFlow = parent->EnclosingFragmentedFlow();
    }
    if (auto *block = DynamicDowncast<RenderBlock>(*this))
    {
      block->SetCachedEnclosingFragmentedFlowNeedsUpdate();
    }

    if (shouldUpdateState)
    {
      SetFragmentedFlowState(FragmentedFlowState::NotInsideFlow);
    }
  }

  void RenderElement::ResetEnclosingFragmentedFlowAndChildInfoIncludingDescendants(
    RenderFragmentedFlow *fragmentedFlow) noexcept
  {
    if (fragmentedFlow)
    {
      fragmentedFlow->RemoveFlowChildInfo(*this);
    }

    for (auto &child : ChildrenOfType<RenderElement>(*this))
    {
      child.ResetEnclosingFragmentedFlowAndChildInfoIncludingDescendants(fragmentedFlow);
    }
  }

  void RenderElement::InsertedIntoTree() noexcept
  {
    // Keep our layer hierarchy updated. Optimize for the common case where we don't have any children
    // and don't have a layer attached to ourselves.
    if (FirstChild() || HasLayer())
    {
      if (auto *parentLayer = LayerParent())
      {
        AddLayers(*this, *this, *parentLayer);
      }
    }

    // If |this| is visible but this object was not, tell the layer it has some visible content
    // that needs to be drawn and layer visibility optimization can't be used
    if (css::used::Visibility(Parent()->Style()) != css::computed::Visibility::Visible
        && css::used::Visibility(Style()) == css::computed::Visibility::Visible && !HasLayer())
    {
      if (auto *parentLayer = LayerParent())
      {
        parentLayer->DirtyVisibleContentStatus();
      }
    }

    RenderObject::InsertedIntoTree();
  }

  void RenderElement::WillBeRemovedFromTree() noexcept
  {
    // If we remove a visible child from an invisible parent, we don't know the layer visibility any more.
    if (css::used::Visibility(Parent()->Style()) != css::computed::Visibility::Visible
        && css::used::Visibility(Style()) == css::computed::Visibility::Visible && !HasLayer())
    {
      // FIXME: should get parent layer. Necessary?
      if (auto *enclosingLayer = Parent()->EnclosingLayer())
      {
        enclosingLayer->DirtyVisibleContentStatus();
      }
    }
    // Keep our layer hierarchy updated.
    if (FirstChild() || HasLayer())
    {
      RemoveLayers();
    }

    RenderObject::WillBeRemovedFromTree();
  }

  void RenderElement::WillBeDestroyed() noexcept
  {
    View().FrameView().RemoveSlowRepaintObject(*this);
    // FIXME: Visibility callbacks, once there are any.

    if (HasCounterNodeMap())
    {
      RenderCounter::DestroyCounterNodes(*this);
    }

    RenderObject::WillBeDestroyed();

    // FIXME: The subtree layout root, outlines and the other upstream clean-up, once there are any.

    auto unregisterImage = [this](StyleImage *image)
    {
      if (image)
      {
        image->RemoveClient(*this);
      }
    };

    auto unregisterImages = [&](const css::ComputedStyle &style)
    {
      for (auto &backgroundLayer : style.BackgroundLayers().UsedValues())
      {
        unregisterImage(backgroundLayer.GetImage().TryStyleImage().get());
      }
      for (auto &maskLayer : style.MaskLayers().UsedValues())
      {
        unregisterImage(maskLayer.GetImage().TryStyleImage().get());
      }
      unregisterImage(style.BorderImageSource().TryStyleImage().get());
      unregisterImage(style.MaskBorderSource().TryStyleImage().get());
      unregisterImage(style.ShapeOutside().GetImage().get());
    };

    if (HasInitializedStyle())
    {
      unregisterImages(_style);

      if (auto *firstLineStyle = Style().GetCachedPseudoStyle({css::PseudoElementType::FirstLine}))
      {
        unregisterImages(*firstLineStyle);
      }
    }

    if (_hasPausedImageAnimations)
    {
      View().RemoveRendererWithPausedImageAnimations(*this);
    }

    if (Style().ContentVisibility() == css::computed::ContentVisibility::Auto && GetElement())
    {
      css::ContentVisibilityDocumentState::Unobserve(*ShareRef(*GetElement()));
    }
  }

#pragma region Painting

  namespace
  {
    void PaintPhaseOf(RenderElement &element, PaintPhase phase, PaintInfo &paintInfo,
                      const LayoutPoint &childPoint) noexcept
    {
      paintInfo.Phase = phase;
      element.Paint(paintInfo, childPoint);
    }
  }

  void RenderElement::PaintOutline(PaintInfo &paintInfo, const LayoutRect &paintRect) noexcept
  {
    if (paintInfo.Context().PaintingDisabled())
    {
      return;
    }

    if (!HasOutline())
    {
      return;
    }

    RenderOutlinePainter {paintInfo}.PaintOutline(*this, paintRect);
  }

  void RenderElement::PaintAsInlineBlock(PaintInfo &paintInfo, const LayoutPoint &childPoint) noexcept
  {
    // Paint all phases atomically, as though the element established its own stacking context.
    // (See Appendix E.2, section 6.4 on inline block/table/replaced elements in the CSS2.1 specification.)
    // This is also used by other elements (e.g. flex items and grid items).
    PaintPhase paintPhaseToUse = IsExcludedAndPlacedInBorder() ? paintInfo.Phase : PaintPhase::Foreground;
    if (paintInfo.Phase == PaintPhase::Selection || paintInfo.Phase == PaintPhase::EventRegion
        || paintInfo.Phase == PaintPhase::TextClip)
    {
      Paint(paintInfo, childPoint);
    }
    else if (paintInfo.Phase == paintPhaseToUse)
    {
      PaintPhaseOf(*this, PaintPhase::BlockBackground, paintInfo, childPoint);
      PaintPhaseOf(*this, PaintPhase::ChildBlockBackgrounds, paintInfo, childPoint);
      PaintPhaseOf(*this, PaintPhase::Float, paintInfo, childPoint);
      PaintPhaseOf(*this, PaintPhase::Foreground, paintInfo, childPoint);
      PaintPhaseOf(*this, PaintPhase::Outline, paintInfo, childPoint);

      // Reset |paintInfo| to the original phase.
      paintInfo.Phase = paintPhaseToUse;
    }
  }

#pragma endregion

#pragma region Layout

  void RenderElement::Layout() noexcept
  {
    krys_debug_assert(NeedsLayout());
    for (auto *child = FirstChild(); child; child = child->NextSibling())
    {
      if (child->NeedsLayout())
      {
        Downcast<RenderElement>(*child).Layout();
      }
      krys_debug_assert(!child->NeedsLayout());
    }
    ClearNeedsLayout();
  }

  void RenderElement::ClearNeedsLayoutForSkippedContent() noexcept
  {
    for (auto &descendant : DescendantsOfTypePostOrder<RenderObject>(*this))
    {
      descendant.ClearNeedsLayout(HadSkippedLayout::Yes);
    }
    ClearNeedsLayout(HadSkippedLayout::Yes);
  }

  void RenderElement::LayoutIfNeeded() noexcept
  {
    if (!NeedsLayout())
    {
      return;
    }
    // FIXME: Replace this with ASSERT after fixing FC layout code not calling into child layout.
    if (LayoutContext().IsSkippedContentForLayout(*this))
    {
      ClearNeedsLayoutForSkippedContent();
      return;
    }
    Layout();
    if (css::IsAnchorPositioned(Style()))
    {
      css::CaptureScrollSnapshots(Downcast<RenderBox>(*this));
    }
  }

  void RenderElement::SetChildNeedsLayout(MarkingBehavior markParents) noexcept
  {
    krys_debug_assert(!IsSetNeedsLayoutForbidden());
    if (NormalChildNeedsLayout())
    {
      return;
    }
    SetNormalChildNeedsLayoutBit(true);
    if (markParents == MarkingBehavior::MarkContainingBlockChain)
    {
      ScheduleLayout(MarkContainingBlocksForLayout());
    }
  }

  void RenderElement::SetNeedsOutOfFlowMovementLayout(const css::ComputedStyle *oldStyle) noexcept
  {
    krys_debug_assert(!IsSetNeedsLayoutForbidden());
    if (NeedsOutOfFlowMovementLayout())
    {
      return;
    }
    SetNeedsOutOfFlowMovementLayoutBit(true);
    ScheduleLayout(MarkContainingBlocksForLayout());
    if (HasLayer())
    {
      if (oldStyle && css::DifferenceRequiresLayerRepaint(Style(), *oldStyle, false))
      {
        SetLayerNeedsFullRepaint();
      }
      else
      {
        SetLayerNeedsFullRepaintForOutOfFlowMovementLayout();
      }
    }
  }

  void RenderElement::ClearChildNeedsLayout() noexcept
  {
    SetNormalChildNeedsLayoutBit(false);
    SetOutOfFlowChildNeedsLayoutBit(false);
    SetNeedsSimplifiedNormalFlowLayoutBit(false);
    SetNeedsOutOfFlowMovementLayoutBit(false);
    SetOutOfFlowChildNeedsStaticPositionLayoutBit(false);
  }

  void RenderElement::SetNeedsLayoutForStyleDifference(css::StyleDifference diff,
                                                       const css::ComputedStyle *oldStyle) noexcept
  {
    if (diff == css::StyleDifferenceResult::Layout)
    {
      SetNeedsLayoutAndPreferredWidthsUpdate();
    }
    else if (diff == css::StyleDifferenceResult::LayoutOutOfFlowMovementOnly)
    {
      SetNeedsOutOfFlowMovementLayout(oldStyle);
    }
    else if (diff == css::StyleDifferenceResult::OverflowAndOutOfFlowMovement)
    {
      SetNeedsOutOfFlowMovementLayout(oldStyle);
      SetNeedsLayoutForOverflowChange();
    }
    else if (diff == css::StyleDifferenceResult::Overflow)
    {
      SetNeedsLayoutForOverflowChange();
    }
  }

  void RenderElement::SetNeedsLayoutForOverflowChange() noexcept
  {
    krys_debug_assert(!IsSetNeedsLayoutForbidden());
    // FIXME: Eagerly preventing simplified layout due to the (unlikely) possibility of a size change
    // is possibly wasteful. We could in theory detect an actual change during layout, and
    // unwind back to restart proper layout.
    if (OverflowChangesMayAffectLayout())
    {
      SetNeedsLayout();
      return;
    }
    if (NeedsSimplifiedNormalFlowLayout())
    {
      return;
    }
    SetNeedsSimplifiedNormalFlowLayoutBit(true);
    ScheduleLayout(MarkContainingBlocksForLayout());
    if (HasLayer())
    {
      SetLayerNeedsFullRepaint();
    }
  }

  void RenderElement::SetOutOfFlowChildNeedsStaticPositionLayout() noexcept
  {
    // FIXME: Currently this dirty bit has a very limited useage but should be expanded to
    // optimize all kinds of out-of-flow cases.
    // It's also assumed that regular, positioned child related bits are already set.
    krys_debug_assert(!IsSetNeedsLayoutForbidden());
    krys_debug_assert(OutOfFlowChildNeedsLayout() || SelfNeedsLayout() || NeedsSimplifiedNormalFlowLayout()
                      || !Parent());
    SetOutOfFlowChildNeedsStaticPositionLayoutBit(true);
  }

#pragma endregion

  namespace
  {
    KRYS_NODISCARD bool GetLeadingCorner(const RenderElement &renderer, PointF &point,
                                         bool &insideFixed) noexcept
    {
      if (renderer.IsSVGRenderer())
      {
        point = renderer.LocalToAbsoluteQuad(renderer.StrokeBoundingBox(), MapCoordinatesMode::UseTransforms)
                  .BoundingBox()
                  .MinXMinYCorner();
        return true;
      }

      if (!renderer.IsInline() || renderer.IsBlockLevelReplacedOrAtomicInline())
      {
        point = renderer.LocalToAbsolute(PointF(), MapCoordinatesMode::UseTransforms, &insideFixed);
        return true;
      }

      // find the next text/image child, to get a position
      const RenderObject *o = &renderer;
      while (o)
      {
        const auto *p = o;
        if (auto *child = o->FirstChildSlow())
        {
          o = child;
        }
        else if (o->NextSibling())
        {
          o = o->NextSibling();
        }
        else
        {
          const RenderObject *next = nullptr;
          while (!next && o->Parent())
          {
            o = o->Parent();
            next = o->NextSibling();
          }
          o = next;

          if (!o)
          {
            break;
          }
        }
        krys_debug_assert(o);

        if (!o->IsInline() || o->IsBlockLevelReplacedOrAtomicInline())
        {
          point = o->LocalToAbsolute(PointF(), MapCoordinatesMode::UseTransforms, &insideFixed);
          return true;
        }

        auto *textRenderer = DynamicDowncast<RenderText>(*o);
        if (p->GetNode() && p->GetNode() == renderer.GetElement() && textRenderer
            && !inline_iterator::LineLeftmostTextBoxFor(*textRenderer))
        {
          // do nothing - skip unrendered whitespace that is a child or next sibling of the anchor
        }
        else if (textRenderer || o->IsBlockLevelReplacedOrAtomicInline())
        {
          point = PointF();
          if (textRenderer)
          {
            if (auto run = inline_iterator::LineLeftmostTextBoxFor(*textRenderer))
            {
              point.Move(static_cast<float>(textRenderer->LinesBoundingBox().X()),
                         run->GetLineBox()->ContentLogicalTop());
            }
          }
          else if (auto *box = DynamicDowncast<RenderBox>(*o))
          {
            point.MoveBy(PointF(box->Location()));
          }
          point = o->Container()->LocalToAbsolute(point, MapCoordinatesMode::UseTransforms, &insideFixed);
          return true;
        }
      }

      // If the target doesn't have any children or siblings that could be used to calculate the scroll
      // position, we must be at the end of the document. Scroll to the bottom.
      // FIXME: who said anything about scrolling?
      if (!o && renderer.GetDocument().View())
      {
        point = PointF(0, static_cast<float>(renderer.View().LayoutOverflowRect().MaxY().ToInt()));
        return true;
      }
      return false;
    }

    KRYS_NODISCARD bool GetTrailingCorner(const RenderElement &renderer, PointF &point,
                                          bool &insideFixed) noexcept
    {
      if (renderer.IsSVGRenderer())
      {
        point = renderer.LocalToAbsoluteQuad(renderer.StrokeBoundingBox(), MapCoordinatesMode::UseTransforms)
                  .BoundingBox()
                  .MaxXMaxYCorner();
        return true;
      }

      if (!renderer.IsInline() || renderer.IsBlockLevelReplacedOrAtomicInline())
      {
        point = renderer.LocalToAbsolute(PointF(Downcast<RenderBox>(renderer).Size()),
                                         MapCoordinatesMode::UseTransforms, &insideFixed);
        return true;
      }

      // find the last text/image child, to get a position
      const RenderObject *o = &renderer;
      while (o)
      {
        if (auto *child = o->LastChildSlow())
        {
          o = child;
        }
        else if (o->PreviousSibling())
        {
          o = o->PreviousSibling();
        }
        else
        {
          const RenderObject *prev = nullptr;
          while (!prev)
          {
            o = o->Parent();
            if (!o)
            {
              return false;
            }
            prev = o->PreviousSibling();
          }
          o = prev;
        }
        krys_debug_assert(o);
        if (auto *textRenderer = DynamicDowncast<RenderText>(*o);
            textRenderer || o->IsBlockLevelReplacedOrAtomicInline())
        {
          point = PointF();
          if (textRenderer)
          {
            auto linesBox = LayoutRect(textRenderer->LinesBoundingBox());
            if (!linesBox.MaxX() && !linesBox.MaxY())
            {
              continue;
            }
            point.MoveBy(PointF(linesBox.MaxXMaxYCorner()));
          }
          else
          {
            point.MoveBy(PointF(Downcast<RenderBox>(*o).FrameRect().MaxXMaxYCorner()));
          }
          point = o->Container()->LocalToAbsolute(point, MapCoordinatesMode::UseTransforms, &insideFixed);
          return true;
        }
      }
      return true;
    }
  }

  LayoutRect RenderElement::AbsoluteAnchorRect(bool *insideFixed) const noexcept
  {
    PointF leading;
    PointF trailing;
    bool leadingInFixed = false;
    bool trailingInFixed = false;
    (void)GetLeadingCorner(*this, leading, leadingInFixed);
    (void)GetTrailingCorner(*this, trailing, trailingInFixed);

    auto upperLeft = leading;
    auto lowerRight = trailing;

    // Vertical writing modes might mean the leading point is not in the top left
    if (!IsInline() || IsBlockLevelReplacedOrAtomicInline())
    {
      upperLeft = PointF(std::min(leading.X(), trailing.X()), std::min(leading.Y(), trailing.Y()));
      lowerRight = PointF(std::max(leading.X(), trailing.X()), std::max(leading.Y(), trailing.Y()));
    } // Otherwise, it's not obvious what to do.

    if (insideFixed)
    {
      // For now, just look at the leading corner. Handling one inside fixed and one not would be tricky.
      *insideFixed = leadingInFixed;
    }

    return EnclosingLayoutRect(RectF(upperLeft, lowerRight.ExpandedTo(upperLeft) - upperLeft));
  }

  Pair<LayoutRect, LayoutRect>
    RenderElement::AbsoluteAnchorRectWithScrollMargin(bool *insideFixed) const noexcept
  {
    auto anchorRect = AbsoluteAnchorRect(insideFixed);

    const auto &scrollMarginBox = Style().GetScrollMarginBox();
    // The scroll snap specification says that the scroll-margin should be applied in the
    // coordinate system of the scroll container and applied to the rectangular bounding
    // box of the transformed border box of the target element.
    // See https://www.w3.org/TR/css-scroll-snap-1/#scroll-margin.
    auto marginRect = anchorRect;
    Expand(marginRect, css::ExtentForRect(scrollMarginBox, anchorRect, Style().UsedZoomForLength()));
    return {marginRect, anchorRect};
  }

  bool RenderElement::VisibleToHitTesting(const HitTestRequest *request) const noexcept
  {
    auto visibility =
      !request || request->UserTriggered() ? css::used::Visibility(Style()) : Style().Visibility();
    return visibility == css::computed::Visibility::Visible && !IsSkippedContent()
           && ((request && request->IgnoreCSSPointerEventsProperty())
               || css::used::PointerEvents(Style()) != css::computed::PointerEvents::None);
  }
}
