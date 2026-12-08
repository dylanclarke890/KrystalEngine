/**
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2000 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2006 Graham Dennis (graham.dennis@gmail.com)
 * Copyright (C) 2014-2021 Google Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestRequest.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

#define KRYS_RENDER_STYLE_PROPERTIES_GETTERS_INLINES_INCLUDE_TRAP 1
#include "Krystal.Web/Rendering/Style/RenderStyleProperties+GettersInlines.hpp"
#undef KRYS_RENDER_STYLE_PROPERTIES_GETTERS_INLINES_INCLUDE_TRAP

namespace krys::web
{
  // MARK: - Comparisons

  inline bool RenderStyle::operator==(const RenderStyle &other) const noexcept
  {
    return _computedStyle == other._computedStyle;
  }

  inline bool RenderStyle::InheritedEqual(const RenderStyle &other) const noexcept
  {
    return _computedStyle.InheritedEqual(other._computedStyle);
  }

  inline bool RenderStyle::NonInheritedEqual(const RenderStyle &other) const noexcept
  {
    return _computedStyle.NonInheritedEqual(other._computedStyle);
  }

  inline bool RenderStyle::FastPathInheritedEqual(const RenderStyle &other) const noexcept
  {
    return _computedStyle.FastPathInheritedEqual(other._computedStyle);
  }

  inline bool RenderStyle::NonFastPathInheritedEqual(const RenderStyle &other) const noexcept
  {
    return _computedStyle.NonFastPathInheritedEqual(other._computedStyle);
  }

  inline bool
    RenderStyle::DescendantAffectingNonInheritedPropertiesEqual(const RenderStyle &other) const noexcept
  {
    return _computedStyle.DescendantAffectingNonInheritedPropertiesEqual(other._computedStyle);
  }

  inline bool RenderStyle::BorderAndBackgroundEqual(const RenderStyle &other) const noexcept
  {
    return _computedStyle.BorderAndBackgroundEqual(other._computedStyle);
  }

  inline bool RenderStyle::ContainerTypeAndNamesEqual(const RenderStyle &other) const noexcept
  {
    return _computedStyle.ContainerTypeAndNamesEqual(other._computedStyle);
  }

  inline bool RenderStyle::ColumnSpanEqual(const RenderStyle &other) const noexcept
  {
    return _computedStyle.ColumnSpanEqual(other._computedStyle);
  }

  inline bool RenderStyle::ScrollPaddingEqual(const RenderStyle &other) const noexcept
  {
    return _computedStyle.ScrollPaddingEqual(other._computedStyle);
  }

  inline bool RenderStyle::FontCascadeEqual(const RenderStyle &other) const noexcept
  {
    return _computedStyle.FontCascadeEqual(other._computedStyle);
  }

  inline bool RenderStyle::ScrollSnapDataEquivalent(const RenderStyle &other) const noexcept
  {
    return _computedStyle.ScrollSnapDataEquivalent(other._computedStyle);
  }

  // MARK: Derived values

  inline bool RenderStyle::CollapseWhiteSpace() const noexcept
  {
    return CollapseWhiteSpace(WhiteSpaceCollapse());
  }

  inline bool RenderStyle::PreserveNewline() const noexcept
  {
    return PreserveNewline(WhiteSpaceCollapse());
  }

  inline bool RenderStyle::Preserves3D() const noexcept
  {
    return UsedTransformStyle3D() == css::computed::TransformStyle3D::Preserve3D;
  }

  inline bool RenderStyle::AffectsTransform() const noexcept
  {
    return HasTransform() || HasOffsetPath() || HasRotate() || HasScale() || HasTranslate();
  }

  inline bool RenderStyle::ShouldPlaceVerticalScrollbarOnLeft() const noexcept
  {
    return !GetWritingMode().IsAnyLeftToRight();
  }

  inline bool RenderStyle::SpecifiesColumns() const noexcept
  {
    return !ColumnCount().IsAuto() || !ColumnWidth().IsAuto();
  }

  inline bool RenderStyle::AutoWrap() const noexcept
  {
    return TextWrapMode() != css::computed::TextWrapMode::NoWrap;
  }

  inline bool RenderStyle::BorderBottomIsTransparent() const noexcept
  {
    return Border().Bottom().IsTransparent();
  }

  inline bool RenderStyle::BorderLeftIsTransparent() const noexcept
  {
    return Border().Left().IsTransparent();
  }

  inline bool RenderStyle::BorderRightIsTransparent() const noexcept
  {
    return Border().Right().IsTransparent();
  }

  inline bool RenderStyle::BorderTopIsTransparent() const noexcept
  {
    return Border().Top().IsTransparent();
  }

  inline bool RenderStyle::ColumnRuleIsTransparent() const noexcept
  {
    return ColumnRule().IsTransparent();
  }

  inline bool RenderStyle::HasExplicitlySetBorderRadius() const noexcept
  {
    return HasExplicitlySetBorderBottomLeftRadius() || HasExplicitlySetBorderBottomRightRadius()
           || HasExplicitlySetBorderTopLeftRadius() || HasExplicitlySetBorderTopRightRadius();
  }

  inline float RenderStyle::ComputedLineHeight() const noexcept
  {
    return _computedStyle.ComputedLineHeight();
  }

  inline float RenderStyle::ComputeLineHeight(const css::computed::LineHeight &lineHeight) const noexcept
  {
    return _computedStyle.ComputeLineHeight(lineHeight);
  }

  // MARK: Derived used values

  inline css::computed::UserModify RenderStyle::UsedUserModify() const noexcept
  {
    return EffectiveInert() ? css::computed::UserModify::ReadOnly : UserModify();
  }

  inline css::computed::PointerEvents RenderStyle::UsedPointerEvents() const noexcept
  {
    return EffectiveInert() ? css::computed::PointerEvents::None : PointerEvents();
  }

  inline css::computed::TransformStyle3D RenderStyle::UsedTransformStyle3D() const noexcept
  {
    return TransformStyleForcedToFlat() ? css::computed::TransformStyle3D::Flat : TransformStyle3D();
  }

  inline float RenderStyle::UsedPerspective() const noexcept
  {
    return Perspective().UsedPerspective();
  }

  inline css::computed::Visibility RenderStyle::UsedVisibility() const noexcept
  {
    if (IsForceHidden()) KRYS_UNLIKELY
    {
      return css::computed::Visibility::Hidden;
    }
    return Visibility();
  }

  inline bool RenderStyle::BreakOnlyAfterWhiteSpace() const noexcept
  {
    return WhiteSpaceCollapse() == css::computed::WhiteSpaceCollapse::Preserve
           || WhiteSpaceCollapse() == css::computed::WhiteSpaceCollapse::PreserveBreaks
           || WhiteSpaceCollapse() == css::computed::WhiteSpaceCollapse::BreakSpaces
           || LineBreak() == css::computed::LineBreak::InternalAfterWhiteSpace;
  }

  inline bool RenderStyle::BreakWords() const noexcept
  {
    return WordBreak() == css::computed::WordBreak::BreakWord
           || OverflowWrap() == css::computed::OverflowWrap::BreakWord
           || OverflowWrap() == css::computed::OverflowWrap::Anywhere;
  }

  constexpr bool RenderStyle::CollapseWhiteSpace(css::computed::WhiteSpaceCollapse mode) noexcept
  {
    return mode == css::computed::WhiteSpaceCollapse::Collapse
           || mode == css::computed::WhiteSpaceCollapse::PreserveBreaks;
  }

  inline bool RenderStyle::IsCollapsibleWhiteSpace(char16_t character) const noexcept
  {
    switch (character)
    {
      case ' ':
      case '\t': return CollapseWhiteSpace();
      case '\n': return !PreserveNewline();
      default:   return false;
    }
  }

  constexpr bool RenderStyle::IsDisplayBlockType(css::computed::Display display) noexcept
  {
    return display == css::computed::Display::Block || display == css::computed::Display::Flex
           || display == css::computed::Display::FlowRoot || display == css::computed::Display::Grid
           || display == css::computed::Display::GridLanes || display == css::computed::Display::ListItem
           || display == css::computed::Display::Table || display == css::computed::Display::RubyBlock;
  }

  constexpr bool RenderStyle::IsDisplayInlineType(css::computed::Display display) noexcept
  {
    return display == css::computed::Display::Inline || display == css::computed::Display::InlineBlock
           || display == css::computed::Display::InlineFlex || display == css::computed::Display::InlineGrid
           || display == css::computed::Display::InlineGridLanes
           || display == css::computed::Display::InlineTable || display == css::computed::Display::Ruby
           || display == css::computed::Display::RubyBase
           || display == css::computed::Display::RubyAnnotation;
  }

  constexpr bool RenderStyle::IsDisplayRegionType() const noexcept
  {
    return Display() == css::computed::Display::Block || Display() == css::computed::Display::InlineBlock
           || Display() == css::computed::Display::TableCell
           || Display() == css::computed::Display::TableCaption
           || Display() == css::computed::Display::ListItem;
  }

  constexpr bool RenderStyle::IsDisplayTableOrTablePart(css::computed::Display display) noexcept
  {
    return display == css::computed::Display::Table || display == css::computed::Display::InlineTable
           || display == css::computed::Display::TableCell || display == css::computed::Display::TableCaption
           || display == css::computed::Display::TableRowGroup
           || display == css::computed::Display::TableHeaderGroup
           || display == css::computed::Display::TableFooterGroup
           || display == css::computed::Display::TableRow
           || display == css::computed::Display::TableColumnGroup
           || display == css::computed::Display::TableColumn;
  }

  constexpr bool RenderStyle::IsInternalTableBox(css::computed::Display display) noexcept
  {
    // https://drafts.csswg.org/css-display-3/#layout-specific-display
    return display == css::computed::Display::TableCell || display == css::computed::Display::TableRowGroup
           || display == css::computed::Display::TableHeaderGroup
           || display == css::computed::Display::TableFooterGroup
           || display == css::computed::Display::TableRow
           || display == css::computed::Display::TableColumnGroup
           || display == css::computed::Display::TableColumn;
  }

  constexpr bool RenderStyle::IsRubyContainerOrInternalRubyBox(css::computed::Display display) noexcept
  {
    return display == css::computed::Display::Ruby || display == css::computed::Display::RubyAnnotation
           || display == css::computed::Display::RubyBase;
  }

  constexpr bool RenderStyle::DoesDisplayGenerateBlockContainer() const noexcept
  {
    auto display = this->Display();
    return (display == css::computed::Display::Block || display == css::computed::Display::InlineBlock
            || display == css::computed::Display::FlowRoot || display == css::computed::Display::ListItem
            || display == css::computed::Display::TableCell
            || display == css::computed::Display::TableCaption);
  }

  constexpr bool RenderStyle::PreserveNewline(css::computed::WhiteSpaceCollapse mode) noexcept
  {
    return mode == css::computed::WhiteSpaceCollapse::Preserve
           || mode == css::computed::WhiteSpaceCollapse::PreserveBreaks
           || mode == css::computed::WhiteSpaceCollapse::BreakSpaces;
  }

  KRYS_NODISCARD inline float AdjustFloatForAbsoluteZoom(float value, const RenderStyle &style) noexcept
  {
    return value / style.UsedZoom();
  }

  KRYS_NODISCARD inline int AdjustForAbsoluteZoom(int value, const RenderStyle &style) noexcept
  {
    double zoomFactor = style.UsedZoom();
    if (zoomFactor == 1)
    {
      return value;
    }
    // Needed because resolveAsLength<int> truncates (rather than rounds) when scaling up.
    if (zoomFactor > 1)
    {
      if (value < 0)
      {
        value--;
      }
      else
      {
        value++;
      }
    }

    return style::RoundForImpreciseConversion<int>(value / zoomFactor);
  }

  KRYS_NODISCARD inline LayoutSize AdjustLayoutSizeForAbsoluteZoom(LayoutSize size,
                                                                   const RenderStyle &style) noexcept
  {
    auto zoom = style.UsedZoom();
    return {LayoutUnit(size.Width() / zoom), LayoutUnit(size.Height() / zoom)};
  }

  KRYS_NODISCARD inline LayoutUnit AdjustLayoutUnitForAbsoluteZoom(LayoutUnit value,
                                                                   const RenderStyle &style) noexcept
  {
    return LayoutUnit(value / style.UsedZoom());
  }

  KRYS_NODISCARD inline float ApplyZoom(float value, const RenderStyle &style) noexcept
  {
    return value * style.UsedZoom();
  }

  KRYS_NODISCARD constexpr css::computed::BorderStyle
    CollapsedBorderStyle(css::computed::BorderStyle style) noexcept
  {
    if (style == css::computed::BorderStyle::Outset)
    {
      return css::computed::BorderStyle::Groove;
    }
    if (style == css::computed::BorderStyle::Inset)
    {
      return css::computed::BorderStyle::Ridge;
    }
    return style;
  }

  inline bool RenderStyle::IsInterCharacterRubyPosition() const noexcept
  {
    return RubyPosition() == css::computed::RubyPosition::InterCharacter;
  }

  KRYS_NODISCARD inline bool GeneratesBox(const RenderStyle &style) noexcept
  {
    return style.Display() != css::computed::Display::None
           && style.Display() != css::computed::Display::Contents;
  }

  KRYS_NODISCARD inline bool IsNonVisibleOverflow(css::computed::Overflow overflow) noexcept
  {
    return overflow == css::computed::Overflow::Hidden || overflow == css::computed::Overflow::Scroll
           || overflow == css::computed::Overflow::Clip;
  }

  KRYS_NODISCARD inline bool PseudoElementRendererIsNeeded(const RenderStyle *style) noexcept
  {
    return style && style->Display() != css::computed::Display::None && style->Content().IsData();
  }

  // MARK: has*() functions

  inline bool RenderStyle::HasAnimations() const noexcept
  {
    return !Animations().IsInitial();
  }

  inline bool RenderStyle::HasAnimationsOrTransitions() const noexcept
  {
    return HasAnimations() || HasTransitions();
  }

  // FIXME: Rename this function.
  inline bool RenderStyle::HasAppearance() const noexcept
  {
    return Appearance() != css::computed::Appearance::None && Appearance() != css::computed::Appearance::Base;
  }

  inline bool RenderStyle::HasAspectRatio() const noexcept
  {
    return AspectRatio().HasRatio();
  }

  inline bool RenderStyle::HasAutoLeftAndRight() const noexcept
  {
    return Left().IsAuto() && Right().IsAuto();
  }

  inline bool RenderStyle::HasAutoLengthContainIntrinsicSize() const noexcept
  {
    return ContainIntrinsicWidth().HasAuto() || ContainIntrinsicHeight().HasAuto();
  }

  inline bool RenderStyle::HasAutoTopAndBottom() const noexcept
  {
    return Top().IsAuto() && Bottom().IsAuto();
  }

  inline bool RenderStyle::HasBackdropFilter() const noexcept
  {
    return !BackdropFilter().IsNone();
  }

  inline bool RenderStyle::HasBackground() const noexcept
  {
    return ColorResolvingCurrentColor(css::PropertyId::BackgroundColor).IsVisible() || HasBackgroundImage();
  }

  inline bool RenderStyle::HasBackgroundImage() const noexcept
  {
    return style::HasImageInAnyLayer(BackgroundLayers());
  }

  inline bool RenderStyle::HasBlendMode() const noexcept
  {
    return BlendMode() != BlendMode::Normal;
  }

  inline bool RenderStyle::HasBorder() const noexcept
  {
    return Border().HasBorder();
  }

  inline bool RenderStyle::HasBorderImage() const noexcept
  {
    return Border().HasBorderImage();
  }

  inline bool RenderStyle::HasBorderImageOutsets() const noexcept
  {
    return !BorderImageSource().IsNone() && !BorderImageOutset().IsZero();
  }

  inline bool RenderStyle::HasBorderRadius() const noexcept
  {
    return Border().HasBorderRadius();
  }

  inline bool RenderStyle::HasBoxShadow() const noexcept
  {
    return !BoxShadow().IsNone();
  }

  inline bool RenderStyle::HasClip() const noexcept
  {
    return !Clip().IsAuto();
  }

  inline bool RenderStyle::HasClipPath() const noexcept
  {
    return !ClipPath().IsNone();
  }

  inline bool RenderStyle::HasContent() const noexcept
  {
    return Content().IsData();
  }

  inline bool RenderStyle::HasFill() const noexcept
  {
    return !Fill().IsNone();
  }

  inline bool RenderStyle::HasFilter() const noexcept
  {
    return !Filter().IsNone();
  }

  inline bool RenderStyle::HasInFlowPosition() const noexcept
  {
    return Position() == css::computed::PositionType::Relative
           || Position() == css::computed::PositionType::Sticky;
  }

  inline bool RenderStyle::HasIsolation() const noexcept
  {
    return Isolation() != css::computed::Isolation::Auto;
  }

  inline bool RenderStyle::HasMarkers() const noexcept
  {
    return !MarkerStart().IsNone() || !MarkerMid().IsNone() || !MarkerEnd().IsNone();
  }

  inline bool RenderStyle::HasMask() const noexcept
  {
    return style::HasImageInAnyLayer(MaskLayers()) || !MaskBorderSource().IsNone();
  }

  inline bool RenderStyle::HasOffsetPath() const noexcept
  {
    return !krys::HoldsAlternative<css::keywords::None>(OffsetPath());
  }

  inline bool RenderStyle::HasOpacity() const noexcept
  {
    return !Opacity().IsOpaque();
  }

  inline bool RenderStyle::HasOutline() const noexcept
  {
    return OutlineStyle() != css::computed::OutlineStyle::None && OutlineWidth().IsPositive();
  }

  inline bool RenderStyle::HasOutlineInVisualOverflow() const noexcept
  {
    return HasOutline() && OutlineSize() > 0;
  }

  inline bool RenderStyle::HasOutOfFlowPosition() const noexcept
  {
    return Position() == css::computed::PositionType::Absolute
           || Position() == css::computed::PositionType::Fixed;
  }

  inline bool RenderStyle::HasPerspective() const noexcept
  {
    return !Perspective().IsNone();
  }

  inline bool RenderStyle::HasPositionedMask() const noexcept
  {
    return style::HasImageInAnyLayer(MaskLayers());
  }

  inline bool RenderStyle::HasRotate() const noexcept
  {
    return !Rotate().IsNone();
  }

  inline bool RenderStyle::HasScale() const noexcept
  {
    return !Scale().IsNone();
  }

  inline bool RenderStyle::HasScrollTimelines() const noexcept
  {
    return !GetScrollTimelines().empty() || !ScrollTimelineNames().IsNone();
  }

  inline bool RenderStyle::HasSnapPosition() const noexcept
  {
    return !ScrollSnapAlign().IsNone();
  }

  inline bool RenderStyle::HasStaticBlockPosition(bool horizontal) const noexcept
  {
    return horizontal ? HasAutoTopAndBottom() : HasAutoLeftAndRight();
  }

  inline bool RenderStyle::HasStaticInlinePosition(bool horizontal) const noexcept
  {
    return horizontal ? HasAutoLeftAndRight() : HasAutoTopAndBottom();
  }

  inline bool RenderStyle::HasStroke() const noexcept
  {
    return !Stroke().IsNone();
  }

  inline bool RenderStyle::HasTextCombine() const noexcept
  {
    return TextCombine() != css::computed::TextCombine::None;
  }

  inline bool RenderStyle::HasTextShadow() const noexcept
  {
    return !TextShadow().IsNone();
  }

  inline bool RenderStyle::HasTransform() const noexcept
  {
    return !Transform().IsNone() || HasOffsetPath();
  }

  inline bool RenderStyle::HasTransformRelatedProperty() const noexcept
  {
    return HasTransform() || HasRotate() || HasScale() || HasTranslate()
           || TransformStyle3D() == css::computed::TransformStyle3D::Preserve3D || HasPerspective();
  }

  inline bool RenderStyle::HasTransitions() const noexcept
  {
    return !Transitions().IsInitial();
  }

  inline bool RenderStyle::HasTranslate() const noexcept
  {
    return !Translate().IsNone();
  }

  inline bool RenderStyle::HasUsedAppearance() const noexcept
  {
    return UsedAppearance() != css::computed::Appearance::None
           && UsedAppearance() != css::computed::Appearance::Base
           && UsedAppearance() != css::computed::Appearance::BaseSelect;
  }

  inline bool RenderStyle::HasUsedContentNone() const noexcept
  {
    return Content().IsNone()
           || (Content().IsNormal()
               && (GetPseudoElementType() == PseudoElementType::Before
                   || GetPseudoElementType() == PseudoElementType::After));
  }

  inline bool RenderStyle::HasViewportConstrainedPosition() const noexcept
  {
    return Position() == css::computed::PositionType::Fixed
           || Position() == css::computed::PositionType::Sticky;
  }

  inline bool RenderStyle::HasViewTimelines() const noexcept
  {
    return !GetViewTimelines().empty() || !ViewTimelineNames().IsNone();
  }

  inline bool RenderStyle::HasVisibleBorder() const noexcept
  {
    return Border().HasVisibleBorder();
  }

  inline bool RenderStyle::HasVisibleBorderDecoration() const noexcept
  {
    return HasVisibleBorder() || HasBorderImage();
  }

  inline bool RenderStyle::HasPositiveStrokeWidth() const noexcept
  {
    // Without an explicit `stroke-width`, text is stroked with the initial `-webkit-text-stroke-width`, which
    // isn't positive.
    if (!HasExplicitlySetStrokeWidth())
    {
      return false;
    }
    return StrokeWidth().IsPossiblyPositive();
  }

  // MARK: is*() functions

  inline bool RenderStyle::IsColumnFlexDirection() const noexcept
  {
    return FlexDirection() == css::computed::FlexDirection::Column
           || FlexDirection() == css::computed::FlexDirection::ColumnReverse;
  }

  inline bool RenderStyle::IsRowFlexDirection() const noexcept
  {
    return FlexDirection() == css::computed::FlexDirection::Row
           || FlexDirection() == css::computed::FlexDirection::RowReverse;
  }

  constexpr bool RenderStyle::IsDisplayBlockLevel() const noexcept
  {
    return IsDisplayBlockType(Display());
  }

  constexpr bool RenderStyle::IsDisplayFlexibleBox(css::computed::Display display) noexcept
  {
    return display == css::computed::Display::Flex || display == css::computed::Display::InlineFlex;
  }

  constexpr bool RenderStyle::IsDisplayFlexibleOrGridFormattingContextBox() const noexcept
  {
    return IsDisplayFlexibleOrGridFormattingContextBox(Display());
  }

  constexpr bool
    RenderStyle::IsDisplayFlexibleOrGridFormattingContextBox(css::computed::Display display) noexcept
  {
    return IsDisplayFlexibleBox(display) || IsDisplayGridFormattingContextBox(display);
  }

  constexpr bool RenderStyle::IsDisplayGridFormattingContextBox(css::computed::Display display) noexcept
  {
    return IsDisplayGridBox(display) || IsDisplayGridLanesBox(display);
  }

  constexpr bool RenderStyle::IsDisplayGridBox(css::computed::Display display) noexcept
  {
    return display == css::computed::Display::Grid || display == css::computed::Display::InlineGrid;
  }

  constexpr bool RenderStyle::IsDisplayGridLanesBox(css::computed::Display display) noexcept
  {
    return display == css::computed::Display::GridLanes || display == css::computed::Display::InlineGridLanes;
  }

  constexpr bool RenderStyle::IsDisplayInlineType() const noexcept
  {
    return IsDisplayInlineType(Display());
  }

  constexpr bool RenderStyle::IsDisplayListItemType(css::computed::Display display) noexcept
  {
    return display == css::computed::Display::ListItem;
  }

  constexpr bool RenderStyle::IsDisplayTableOrTablePart() const noexcept
  {
    return IsDisplayTableOrTablePart(Display());
  }

  constexpr bool RenderStyle::IsInternalTableBox() const noexcept
  {
    return IsInternalTableBox(Display());
  }

  constexpr bool RenderStyle::IsRubyContainerOrInternalRubyBox() const noexcept
  {
    return IsRubyContainerOrInternalRubyBox(Display());
  }

  inline bool RenderStyle::IsFixedTableLayout() const noexcept
  {
    return TableLayout() == css::computed::TableLayout::Fixed
           && (LogicalWidth().IsSpecified() || LogicalWidth().IsFitContent()
               || LogicalWidth().IsFillAvailable() || LogicalWidth().IsMinContent());
  }

  inline bool RenderStyle::IsFloating() const noexcept
  {
    return Floating() != css::computed::Float::None;
  }

  constexpr bool RenderStyle::IsOriginalDisplayBlockType() const noexcept
  {
    return IsDisplayBlockType(OriginalDisplay());
  }

  constexpr bool RenderStyle::IsOriginalDisplayInlineType() const noexcept
  {
    return IsDisplayInlineType(OriginalDisplay());
  }

  constexpr bool RenderStyle::IsOriginalDisplayListItemType() const noexcept
  {
    return IsDisplayListItemType(OriginalDisplay());
  }

  inline bool RenderStyle::IsOverflowVisible() const noexcept
  {
    return OverflowX() == css::computed::Overflow::Visible || OverflowY() == css::computed::Overflow::Visible;
  }

  inline bool RenderStyle::IsReverseFlexDirection() const noexcept
  {
    return FlexDirection() == css::computed::FlexDirection::RowReverse
           || FlexDirection() == css::computed::FlexDirection::ColumnReverse;
  }

  inline bool RenderStyle::IsSkippedRootOrSkippedContent() const noexcept
  {
    return UsedContentVisibility() != css::computed::ContentVisibility::Visible;
  }

  // MARK: - Logical getters

  // MARK: logical inset value aliases

  inline const css::computed::InsetEdge &RenderStyle::LogicalTop() const noexcept
  {
    return InsetBefore();
  }

  inline const css::computed::InsetEdge &RenderStyle::LogicalRight() const noexcept
  {
    return InsetLogicalRight();
  }

  inline const css::computed::InsetEdge &RenderStyle::LogicalBottom() const noexcept
  {
    return InsetAfter();
  }

  inline const css::computed::InsetEdge &RenderStyle::LogicalLeft() const noexcept
  {
    return InsetLogicalLeft();
  }

  // MARK: logical aggregate border values

  inline const BorderValue &RenderStyle::BorderBefore() const noexcept
  {
    return BorderBefore(GetWritingMode());
  }

  inline const BorderValue &RenderStyle::BorderAfter() const noexcept
  {
    return BorderAfter(GetWritingMode());
  }

  inline const BorderValue &RenderStyle::BorderStart() const noexcept
  {
    return BorderStart(GetWritingMode());
  }

  inline const BorderValue &RenderStyle::BorderEnd() const noexcept
  {
    return BorderEnd(GetWritingMode());
  }

  // MARK: logical aspect-ratio values

  inline css::computed::Number<css::NonNegative> RenderStyle::AspectRatioLogicalHeight() const noexcept
  {
    return GetWritingMode().IsHorizontal() ? AspectRatio().Height() : AspectRatio().Width();
  }

  inline css::computed::Number<css::NonNegative> RenderStyle::AspectRatioLogicalWidth() const noexcept
  {
    return GetWritingMode().IsHorizontal() ? AspectRatio().Width() : AspectRatio().Height();
  }

  inline double RenderStyle::LogicalAspectRatio() const noexcept
  {
    auto ratio = AspectRatio().TryRatio();
    krys_debug_assert(ratio);

    if (GetWritingMode().IsHorizontal())
    {
      return ratio->Numerator.Value / ratio->Denominator.Value;
    }
    return ratio->Denominator.Value / ratio->Numerator.Value;
  }

  inline css::computed::BoxSizing RenderStyle::BoxSizingForAspectRatio() const noexcept
  {
    return AspectRatio().IsAutoAndRatio() ? css::computed::BoxSizing::ContentBox : BoxSizing();
  }

  // MARK: logical grid values

  inline const css::computed::GapGutter &
    RenderStyle::Gap(style::GridTrackSizingDirection direction) const noexcept
  {
    return direction == style::GridTrackSizingDirection::Columns ? ColumnGap() : RowGap();
  }

  inline const css::computed::GridTrackSizes &
    RenderStyle::GridAutoList(style::GridTrackSizingDirection direction) const noexcept
  {
    return direction == style::GridTrackSizingDirection::Columns ? GridAutoColumns() : GridAutoRows();
  }

  inline const css::computed::GridPosition &
    RenderStyle::GridItemEnd(style::GridTrackSizingDirection direction) const noexcept
  {
    return direction == style::GridTrackSizingDirection::Columns ? GridItemColumnEnd() : GridItemRowEnd();
  }

  inline const css::computed::GridPosition &
    RenderStyle::GridItemStart(style::GridTrackSizingDirection direction) const noexcept
  {
    return direction == style::GridTrackSizingDirection::Columns ? GridItemColumnStart() : GridItemRowStart();
  }

  inline const css::computed::GridTemplateList &
    RenderStyle::GridTemplateList(style::GridTrackSizingDirection direction) const noexcept
  {
    return direction == style::GridTrackSizingDirection::Columns ? GridTemplateColumns() : GridTemplateRows();
  }

  /// @brief Whether @p style leaves its renderer visible to @p request (ignoring pointer-events).
  KRYS_NODISCARD inline bool IsVisibleToHitTesting(const RenderStyle &style,
                                                   const HitTestRequest &request) noexcept
  {
    return (request.UserTriggered() ? style.UsedVisibility() : style.Visibility())
           == css::computed::Visibility::Visible;
  }
}
