/*
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 *           (C) 2000 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2024 Apple Inc. All rights reserved.
 * Copyright (C) 2006 Graham Dennis (graham.dennis@gmail.com)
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
 *
 */

#pragma once

#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/GapGutter.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/AnchorName.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/NameScope.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/PositionAnchor.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/PositionTryFallbacks.hpp"
#include "Krystal.Web/Css/Modules/AnchorPosition/Computed/PositionVisibility.hpp"
#include "Krystal.Web/Css/Modules/Box/Computed/MarginTrim.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/Contain/Computed/Contain.hpp"
#include "Krystal.Web/Css/Modules/Contain/Computed/ContainerName.hpp"
#include "Krystal.Web/Css/Modules/Grid/Computed/ItemTolerance.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/WebKitInitialLetter.hpp"
#include "Krystal.Web/Css/Modules/Masking/Computed/Clip.hpp"
#include "Krystal.Web/Css/Modules/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/Css/Modules/Masking/Computed/MaskBorder.hpp"
#include "Krystal.Web/Css/Modules/Motion/Computed/OffsetAnchor.hpp"
#include "Krystal.Web/Css/Modules/Motion/Computed/OffsetDistance.hpp"
#include "Krystal.Web/Css/Modules/Motion/Computed/OffsetPath.hpp"
#include "Krystal.Web/Css/Modules/Motion/Computed/OffsetPosition.hpp"
#include "Krystal.Web/Css/Modules/Motion/Computed/OffsetRotate.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/MaximumLines.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/ScrollbarGutter.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/ScrollBehavior.hpp"
#include "Krystal.Web/Css/Modules/PointerEvents/Computed/TouchAction.hpp"
#include "Krystal.Web/Css/Modules/Rhythm/Computed/BlockStepSize.hpp"
#include "Krystal.Web/Css/Modules/Scoping/ScopedName.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ProgressTimelineAxes.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ProgressTimelineName.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ScrollTimelines.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ViewTimelineInsets.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/ViewTimelines.hpp"
#include "Krystal.Web/Css/Modules/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollMargin.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollPadding.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollSnapAlign.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollSnapType.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Computed/ShapeImageThreshold.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Computed/ShapeMargin.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Computed/ShapeOutside.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Computed/ContainIntrinsicSize.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextDecorationThickness.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Computed/Perspective.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Computed/PerspectiveOrigin.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Computed/Rotate.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Computed/Scale.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Computed/Translate.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Viewport/Computed/Zoom.hpp"
#include "Krystal.Web/Css/Modules/WillChange/Computed/WillChange.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"
#include "Krystal.Web/Rendering/Style/CounterDirectives.hpp"
#include <memory>

namespace krys::web
{
  using namespace css::literals;

  class PathOperation;
  class StyleBackdropFilterData;
  class StyleCustomPropertyData;
  class StyleFlexibleBoxData;
  class StyleGridData;
  class StyleGridItemData;
  class StyleMaskBorderData;
  class StyleMultiColData;
  class StyleResolver;
  class StyleTransformData;

  namespace style
  {
    class CustomPropertyData;
  }

  // This struct is for rarely used non-inherited CSS3, CSS2 and non-standard properties.
  // By grouping them together, we save space, and only allocate this object when someone
  // actually uses one of these properties.
  class StyleRareNonInheritedData : public RefCounted<StyleRareNonInheritedData>
  {
  public:
    KRYS_NODISCARD static Ref<StyleRareNonInheritedData> Create() noexcept
    {
      return AdoptRef(*new StyleRareNonInheritedData);
    }

    KRYS_NODISCARD Ref<StyleRareNonInheritedData> Copy() const noexcept;

    ~StyleRareNonInheritedData() noexcept;

    bool operator==(const StyleRareNonInheritedData &) const noexcept;

    KRYS_NODISCARD css::computed::Contain UsedContain() const noexcept;

    css::computed::ContainIntrinsicSize ContainIntrinsicWidth;
    css::computed::ContainIntrinsicSize ContainIntrinsicHeight;

    css::computed::Zoom Zoom;

    css::computed::MaximumLines MaxLines;

    css::computed::TouchAction TouchAction;

    css::computed::WebkitInitialLetter InitialLetter;

    DataRef<StyleBackdropFilterData> BackdropFilter;
    DataRef<StyleGridData> Grid;
    DataRef<StyleGridItemData> GridItem;
    DataRef<StyleMaskBorderData> MaskBorder;

    css::computed::Clip Clip {css::keywords::Auto {}};

    css::computed::ScrollMarginBox ScrollMargin {0_css_px};
    css::computed::ScrollPaddingBox ScrollPadding {css::keywords::Auto {}};

    CounterDirectiveMap CounterDirectives;

    css::computed::WillChange WillChange;

    css::computed::ShapeOutside ShapeOutside;
    css::computed::ShapeMargin ShapeMargin;
    css::computed::ShapeImageThreshold ShapeImageThreshold;

    css::computed::Perspective Perspective;
    css::computed::PerspectiveOrigin PerspectiveOrigin;

    css::computed::ClipPath ClipPath;

    DataRef<style::CustomPropertyData> CustomProperties;
    HashSet<CSSOMStringAtom> CustomPaintWatchedProperties;

    css::computed::Rotate Rotate;
    css::computed::Scale Scale;
    css::computed::Translate Translate;

    css::computed::ContainerNames ContainerNames;

    css::computed::GapGutter ColumnGap;
    css::computed::GapGutter RowGap;

    css::computed::ItemTolerance ItemTolerance;

    css::computed::OffsetPath OffsetPath;
    css::computed::OffsetDistance OffsetDistance;
    css::computed::OffsetPosition OffsetPosition;
    css::computed::OffsetAnchor OffsetAnchor;
    css::computed::OffsetRotate OffsetRotate;

    css::computed::Color TextDecorationColor;
    css::computed::TextDecorationThickness TextDecorationThickness;

    css::computed::ScrollTimelines ScrollTimelines;
    css::computed::ProgressTimelineAxes ScrollTimelineAxes;
    css::computed::ProgressTimelineNames ScrollTimelineNames;

    css::computed::ViewTimelines ViewTimelines;
    css::computed::ViewTimelineInsets ViewTimelineInsets;
    css::computed::ProgressTimelineAxes ViewTimelineAxes;
    css::computed::ProgressTimelineNames ViewTimelineNames;

    style::NameScope TimelineScope;

    css::computed::ScrollbarGutter ScrollbarGutter;

    css::computed::ScrollSnapType ScrollSnapType;
    css::computed::ScrollSnapAlign ScrollSnapAlign;

    CSSOMStringAtom PseudoElementNameArgument;

    css::computed::AnchorNames AnchorNames;
    style::NameScope AnchorScope;
    css::computed::PositionAnchor PositionAnchor;
    css::computed::PositionArea PositionArea;
    css::computed::PositionTryFallbacks PositionTryFallbacks;
    Maybe<size_t> UsedPositionOptionIndex;

    css::computed::BlockStepSize BlockStepSize;
    unsigned BlockStepAlign : 2;
    unsigned BlockStepInsert : 2;
    unsigned BlockStepRound : 2;

    unsigned OverscrollBehaviorX : 2;
    unsigned OverscrollBehaviorY : 2;

    unsigned TransformStyle3D : 2;
    unsigned TransformStyleForcedToFlat
      : 1 {false}; // The used value for transform-style is forced to flat by a grouping property.
    unsigned BackfaceVisibility : 1;

    unsigned ScrollBehavior : 1;
    unsigned TextDecorationStyle : 3;
    unsigned TextGroupAlign : 3;
    unsigned ContentVisibility : 2;
    unsigned EffectiveBlendMode : 5;
    unsigned Isolation : 1;
    unsigned Overlay : 1;
    unsigned InputSecurity : 1;
    unsigned BreakBefore : 4;
    unsigned BreakAfter : 4;
    unsigned BreakInside : 3;
    unsigned ContainerType : 2;
    unsigned TextBoxTrim : 2;
    unsigned OverflowAnchor : 1;
    unsigned PositionTryOrder : 3;
    unsigned PositionVisibility : 3;
    unsigned FieldSizing : 1;
    unsigned NativeAppearanceDisabled : 1 {static_cast<unsigned>(false)};
    unsigned ScrollbarWidth : 2;
    unsigned UsesAnchorFunctions : 1 {false};
    unsigned AnchorFunctionScrollCompensatedAxes : 2 {0};
    unsigned UsesTreeCountingFunctions : 1;
    unsigned IsPopoverInvoker : 1 {false};
    unsigned UseSVGZoomRulesForLength : 1 {false};
    unsigned MarginTrim : 4;
    unsigned Contain : 5;
    unsigned OverflowContinue : 1;
    unsigned ScrollSnapStop : 1;

  private:
    StyleRareNonInheritedData() noexcept;

    StyleRareNonInheritedData(const StyleRareNonInheritedData &) noexcept;
  };
}
