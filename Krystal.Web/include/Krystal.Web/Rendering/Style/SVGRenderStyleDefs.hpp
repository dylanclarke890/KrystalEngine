/*
    Copyright (C) 2004, 2005, 2007 Nikolas Zimmermann <zimmermann@kde.org>
                  2004, 2005 Rob Buis <buis@kde.org>
    Copyright (C) Research In Motion Limited 2010. All rights reserved.
    Copyright (C) 2014 Adobe Systems Incorporated. All rights reserved.
    Copyright (C) 2025 Samuel Weinig <sam@webkit.org>

    Based on khtml code by:
    Copyright (C) 2000-2003 Lars Knoll (knoll@kde.org)
              (C) 2000 Antti Koivisto (koivisto@kde.org)
              (C) 2000-2003 Dirk Mueller (mueller@kde.org)
              (C) 2002-2003 Apple Inc. All rights reserved.

    This library is free software; you can redistribute it and/or
    modify it under the terms of the GNU Library General Public
    License as published by the Free Software Foundation; either
    version 2 of the License, or (at your option) any later version.

    This library is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    Library General Public License for more details.

    You should have received a copy of the GNU Library General Public License
    along with this library; see the file COPYING.LIB.  If not, write to
    the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
    Boston, MA 02110-1301, USA.
*/

#pragma once

#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Opacity.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/Computed/SVGStrokeDasharray.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/Computed/SVGStrokeDashoffset.hpp"
#include "Krystal.Web/Css/Modules/Inline/Computed/SVGBaselineShift.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGCenterCoordinateComponent.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGCoordinateComponent.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGMarkerResource.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGPaint.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGPathData.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGRadius.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGRadiusComponent.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"

namespace krys::web
{
  // Inherited/Non-Inherited Style Datastructures
  class StyleFillData : public RefCounted<StyleFillData>
  {
  public:
    KRYS_NODISCARD static Ref<StyleFillData> Create() noexcept
    {
      return AdoptRef(*new StyleFillData);
    }

    KRYS_NODISCARD Ref<StyleFillData> Copy() const noexcept;

    bool operator==(const StyleFillData &) const noexcept;

    css::computed::Opacity FillOpacity;
    css::computed::SVGPaint Fill;

  private:
    StyleFillData() noexcept;

    StyleFillData(const StyleFillData &) noexcept;
  };

  class StyleStrokeData : public RefCounted<StyleStrokeData>
  {
  public:
    KRYS_NODISCARD static Ref<StyleStrokeData> Create() noexcept
    {
      return AdoptRef(*new StyleStrokeData);
    }

    KRYS_NODISCARD Ref<StyleStrokeData> Copy() const noexcept;

    bool operator==(const StyleStrokeData &) const noexcept;

    css::computed::Opacity StrokeOpacity;
    css::computed::SVGPaint Stroke;
    css::computed::SVGStrokeDashoffset StrokeDashOffset;
    css::computed::SVGStrokeDasharray StrokeDashArray;

  private:
    StyleStrokeData() noexcept;

    StyleStrokeData(const StyleStrokeData &) noexcept;
  };

  class StyleStopData : public RefCounted<StyleStopData>
  {
  public:
    KRYS_NODISCARD static Ref<StyleStopData> Create() noexcept
    {
      return AdoptRef(*new StyleStopData);
    }

    KRYS_NODISCARD Ref<StyleStopData> Copy() const noexcept;

    bool operator==(const StyleStopData &) const noexcept;

    css::computed::Opacity StopOpacity;
    css::computed::Color StopColor;

  private:
    StyleStopData() noexcept;

    StyleStopData(const StyleStopData &) noexcept;
  };

  // Note: the rule for this class is, *no inheritance* of these props
  class StyleMiscData : public RefCounted<StyleMiscData>
  {
  public:
    KRYS_NODISCARD static Ref<StyleMiscData> Create() noexcept
    {
      return AdoptRef(*new StyleMiscData);
    }

    KRYS_NODISCARD Ref<StyleMiscData> Copy() const noexcept;

    bool operator==(const StyleMiscData &) const noexcept;

    css::computed::Opacity FloodOpacity;
    css::computed::Color FloodColor;
    css::computed::Color LightingColor;

    css::computed::SVGBaselineShift BaselineShift;

  private:
    StyleMiscData() noexcept;

    StyleMiscData(const StyleMiscData &) noexcept;
  };

  // Inherited resources
  class StyleInheritedResourceData : public RefCounted<StyleInheritedResourceData>
  {
  public:
    KRYS_NODISCARD static Ref<StyleInheritedResourceData> Create() noexcept
    {
      return AdoptRef(*new StyleInheritedResourceData);
    }

    KRYS_NODISCARD Ref<StyleInheritedResourceData> Copy() const noexcept;

    bool operator==(const StyleInheritedResourceData &) const noexcept;

    css::computed::SVGMarkerResource MarkerStart;
    css::computed::SVGMarkerResource MarkerMid;
    css::computed::SVGMarkerResource MarkerEnd;

  private:
    StyleInheritedResourceData() noexcept;

    StyleInheritedResourceData(const StyleInheritedResourceData &) noexcept;
  };

  // Positioning and sizing properties.
  class StyleLayoutData : public RefCounted<StyleLayoutData>
  {
  public:
    KRYS_NODISCARD static Ref<StyleLayoutData> Create() noexcept
    {
      return AdoptRef(*new StyleLayoutData);
    }

    KRYS_NODISCARD Ref<StyleLayoutData> Copy() const noexcept;

    bool operator==(const StyleLayoutData &) const noexcept;

    css::computed::SVGCenterCoordinateComponent Cx;
    css::computed::SVGCenterCoordinateComponent Cy;
    css::computed::SVGRadius R;
    css::computed::SVGRadiusComponent Rx;
    css::computed::SVGRadiusComponent Ry;
    css::computed::SVGCoordinateComponent X;
    css::computed::SVGCoordinateComponent Y;
    css::computed::SVGPathData D;

  private:
    StyleLayoutData() noexcept;

    StyleLayoutData(const StyleLayoutData &) noexcept;
  };
}
