/*
 * Copyright (C) 2020-2022 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Layout/Integration/LayoutIntegrationBoxTreeUpdater.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/SliderThumbElement.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/Text/TextUtil.hpp"
#include "Krystal.Web/Layout/LayoutTree/FormattingContextBoxIterator.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/Rendering/AnonymousStyle.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderTextControl.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListMarker.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/Line/InlineWalker.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderCombineText.hpp"
#include "Krystal.Web/Rendering/RenderFlexibleBox.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderLineBreak.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderImage.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderReplaced.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGInline.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTable.hpp"

namespace krys::web::layout_integration
{
  namespace
  {
    KRYS_NODISCARD UniquePtr<css::ComputedStyle> FirstLineStyleFor(const RenderObject &renderer) noexcept
    {
      const auto &firstLineStyle = renderer.FirstLineStyle();
      if (&renderer.Style() == &firstLineStyle)
      {
        return nullptr;
      }
      return css::ComputedStyle::ClonePtr(firstLineStyle);
    }

    KRYS_NODISCARD layout::Box::AnonymousBox IsAnonymous(const RenderObject &renderer) noexcept
    {
      return renderer.IsAnonymous() ? layout::Box::AnonymousBox::Yes : layout::Box::AnonymousBox::No;
    }

    KRYS_NODISCARD layout::Box::ElementAttributes ElementAttributes(const RenderElement &renderer) noexcept
    {
      auto nodeType = [&]
      {
        if (Is<RenderListMarker>(renderer))
        {
          return layout::Box::NodeType::ListMarker;
        }

        if (Is<RenderReplaced>(renderer))
        {
          return Is<RenderImage>(renderer) ? layout::Box::NodeType::Image
                                           : layout::Box::NodeType::ReplacedElement;
        }

        // The slider container is a flex box of its own element (upstream's RenderSliderContainer).
        if (renderer.IsRenderButton() || renderer.IsRenderMenuList()
            || Is<RenderTextControlInnerContainer>(renderer) || renderer.IsRenderSlider()
            || Is<html::SliderContainerElement>(renderer.GetElement()))
        {
          return layout::Box::NodeType::ImplicitFlexBox;
        }

        if (auto *renderLineBreak = DynamicDowncast<RenderLineBreak>(renderer))
        {
          return renderLineBreak->IsWBR() ? layout::Box::NodeType::WordBreakOpportunity
                                          : layout::Box::NodeType::LineBreak;
        }

        if (Is<RenderTable>(renderer))
        {
          return layout::Box::NodeType::TableBox;
        }

        return layout::Box::NodeType::GenericElement;
      }();
      return {nodeType, IsAnonymous(renderer)};
    }
  }

  BoxTreeUpdater::BoxTreeUpdater(RenderBlock &rootRenderer) noexcept
      : _rootRenderer(rootRenderer), _document(ShareCheckedPtr(&rootRenderer.GetDocument()))
  {
  }

  BoxTreeUpdater::BoxTreeUpdater(RenderBlock &rootRenderer, const Document &document) noexcept
      : _rootRenderer(rootRenderer), _document(ShareCheckedPtr(&document))
  {
  }

  BoxTreeUpdater::~BoxTreeUpdater() noexcept = default;

  CheckedRef<layout::ElementBox> BoxTreeUpdater::Build() noexcept
  {
    auto *rootBox = _rootRenderer.LayoutBox();
    if (!rootBox)
    {
      auto newRootBox = CreateLayoutBox(_rootRenderer);
      rootBox = Downcast<layout::ElementBox>(newRootBox.get());
      _rootRenderer.SetLayoutBox(*rootBox);
      GetInitialContainingBlock().AppendChild(krys::move(newRootBox));
    }

    if (Is<RenderBlockFlow>(_rootRenderer))
    {
      rootBox->SetIsInlineIntegrationRoot();
    }

    auto isAnonymousTextIndentCandidateForIntegration = [&]
    {
      if (!_rootRenderer.IsAnonymousBlock())
      {
        return false;
      }

      if (_rootRenderer.IsBlockBox())
      {
        return !_rootRenderer.Parent() || _rootRenderer.Parent()->FirstChild() == &_rootRenderer;
      }

      // E.g. flex and grid items are not block boxes (they are block containers though).
      return _rootRenderer.IsBlockContainer();
    };
    rootBox->SetIsAnonymousTextIndentCandidateForIntegration(isAnonymousTextIndentCandidateForIntegration());

    if (Is<RenderBlockFlow>(_rootRenderer))
    {
      BuildTreeForInlineContent();
    }
    else if (Is<RenderFlexibleBox>(_rootRenderer))
    {
      BuildTreeForFlexContent();
    }
    else if (Is<RenderGrid>(_rootRenderer))
    {
      BuildTreeForGridContent();
    }
    else
    {
      krys_debug_assert_msg(false, "Not implemented yet");
    }

    return ShareCheckedRef(RootLayoutBox());
  }

  void BoxTreeUpdater::TearDown() noexcept
  {
    if (_document->RenderTreeBeingDestroyed())
    {
      RootLayoutBox().DestroyChildren();
      return;
    }

    List<layout::Box *> boxesToDetach;
    for (auto &constLayoutBox : layout::FormattingContextBoxes(RootLayoutBox()))
    {
      auto &layoutBox = const_cast<layout::Box &>(constLayoutBox);
      auto *renderer = layoutBox.RendererForIntegration();
      if (!renderer)
      {
        continue;
      }

      auto *renderBlockFlow = DynamicDowncast<RenderBlockFlow>(*renderer);
      auto isLFCInlineBlock = renderBlockFlow && renderBlockFlow->InlineLayout();
      if (isLFCInlineBlock)
      {
        boxesToDetach.push_back(&layoutBox);
      }
    }

    for (auto *toDetach : boxesToDetach)
    {
      auto detachedBox = toDetach->RemoveFromParent();
      GetInitialContainingBlock().AppendChild(krys::move(detachedBox));
    }

    if (&RootLayoutBox().Parent() == &GetInitialContainingBlock())
    {
      (void)RootLayoutBox().RemoveFromParent();
    }
    else
    {
      RootLayoutBox().DestroyChildren();
    }
  }

  void BoxTreeUpdater::AdjustStyleIfNeeded(const RenderElement &renderer, css::ComputedStyle &style,
                                           css::ComputedStyle *firstLineStyle) noexcept
  {
    auto adjustStyle = [&](css::ComputedStyle &styleToAdjust)
    {
      if (Is<RenderBlock>(renderer))
      {
        if (styleToAdjust.Display() == css::computed::Display::Inline)
        {
          styleToAdjust.SetDisplay(css::computed::Display::InlineBlock);
        }

        if (renderer.IsAnonymousBlock())
        {
          const auto &anonBlockParentStyle = renderer.Parent()->Style();
          // overflow and text-overflow property values don't get forwarded to anonymous block boxes.
          // e.g. <div style="overflow: hidden; text-overflow: ellipsis; width: 100px; white-space: pre;">this
          // text should have ellipsis<div></div></div>
          styleToAdjust.SetTextOverflow(anonBlockParentStyle.TextOverflow());
          styleToAdjust.SetOverflowX(anonBlockParentStyle.OverflowX());
          styleToAdjust.SetOverflowY(anonBlockParentStyle.OverflowY());
        }

        if (renderer.IsRenderTextControl() || renderer.IsRenderMathMLMath())
        {
          // Something like <input style="appearance:none; display:table-header-group"> confuses IFC.
          if (css::computed::IsInternalTableBox(styleToAdjust.Display())
              || styleToAdjust.Display() == css::computed::Display::TableCaption)
          {
            styleToAdjust.SetDisplay(css::computed::Display::Block);
          }
        }
        return;
      }

      if (auto *renderInline = DynamicDowncast<RenderInline>(renderer))
      {
        auto isSupportedInlineDisplay = [&]
        {
          auto display = styleToAdjust.Display();
          if (display == css::computed::Display::RubyBase
              || display == css::computed::Display::RubyAnnotation)
          {
            return renderInline->Parent()->Style().Display() == css::computed::Display::Ruby;
          }
          if (Is<RenderSVGInline>(*renderInline))
          {
            return display == css::computed::Display::Inline;
          }
          return css::computed::IsInlineType(styleToAdjust.Display());
        };

        if (!isSupportedInlineDisplay())
        {
          styleToAdjust.SetDisplay(css::computed::Display::Inline);
        }
        if (Is<RenderSVGInline>(*renderInline))
        {
          styleToAdjust.SetFloating(css::computed::Float::None);
        }
        return;
      }

      if (auto *renderLineBreak = DynamicDowncast<RenderLineBreak>(renderer))
      {
        if (!css::computed::IsOutOfFlow(styleToAdjust.Position()))
        {
          // Force in-flow display value to inline (see webkit.org/b/223151).
          styleToAdjust.SetDisplay(css::computed::Display::Inline);
        }

        styleToAdjust.SetFloating(css::computed::Float::None);
        // Clear property should only apply on block elements, however,
        // it appears that browsers seem to ignore it on <br> inline elements.
        // https://drafts.csswg.org/css2/#propdef-clear
        if (renderLineBreak->IsWBR())
        {
          styleToAdjust.SetClear(css::computed::Clear::None);
        }
        return;
      }
    };

    adjustStyle(style);
    if (firstLineStyle)
    {
      adjustStyle(*firstLineStyle);
    }
  }

  UniquePtr<layout::Box> BoxTreeUpdater::CreateLayoutBox(RenderObject &renderer) noexcept
  {
    UniquePtr<css::ComputedStyle> firstLineStyle = FirstLineStyleFor(renderer);

    if (auto *textRenderer = DynamicDowncast<RenderText>(renderer))
    {
      auto style = CreateAnonymousStyleWithDisplay(textRenderer->Style(), css::computed::Display::Inline);

      auto *combineTextRenderer = DynamicDowncast<RenderCombineText>(*textRenderer);
      auto isCombinedText = combineTextRenderer && combineTextRenderer->IsCombined();
      utf8_string text = isCombinedText ? textRenderer->OriginalText() : textRenderer->Text();

      auto canUseSimpleFontCodePath = textRenderer->CanUseSimpleFontCodePath();
      auto canUseSimplifiedTextMeasuring = textRenderer->CanUseSimplifiedTextMeasuring();
      if (!canUseSimplifiedTextMeasuring)
      {
        canUseSimplifiedTextMeasuring =
          canUseSimpleFontCodePath
          && layout::TextUtil::CanUseSimplifiedTextMeasuring(
            text, style.GetFontCascade(), css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()),
            firstLineStyle.get());
        textRenderer->SetCanUseSimplifiedTextMeasuring(*canUseSimplifiedTextMeasuring);
      }

      auto hasPositionDependentContentWidth = textRenderer->HasPositionDependentContentWidth();
      if (!hasPositionDependentContentWidth)
      {
        hasPositionDependentContentWidth = layout::TextUtil::HasPositionDependentContentWidth(text);
        textRenderer->SetHasPositionDependentContentWidth(*hasPositionDependentContentWidth);
      }

      auto hasStrongDirectionalityContent = textRenderer->HasStrongDirectionalityContent();
      if (!hasStrongDirectionalityContent)
      {
        hasStrongDirectionalityContent = layout::TextUtil::ContainsStrongDirectionalityText(text);
        textRenderer->SetHasStrongDirectionalityContent(*hasStrongDirectionalityContent);
      }

      using ContentCharacteristic = layout::InlineTextBox::ContentCharacteristic;
      auto contentCharacteristic = EnumSet<ContentCharacteristic> {};
      if (canUseSimpleFontCodePath)
      {
        contentCharacteristic.Add(ContentCharacteristic::CanUseSimpleFontCodepath);
      }
      if (textRenderer->ShouldUseSimpleGlyphOverflowCodePath())
      {
        contentCharacteristic.Add(ContentCharacteristic::ShouldUseSimpleGlyphOverflowCodePath);
      }
      if (*canUseSimplifiedTextMeasuring)
      {
        contentCharacteristic.Add(ContentCharacteristic::CanUseSimplifiedContentMeasuring);
      }
      if (*hasPositionDependentContentWidth)
      {
        contentCharacteristic.Add(ContentCharacteristic::HasPositionDependentContentWidth);
      }
      if (*hasStrongDirectionalityContent)
      {
        contentCharacteristic.Add(ContentCharacteristic::HasStrongDirectionalityContent);
      }
      return CreateUnique<layout::InlineTextBox>(krys::move(text), isCombinedText, contentCharacteristic,
                                                 krys::move(style), krys::move(firstLineStyle));
    }

    auto &renderElement = Downcast<RenderElement>(renderer);
    auto style = css::ComputedStyle::Clone(renderElement.Style());
    AdjustStyleIfNeeded(renderElement, style, firstLineStyle.get());

    if (auto *listMarkerRenderer = DynamicDowncast<RenderListMarker>(renderElement))
    {
      EnumSet<layout::ElementBox::ListMarkerAttribute> listMarkerAttributes;
      if (listMarkerRenderer->IsImage())
      {
        listMarkerAttributes.Add(layout::ElementBox::ListMarkerAttribute::Image);
      }
      if (!listMarkerRenderer->IsInside())
      {
        listMarkerAttributes.Add(layout::ElementBox::ListMarkerAttribute::Outside);
      }
      return CreateUnique<layout::ElementBox>(ElementAttributes(renderElement), listMarkerAttributes,
                                              krys::move(style), krys::move(firstLineStyle));
    }

    return CreateUnique<layout::ElementBox>(ElementAttributes(renderElement), krys::move(style),
                                            krys::move(firstLineStyle));
  }

  void BoxTreeUpdater::BuildTreeForInlineContent() noexcept
  {
    for (auto walker = InlineWalker(Downcast<RenderBlockFlow>(_rootRenderer)); !walker.AtEnd();
         walker.Advance())
    {
      auto &childRenderer = *walker.Current();
      auto childLayoutBox = [&]
      {
        if (auto *existingChildBox = childRenderer.LayoutBox())
        {
          return existingChildBox->RemoveFromParent();
        }
        return CreateLayoutBox(childRenderer);
      };
      InsertChild(childLayoutBox(), childRenderer, childRenderer.PreviousSibling());
    }
  }

  void BoxTreeUpdater::BuildTreeForFlexContent() noexcept
  {
    for (auto &flexItemRenderer : ChildrenOfType<RenderElement>(_rootRenderer))
    {
      if (auto *existingChildBox = flexItemRenderer.LayoutBox())
      {
        InsertChild(existingChildBox->RemoveFromParent(), flexItemRenderer,
                    flexItemRenderer.PreviousSibling());
        continue;
      }

      auto style = css::ComputedStyle::Clone(flexItemRenderer.Style());
      auto flexItemBox =
        CreateUnique<layout::ElementBox>(ElementAttributes(flexItemRenderer), krys::move(style));
      InsertChild(krys::move(flexItemBox), flexItemRenderer, flexItemRenderer.PreviousSibling());
    }
  }

  void BoxTreeUpdater::BuildTreeForGridContent() noexcept
  {
    for (auto &gridItemRenderer : ChildrenOfType<RenderElement>(_rootRenderer))
    {
      if (auto *existingChildBox = gridItemRenderer.LayoutBox())
      {
        InsertChild(existingChildBox->RemoveFromParent(), gridItemRenderer,
                    gridItemRenderer.PreviousSibling());
        continue;
      }

      auto style = css::ComputedStyle::Clone(gridItemRenderer.Style());
      auto gridItemBox =
        CreateUnique<layout::ElementBox>(ElementAttributes(gridItemRenderer), krys::move(style));
      InsertChild(krys::move(gridItemBox), gridItemRenderer, gridItemRenderer.PreviousSibling());
    }
  }

  void BoxTreeUpdater::InsertChild(UniquePtr<layout::Box> childBox, RenderObject &childRenderer,
                                   const RenderObject *beforeChild) noexcept
  {
    auto &parentBox = *childRenderer.Parent()->LayoutBox();
    auto *beforeChildBox = beforeChild ? beforeChild->LayoutBox() : nullptr;
    childRenderer.SetLayoutBox(*childBox);
    parentBox.InsertChild(krys::move(childBox), const_cast<layout::Box *>(beforeChildBox));
  }

  namespace
  {
    void UpdateContentCharacteristic(const RenderText &rendererText,
                                     layout::InlineTextBox &inlineTextBox) noexcept
    {
      const auto &rendererStyle = rendererText.Style();
      auto shouldUpdateContentCharacteristic = !rendererStyle.FontCascadeEqual(inlineTextBox.Style());
      if (!shouldUpdateContentCharacteristic)
      {
        return;
      }

      using ContentCharacteristic = layout::InlineTextBox::ContentCharacteristic;
      auto contentCharacteristic = EnumSet<ContentCharacteristic> {};
      // These may only change when content changes.
      if (inlineTextBox.CanUseSimpleFontCodePath())
      {
        contentCharacteristic.Add(ContentCharacteristic::CanUseSimpleFontCodepath);
      }
      if (inlineTextBox.ShouldUseSimpleGlyphOverflowCodePath())
      {
        contentCharacteristic.Add(ContentCharacteristic::ShouldUseSimpleGlyphOverflowCodePath);
      }
      if (inlineTextBox.HasPositionDependentContentWidth())
      {
        contentCharacteristic.Add(ContentCharacteristic::HasPositionDependentContentWidth);
      }
      if (inlineTextBox.HasStrongDirectionalityContent())
      {
        contentCharacteristic.Add(ContentCharacteristic::HasStrongDirectionalityContent);
      }

      if (inlineTextBox.CanUseSimpleFontCodePath()
          && layout::TextUtil::CanUseSimplifiedTextMeasuring(
            inlineTextBox.Content(), rendererStyle.GetFontCascade(),
            css::computed::CollapsesWhiteSpace(rendererStyle.WhiteSpaceCollapse()),
            &rendererText.FirstLineStyle()))
      {
        contentCharacteristic.Add(ContentCharacteristic::CanUseSimplifiedContentMeasuring);
      }

      inlineTextBox.SetContentCharacteristic(contentCharacteristic);
    }

    void UpdateListMarkerAttributes(const RenderListMarker &listMarkerRenderer,
                                    layout::ElementBox &layoutBox) noexcept
    {
      auto listMarkerAttributes = EnumSet<layout::ElementBox::ListMarkerAttribute> {};
      if (listMarkerRenderer.IsImage())
      {
        listMarkerAttributes.Add(layout::ElementBox::ListMarkerAttribute::Image);
      }
      if (!listMarkerRenderer.IsInside())
      {
        listMarkerAttributes.Add(layout::ElementBox::ListMarkerAttribute::Outside);
      }
      layoutBox.SetListMarkerAttributes(listMarkerAttributes);
    }
  }

  void BoxTreeUpdater::UpdateStyle(const RenderObject &renderer) noexcept
  {
    auto *layoutBox = const_cast<layout::Box *>(renderer.LayoutBox());
    if (!layoutBox)
    {
      krys_debug_assert(false);
      return;
    }

    if (auto *renderText = DynamicDowncast<RenderText>(renderer))
    {
      if (auto *inlineTextBox = DynamicDowncast<layout::InlineTextBox>(*layoutBox))
      {
        UpdateContentCharacteristic(*renderText, *inlineTextBox);
        inlineTextBox->UpdateStyle(
          CreateAnonymousStyleWithDisplay(renderText->Style(), css::computed::Display::Inline),
          FirstLineStyleFor(*renderText));
        return;
      }
      krys_debug_assert(false);
      return;
    }

    auto firstLineNewStyle = FirstLineStyleFor(renderer);
    auto newStyle = css::ComputedStyle::Clone(Downcast<RenderElement>(renderer).Style());
    AdjustStyleIfNeeded(Downcast<RenderElement>(renderer), newStyle, firstLineNewStyle.get());
    layoutBox->UpdateStyle(krys::move(newStyle), krys::move(firstLineNewStyle));

    if (auto *listMarkerRenderer = DynamicDowncast<RenderListMarker>(renderer);
        listMarkerRenderer && Is<layout::ElementBox>(*layoutBox))
    {
      UpdateListMarkerAttributes(*listMarkerRenderer, Downcast<layout::ElementBox>(*layoutBox));
    }
  }

  void BoxTreeUpdater::UpdateContent(const RenderText &textRenderer) noexcept
  {
    auto &inlineTextBox = const_cast<layout::InlineTextBox &>(*textRenderer.LayoutBox());
    const auto &style = inlineTextBox.Style();

    auto *combineTextRenderer = DynamicDowncast<RenderCombineText>(textRenderer);
    utf8_string text = combineTextRenderer && combineTextRenderer->IsCombined() ? textRenderer.OriginalText()
                                                                                : textRenderer.Text();

    using ContentCharacteristic = layout::InlineTextBox::ContentCharacteristic;
    auto contentCharacteristic = EnumSet<ContentCharacteristic> {};
    if (textRenderer.CanUseSimpleFontCodePath())
    {
      contentCharacteristic.Add(ContentCharacteristic::CanUseSimpleFontCodepath);
    }
    if (textRenderer.CanUseSimpleFontCodePath()
        && layout::TextUtil::CanUseSimplifiedTextMeasuring(
          text, style.GetFontCascade(), css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()),
          &inlineTextBox.FirstLineStyle()))
    {
      contentCharacteristic.Add(ContentCharacteristic::CanUseSimplifiedContentMeasuring);
    }
    if (textRenderer.ShouldUseSimpleGlyphOverflowCodePath())
    {
      contentCharacteristic.Add(ContentCharacteristic::ShouldUseSimpleGlyphOverflowCodePath);
    }

    auto hasPositionDependentContentWidth = textRenderer.HasPositionDependentContentWidth();
    if (!hasPositionDependentContentWidth)
    {
      hasPositionDependentContentWidth = layout::TextUtil::HasPositionDependentContentWidth(text);
      const_cast<RenderText &>(textRenderer)
        .SetHasPositionDependentContentWidth(*hasPositionDependentContentWidth);
    }
    if (*hasPositionDependentContentWidth)
    {
      contentCharacteristic.Add(ContentCharacteristic::HasPositionDependentContentWidth);
    }

    auto hasStrongDirectionalityContent = textRenderer.HasStrongDirectionalityContent();
    if (!hasStrongDirectionalityContent)
    {
      hasStrongDirectionalityContent = layout::TextUtil::ContainsStrongDirectionalityText(text);
      const_cast<RenderText &>(textRenderer)
        .SetHasStrongDirectionalityContent(*hasStrongDirectionalityContent);
    }
    if (*hasStrongDirectionalityContent)
    {
      contentCharacteristic.Add(ContentCharacteristic::HasStrongDirectionalityContent);
    }

    inlineTextBox.SetContent(krys::move(text), contentCharacteristic);
  }

  const layout::Box &BoxTreeUpdater::Insert(const RenderElement &, RenderObject &child,
                                            const RenderObject *beforeChild) noexcept
  {
    InsertChild(CreateLayoutBox(child), child, beforeChild);
    return *child.LayoutBox();
  }

  UniquePtr<layout::Box> BoxTreeUpdater::Remove(const RenderElement &, RenderObject &child) noexcept
  {
    krys_debug_assert(child.LayoutBox());
    auto *layoutBox = child.LayoutBox();
    child.ClearLayoutBox();
    return layoutBox->RemoveFromParent();
  }

  const layout::ElementBox &BoxTreeUpdater::RootLayoutBox() const noexcept
  {
    return *_rootRenderer.LayoutBox();
  }

  layout::ElementBox &BoxTreeUpdater::RootLayoutBox() noexcept
  {
    return *_rootRenderer.LayoutBox();
  }

  layout::InitialContainingBlock &BoxTreeUpdater::GetInitialContainingBlock() noexcept
  {
    return _rootRenderer.View().GetInitialContainingBlock();
  }
}
