/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2004-2005 Allan Sandfeld Jensen (kde@carewolf.com)
 * Copyright (C) 2006, 2007 Nicholas Shanks (webkit@nickshanks.com)
 * Copyright (C) 2005-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alexey Proskuryakov <ap@webkit.org>
 * Copyright (C) 2007, 2008 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2008, 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 * Copyright (c) 2011, Code Aurora Forum. All rights reserved.
 * Copyright (C) Research In Motion Limited 2011. All rights reserved.
 * Copyright (C) 2012-2020 Google Inc. All rights reserved.
 * Copyright (C) 2014, 2020, 2022 Igalia S.L.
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

#include "Krystal.Web/CSS/Cascade/StyleAdjuster.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfPosition.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Contain/Used/Contain.hpp"
#include "Krystal.Web/CSS/Contain/Used/ContentVisibility.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Display/Computed/DisplayQueries.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridQueries.hpp"
#include "Krystal.Web/CSS/PointerEvents/Used/TouchAction.hpp"
#include "Krystal.Web/CSS/Position/Computed/PositionQueries.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Selectors/UserAgentParts.hpp"
#include "Krystal.Web/CSS/TextDecoration/Used/TextDecorationLine.hpp"
#include "Krystal.Web/CSS/UI/Used/Inertness.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLMathElement.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include "Krystal.Web/Rendering/Style/LineBoxSizing.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGForeignObjectElement.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD bool IsHTMLElement(const Element *element, TagName tagName) noexcept
    {
      return element && Is<HTMLElement>(*element) && element->TagQualifiedName().TagName() == tagName;
    }

    KRYS_NODISCARD bool HasLocalName(const Element *element, TagName tagName) noexcept
    {
      return element && element->TagQualifiedName().TagName() == tagName;
    }

    KRYS_NODISCARD bool HasUnsupportedRubyDisplay(computed::Display display, const Element *element) noexcept
    {
      // Only allow ruby elements to have ruby display types for now.
      switch (display)
      {
        case computed::Display::Ruby:
        case computed::Display::RubyBlock:
          // Test for localName so this also allows WebVTT ruby elements.
          return !HasLocalName(element, TagName::ruby);
        case computed::Display::RubyAnnotation: return !HasLocalName(element, TagName::rt);
        case computed::Display::RubyBase:       krys_debug_assert(false); return false;
        default:                                return false;
      }
    }

    // MARK: - Elements

    /// @brief The rules for particular elements that their computed and used values don't cover.
    void AdjustForElement(ComputedStyle &style, const Element &elementRef) noexcept
    {
      const auto *element = &elementRef;

      // Textarea considers overflow visible as auto.
      if (IsHTMLElement(element, TagName::textarea))
      {
        style.SetOverflowX(style.OverflowX() == computed::Overflow::Visible ? computed::Overflow::Auto
                                                                            : style.OverflowX());
        style.SetOverflowY(style.OverflowY() == computed::Overflow::Visible ? computed::Overflow::Auto
                                                                            : style.OverflowY());
      }

      if (auto *input = DynamicDowncast<HTMLInputElement>(DynamicDowncast<HTMLElement>(element));
          input && input->IsPasswordField())
      {
        style.SetTextSecurity(style.InputSecurity() == computed::InputSecurity::Auto
                                ? computed::TextSecurity::Disc
                                : computed::TextSecurity::None);
      }

      // Disallow -internal-user-modify on ::pseudo elements, except if that pseudo-element targets a slot,
      // in which case we want the editability to be passed onto the slotted contents.
      if (element->IsInUserAgentShadowTree() && element->UserAgentPart() != null
          && !Is<HTMLSlotElement>(*element))
      {
        style.SetUserModify(computed::UserModify::ReadOnly);
      }

      if (IsHTMLElement(element, TagName::marquee))
      {
        // There is no marquee direction property, so marquees are horizontal.
        // Make horizontal marquees not wrap.
        style.SetWhiteSpaceCollapse(computed::WhiteSpaceCollapse::Collapse);
        style.SetTextWrapMode(computed::TextWrapMode::NoWrap);
        style.SetTextAlign(computed::TextAlign::Start);
      }

      // FIXME: Force-hide the element for its visibility adjustment (`VisibilityAdjustment::Subtree`);
      // elements have no visibility adjustment.

      if (element->InvokedPopover())
      {
        style.SetIsPopoverInvoker();
      }

      // The detailsAutoExpandEnabled setting is on by default.
      if (element->IsInUserAgentShadowTree()
          && element->UserAgentPart() == user_agent_parts::DetailsContent())
      {
        style.SetAutoRevealsWhenFound();
      }

      if (auto *htmlElement = DynamicDowncast<HTMLElement>(element);
          htmlElement && htmlElement->IsHiddenUntilFound())
      {
        style.SetAutoRevealsWhenFound();
      }
    }

    // MARK: - Rules that layout needs

    // These keep styles to what the render tree can lay out, so they're to be looked at again when it's
    // rewritten.

    void AdjustFramesetForLayout(ComputedStyle &style, const Element *element) noexcept
    {
      if (!IsHTMLElement(element, TagName::frame) && !IsHTMLElement(element, TagName::frameset))
      {
        return;
      }

      // Framesets ignore display, position and float properties.
      style.SetPosition(computed::PositionType::Static);
      style.SetEffectiveDisplay(computed::Display::Block);
      style.SetFloating(computed::Float::None);
    }

    void AdjustRubyForLayout(ComputedStyle &style, const Element *element) noexcept
    {
      // Ruby text does not support float or position. This might change with evolution of the
      // specification.
      if (IsHTMLElement(element, TagName::rt))
      {
        style.SetPosition(computed::PositionType::Static);
        style.SetFloating(computed::Float::None);
      }

      if (HasUnsupportedRubyDisplay(style.Display(), element))
      {
        style.SetEffectiveDisplay(style.Display() == computed::Display::RubyBlock
                                    ? computed::Display::Block
                                    : computed::Display::Inline);
      }
    }

    void AdjustTablePartForLayout(ComputedStyle &style, const ComputedStyle &parentStyle) noexcept
    {
      // After performing the display mutation, check table rows. We do not honor position:relative or
      // position:sticky on table rows or cells. This has been established for position:relative in CSS2.1
      // (and caused a crash in containingBlock() on some sites).
      if ((style.Display() == computed::Display::TableHeaderGroup
           || style.Display() == computed::Display::TableRowGroup
           || style.Display() == computed::Display::TableFooterGroup
           || style.Display() == computed::Display::TableRow)
          && style.Position() == computed::PositionType::Relative)
      {
        style.SetPosition(computed::PositionType::Static);
      }

      // writing-mode does not apply to table row groups, table column groups, table rows, and table columns.
      if (style.Display() == computed::Display::TableColumn
          || style.Display() == computed::Display::TableColumnGroup
          || style.Display() == computed::Display::TableFooterGroup
          || style.Display() == computed::Display::TableHeaderGroup
          || style.Display() == computed::Display::TableRow
          || style.Display() == computed::Display::TableRowGroup)
      {
        style.SetWritingMode(parentStyle.GetWritingMode().ComputedWritingMode());
      }
    }

    void AdjustTableOverflowForLayout(ComputedStyle &style) noexcept
    {
      // @see https://drafts.csswg.org/css2/#overflow
      // Tables only support overflow:hidden and overflow:visible and ignore anything else. As a table is not
      // a block container box the rules for resolving conflicting x and y values in CSS Overflow Module Level
      // 3 do not apply. Arguably overflow-x and overflow-y aren't allowed on tables but all UAs allow it.
      if (style.OverflowX() != computed::Overflow::Hidden)
      {
        style.SetOverflowX(computed::Overflow::Visible);
      }
      if (style.OverflowY() != computed::Overflow::Hidden)
      {
        style.SetOverflowY(computed::Overflow::Visible);
      }
      // If we are left with conflicting overflow values for the x and y axes on a table then resolve
      // both to Overflow::Visible. This is interoperable behaviour but is not specced anywhere.
      if (style.OverflowX() == computed::Overflow::Visible)
      {
        style.SetOverflowY(computed::Overflow::Visible);
      }
      else if (style.OverflowY() == computed::Overflow::Visible)
      {
        style.SetOverflowX(computed::Overflow::Visible);
      }
    }
  }

  StyleAdjuster::StyleAdjuster(const Document &document, const ComputedStyle &parentStyle,
                               const ComputedStyle *parentBoxStyle, Element *element) noexcept
      : _document(ShareCheckedRef(document)), _parentStyle(parentStyle),
        _parentBoxStyle(parentBoxStyle ? *parentBoxStyle : _parentStyle), _element(ShareRefPtr(element))
  {
  }

  void StyleAdjuster::AdjustFromBuilder(ComputedStyle &style) noexcept
  {
    // Do some adjustments that don't depend on element or parent style and are safe to cache.
    // This allows copy-on-write to trigger before caching.

    if (style.SpecifiedZIndex().IsAuto())
    {
      if (used::HasStackingContextProperty(style))
      {
        style.SetUsedZIndex(0);
      }
    }
    else if (style.Position() != computed::PositionType::Static)
    {
      style.SetUsedZIndex(style.SpecifiedZIndex());
    }

    // Adjust any coordinated value lists.
    style.AdjustAnimations();
    style.AdjustTransitions();
    style.AdjustBackgroundLayers();
    style.AdjustMaskLayers();

    // Do the same for scroll-timeline and view-timeline longhands.
    style.AdjustScrollTimelines();
    style.AdjustViewTimelines();
  }

  void StyleAdjuster::AdjustFirstLetterStyle(ComputedStyle &style) noexcept
  {
    if (style.GetPseudoElementType() != css::PseudoElementType::FirstLetter)
    {
      return;
    }

    // Force inline display (except for floating first-letters).
    style.SetEffectiveDisplay(style.Floating() != css::computed::Float::None ? computed::Display::Block
                                                                             : computed::Display::Inline);
  }

  void StyleAdjuster::AdjustFirstLineStyle(ComputedStyle &style) noexcept
  {
    if (style.GetPseudoElementType() != css::PseudoElementType::FirstLine)
    {
      return;
    }

    // Force inline display.
    style.SetEffectiveDisplay(computed::Display::Inline);
  }

  void StyleAdjuster::AdjustAnimatedStyle(ComputedStyle &style,
                                          EnumSet<AnimationImpact> impact) const noexcept
  {
    // The animated style keeps its overlay, which a transition may hold at auto while the element leaves
    // the top layer.
    AdjustInternal(style);

    // Set an explicit used z-index in two cases:
    // 1. When the element respects z-index, and the style has an explicit z-index set (for example, the
    //    animation itself may animate z-index).
    // 2. When we want the stacking context side-effets of explicit z-index, via forceStackingContext.
    // It's important to not clobber an existing used z-index, since an earlier animation may have set it, but
    // we may still need to update the used z-index value from the specified value.

    if (style.UsedZIndex().IsAuto() && impact.contains(AnimationImpact::ForcesStackingContext))
    {
      style.SetUsedZIndex(0);
    }
  }

  void StyleAdjuster::Adjust(ComputedStyle &style) const noexcept
  {
    style.SetOverlay(computed::OverlayForElement(_element.get()));

    AdjustInternal(style);
  }

  void StyleAdjuster::AdjustInternal(ComputedStyle &style) const noexcept
  {
    const auto *element = _element.get();
    bool isDocumentElement = element && _document->DocumentElement().get() == element;

    if (element && Is<MathMLMathElement>(*element))
    {
      style.SetLineBoxSizing(LineBoxSizing::Math);
    }

    if (style.Display() == computed::Display::Contents)
    {
      style.SetEffectiveDisplay(computed::DisplayForContents(style, element, isDocumentElement));
    }

    AdjustFramesetForLayout(style, element);

    if (computed::GeneratesBox(style.Display()))
    {
      AdjustBox(style, isDocumentElement);
    }

    if (computed::IsOutOfFlow(style.Position()))
    {
      style.SetFloating(computed::Float::None);
    }

    style.SetUsedZIndex(
      used::ZIndex(style, _parentBoxStyle, isDocumentElement || dom::IsInTopLayerOrBackdrop(style, element)));

    if (element)
    {
      AdjustForElement(style, *element);
    }

    if (used::InheritsTextDecorationLines(style, element))
    {
      style.AddToTextDecorationLineInEffect(style.TextDecorationLine());
    }
    else
    {
      style.SetTextDecorationLineInEffect(computed::TextDecorationLine {style.TextDecorationLine()});
    }

    AdjustOverflow(style);

    if (style.Appearance() != computed::Appearance::None && style.Appearance() != computed::Appearance::Base)
    {
      AdjustThemeStyle(style, _parentStyle);
    }

    if (const auto *svgElement = DynamicDowncast<SVGElement>(element))
    {
      AdjustSVGElementStyle(style, *svgElement);
    }

    style.SetJustifyItems(style.JustifyItems().ResolveLegacy(_parentBoxStyle.JustifyItems()));
    style.SetUsedTouchAction(used::TouchAction(style, _parentStyle));
    style.SetEffectiveInert(used::IsInert(style, element));
    style.SetUsedContentVisibility(used::ContentVisibility(style, _parentStyle, element));

    if (style.ContentVisibility() == computed::ContentVisibility::Auto)
    {
      style.ContainIntrinsicWidthAddAuto();
      style.ContainIntrinsicHeightAddAuto();
    }
  }

  void StyleAdjuster::AdjustBox(ComputedStyle &style, bool isDocumentElement) const noexcept
  {
    const auto *element = _element.get();

    // Tables never support the -webkit-* values for text-align and will reset back to the default.
    if (IsHTMLElement(element, TagName::table)
        && (style.TextAlign() == computed::TextAlign::WebKitLeft
            || style.TextAlign() == computed::TextAlign::WebKitCenter
            || style.TextAlign() == computed::TextAlign::WebKitRight))
    {
      style.SetTextAlign(computed::TextAlign::Start);
    }

    if (IsHTMLElement(element, TagName::legend))
    {
      style.SetEffectiveDisplay(computed::Blockify(style.Display()));
    }

    AdjustRubyForLayout(style, element);

    if (!isDocumentElement && dom::IsInTopLayerOrBackdrop(style, element))
    {
      style.SetPosition(computed::PositionInTopLayer(style.Position()));
    }

    if (computed::IsBlockified(style, isDocumentElement))
    {
      style.SetEffectiveDisplay(computed::Blockify(style.Display()));
    }

    AdjustFirstLetterStyle(style);
    AdjustFirstLineStyle(style);

    if (computed::IsInlineBlockForWritingMode(style, _parentStyle))
    {
      style.SetEffectiveDisplay(computed::Display::InlineBlock);
    }

    AdjustTablePartForLayout(style, _parentStyle);

    style.SetGridAutoFlowDirection(computed::GridAutoFlowDirection(style));

    bool isFlexOrGridItem = computed::IsFlexOrGridContainer(_parentBoxStyle.Display());
    style.SetIgnoresFloat(isFlexOrGridItem && style.Floating() != computed::Float::None);
    if (isFlexOrGridItem)
    {
      style.SetEffectiveDisplay(computed::Blockify(style.Display()));
    }

    if (computed::IsInlinifiedByRuby(style, _parentBoxStyle))
    {
      style.SetEffectiveDisplay(computed::Inlinify(style.Display()));
    }
    if (computed::IsRubyContainerOrInternalRubyBox(style.Display()))
    {
      style.SetUnicodeBidi(computed::IsolateForRuby(style.UnicodeBidi()));
    }
  }

  void StyleAdjuster::AdjustOverflow(ComputedStyle &style) noexcept
  {
    bool isTable =
      style.Display() == computed::Display::Table || style.Display() == computed::Display::InlineTable;
    bool clips =
      !computed::IsVisibleOrClip(style.OverflowX()) || !computed::IsVisibleOrClip(style.OverflowY());
    if (isTable && clips)
    {
      AdjustTableOverflowForLayout(style);
      return;
    }

    auto overflowX = computed::ResolveOverflow(style.OverflowX(), style.OverflowY());
    auto overflowY = computed::ResolveOverflow(style.OverflowY(), style.OverflowX());
    style.SetOverflowX(overflowX);
    style.SetOverflowY(overflowY);
  }

  void StyleAdjuster::AdjustSVGElementStyle(ComputedStyle &style, const SVGElement &svgElement) noexcept
  {
    // Only the root <svg> element in an SVG document fragment tree honors css position
    if (!svgElement.IsOutermostSVGSVGElement())
    {
      style.SetPosition(css::computed::InitialPosition());
    }

    // (Legacy)RenderSVGRoot handles zooming for the whole SVG subtree, so foreignObject content should
    // not be scaled again.
    if (Is<SVGForeignObjectElement>(svgElement))
    {
      std::ignore = style.SetUsedZoom(css::ToUsed<float>(css::computed::InitialZoom()));
    }

    // SVG text layout code expects us to be a block-level style element.
    // While in theory any block level element would work (flex, grid etc), since we construct RenderBlockFlow
    // for both foreign object and svg text, in practice only block layout happens here.
    if ((Is<SVGForeignObjectElement>(svgElement)
         || svgElement.TagQualifiedName().LocalName().View() == u8"text")
        && css::computed::GeneratesBox(style.Display()))
    {
      style.SetEffectiveDisplay(computed::Display::Block);
    }
  }

  void StyleAdjuster::AdjustThemeStyle(ComputedStyle &style, const ComputedStyle &parentStyle) const noexcept
  {
    krys_debug_assert((style.Appearance() != css::computed::Appearance::None
                       && style.Appearance() != css::computed::Appearance::Base));
    auto isOldWidthAuto = style.Width().IsAuto();
    auto isOldMinWidthAuto = style.MinWidth().IsAuto();
    auto isOldHeightAuto = style.Height().IsAuto();
    auto isOldMinHeightAuto = style.MinHeight().IsAuto();

    RenderTheme::Singleton().AdjustStyle(style, parentStyle, _element.get());

    if (css::used::Contain(style).Contains(computed::ContainValue::Size))
    {
      if (!style.ContainIntrinsicWidth().IsNone())
      {
        if (isOldWidthAuto)
        {
          style.SetWidth(keywords::Auto {});
        }
        if (isOldMinWidthAuto)
        {
          style.SetMinWidth(keywords::Auto {});
        }
      }
      if (!style.ContainIntrinsicHeight().IsNone())
      {
        if (isOldHeightAuto)
        {
          style.SetHeight(keywords::Auto {});
        }
        if (isOldMinHeightAuto)
        {
          style.SetMinHeight(keywords::Auto {});
        }
      }
    }
  }
}
