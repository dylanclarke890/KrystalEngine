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

#include "Krystal.Web/Css/Cascade/StyleAdjuster.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Css/Resolution/StyleUpdate.hpp"
#include "Krystal.Web/Css/Selectors/UserAgentParts.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Html/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLDialogElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLTableElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/Html/Window.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLMathElement.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include "Krystal.Web/Rendering/Style/LineBoxSizing.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+ContainmentInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include "Krystal.Web/Svg/Elements/SVGElement.hpp"
#include "Krystal.Web/Svg/Elements/SVGForeignObjectElement.hpp"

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

    // https://www.w3.org/TR/css-display-3/#transformations
    KRYS_NODISCARD css::computed::Display EquivalentBlockDisplay(const RenderStyle &style) noexcept
    {
      switch (auto display = style.Display())
      {
        case css::computed::Display::Block:
        case css::computed::Display::Table:
        case css::computed::Display::Flex:
        case css::computed::Display::Grid:
        case css::computed::Display::GridLanes:
        case css::computed::Display::FlowRoot:
        case css::computed::Display::ListItem:
        case css::computed::Display::RubyBlock:        return display;
        case css::computed::Display::InlineTable:      return css::computed::Display::Table;
        case css::computed::Display::InlineFlex:       return css::computed::Display::Flex;
        case css::computed::Display::InlineGrid:       return css::computed::Display::Grid;
        case css::computed::Display::InlineGridLanes:  return css::computed::Display::GridLanes;
        case css::computed::Display::Ruby:             return css::computed::Display::RubyBlock;

        case css::computed::Display::Inline:
        case css::computed::Display::InlineBlock:
        case css::computed::Display::TableRowGroup:
        case css::computed::Display::TableHeaderGroup:
        case css::computed::Display::TableFooterGroup:
        case css::computed::Display::TableRow:
        case css::computed::Display::TableColumnGroup:
        case css::computed::Display::TableColumn:
        case css::computed::Display::TableCell:
        case css::computed::Display::TableCaption:
        case css::computed::Display::RubyBase:
        case css::computed::Display::RubyAnnotation:   return css::computed::Display::Block;

        case css::computed::Display::Contents:
          krys_debug_assert(false);
          return css::computed::Display::Contents;
        case css::computed::Display::None: krys_debug_assert(false); return css::computed::Display::None;
      }
      krys_debug_assert(false);
      return css::computed::Display::Block;
    }

    // https://www.w3.org/TR/css-display-3/#transformations
    KRYS_NODISCARD css::computed::Display EquivalentInlineDisplay(const RenderStyle &style) noexcept
    {
      switch (auto display = style.Display())
      {
        case css::computed::Display::Block:            return css::computed::Display::InlineBlock;
        case css::computed::Display::Table:            return css::computed::Display::InlineTable;
        case css::computed::Display::Flex:             return css::computed::Display::InlineFlex;
        case css::computed::Display::Grid:             return css::computed::Display::InlineGrid;
        case css::computed::Display::GridLanes:        return css::computed::Display::InlineGridLanes;
        case css::computed::Display::RubyBlock:        return css::computed::Display::Ruby;

        case css::computed::Display::Inline:
        case css::computed::Display::InlineBlock:
        case css::computed::Display::InlineTable:
        case css::computed::Display::InlineFlex:
        case css::computed::Display::InlineGrid:
        case css::computed::Display::InlineGridLanes:
        case css::computed::Display::Ruby:
        case css::computed::Display::RubyBase:
        case css::computed::Display::RubyAnnotation:   return display;

        case css::computed::Display::FlowRoot:
        case css::computed::Display::ListItem:
        case css::computed::Display::TableRowGroup:
        case css::computed::Display::TableHeaderGroup:
        case css::computed::Display::TableFooterGroup:
        case css::computed::Display::TableRow:
        case css::computed::Display::TableColumnGroup:
        case css::computed::Display::TableColumn:
        case css::computed::Display::TableCell:
        case css::computed::Display::TableCaption:     return css::computed::Display::Inline;

        case css::computed::Display::Contents:
          krys_debug_assert(false);
          return css::computed::Display::Contents;
        case css::computed::Display::None: krys_debug_assert(false); return css::computed::Display::None;
      }
      krys_debug_assert(false);
      return css::computed::Display::Inline;
    }

    KRYS_NODISCARD bool ShouldInheritTextDecorationsInEffect(const RenderStyle &style,
                                                             const Element *element) noexcept
    {
      if (style.IsFloating() || style.HasOutOfFlowPosition())
      {
        return false;
      }

      // FIXME: Media elements' user agent shadow roots (the media controls) stop text decorations, with
      // media.

      // Outermost <svg> roots are considered to be atomic inline-level.
      if (auto *svgElement = DynamicDowncast<SVGElement>(element);
          svgElement && svgElement->IsOutermostSVGSVGElement())
      {
        return false;
      }

      switch (style.Display())
      {
        case css::computed::Display::InlineTable:
        case css::computed::Display::InlineBlock:
        case css::computed::Display::InlineGrid:
        case css::computed::Display::InlineGridLanes:
        case css::computed::Display::InlineFlex:      return false;
        default:                                      break;
      };

      return true;
    }

    KRYS_NODISCARD bool IsScrollableOverflow(css::computed::Overflow overflow) noexcept
    {
      return overflow == css::computed::Overflow::Scroll || overflow == css::computed::Overflow::Auto;
    }

    KRYS_NODISCARD css::computed::TouchAction
      ComputeUsedTouchAction(const RenderStyle &style, css::computed::TouchAction usedTouchAction) noexcept
    {
      // https://w3c.github.io/pointerevents/#determining-supported-touch-behavior
      // "A touch behavior is supported if it conforms to the touch-action property of each element between
      // the hit tested element and its nearest ancestor with the default touch behavior (including both the
      // hit tested element and the element with the default touch behavior)."

      bool hasDefaultTouchBehavior =
        IsScrollableOverflow(style.OverflowX()) || IsScrollableOverflow(style.OverflowY());
      if (hasDefaultTouchBehavior)
      {
        usedTouchAction = ComputedStyle::InitialTouchAction();
      }

      auto touchAction = style.TouchAction();
      if (touchAction == ComputedStyle::InitialTouchAction())
      {
        return usedTouchAction;
      }

      if (usedTouchAction.IsNone() || touchAction.IsNone())
      {
        return css::keywords::None {};
      }

      auto usedTouchActionEnumSet = usedTouchAction.TryEnumSet();
      if (!usedTouchActionEnumSet)
      {
        return touchAction;
      }

      auto touchActionEnumSet = touchAction.TryEnumSet();
      if (!touchActionEnumSet)
      {
        return usedTouchAction;
      }

      css::computed::TouchActionValueEnumSet sharedTouchActions {**usedTouchActionEnumSet
                                                                 & **touchActionEnumSet};
      if (sharedTouchActions.empty())
      {
        return css::keywords::None {};
      }

      return sharedTouchActions;
    }

    KRYS_NODISCARD bool IsOverflowClipOrVisible(css::computed::Overflow overflow) noexcept
    {
      return overflow == css::computed::Overflow::Clip || overflow == css::computed::Overflow::Visible;
    }

    KRYS_NODISCARD bool ShouldInlinifyForRuby(const RenderStyle &style,
                                              const RenderStyle &parentBoxStyle) noexcept
    {
      auto parentDisplay = parentBoxStyle.Display();
      auto hasRubyParent = parentDisplay == css::computed::Display::Ruby
                           || parentDisplay == css::computed::Display::RubyBlock
                           || parentDisplay == css::computed::Display::RubyAnnotation
                           || parentDisplay == css::computed::Display::RubyBase;

      return hasRubyParent && !style.HasOutOfFlowPosition() && !style.IsFloating();
    }

    KRYS_NODISCARD bool HasUnsupportedRubyDisplay(css::computed::Display display,
                                                  const Element *element) noexcept
    {
      // Only allow ruby elements to have ruby display types for now.
      switch (display)
      {
        case css::computed::Display::Ruby:
        case css::computed::Display::RubyBlock:
          // Test for localName so this also allows WebVTT ruby elements.
          return !HasLocalName(element, TagName::ruby);
        case css::computed::Display::RubyAnnotation: return !HasLocalName(element, TagName::rt);
        case css::computed::Display::RubyBase:       krys_debug_assert(false); return false;
        default:                                     return false;
      }
    }

    // https://drafts.csswg.org/css-ruby-1/#bidi
    KRYS_NODISCARD css::computed::UnicodeBidi
      ForceBidiIsolationForRuby(css::computed::UnicodeBidi unicodeBidi) noexcept
    {
      switch (unicodeBidi)
      {
        case css::computed::UnicodeBidi::Normal:
        case css::computed::UnicodeBidi::Embed:
        case css::computed::UnicodeBidi::Isolate:         return css::computed::UnicodeBidi::Isolate;
        case css::computed::UnicodeBidi::Override:
        case css::computed::UnicodeBidi::IsolateOverride: return css::computed::UnicodeBidi::IsolateOverride;
        case css::computed::UnicodeBidi::Plaintext:       return css::computed::UnicodeBidi::Plaintext;
      }
      krys_debug_assert(false);
      return css::computed::UnicodeBidi::Isolate;
    }

    KRYS_NODISCARD bool ShouldTreatAutoZIndexAsZero(const RenderStyle &style) noexcept
    {
      return style.HasOpacity() || style.HasTransformRelatedProperty() || style.HasMask()
             || style.HasClipPath() || style.HasFilter() || style.HasBackdropFilter() || style.HasBlendMode()
             || style.HasIsolation() || style.Position() == css::computed::PositionType::Sticky
             || style.Position() == css::computed::PositionType::Fixed
             || style.WillChange().CanCreateStackingContext();
    }

    KRYS_NODISCARD bool HasEffectiveDisplayNoneForDisplayContents(const Element &element) noexcept
    {
      // https://drafts.csswg.org/css-display-3/#unbox-svg
      // FIXME: <g>, <use> and <tspan> have special (?) behavior for display:contents in the current draft
      // spec.
      if (Is<SVGElement>(element))
      {
        return true;
      }
      // Not sure MathML code can handle it.
      if (Is<MathMLElement>(element))
      {
        return true;
      }
      if (!Is<HTMLElement>(element))
      {
        return false;
      }

      // https://drafts.csswg.org/css-display-3/#unbox-html
      switch (element.TagQualifiedName().TagName())
      {
        case TagName::br:
        case TagName::wbr:
        case TagName::meter:
        case TagName::applet:
        case TagName::progress:
        case TagName::canvas:
        case TagName::embed:
        case TagName::object:
        case TagName::audio:
        case TagName::iframe:
        case TagName::img:
        case TagName::video:
        case TagName::frame:
        case TagName::frameset:
        case TagName::input:
        case TagName::textarea:
        case TagName::select:   return true;
        default:                break;
      }

      return false;
    }
  }

  StyleAdjuster::StyleAdjuster(const Document &document, const RenderStyle &parentStyle,
                               const RenderStyle *parentBoxStyle, Element *element) noexcept
      : _document(ShareCheckedRef(document)), _parentStyle(parentStyle),
        _parentBoxStyle(parentBoxStyle ? *parentBoxStyle : _parentStyle), _element(ShareRefPtr(element))
  {
  }

  bool StyleAdjuster::AdjustEventListenerRegionTypesForRootStyle(RenderStyle &rootStyle,
                                                                 const Document &document) noexcept
  {
    auto regionTypes = ComputeEventListenerRegionTypes(document, rootStyle, document, {});
    if (auto *window = document.Window())
    {
      regionTypes.Add(ComputeEventListenerRegionTypes(document, rootStyle, *window, {}));
    }

    bool changed = regionTypes != rootStyle.EventListenerRegionTypes();
    rootStyle.SetEventListenerRegionTypes(regionTypes);
    return changed;
  }

  EnumSet<EventListenerRegionType>
    StyleAdjuster::ComputeEventListenerRegionTypes(const Document &, const RenderStyle &, const EventTarget &,
                                                   EnumSet<EventListenerRegionType> parentTypes) noexcept
  {
    // Event listener regions (wheel, touch and interaction regions) are platform features that aren't
    // enabled, so the types are the parent's.
    return parentTypes;
  }

  void StyleAdjuster::AdjustFromBuilder(RenderStyle &style) noexcept
  {
    // Do some adjustments that don't depend on element or parent style and are safe to cache.
    // This allows copy-on-write to trigger before caching.

    if (style.SpecifiedZIndex().IsAuto())
    {
      if (ShouldTreatAutoZIndexAsZero(style))
      {
        style.SetUsedZIndex(0);
      }
    }
    else if (style.Position() != css::computed::PositionType::Static)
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

  void StyleAdjuster::AdjustFirstLetterStyle(RenderStyle &style) noexcept
  {
    if (style.GetPseudoElementType() != PseudoElementType::FirstLetter)
    {
      return;
    }

    // Force inline display (except for floating first-letters).
    style.SetEffectiveDisplay(style.IsFloating() ? css::computed::Display::Block
                                                 : css::computed::Display::Inline);
  }

  void StyleAdjuster::AdjustFirstLineStyle(RenderStyle &style) noexcept
  {
    if (style.GetPseudoElementType() != PseudoElementType::FirstLine)
    {
      return;
    }

    // Force inline display.
    style.SetEffectiveDisplay(css::computed::Display::Inline);
  }

  void StyleAdjuster::AdjustAnimatedStyle(RenderStyle &style, EnumSet<AnimationImpact> impact) const noexcept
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

  void StyleAdjuster::Adjust(RenderStyle &style) const noexcept
  {
    // The user agent's `* { overlay: none !important }` rule, and its `overlay: auto !important` rule for
    // each element in the top layer that isn't pending removal.
    // https://drafts.csswg.org/css-position-4/#overlay
    auto *element = _element.get();
    bool inTopLayer = element && element->IsInTopLayer() && !_document->IsPendingTopLayerRemoval(*element);
    style.SetOverlay(inTopLayer ? css::computed::Overlay::Auto : css::computed::Overlay::None);

    AdjustInternal(style);
  }

  void StyleAdjuster::AdjustInternal(RenderStyle &style) const noexcept
  {
    if (_element && Is<MathMLMathElement>(*_element))
    {
      style.SetLineBoxSizing(LineBoxSizing::Math);
    }

    if (style.Display() == css::computed::Display::Contents)
    {
      AdjustDisplayContentsStyle(style);
    }

    if (IsHTMLElement(_element.get(), TagName::frame) || IsHTMLElement(_element.get(), TagName::frameset))
    {
      // Framesets ignore display, position and float properties.
      style.SetPosition(css::computed::PositionType::Static);
      style.SetEffectiveDisplay(css::computed::Display::Block);
      style.SetFloating(css::computed::Float::None);
    }

    auto documentElement = _document->DocumentElement();

    if (style.Display() != css::computed::Display::None
        && style.Display() != css::computed::Display::Contents)
    {
      if (auto *element = _element.get())
      {
        // Tables never support the -webkit-* values for text-align and will reset back to the default.
        if (IsHTMLElement(element, TagName::table)
            && (style.TextAlign() == css::computed::TextAlign::WebKitLeft
                || style.TextAlign() == css::computed::TextAlign::WebKitCenter
                || style.TextAlign() == css::computed::TextAlign::WebKitRight))
        {
          style.SetTextAlign(css::computed::TextAlign::Start);
        }

        // Ruby text does not support float or position. This might change with evolution of the
        // specification.
        if (IsHTMLElement(element, TagName::rt))
        {
          style.SetPosition(css::computed::PositionType::Static);
          style.SetFloating(css::computed::Float::None);
        }

        if (IsHTMLElement(element, TagName::legend))
        {
          style.SetEffectiveDisplay(EquivalentBlockDisplay(style));
        }
      }

      if (HasUnsupportedRubyDisplay(style.Display(), _element.get()))
      {
        style.SetEffectiveDisplay(style.Display() == css::computed::Display::RubyBlock
                                    ? css::computed::Display::Block
                                    : css::computed::Display::Inline);
      }

      // Top layer elements are always position: absolute; unless the position is set to fixed.
      // https://fullscreen.spec.whatwg.org/#new-stacking-layer
      if (_element.get() != documentElement.get() && style.Position() != css::computed::PositionType::Absolute
          && style.Position() != css::computed::PositionType::Fixed
          && dom::IsInTopLayerOrBackdrop(style, _element.get()))
      {
        style.SetPosition(css::computed::PositionType::Absolute);
      }

      // Absolute/fixed positioned elements, floating elements and the document element need block-like
      // outside display.
      if (style.HasOutOfFlowPosition() || style.IsFloating()
          || (_element && documentElement.get() == _element.get()))
      {
        style.SetEffectiveDisplay(EquivalentBlockDisplay(style));
      }

      AdjustFirstLetterStyle(style);
      AdjustFirstLineStyle(style);

      // FIXME: Don't support this mutation for pseudo styles like first-letter or first-line, since it's not
      // completely clear how that should work.
      if (style.Display() == css::computed::Display::Inline && !style.GetPseudoElementType()
          && style.GetWritingMode().ComputedWritingMode()
               != _parentStyle.GetWritingMode().ComputedWritingMode())
      {
        style.SetEffectiveDisplay(css::computed::Display::InlineBlock);
      }

      // After performing the display mutation, check table rows. We do not honor position:relative or
      // position:sticky on table rows or cells. This has been established for position:relative in CSS2.1
      // (and caused a crash in containingBlock() on some sites).
      if ((style.Display() == css::computed::Display::TableHeaderGroup
           || style.Display() == css::computed::Display::TableRowGroup
           || style.Display() == css::computed::Display::TableFooterGroup
           || style.Display() == css::computed::Display::TableRow)
          && style.Position() == css::computed::PositionType::Relative)
      {
        style.SetPosition(css::computed::PositionType::Static);
      }

      // writing-mode does not apply to table row groups, table column groups, table rows, and table columns.
      if (style.Display() == css::computed::Display::TableColumn
          || style.Display() == css::computed::Display::TableColumnGroup
          || style.Display() == css::computed::Display::TableFooterGroup
          || style.Display() == css::computed::Display::TableHeaderGroup
          || style.Display() == css::computed::Display::TableRow
          || style.Display() == css::computed::Display::TableRowGroup)
      {
        style.SetWritingMode(_parentStyle.GetWritingMode().ComputedWritingMode());
      }

      // FIXME: Adjust this once CSSWG clarifies exactly how the initial value should compute on other display
      // types. For now, this gives mostly backwards-compatible behavior.
      if (style.Display() == css::computed::Display::Grid
          || style.Display() == css::computed::Display::InlineGrid)
      {
        if (style.GridAutoFlow().GetDirection() == css::computed::GridAutoFlow::Direction::Normal)
        {
          style.SetGridAutoFlowDirection(css::computed::GridAutoFlow::Direction::Row);
        }
      }
      else if (style.Display() == css::computed::Display::GridLanes
               || style.Display() == css::computed::Display::InlineGridLanes)
      {
        if (style.GridAutoFlow().GetDirection() == css::computed::GridAutoFlow::Direction::Normal)
        {
          if (!style.GridTemplateRows().IsNone() && style.GridTemplateColumns().IsNone())
          {
            style.SetGridAutoFlowDirection(css::computed::GridAutoFlow::Direction::Column);
          }
          else
          {
            style.SetGridAutoFlowDirection(css::computed::GridAutoFlow::Direction::Row);
          }
        }
      }

      // https://www.w3.org/TR/css-display/#transformations
      // "A parent with a grid or flex display value blockifies the box’s display type."
      if (_parentBoxStyle.IsDisplayFlexibleOrGridFormattingContextBox())
      {
        style.SetFloating(css::computed::Float::None);
        style.SetEffectiveDisplay(EquivalentBlockDisplay(style));
      }

      // https://www.w3.org/TR/css-ruby-1/#anon-gen-inlinize
      if (ShouldInlinifyForRuby(style, _parentBoxStyle))
      {
        style.SetEffectiveDisplay(EquivalentInlineDisplay(style));
      }
      // https://drafts.csswg.org/css-ruby-1/#bidi
      if (style.IsRubyContainerOrInternalRubyBox())
      {
        style.SetUnicodeBidi(ForceBidiIsolationForRuby(style.UnicodeBidi()));
      }
    }

    auto hasAutoZIndex = [](const RenderStyle &style, const RenderStyle &parentBoxStyle)
    {
      if (style.SpecifiedZIndex().IsAuto())
      {
        return true;
      }

      // Make sure our z-index value is only applied if the object is positioned.
      return style.Position() == css::computed::PositionType::Static
             && !parentBoxStyle.IsDisplayFlexibleOrGridFormattingContextBox();
    };

    bool hasAutoSpecifiedZIndex = hasAutoZIndex(style, _parentBoxStyle);

    // FIXME: A hidden backface in a 3D context counts as a transform with the backface visibility
    // interoperability setting (off by default).
    auto hasTransformRelatedProperty = [](const RenderStyle &style)
    {
      return style.HasTransformRelatedProperty();
    };

    // Auto z-index becomes 0 for the root element and transparent objects. This prevents
    // cases where objects that should be blended as a single unit end up with a non-transparent
    // object wedged in between them. Auto z-index also becomes 0 for objects that specify
    // transforms/masks/reflections.
    if (hasAutoSpecifiedZIndex)
    {
      if ((_element && documentElement.get() == _element.get()) || hasTransformRelatedProperty(style)
          || ShouldTreatAutoZIndexAsZero(style) || dom::IsInTopLayerOrBackdrop(style, _element.get()))
      {
        style.SetUsedZIndex(0);
      }
      else
      {
        style.SetUsedZIndex(css::keywords::Auto {});
      }
    }
    else
    {
      style.SetUsedZIndex(style.SpecifiedZIndex());
    }

    if (auto *element = _element.get())
    {
      // Textarea considers overflow visible as auto.
      if (IsHTMLElement(element, TagName::textarea))
      {
        style.SetOverflowX(style.OverflowX() == css::computed::Overflow::Visible
                             ? css::computed::Overflow::Auto
                             : style.OverflowX());
        style.SetOverflowY(style.OverflowY() == css::computed::Overflow::Visible
                             ? css::computed::Overflow::Auto
                             : style.OverflowY());
      }

      if (auto *input = DynamicDowncast<HTMLInputElement>(DynamicDowncast<HTMLElement>(element));
          input && input->IsPasswordField())
      {
        style.SetTextSecurity(style.InputSecurity() == css::computed::InputSecurity::Auto
                                ? css::computed::TextSecurity::Disc
                                : css::computed::TextSecurity::None);
      }

      // Disallow -internal-user-modify on ::pseudo elements, except if that pseudo-element targets a slot,
      // in which case we want the editability to be passed onto the slotted contents.
      if (element->IsInUserAgentShadowTree() && element->UserAgentPart() != null
          && !Is<HTMLSlotElement>(*element))
      {
        style.SetUserModify(css::computed::UserModify::ReadOnly);
      }

      if (IsHTMLElement(element, TagName::marquee))
      {
        // There is no marquee direction property, so marquees are horizontal.
        // Make horizontal marquees not wrap.
        style.SetWhiteSpaceCollapse(css::computed::WhiteSpaceCollapse::Collapse);
        style.SetTextWrapMode(css::computed::TextWrapMode::NoWrap);
        style.SetTextAlign(css::computed::TextAlign::Start);
      }

      // FIXME: Force-hide the element for its visibility adjustment (`VisibilityAdjustment::Subtree`);
      // elements have no visibility adjustment.

      if (element->InvokedPopover())
      {
        style.SetIsPopoverInvoker();
      }

      // The detailsAutoExpandEnabled setting is on by default.
      if (element->IsInUserAgentShadowTree()
          && element->UserAgentPart() == css::user_agent_parts::DetailsContent())
      {
        style.SetAutoRevealsWhenFound();
      }

      if (auto *htmlElement = DynamicDowncast<HTMLElement>(element);
          htmlElement && htmlElement->IsHiddenUntilFound())
      {
        style.SetAutoRevealsWhenFound();
      }
    }

    if (ShouldInheritTextDecorationsInEffect(style, _element.get()))
    {
      style.AddToTextDecorationLineInEffect(style.TextDecorationLine());
    }
    else
    {
      style.SetTextDecorationLineInEffect(css::computed::TextDecorationLine {style.TextDecorationLine()});
    }

    bool overflowIsClipOrVisible =
      IsOverflowClipOrVisible(style.OverflowY()) && IsOverflowClipOrVisible(style.OverflowX());

    if (!overflowIsClipOrVisible
        && (style.Display() == css::computed::Display::Table
            || style.Display() == css::computed::Display::InlineTable))
    {
      // Tables only support overflow:hidden and overflow:visible and ignore anything else,
      // see https://drafts.csswg.org/css2/#overflow. As a table is not a block
      // container box the rules for resolving conflicting x and y values in CSS Overflow Module
      // Level 3 do not apply. Arguably overflow-x and overflow-y aren't allowed on tables but
      // all UAs allow it.
      if (style.OverflowX() != css::computed::Overflow::Hidden)
      {
        style.SetOverflowX(css::computed::Overflow::Visible);
      }
      if (style.OverflowY() != css::computed::Overflow::Hidden)
      {
        style.SetOverflowY(css::computed::Overflow::Visible);
      }
      // If we are left with conflicting overflow values for the x and y axes on a table then resolve
      // both to Overflow::Visible. This is interoperable behaviour but is not specced anywhere.
      if (style.OverflowX() == css::computed::Overflow::Visible)
      {
        style.SetOverflowY(css::computed::Overflow::Visible);
      }
      else if (style.OverflowY() == css::computed::Overflow::Visible)
      {
        style.SetOverflowX(css::computed::Overflow::Visible);
      }
    }
    else if (!IsOverflowClipOrVisible(style.OverflowY()))
    {
      // Values of 'clip' and 'visible' can only be used with 'clip' and 'visible'.
      // If they aren't, 'clip' and 'visible' is reset.
      if (style.OverflowX() == css::computed::Overflow::Visible)
      {
        style.SetOverflowX(css::computed::Overflow::Auto);
      }
      else if (style.OverflowX() == css::computed::Overflow::Clip)
      {
        style.SetOverflowX(css::computed::Overflow::Hidden);
      }
    }
    else if (!IsOverflowClipOrVisible(style.OverflowX()))
    {
      // Values of 'clip' and 'visible' can only be used with 'clip' and 'visible'.
      // If they aren't, 'clip' and 'visible' is reset.
      if (style.OverflowY() == css::computed::Overflow::Visible)
      {
        style.SetOverflowY(css::computed::Overflow::Auto);
      }
      else if (style.OverflowY() == css::computed::Overflow::Clip)
      {
        style.SetOverflowY(css::computed::Overflow::Hidden);
      }
    }

    // Let the theme also have a crack at adjusting the style.
    if (style.HasAppearance())
    {
      AdjustThemeStyle(style, _parentStyle);
    }

    if (style.Preserves3D())
    {
      bool forceToFlat = style.OverflowX() != css::computed::Overflow::Visible || style.HasOpacity()
                         || style.OverflowY() != css::computed::Overflow::Visible || style.HasClip()
                         || style.HasClipPath() || style.HasFilter() || style.HasIsolation()
                         || style.HasMask() || style.HasBackdropFilter() || style.HasBlendMode();
      style.SetTransformStyleForcedToFlat(forceToFlat);
    }

    style.SetIsEffectivelyTransparent(style.Opacity().IsTransparent()
                                      || _parentStyle.IsEffectivelyTransparent());

    if (auto *element = DynamicDowncast<SVGElement>(_element.get()))
    {
      AdjustSVGElementStyle(style, *element);
    }

    // If the inherited value of justify-items includes the 'legacy' keyword (plus 'left', 'right' or
    // 'center'), 'legacy' computes to the the inherited value. Otherwise, 'auto' computes to 'normal'.
    if (_parentBoxStyle.JustifyItems().Resolve().PositionType() == ItemPositionType::Legacy
        && style.JustifyItems().Resolve().Position() == ItemPosition::Legacy)
    {
      style.SetJustifyItems(_parentBoxStyle.JustifyItems());
    }

    style.SetUsedTouchAction(ComputeUsedTouchAction(style, _parentStyle.UsedTouchAction()));

    // Counterpart in Element::addToTopLayer/removeFromTopLayer!
    auto hasInertAttribute = [](const Element *element) -> bool
    {
      return element && Is<HTMLElement>(*element) && element->HasAttribute(u8"inert");
    };
    // FIXME: Fullscreen elements, once there are any.
    auto isInertSubtreeRoot = [&](const Element *element) -> bool
    {
      if (_document->ActiveModalDialog() && element && element == _document->DocumentElement().get())
      {
        return true;
      }
      return hasInertAttribute(element);
    };
    if (isInertSubtreeRoot(_element.get()))
    {
      style.SetEffectiveInert(true);
    }
    // https://html.spec.whatwg.org/multipage/form-elements.html#the-button-element
    // If a button element is the first child which is an element of a select element, then it is inert.
    if (auto *button = DynamicDowncast<HTMLButtonElement>(_element.get());
        button && Is<HTMLSelectElement>(button->ParentNode())
        && dom::TreeTraversal::FirstElementChild(*button->ParentNode()) == button)
    {
      style.SetEffectiveInert(true);
    }

    if (auto *element = _element.get())
    {
      // Make sure the active dialog is interactable when the whole document is blocked by the modal dialog
      if (element == _document->ActiveModalDialog() && !hasInertAttribute(element))
      {
        style.SetEffectiveInert(false);
      }

      style.SetEventListenerRegionTypes(ComputeEventListenerRegionTypes(
        *_document, style, *element, _parentStyle.EventListenerRegionTypes()));
    }

    if (_parentStyle.ContentVisibility() != css::computed::ContentVisibility::Hidden)
    {
      if (_element && IsSkippedContentRoot(style, *_element))
      {
        style.SetUsedContentVisibility(style.ContentVisibility());
      }
    }
    if (style.ContentVisibility() == css::computed::ContentVisibility::Auto)
    {
      style.ContainIntrinsicWidthAddAuto();
      style.ContainIntrinsicHeightAddAuto();
    }
  }

  void StyleAdjuster::AdjustDisplayContentsStyle(RenderStyle &style) const noexcept
  {
    bool isInTopLayer = dom::IsInTopLayerOrBackdrop(style, _element.get());
    if (isInTopLayer || (_element && _document->DocumentElement().get() == _element.get()))
    {
      style.SetEffectiveDisplay(css::computed::Display::Block);
      return;
    }

    if (!_element && style.GetPseudoElementType() != PseudoElementType::Before
        && style.GetPseudoElementType() != PseudoElementType::After)
    {
      style.SetEffectiveDisplay(css::computed::Display::None);
      return;
    }

    if (_element && HasEffectiveDisplayNoneForDisplayContents(*_element))
    {
      style.SetEffectiveDisplay(css::computed::Display::None);
    }
  }

  void StyleAdjuster::AdjustSVGElementStyle(RenderStyle &style, const SVGElement &svgElement) noexcept
  {
    // Only the root <svg> element in an SVG document fragment tree honors css position
    if (!svgElement.IsOutermostSVGSVGElement())
    {
      style.SetPosition(ComputedStyle::InitialPosition());
    }

    // (Legacy)RenderSVGRoot handles zooming for the whole SVG subtree, so foreignObject content should
    // not be scaled again.
    if (Is<SVGForeignObjectElement>(svgElement))
    {
      std::ignore = style.SetUsedZoom(Evaluate<float>(ComputedStyle::InitialZoom()));
    }

    // SVG text layout code expects us to be a block-level style element.
    // While in theory any block level element would work (flex, grid etc), since we construct RenderBlockFlow
    // for both foreign object and svg text, in practice only block layout happens here.
    if ((Is<SVGForeignObjectElement>(svgElement)
         || svgElement.TagQualifiedName().LocalName().View() == u8"text")
        && GeneratesBox(style))
    {
      style.SetEffectiveDisplay(css::computed::Display::Block);
    }
  }

  void StyleAdjuster::AdjustThemeStyle(RenderStyle &style, const RenderStyle &parentStyle) const noexcept
  {
    krys_debug_assert(style.HasAppearance());
    auto isOldWidthAuto = style.Width().IsAuto();
    auto isOldMinWidthAuto = style.MinWidth().IsAuto();
    auto isOldHeightAuto = style.Height().IsAuto();
    auto isOldMinHeightAuto = style.MinHeight().IsAuto();

    RenderTheme::Singleton().AdjustStyle(style, parentStyle, _element.get());

    if (style.UsedContain().contains(css::computed::ContainValue::Size))
    {
      if (!style.ContainIntrinsicWidth().IsNone())
      {
        if (isOldWidthAuto)
        {
          style.SetWidth(css::keywords::Auto {});
        }
        if (isOldMinWidthAuto)
        {
          style.SetMinWidth(css::keywords::Auto {});
        }
      }
      if (!style.ContainIntrinsicHeight().IsNone())
      {
        if (isOldHeightAuto)
        {
          style.SetHeight(css::keywords::Auto {});
        }
        if (isOldMinHeightAuto)
        {
          style.SetMinHeight(css::keywords::Auto {});
        }
      }
    }
  }

  void StyleAdjuster::PropagateToDocumentElementAndInitialContainingBlock(StyleUpdate &update,
                                                                          const Document &document) noexcept
  {
    auto body = document.Body();
    auto *bodyStyle = body ? update.ElementStyle(*body) : nullptr;
    auto *documentElementStyle = update.ElementStyle(*document.DocumentElement());

    if (!documentElementStyle)
    {
      return;
    }

    // https://drafts.csswg.org/css-contain-2/#contain-property
    // "Additionally, when any containments are active on either the HTML html or body elements, propagation
    // of properties from the body element to the initial containing block, the viewport, or the canvas
    // background, is disabled."
    auto shouldPropagateFromBody = [&]
    {
      if (bodyStyle && !bodyStyle->UsedContain().IsNone())
      {
        return false;
      }
      return documentElementStyle->UsedContain().IsNone();
    }();

    auto writingMode = [&]
    {
      if (shouldPropagateFromBody && bodyStyle && bodyStyle->HasExplicitlySetWritingMode())
      {
        return bodyStyle->GetWritingMode().ComputedWritingMode();
      }
      if (documentElementStyle->HasExplicitlySetWritingMode())
      {
        return documentElementStyle->GetWritingMode().ComputedWritingMode();
      }
      return ComputedStyle::InitialWritingMode();
    }();

    auto direction = [&]
    {
      if (documentElementStyle->HasExplicitlySetDirection())
      {
        return documentElementStyle->GetWritingMode().ComputedTextDirection();
      }
      if (shouldPropagateFromBody && bodyStyle && bodyStyle->HasExplicitlySetDirection())
      {
        return bodyStyle->GetWritingMode().ComputedTextDirection();
      }
      return ComputedStyle::InitialDirection();
    }();

    // https://drafts.csswg.org/css-writing-modes-3/#icb
    auto &renderViewStyle = document.RenderViewStyle();
    auto viewWritingMode = renderViewStyle.GetWritingMode();
    if (writingMode != viewWritingMode.ComputedWritingMode()
        || direction != viewWritingMode.ComputedTextDirection())
    {
      auto newRootStyle = RenderStyle::ClonePtr(renderViewStyle);
      newRootStyle->SetWritingMode(writingMode);
      newRootStyle->SetDirection(direction);
      update.AddInitialContainingBlockUpdate(krys::move(newRootStyle));
    }

    // https://drafts.csswg.org/css-writing-modes-3/#principal-flow
    if (writingMode != documentElementStyle->GetWritingMode().ComputedWritingMode()
        || direction != documentElementStyle->GetWritingMode().ComputedTextDirection())
    {
      auto documentElement = const_cast<Document &>(document).DocumentElement();
      auto *documentElementUpdate = update.GetElementUpdate(*documentElement);
      if (!documentElementUpdate)
      {
        update.AddElement(*documentElement, nullptr, {RenderStyle::ClonePtr(*documentElementStyle)});
        documentElementUpdate = update.GetElementUpdate(*documentElement);
      }
      documentElementUpdate->Style->SetWritingMode(writingMode);
      documentElementUpdate->Style->SetDirection(direction);
      documentElementUpdate->Changes.Add(StyleChange::Inherited);
    }
  }

  UniquePtr<RenderStyle>
    StyleAdjuster::RestoreUsedDocumentElementStyleToComputed(const RenderStyle &style) noexcept
  {
    if (style.GetWritingMode().ComputedWritingMode() == ComputedStyle::InitialWritingMode()
        && style.GetWritingMode().ComputedTextDirection() == ComputedStyle::InitialDirection())
    {
      return {};
    }

    auto adjusted = RenderStyle::ClonePtr(style);
    if (!style.HasExplicitlySetWritingMode())
    {
      adjusted->SetWritingMode(ComputedStyle::InitialWritingMode());
    }
    if (!style.HasExplicitlySetDirection())
    {
      adjusted->SetDirection(ComputedStyle::InitialDirection());
    }

    return adjusted;
  }
}
