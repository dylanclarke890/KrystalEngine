/*
 * Copyright (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2004-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2011 Adobe Systems Incorporated. All rights reserved.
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

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/Animation/Timelines/ScrollAxis.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleBase+ConstructionInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/StyleInheritedData.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/Storage/SVGRenderStyle.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Resolution/StyleResolver.hpp"
#include "Krystal.Web/Css/Text/Computed/TextTransform.hpp"
#include "Krystal.Web/Css/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Css/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Rendering/MotionPath.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleSelfAlignmentData.hpp"
#include "Krystal.Web/Rendering/TransformOperationData.hpp"
#include <algorithm>

namespace krys::web::css
{
  void ComputedStyle::InheritFrom(const ComputedStyle &inheritParent) noexcept
  {
    _rareInheritedData = inheritParent._rareInheritedData;
    _inheritedData = inheritParent._inheritedData;
    _inheritedFlags = inheritParent._inheritedFlags;

    if (_svgStyle != inheritParent._svgStyle)
    {
      _svgStyle.Access().InheritFrom(*inheritParent._svgStyle);
    }
  }

  void ComputedStyle::InheritIgnoringCustomPropertiesFrom(const ComputedStyle &inheritParent) noexcept
  {
    auto oldCustomProperties = _rareInheritedData->CustomProperties;
    InheritFrom(inheritParent);
    if (oldCustomProperties != _rareInheritedData->CustomProperties)
    {
      _rareInheritedData.Access().CustomProperties = oldCustomProperties;
    }
  }

  void ComputedStyle::InheritUnicodeBidiFrom(const ComputedStyle &inheritParent) noexcept
  {
    _nonInheritedFlags.UnicodeBidi = inheritParent._nonInheritedFlags.UnicodeBidi;
  }

  void ComputedStyle::FastPathInheritFrom(const ComputedStyle &inheritParent) noexcept
  {
    krys_debug_assert(!DisallowsFastPathInheritance());

    // FIXME: Use this mechanism for other properties too, like variables.
    _inheritedFlags.Visibility = inheritParent._inheritedFlags.Visibility;
    _inheritedFlags.HasExplicitlySetColor = inheritParent._inheritedFlags.HasExplicitlySetColor;

    if (_inheritedData.get() != inheritParent._inheritedData.get())
    {
      if (_inheritedData->NonFastPathInheritedEqual(*inheritParent._inheritedData))
      {
        _inheritedData = inheritParent._inheritedData;
        return;
      }
      _inheritedData.Access().FastPathInheritFrom(*inheritParent._inheritedData);
    }
  }

  void ComputedStyle::CopyNonInheritedFrom(const ComputedStyle &other) noexcept
  {
    _nonInheritedData = other._nonInheritedData;
    _nonInheritedFlags.CopyNonInheritedFrom(other._nonInheritedFlags);

    if (_svgStyle != other._svgStyle)
    {
      _svgStyle.Access().CopyNonInheritedFrom(*other._svgStyle);
    }

    krys_debug_assert(Zoom() == InitialZoom());
  }

  void ComputedStyle::CopyContentFrom(const ComputedStyle &other) noexcept
  {
    if (!other._nonInheritedData->MiscData->Content.IsData())
    {
      return;
    }
    _nonInheritedData.Access().MiscData.Access().Content = other._nonInheritedData->MiscData->Content;
  }

  void ComputedStyle::CopyPseudoElementBitsFrom(const ComputedStyle &other) noexcept
  {
    _nonInheritedFlags.PseudoBits = other._nonInheritedFlags.PseudoBits;
  }

  bool ComputedStyle::operator==(const ComputedStyle &other) const noexcept
  {
    // compare everything except the pseudoStyle pointer
    return _inheritedFlags == other._inheritedFlags && _nonInheritedFlags == other._nonInheritedFlags
           && _nonInheritedData == other._nonInheritedData && _rareInheritedData == other._rareInheritedData
           && _inheritedData == other._inheritedData && _svgStyle == other._svgStyle;
  }

  bool ComputedStyle::InheritedEqual(const ComputedStyle &other) const noexcept
  {
    return _inheritedFlags == other._inheritedFlags && _inheritedData == other._inheritedData
           && (_svgStyle.get() == other._svgStyle.get() || _svgStyle->InheritedEqual(other._svgStyle))
           && _rareInheritedData == other._rareInheritedData;
  }

  bool ComputedStyle::NonInheritedEqual(const ComputedStyle &other) const noexcept
  {
    return _nonInheritedFlags == other._nonInheritedFlags && _nonInheritedData == other._nonInheritedData
           && (_svgStyle.get() == other._svgStyle.get() || _svgStyle->NonInheritedEqual(other._svgStyle));
  }

  bool ComputedStyle::FastPathInheritedEqual(const ComputedStyle &other) const noexcept
  {
    if (_inheritedFlags.Visibility != other._inheritedFlags.Visibility)
    {
      return false;
    }
    if (_inheritedFlags.HasExplicitlySetColor != other._inheritedFlags.HasExplicitlySetColor)
    {
      return false;
    }
    if (_inheritedData.get() == other._inheritedData.get())
    {
      return true;
    }
    return _inheritedData->FastPathInheritedEqual(*other._inheritedData);
  }

  bool ComputedStyle::NonFastPathInheritedEqual(const ComputedStyle &other) const noexcept
  {
    auto withoutFastPathFlags = [](auto flags)
    {
      flags.Visibility = {};
      flags.HasExplicitlySetColor = {};
      return flags;
    };
    if (withoutFastPathFlags(_inheritedFlags) != withoutFastPathFlags(other._inheritedFlags))
    {
      return false;
    }
    if (_inheritedData.get() != other._inheritedData.get()
        && !_inheritedData->NonFastPathInheritedEqual(*other._inheritedData))
    {
      return false;
    }
    if (_rareInheritedData != other._rareInheritedData)
    {
      return false;
    }
    if (_svgStyle.get() != other._svgStyle.get() && !_svgStyle->InheritedEqual(other._svgStyle))
    {
      return false;
    }
    return true;
  }

  bool
    ComputedStyle::DescendantAffectingNonInheritedPropertiesEqual(const ComputedStyle &other) const noexcept
  {
    if (_nonInheritedData.get() == other._nonInheritedData.get()
        || _nonInheritedData->MiscData.get() == other._nonInheritedData->MiscData.get())
    {
      return true;
    }

    if (_nonInheritedData->MiscData->AlignItems != other._nonInheritedData->MiscData->AlignItems)
    {
      return false;
    }

    if (_nonInheritedData->MiscData->JustifyItems != other._nonInheritedData->MiscData->JustifyItems)
    {
      return false;
    }

    if (_nonInheritedData->MiscData->UsedAppearance != other._nonInheritedData->MiscData->UsedAppearance)
    {
      return false;
    }

    return true;
  }

  bool ComputedStyle::BorderAndBackgroundEqual(const ComputedStyle &other) const noexcept
  {
    return BorderEqual(other) && BackgroundLayers() == other.BackgroundLayers()
           && BackgroundColor() == other.BackgroundColor();
  }

  float ComputedStyle::ComputedLineHeight() const noexcept
  {
    return ComputeLineHeight(LineHeight());
  }

  float ComputedStyle::ComputeLineHeight(const computed::LineHeight &lineHeight) const noexcept
  {
    return krys::SwitchOn(
      lineHeight, [&](const keywords::Normal &) -> float { return MetricsOfPrimaryFont().LineSpacing; },
      [&](const computed::LineHeight::Fixed &fixed) -> float
      { return Evaluate<LayoutUnit>(fixed, UsedZoomForLength()).ToFloat(); },
      [&](const computed::LineHeight::Percentage &percentage) -> float
      { return Evaluate<LayoutUnit>(percentage, LayoutUnit {ComputedFontSize()}).ToFloat(); },
      [&](const computed::LineHeight::Calc &calc) -> float
      { return Evaluate<LayoutUnit>(calc, LayoutUnit {ComputedFontSize()}, UsedZoomForLength()).ToFloat(); });
  }

  void ComputedStyle::SetPageScaleTransform(float scale) noexcept
  {
    if (scale == 1)
    {
      return;
    }

    SetTransform(computed::Transform {computed::TransformFunction {computed::ScaleFunction {scale, scale, 1},
                                                                   computed::TransformFunctionType::Scale}});
    SetTransformOriginX(0_css_px);
    SetTransformOriginY(0_css_px);
  }

  bool ComputedStyle::ScrollSnapDataEquivalent(const ComputedStyle &other) const noexcept
  {
    if (_nonInheritedData.get() == other._nonInheritedData.get()
        || _nonInheritedData->RareData.get() == other._nonInheritedData->RareData.get())
    {
      return true;
    }

    return _nonInheritedData->RareData->ScrollMargin == other._nonInheritedData->RareData->ScrollMargin
           && _nonInheritedData->RareData->ScrollSnapAlign
                == other._nonInheritedData->RareData->ScrollSnapAlign
           && _nonInheritedData->RareData->ScrollSnapStop == other._nonInheritedData->RareData->ScrollSnapStop
           && _nonInheritedData->RareData->ScrollSnapAlign
                == other._nonInheritedData->RareData->ScrollSnapAlign;
  }

  // MARK: - Style adjustment utilities

  void ComputedStyle::AdjustAnimations() noexcept
  {
    if (Animations().IsInitial())
    {
      return;
    }

    EnsureAnimations().PrepareForUse();
  }

  void ComputedStyle::AdjustTransitions() noexcept
  {
    if (Transitions().IsInitial())
    {
      return;
    }

    EnsureTransitions().PrepareForUse();
  }

  void ComputedStyle::AdjustBackgroundLayers() noexcept
  {
    if (BackgroundLayers().IsInitial())
    {
      return;
    }

    EnsureBackgroundLayers().PrepareForUse();
  }

  void ComputedStyle::AdjustMaskLayers() noexcept
  {
    if (MaskLayers().IsInitial())
    {
      return;
    }

    EnsureMaskLayers().PrepareForUse();
  }

  void ComputedStyle::AdjustScrollTimelines() noexcept
  {
    auto &names = ScrollTimelineNames();
    if (names.IsNone() && GetScrollTimelines().empty())
    {
      return;
    }

    auto &axes = ScrollTimelineAxes();
    auto numberOfAxes = axes.size();
    krys_debug_assert(numberOfAxes > 0);

    auto timelines = CommaSeparated<FixedList<Ref<ScrollTimeline>>>(
      std::from_range,
      std::views::iota(0uz, names.size())
        | std::views::transform(
          [&](auto i) { return ScrollTimeline::Create(names[i].Value.Value, axes[i % numberOfAxes]); }));
    _nonInheritedData.Access().RareData.Access().ScrollTimelines =
      computed::ScrollTimelines {krys::move(*timelines)};
  }

  void ComputedStyle::AdjustViewTimelines() noexcept
  {
    auto &names = ViewTimelineNames();
    if (names.IsNone() && GetViewTimelines().empty())
    {
      return;
    }

    auto &axes = ViewTimelineAxes();
    auto numberOfAxes = axes.size();
    krys_debug_assert(numberOfAxes > 0);

    auto &insets = ViewTimelineInsets();
    auto numberOfInsets = insets.size();
    krys_debug_assert(numberOfInsets > 0);

    auto timelines = CommaSeparated<FixedList<Ref<ViewTimeline>>>(
      std::from_range, std::views::iota(0uz, names.size())
                         | std::views::transform(
                           [&](auto i)
                           {
                             return ViewTimeline::Create(names[i].Value.Value, axes[i % numberOfAxes],
                                                         insets[i % numberOfInsets]);
                           }));
    _nonInheritedData.Access().RareData.Access().ViewTimelines =
      computed::ViewTimelines {krys::move(*timelines)};
  }
}
