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
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/StyleUpdate.hpp"
#include "Krystal.Web/CSS/Selectors/UserAgentParts.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/Transforms/Used/TransformStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDialogElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/HTML/Window.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"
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

    /// @see https://www.w3.org/TR/css-display-3/#transformations
    KRYS_NODISCARD computed::Display EquivalentBlockDisplay(const ComputedStyle &style) noexcept
    {
      switch (auto display = style.Display())
      {
        case computed::Display::Block:
        case computed::Display::Table:
        case computed::Display::Flex:
        case computed::Display::Grid:
        case computed::Display::GridLanes:
        case computed::Display::FlowRoot:
        case computed::Display::ListItem:
        case computed::Display::RubyBlock:        return display;
        case computed::Display::InlineTable:      return computed::Display::Table;
        case computed::Display::InlineFlex:       return computed::Display::Flex;
        case computed::Display::InlineGrid:       return computed::Display::Grid;
        case computed::Display::InlineGridLanes:  return computed::Display::GridLanes;
        case computed::Display::Ruby:             return computed::Display::RubyBlock;

        case computed::Display::Inline:
        case computed::Display::InlineBlock:
        case computed::Display::TableRowGroup:
        case computed::Display::TableHeaderGroup:
        case computed::Display::TableFooterGroup:
        case computed::Display::TableRow:
        case computed::Display::TableColumnGroup:
        case computed::Display::TableColumn:
        case computed::Display::TableCell:
        case computed::Display::TableCaption:
        case computed::Display::RubyBase:
        case computed::Display::RubyAnnotation:   return computed::Display::Block;

        case computed::Display::Contents:         krys_debug_assert(false); return computed::Display::Contents;
        case computed::Display::None:             krys_debug_assert(false); return computed::Display::None;
      }
      krys_debug_assert(false);
      return computed::Display::Block;
    }

    /// @see https://www.w3.org/TR/css-display-3/#transformations
    KRYS_NODISCARD computed::Display EquivalentInlineDisplay(const ComputedStyle &style) noexcept
    {
      switch (auto display = style.Display())
      {
        case computed::Display::Block:            return computed::Display::InlineBlock;
        case computed::Display::Table:            return computed::Display::InlineTable;
        case computed::Display::Flex:             return computed::Display::InlineFlex;
        case computed::Display::Grid:             return computed::Display::InlineGrid;
        case computed::Display::GridLanes:        return computed::Display::InlineGridLanes;
        case computed::Display::RubyBlock:        return computed::Display::Ruby;

        case computed::Display::Inline:
        case computed::Display::InlineBlock:
        case computed::Display::InlineTable:
        case computed::Display::InlineFlex:
        case computed::Display::InlineGrid:
        case computed::Display::InlineGridLanes:
        case computed::Display::Ruby:
        case computed::Display::RubyBase:
        case computed::Display::RubyAnnotation:   return display;

        case computed::Display::FlowRoot:
        case computed::Display::ListItem:
        case computed::Display::TableRowGroup:
        case computed::Display::TableHeaderGroup:
        case computed::Display::TableFooterGroup:
        case computed::Display::TableRow:
        case computed::Display::TableColumnGroup:
        case computed::Display::TableColumn:
        case computed::Display::TableCell:
        case computed::Display::TableCaption:     return computed::Display::Inline;

        case computed::Display::Contents:         krys_debug_assert(false); return computed::Display::Contents;
        case computed::Display::None:             krys_debug_assert(false); return computed::Display::None;
      }
      krys_debug_assert(false);
      return computed::Display::Inline;
    }

    KRYS_NODISCARD bool ShouldInheritTextDecorationsInEffect(const ComputedStyle &style,
                                                             const Element *element) noexcept
    {
      if (style.Floating() != css::computed::Float::None || css::computed::IsOutOfFlow(style.Position()))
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
        case computed::Display::InlineTable:
        case computed::Display::InlineBlock:
        case computed::Display::InlineGrid:
        case computed::Display::InlineGridLanes:
        case computed::Display::InlineFlex:      return false;
        default:                                 break;
      };

      return true;
    }

    KRYS_NODISCARD bool IsScrollableOverflow(computed::Overflow overflow) noexcept
    {
      return overflow == computed::Overflow::Scroll || overflow == computed::Overflow::Auto;
    }

    KRYS_NODISCARD computed::TouchAction
      ComputeUsedTouchAction(const ComputedStyle &style, computed::TouchAction usedTouchAction) noexcept
    {
      // @see https://w3c.github.io/pointerevents/#determining-supported-touch-behavior
      // "A touch behavior is supported if it conforms to the touch-action property of each element between
      // the hit tested element and its nearest ancestor with the default touch behavior (including both the
      // hit tested element and the element with the default touch behavior)."

      bool hasDefaultTouchBehavior =
        IsScrollableOverflow(style.OverflowX()) || IsScrollableOverflow(style.OverflowY());
      if (hasDefaultTouchBehavior)
      {
        usedTouchAction = css::computed::InitialTouchAction();
      }

      auto touchAction = style.TouchAction();
      if (touchAction == css::computed::InitialTouchAction())
      {
        return usedTouchAction;
      }

      if (usedTouchAction.IsNone() || touchAction.IsNone())
      {
        return keywords::None {};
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

      computed::TouchActionValueEnumSet sharedTouchActions {**usedTouchActionEnumSet & **touchActionEnumSet};
      if (sharedTouchActions.empty())
      {
        return keywords::None {};
      }

      return sharedTouchActions;
    }

    KRYS_NODISCARD bool IsOverflowClipOrVisible(computed::Overflow overflow) noexcept
    {
      return overflow == computed::Overflow::Clip || overflow == computed::Overflow::Visible;
    }

    KRYS_NODISCARD bool ShouldInlinifyForRuby(const ComputedStyle &style,
                                              const ComputedStyle &parentBoxStyle) noexcept
    {
      auto parentDisplay = parentBoxStyle.Display();
      auto hasRubyParent =
        parentDisplay == computed::Display::Ruby || parentDisplay == computed::Display::RubyBlock
        || parentDisplay == computed::Display::RubyAnnotation || parentDisplay == computed::Display::RubyBase;

      return hasRubyParent && !css::computed::IsOutOfFlow(style.Position())
             && style.Floating() == css::computed::Float::None;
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

    /// @see https://drafts.csswg.org/css-ruby-1/#bidi
    KRYS_NODISCARD computed::UnicodeBidi ForceBidiIsolationForRuby(computed::UnicodeBidi unicodeBidi) noexcept
    {
      switch (unicodeBidi)
      {
        case computed::UnicodeBidi::Normal:
        case computed::UnicodeBidi::Embed:
        case computed::UnicodeBidi::Isolate:         return computed::UnicodeBidi::Isolate;
        case computed::UnicodeBidi::Override:
        case computed::UnicodeBidi::IsolateOverride: return computed::UnicodeBidi::IsolateOverride;
        case computed::UnicodeBidi::Plaintext:       return computed::UnicodeBidi::Plaintext;
      }
      krys_debug_assert(false);
      return computed::UnicodeBidi::Isolate;
    }

    KRYS_NODISCARD bool ShouldTreatAutoZIndexAsZero(const ComputedStyle &style) noexcept
    {
      return !style.Opacity().IsOpaque() || css::computed::HasTransformRelatedProperty(style)
             || css::computed::HasMask(style) || !style.ClipPath().IsNone() || !style.Filter().IsNone()
             || !style.BackdropFilter().IsNone() || style.BlendMode() != krys::BlendMode::Normal
             || style.Isolation() != css::computed::Isolation::Auto
             || style.Position() == computed::PositionType::Sticky
             || style.Position() == computed::PositionType::Fixed
             || style.WillChange().CanCreateStackingContext();
    }

    KRYS_NODISCARD bool HasEffectiveDisplayNoneForDisplayContents(const Element &element) noexcept
    {
      // @see https://drafts.csswg.org/css-display-3/#unbox-svg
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

      // @see https://drafts.csswg.org/css-display-3/#unbox-html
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
      if (ShouldTreatAutoZIndexAsZero(style))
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
    // The user agent's `* { overlay: none !important }` rule, and its `overlay: auto !important` rule for
    // each element in the top layer that isn't pending removal.
    // @see https://drafts.csswg.org/css-position-4/#overlay
    auto *element = _element.get();
    bool inTopLayer = element && element->IsInTopLayer() && !_document->IsPendingTopLayerRemoval(*element);
    style.SetOverlay(inTopLayer ? computed::Overlay::Auto : computed::Overlay::None);

    AdjustInternal(style);
  }

  void StyleAdjuster::AdjustInternal(ComputedStyle &style) const noexcept
  {
    if (_element && Is<MathMLMathElement>(*_element))
    {
      style.SetLineBoxSizing(LineBoxSizing::Math);
    }

    if (style.Display() == computed::Display::Contents)
    {
      AdjustDisplayContentsStyle(style);
    }

    if (IsHTMLElement(_element.get(), TagName::frame) || IsHTMLElement(_element.get(), TagName::frameset))
    {
      // Framesets ignore display, position and float properties.
      style.SetPosition(computed::PositionType::Static);
      style.SetEffectiveDisplay(computed::Display::Block);
      style.SetFloating(computed::Float::None);
    }

    auto documentElement = _document->DocumentElement();

    if (style.Display() != computed::Display::None && style.Display() != computed::Display::Contents)
    {
      if (auto *element = _element.get())
      {
        // Tables never support the -webkit-* values for text-align and will reset back to the default.
        if (IsHTMLElement(element, TagName::table)
            && (style.TextAlign() == computed::TextAlign::WebKitLeft
                || style.TextAlign() == computed::TextAlign::WebKitCenter
                || style.TextAlign() == computed::TextAlign::WebKitRight))
        {
          style.SetTextAlign(computed::TextAlign::Start);
        }

        // Ruby text does not support float or position. This might change with evolution of the
        // specification.
        if (IsHTMLElement(element, TagName::rt))
        {
          style.SetPosition(computed::PositionType::Static);
          style.SetFloating(computed::Float::None);
        }

        if (IsHTMLElement(element, TagName::legend))
        {
          style.SetEffectiveDisplay(EquivalentBlockDisplay(style));
        }
      }

      if (HasUnsupportedRubyDisplay(style.Display(), _element.get()))
      {
        style.SetEffectiveDisplay(style.Display() == computed::Display::RubyBlock
                                    ? computed::Display::Block
                                    : computed::Display::Inline);
      }

      // Top layer elements are always position: absolute; unless the position is set to fixed.
      // @see https://fullscreen.spec.whatwg.org/#new-stacking-layer
      if (_element.get() != documentElement.get() && style.Position() != computed::PositionType::Absolute
          && style.Position() != computed::PositionType::Fixed
          && dom::IsInTopLayerOrBackdrop(style, _element.get()))
      {
        style.SetPosition(computed::PositionType::Absolute);
      }

      // Absolute/fixed positioned elements, floating elements and the document element need block-like
      // outside display.
      if (css::computed::IsOutOfFlow(style.Position()) || style.Floating() != css::computed::Float::None
          || (_element && documentElement.get() == _element.get()))
      {
        style.SetEffectiveDisplay(EquivalentBlockDisplay(style));
      }

      AdjustFirstLetterStyle(style);
      AdjustFirstLineStyle(style);

      // FIXME: Don't support this mutation for pseudo styles like first-letter or first-line, since it's not
      // completely clear how that should work.
      if (style.Display() == computed::Display::Inline && !style.GetPseudoElementType()
          && style.GetWritingMode().ComputedWritingMode()
               != _parentStyle.GetWritingMode().ComputedWritingMode())
      {
        style.SetEffectiveDisplay(computed::Display::InlineBlock);
      }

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
        style.SetWritingMode(_parentStyle.GetWritingMode().ComputedWritingMode());
      }

      // FIXME: Adjust this once CSSWG clarifies exactly how the initial value should compute on other display
      // types. For now, this gives mostly backwards-compatible behavior.
      if (style.Display() == computed::Display::Grid || style.Display() == computed::Display::InlineGrid)
      {
        if (style.GridAutoFlow().GetDirection() == computed::GridAutoFlow::Direction::Normal)
        {
          style.SetGridAutoFlowDirection(computed::GridAutoFlow::Direction::Row);
        }
      }
      else if (style.Display() == computed::Display::GridLanes
               || style.Display() == computed::Display::InlineGridLanes)
      {
        if (style.GridAutoFlow().GetDirection() == computed::GridAutoFlow::Direction::Normal)
        {
          if (!style.GridTemplateRows().IsNone() && style.GridTemplateColumns().IsNone())
          {
            style.SetGridAutoFlowDirection(computed::GridAutoFlow::Direction::Column);
          }
          else
          {
            style.SetGridAutoFlowDirection(computed::GridAutoFlow::Direction::Row);
          }
        }
      }

      // @see https://www.w3.org/TR/css-display/#transformations
      // "A parent with a grid or flex display value blockifies the box’s display type."
      if (css::computed::IsFlexOrGridContainer(_parentBoxStyle.Display()))
      {
        style.SetFloating(computed::Float::None);
        style.SetEffectiveDisplay(EquivalentBlockDisplay(style));
      }

      // @see https://www.w3.org/TR/css-ruby-1/#anon-gen-inlinize
      if (ShouldInlinifyForRuby(style, _parentBoxStyle))
      {
        style.SetEffectiveDisplay(EquivalentInlineDisplay(style));
      }
      // @see https://drafts.csswg.org/css-ruby-1/#bidi
      if (css::computed::IsRubyContainerOrInternalRubyBox(style.Display()))
      {
        style.SetUnicodeBidi(ForceBidiIsolationForRuby(style.UnicodeBidi()));
      }
    }

    auto hasAutoZIndex = [](const ComputedStyle &style, const ComputedStyle &parentBoxStyle)
    {
      if (style.SpecifiedZIndex().IsAuto())
      {
        return true;
      }

      // Make sure our z-index value is only applied if the object is positioned.
      return style.Position() == computed::PositionType::Static
             && !css::computed::IsFlexOrGridContainer(parentBoxStyle.Display());
    };

    bool hasAutoSpecifiedZIndex = hasAutoZIndex(style, _parentBoxStyle);

    // FIXME: A hidden backface in a 3D context counts as a transform with the backface visibility
    // interoperability setting (off by default).
    auto hasTransformRelatedProperty = [](const ComputedStyle &style)
    {
      return css::computed::HasTransformRelatedProperty(style);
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
        style.SetUsedZIndex(keywords::Auto {});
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

    if (ShouldInheritTextDecorationsInEffect(style, _element.get()))
    {
      style.AddToTextDecorationLineInEffect(style.TextDecorationLine());
    }
    else
    {
      style.SetTextDecorationLineInEffect(computed::TextDecorationLine {style.TextDecorationLine()});
    }

    bool overflowIsClipOrVisible =
      IsOverflowClipOrVisible(style.OverflowY()) && IsOverflowClipOrVisible(style.OverflowX());

    if (!overflowIsClipOrVisible
        && (style.Display() == computed::Display::Table || style.Display() == computed::Display::InlineTable))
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
    else if (!IsOverflowClipOrVisible(style.OverflowY()))
    {
      // Values of 'clip' and 'visible' can only be used with 'clip' and 'visible'.
      // If they aren't, 'clip' and 'visible' is reset.
      if (style.OverflowX() == computed::Overflow::Visible)
      {
        style.SetOverflowX(computed::Overflow::Auto);
      }
      else if (style.OverflowX() == computed::Overflow::Clip)
      {
        style.SetOverflowX(computed::Overflow::Hidden);
      }
    }
    else if (!IsOverflowClipOrVisible(style.OverflowX()))
    {
      // Values of 'clip' and 'visible' can only be used with 'clip' and 'visible'.
      // If they aren't, 'clip' and 'visible' is reset.
      if (style.OverflowY() == computed::Overflow::Visible)
      {
        style.SetOverflowY(computed::Overflow::Auto);
      }
      else if (style.OverflowY() == computed::Overflow::Clip)
      {
        style.SetOverflowY(computed::Overflow::Hidden);
      }
    }

    // Let the theme also have a crack at adjusting the style.
    if (style.Appearance() != css::computed::Appearance::None
        && style.Appearance() != css::computed::Appearance::Base)
    {
      AdjustThemeStyle(style, _parentStyle);
    }

    if (css::used::Preserves3D(style))
    {
      bool forceToFlat = style.OverflowX() != computed::Overflow::Visible || !style.Opacity().IsOpaque()
                         || style.OverflowY() != computed::Overflow::Visible || !style.Clip().IsAuto()
                         || !style.ClipPath().IsNone() || !style.Filter().IsNone()
                         || style.Isolation() != css::computed::Isolation::Auto
                         || css::computed::HasMask(style) || !style.BackdropFilter().IsNone()
                         || style.BlendMode() != krys::BlendMode::Normal;
      style.SetTransformStyleForcedToFlat(forceToFlat);
    }

    style.SetIsEffectivelyTransparent(style.Opacity().IsTransparent()
                                      || _parentStyle.IsEffectivelyTransparent());

    if (auto *element = DynamicDowncast<SVGElement>(_element.get()))
    {
      AdjustSVGElementStyle(style, *element);
    }

    // A bare `legacy` computes to the inherited value if that's `legacy` with a position, and otherwise to
    // `normal`.
    // @see https://drafts.csswg.org/css-align/#valdef-justify-items-legacy
    if (style.JustifyItems().IsLegacyNone())
    {
      style.SetJustifyItems(_parentBoxStyle.JustifyItems().Legacy()
                              ? _parentBoxStyle.JustifyItems()
                              : css::computed::JustifyItems {css::keywords::Normal {}});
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
    // @see https://html.spec.whatwg.org/multipage/form-elements.html#the-button-element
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
    }

    if (_parentStyle.ContentVisibility() != computed::ContentVisibility::Hidden)
    {
      if (_element && css::used::IsSkippedContentRoot(style, *_element))
      {
        style.SetUsedContentVisibility(style.ContentVisibility());
      }
    }
    if (style.ContentVisibility() == computed::ContentVisibility::Auto)
    {
      style.ContainIntrinsicWidthAddAuto();
      style.ContainIntrinsicHeightAddAuto();
    }
  }

  void StyleAdjuster::AdjustDisplayContentsStyle(ComputedStyle &style) const noexcept
  {
    bool isInTopLayer = dom::IsInTopLayerOrBackdrop(style, _element.get());
    if (isInTopLayer || (_element && _document->DocumentElement().get() == _element.get()))
    {
      style.SetEffectiveDisplay(computed::Display::Block);
      return;
    }

    if (!_element && style.GetPseudoElementType() != css::PseudoElementType::Before
        && style.GetPseudoElementType() != css::PseudoElementType::After)
    {
      style.SetEffectiveDisplay(computed::Display::None);
      return;
    }

    if (_element && HasEffectiveDisplayNoneForDisplayContents(*_element))
    {
      style.SetEffectiveDisplay(computed::Display::None);
    }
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

    // @see https://drafts.csswg.org/css-contain-2/#contain-property
    // "Additionally, when any containments are active on either the HTML html or body elements, propagation
    // of properties from the body element to the initial containing block, the viewport, or the canvas
    // background, is disabled."
    auto shouldPropagateFromBody = [&]
    {
      if (bodyStyle && !css::used::Contain(*bodyStyle).IsNone())
      {
        return false;
      }
      return css::used::Contain(*documentElementStyle).IsNone();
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
      return css::computed::InitialWritingMode();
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
      return css::computed::InitialDirection();
    }();

    // @see https://drafts.csswg.org/css-writing-modes-3/#icb
    auto &renderViewStyle = document.RenderViewStyle();
    auto viewWritingMode = renderViewStyle.GetWritingMode();
    if (writingMode != viewWritingMode.ComputedWritingMode()
        || direction != viewWritingMode.ComputedTextDirection())
    {
      auto newRootStyle = ComputedStyle::ClonePtr(renderViewStyle);
      newRootStyle->SetWritingMode(writingMode);
      newRootStyle->SetDirection(direction);
      update.AddInitialContainingBlockUpdate(krys::move(newRootStyle));
    }

    // @see https://drafts.csswg.org/css-writing-modes-3/#principal-flow
    if (writingMode != documentElementStyle->GetWritingMode().ComputedWritingMode()
        || direction != documentElementStyle->GetWritingMode().ComputedTextDirection())
    {
      auto documentElement = const_cast<Document &>(document).DocumentElement();
      auto *documentElementUpdate = update.GetElementUpdate(*documentElement);
      if (!documentElementUpdate)
      {
        update.AddElement(*documentElement, nullptr, {ComputedStyle::ClonePtr(*documentElementStyle)});
        documentElementUpdate = update.GetElementUpdate(*documentElement);
      }
      documentElementUpdate->Style->SetWritingMode(writingMode);
      documentElementUpdate->Style->SetDirection(direction);
      documentElementUpdate->Changes.Add(StyleChange::Inherited);
    }
  }

  UniquePtr<ComputedStyle>
    StyleAdjuster::RestoreUsedDocumentElementStyleToComputed(const ComputedStyle &style) noexcept
  {
    if (style.GetWritingMode().ComputedWritingMode() == css::computed::InitialWritingMode()
        && style.GetWritingMode().ComputedTextDirection() == css::computed::InitialDirection())
    {
      return {};
    }

    auto adjusted = ComputedStyle::ClonePtr(style);
    if (!style.HasExplicitlySetWritingMode())
    {
      adjusted->SetWritingMode(css::computed::InitialWritingMode());
    }
    if (!style.HasExplicitlySetDirection())
    {
      adjusted->SetDirection(css::computed::InitialDirection());
    }

    return adjusted;
  }
}
