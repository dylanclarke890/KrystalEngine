/*
 * Copyright (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2004-2017 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Rendering/Style/StyleRareNonInheritedData.hpp"

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"

namespace krys::web
{
  StyleRareNonInheritedData::StyleRareNonInheritedData() noexcept
      : ContainIntrinsicWidth(css::ComputedStyle::InitialContainIntrinsicWidth()),
        ContainIntrinsicHeight(css::ComputedStyle::InitialContainIntrinsicHeight()),
        Zoom(css::ComputedStyle::InitialZoom()), MaxLines(css::ComputedStyle::InitialMaxLines()),
        TouchAction(css::ComputedStyle::InitialTouchAction()),
        InitialLetter(css::ComputedStyle::InitialInitialLetter()),
        BackdropFilter(StyleBackdropFilterData::Create()), Grid(StyleGridData::Create()),
        GridItem(StyleGridItemData::Create()), MaskBorder(StyleMaskBorderData::Create()),
        Clip(css::ComputedStyle::InitialClip())
        // ScrollMargin
        // ScrollPadding
        // CounterDirectives
        ,
        WillChange(css::ComputedStyle::InitialWillChange()),
        ShapeOutside(css::ComputedStyle::InitialShapeOutside()),
        ShapeMargin(css::ComputedStyle::InitialShapeMargin()),
        ShapeImageThreshold(css::ComputedStyle::InitialShapeImageThreshold()),
        Perspective(css::ComputedStyle::InitialPerspective()),
        PerspectiveOrigin(
          {css::ComputedStyle::InitialPerspectiveOriginX(), css::ComputedStyle::InitialPerspectiveOriginY()}),
        ClipPath(css::ComputedStyle::InitialClipPath()), CustomProperties(css::CustomPropertyData::Create())
        // CustomPaintWatchedProperties
        ,
        Rotate(css::ComputedStyle::InitialRotate()), Scale(css::ComputedStyle::InitialScale()),
        Translate(css::ComputedStyle::InitialTranslate()),
        ContainerNames(css::ComputedStyle::InitialContainerNames()),
        ColumnGap(css::ComputedStyle::InitialColumnGap()), RowGap(css::ComputedStyle::InitialRowGap()),
        ItemTolerance(css::ComputedStyle::InitialItemTolerance()),
        OffsetPath(css::ComputedStyle::InitialOffsetPath()),
        OffsetDistance(css::ComputedStyle::InitialOffsetDistance()),
        OffsetPosition(css::ComputedStyle::InitialOffsetPosition()),
        OffsetAnchor(css::ComputedStyle::InitialOffsetAnchor()),
        OffsetRotate(css::ComputedStyle::InitialOffsetRotate()),
        TextDecorationColor(css::ComputedStyle::InitialTextDecorationColor()),
        TextDecorationThickness(css::ComputedStyle::InitialTextDecorationThickness())
        // ScrollTimelines
        ,
        ScrollTimelineAxes(css::ComputedStyle::InitialScrollTimelineAxes()),
        ScrollTimelineNames(css::ComputedStyle::InitialScrollTimelineNames())
        // ViewTimelines
        ,
        ViewTimelineInsets(css::ComputedStyle::InitialViewTimelineInsets()),
        ViewTimelineAxes(css::ComputedStyle::InitialViewTimelineAxes()),
        ViewTimelineNames(css::ComputedStyle::InitialViewTimelineNames()),
        TimelineScope(css::ComputedStyle::InitialTimelineScope()),
        ScrollbarGutter(css::ComputedStyle::InitialScrollbarGutter()),
        ScrollSnapType(css::ComputedStyle::InitialScrollSnapType()),
        ScrollSnapAlign(css::ComputedStyle::InitialScrollSnapAlign()), PseudoElementNameArgument(null),
        AnchorNames(css::ComputedStyle::InitialAnchorNames()),
        AnchorScope(css::ComputedStyle::InitialAnchorScope()),
        PositionAnchor(css::ComputedStyle::InitialPositionAnchor()),
        PositionArea(css::ComputedStyle::InitialPositionArea()),
        PositionTryFallbacks(css::ComputedStyle::InitialPositionTryFallbacks()),
        BlockStepSize(css::ComputedStyle::InitialBlockStepSize()),
        BlockStepAlign(static_cast<unsigned>(css::ComputedStyle::InitialBlockStepAlign())),
        BlockStepInsert(static_cast<unsigned>(css::ComputedStyle::InitialBlockStepInsert())),
        BlockStepRound(static_cast<unsigned>(css::ComputedStyle::InitialBlockStepRound())),
        OverscrollBehaviorX(static_cast<unsigned>(css::ComputedStyle::InitialOverscrollBehaviorX())),
        OverscrollBehaviorY(static_cast<unsigned>(css::ComputedStyle::InitialOverscrollBehaviorY())),
        TransformStyle3D(static_cast<unsigned>(css::ComputedStyle::InitialTransformStyle3D())),

        BackfaceVisibility(static_cast<unsigned>(css::ComputedStyle::InitialBackfaceVisibility())),
        ScrollBehavior(static_cast<unsigned>(css::ComputedStyle::InitialScrollBehavior())),
        TextDecorationStyle(static_cast<unsigned>(css::ComputedStyle::InitialTextDecorationStyle())),
        TextGroupAlign(static_cast<unsigned>(css::ComputedStyle::InitialTextGroupAlign())),
        ContentVisibility(static_cast<unsigned>(css::ComputedStyle::InitialContentVisibility())),
        EffectiveBlendMode(static_cast<unsigned>(css::ComputedStyle::InitialBlendMode())),
        Isolation(static_cast<unsigned>(css::ComputedStyle::InitialIsolation())),
        Overlay(static_cast<unsigned>(css::ComputedStyle::InitialOverlay())),
        InputSecurity(static_cast<unsigned>(css::ComputedStyle::InitialInputSecurity())),
        BreakBefore(static_cast<unsigned>(css::ComputedStyle::InitialBreakBefore())),
        BreakAfter(static_cast<unsigned>(css::ComputedStyle::InitialBreakAfter())),
        BreakInside(static_cast<unsigned>(css::ComputedStyle::InitialBreakInside())),
        ContainerType(static_cast<unsigned>(css::ComputedStyle::InitialContainerType())),
        TextBoxTrim(static_cast<unsigned>(css::ComputedStyle::InitialTextBoxTrim())),
        OverflowAnchor(static_cast<unsigned>(css::ComputedStyle::InitialOverflowAnchor())),
        PositionTryOrder(static_cast<unsigned>(css::ComputedStyle::InitialPositionTryOrder())),
        PositionVisibility(static_cast<unsigned>(css::ComputedStyle::InitialPositionVisibility().ToRaw())),
        FieldSizing(static_cast<unsigned>(css::ComputedStyle::InitialFieldSizing())),

        ScrollbarWidth(static_cast<unsigned>(css::ComputedStyle::InitialScrollbarWidth())),

        MarginTrim(static_cast<unsigned>(css::ComputedStyle::InitialMarginTrim().ToRaw())),
        Contain(static_cast<unsigned>(css::ComputedStyle::InitialContain().ToRaw())),
        OverflowContinue(static_cast<unsigned>(css::ComputedStyle::InitialOverflowContinue())),
        ScrollSnapStop(static_cast<unsigned>(css::ComputedStyle::InitialScrollSnapStop()))
  {
  }

  inline StyleRareNonInheritedData::StyleRareNonInheritedData(const StyleRareNonInheritedData &o) noexcept
      : ContainIntrinsicWidth(o.ContainIntrinsicWidth), ContainIntrinsicHeight(o.ContainIntrinsicHeight),
        Zoom(o.Zoom), MaxLines(o.MaxLines), TouchAction(o.TouchAction), InitialLetter(o.InitialLetter),
        BackdropFilter(o.BackdropFilter), Grid(o.Grid), GridItem(o.GridItem), MaskBorder(o.MaskBorder),
        Clip(o.Clip), ScrollMargin(o.ScrollMargin), ScrollPadding(o.ScrollPadding),
        CounterDirectives(o.CounterDirectives), WillChange(o.WillChange), ShapeOutside(o.ShapeOutside),
        ShapeMargin(o.ShapeMargin), ShapeImageThreshold(o.ShapeImageThreshold), Perspective(o.Perspective),
        PerspectiveOrigin(o.PerspectiveOrigin), ClipPath(o.ClipPath), CustomProperties(o.CustomProperties),
        CustomPaintWatchedProperties(o.CustomPaintWatchedProperties), Rotate(o.Rotate), Scale(o.Scale),
        Translate(o.Translate), ContainerNames(o.ContainerNames), ColumnGap(o.ColumnGap), RowGap(o.RowGap),
        ItemTolerance(o.ItemTolerance), OffsetPath(o.OffsetPath), OffsetDistance(o.OffsetDistance),
        OffsetPosition(o.OffsetPosition), OffsetAnchor(o.OffsetAnchor), OffsetRotate(o.OffsetRotate),
        TextDecorationColor(o.TextDecorationColor), TextDecorationThickness(o.TextDecorationThickness),
        ScrollTimelines(o.ScrollTimelines), ScrollTimelineAxes(o.ScrollTimelineAxes),
        ScrollTimelineNames(o.ScrollTimelineNames), ViewTimelines(o.ViewTimelines),
        ViewTimelineInsets(o.ViewTimelineInsets), ViewTimelineAxes(o.ViewTimelineAxes),
        ViewTimelineNames(o.ViewTimelineNames), TimelineScope(o.TimelineScope),
        ScrollbarGutter(o.ScrollbarGutter), ScrollSnapType(o.ScrollSnapType),
        ScrollSnapAlign(o.ScrollSnapAlign), PseudoElementNameArgument(o.PseudoElementNameArgument),
        AnchorNames(o.AnchorNames), AnchorScope(o.AnchorScope), PositionAnchor(o.PositionAnchor),
        PositionArea(o.PositionArea), PositionTryFallbacks(o.PositionTryFallbacks),
        UsedPositionOptionIndex(o.UsedPositionOptionIndex), BlockStepSize(o.BlockStepSize),
        BlockStepAlign(o.BlockStepAlign), BlockStepInsert(o.BlockStepInsert),
        BlockStepRound(o.BlockStepRound), OverscrollBehaviorX(o.OverscrollBehaviorX),
        OverscrollBehaviorY(o.OverscrollBehaviorY), TransformStyle3D(o.TransformStyle3D),
        TransformStyleForcedToFlat(o.TransformStyleForcedToFlat), BackfaceVisibility(o.BackfaceVisibility),
        ScrollBehavior(o.ScrollBehavior), TextDecorationStyle(o.TextDecorationStyle),
        TextGroupAlign(o.TextGroupAlign), ContentVisibility(o.ContentVisibility),
        EffectiveBlendMode(o.EffectiveBlendMode), Isolation(o.Isolation), Overlay(o.Overlay),
        InputSecurity(o.InputSecurity), BreakBefore(o.BreakBefore), BreakAfter(o.BreakAfter),
        BreakInside(o.BreakInside), ContainerType(o.ContainerType), TextBoxTrim(o.TextBoxTrim),
        OverflowAnchor(o.OverflowAnchor), PositionTryOrder(o.PositionTryOrder),
        PositionVisibility(o.PositionVisibility), FieldSizing(o.FieldSizing),
        NativeAppearanceDisabled(o.NativeAppearanceDisabled), ScrollbarWidth(o.ScrollbarWidth),
        UsesAnchorFunctions(o.UsesAnchorFunctions),
        AnchorFunctionScrollCompensatedAxes(o.AnchorFunctionScrollCompensatedAxes),
        IsPopoverInvoker(o.IsPopoverInvoker), UseSVGZoomRulesForLength(o.UseSVGZoomRulesForLength),
        MarginTrim(o.MarginTrim), Contain(o.Contain), OverflowContinue(o.OverflowContinue),
        ScrollSnapStop(o.ScrollSnapStop)
  {
  }

  Ref<StyleRareNonInheritedData> StyleRareNonInheritedData::Copy() const noexcept
  {
    return AdoptRef(*new StyleRareNonInheritedData(*this));
  }

  StyleRareNonInheritedData::~StyleRareNonInheritedData() noexcept = default;

  bool StyleRareNonInheritedData::operator==(const StyleRareNonInheritedData &o) const noexcept
  {
    return ContainIntrinsicWidth == o.ContainIntrinsicWidth
           && ContainIntrinsicHeight == o.ContainIntrinsicHeight && Zoom == o.Zoom && MaxLines == o.MaxLines
           && TouchAction == o.TouchAction && InitialLetter == o.InitialLetter
           && BackdropFilter == o.BackdropFilter && Grid == o.Grid && GridItem == o.GridItem
           && MaskBorder == o.MaskBorder && Clip == o.Clip && ScrollMargin == o.ScrollMargin
           && ScrollPadding == o.ScrollPadding && CounterDirectives == o.CounterDirectives
           && WillChange == o.WillChange && ShapeOutside == o.ShapeOutside && ShapeMargin == o.ShapeMargin
           && ShapeImageThreshold == o.ShapeImageThreshold && Perspective == o.Perspective
           && PerspectiveOrigin == o.PerspectiveOrigin && ClipPath == o.ClipPath
           && TextDecorationColor == o.TextDecorationColor && CustomProperties == o.CustomProperties
           && CustomPaintWatchedProperties == o.CustomPaintWatchedProperties && Rotate == o.Rotate
           && Scale == o.Scale && Translate == o.Translate && ContainerNames == o.ContainerNames
           && ColumnGap == o.ColumnGap && RowGap == o.RowGap && ItemTolerance == o.ItemTolerance
           && OffsetPath == o.OffsetPath && OffsetDistance == o.OffsetDistance
           && OffsetPosition == o.OffsetPosition && OffsetAnchor == o.OffsetAnchor
           && OffsetRotate == o.OffsetRotate && TextDecorationThickness == o.TextDecorationThickness
           && ScrollTimelines == o.ScrollTimelines && ScrollTimelineAxes == o.ScrollTimelineAxes
           && ScrollTimelineNames == o.ScrollTimelineNames && ViewTimelines == o.ViewTimelines
           && ViewTimelineInsets == o.ViewTimelineInsets && ViewTimelineAxes == o.ViewTimelineAxes
           && ViewTimelineNames == o.ViewTimelineNames && TimelineScope == o.TimelineScope
           && ScrollbarGutter == o.ScrollbarGutter && ScrollSnapType == o.ScrollSnapType
           && ScrollSnapAlign == o.ScrollSnapAlign && PseudoElementNameArgument == o.PseudoElementNameArgument
           && AnchorNames == o.AnchorNames && AnchorScope == o.AnchorScope
           && PositionAnchor == o.PositionAnchor && PositionArea == o.PositionArea
           && PositionTryFallbacks == o.PositionTryFallbacks
           && UsedPositionOptionIndex == o.UsedPositionOptionIndex && BlockStepSize == o.BlockStepSize
           && BlockStepAlign == o.BlockStepAlign && BlockStepInsert == o.BlockStepInsert
           && BlockStepRound == o.BlockStepRound && OverscrollBehaviorX == o.OverscrollBehaviorX
           && OverscrollBehaviorY == o.OverscrollBehaviorY && TransformStyle3D == o.TransformStyle3D
           && TransformStyleForcedToFlat == o.TransformStyleForcedToFlat
           && BackfaceVisibility == o.BackfaceVisibility && ScrollBehavior == o.ScrollBehavior
           && TextDecorationStyle == o.TextDecorationStyle && TextGroupAlign == o.TextGroupAlign
           && EffectiveBlendMode == o.EffectiveBlendMode && Isolation == o.Isolation && Overlay == o.Overlay
           && InputSecurity == o.InputSecurity && ContentVisibility == o.ContentVisibility
           && BreakAfter == o.BreakAfter && BreakBefore == o.BreakBefore && BreakInside == o.BreakInside
           && ContainerType == o.ContainerType && TextBoxTrim == o.TextBoxTrim
           && OverflowAnchor == o.OverflowAnchor && PositionTryOrder == o.PositionTryOrder
           && PositionVisibility == o.PositionVisibility && FieldSizing == o.FieldSizing
           && NativeAppearanceDisabled == o.NativeAppearanceDisabled && ScrollbarWidth == o.ScrollbarWidth
           && UsesAnchorFunctions == o.UsesAnchorFunctions
           && AnchorFunctionScrollCompensatedAxes == o.AnchorFunctionScrollCompensatedAxes
           && IsPopoverInvoker == o.IsPopoverInvoker && UseSVGZoomRulesForLength == o.UseSVGZoomRulesForLength
           && MarginTrim == o.MarginTrim && Contain == o.Contain && OverflowContinue == o.OverflowContinue
           && ScrollSnapStop == o.ScrollSnapStop;
  }

  css::computed::Contain StyleRareNonInheritedData::UsedContain() const noexcept
  {
    auto result = css::computed::Contain::FromRaw(Contain);

    switch (static_cast<css::computed::ContainerType>(ContainerType))
    {
      case css::computed::ContainerType::Normal: break;
      case css::computed::ContainerType::Size:
        result.Add({css::computed::ContainValue::Style, css::computed::ContainValue::Size});
        break;
      case css::computed::ContainerType::InlineSize:
        result.Add({css::computed::ContainValue::Style, css::computed::ContainValue::InlineSize});
        break;
    };

    return result;
  }
}
