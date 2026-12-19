/*
 * Copyright (C) 2004-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2016 Google Inc. All rights reserved.
 *           (C) 2005 Rob Buis <buis@kde.org>
 *           (C) 2006 Alexander Kellett <lypanov@kde.org>
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Rendering/SVG/SVGRenderTreeAsText.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Context/NullGraphicsContext.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorInlineBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorSVGTextBox.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGContainer.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGImage.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceClipper.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceFilter.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceLinearGradient.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceMarker.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceMasker.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourcePattern.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceRadialGradient.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceSolidColor.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGRoot.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGShape.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGGradientStop.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGInlineText.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGText.hpp"
#include "Krystal.Web/SVG/Elements/SVGCircleElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGEllipseElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGLinearGradientElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGLineElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPathElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPolyElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGRadialGradientElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGRectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGStopElement.hpp"
#include "Krystal.Web/SVG/Graphics/Filters/SVGFilterPrimitives.hpp"
#include "Krystal.Web/SVG/Internals/SVGPathUtilities.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/SVGMarkerTypes.hpp"
#include "Krystal.Web/SVG/SVGPointList.hpp"
#include "Krystal.Web/SVG/SVGURIReference.hpp"

namespace krys::web
{
  namespace
  {
    // Streams list separators, i.e. ", " in string "a, b, c, d", when it isn't known which item in the list
    // is the first one to be printed, but strings like ", b, c" should still be avoided.
    class TextStreamSeparator
    {
    private:
      char8_t _separator;
      bool _needToSeparate {false};

    public:
      explicit TextStreamSeparator(char8_t separator) noexcept : _separator(separator)
      {
      }

      friend TextStream &operator<<(TextStream &ts, TextStreamSeparator &separator) noexcept
      {
        if (separator._needToSeparate)
        {
          ts << separator._separator;
        }
        else
        {
          separator._needToSeparate = true;
        }
        return ts;
      }
    };

    TextStream &operator<<(TextStream &ts, const FixedList<float> &a) noexcept
    {
      ts << '{';
      bool isFirst = true;
      for (auto value : a)
      {
        if (isFirst)
        {
          isFirst = false;
        }
        else
        {
          ts << u8", ";
        }
        ts << value;
      }
      ts << '}';
      return ts;
    }

    TextStream &operator<<(TextStream &ts, const SVGUnitTypes::SVGUnitType &unitType) noexcept
    {
      ts << SVGPropertyTraits<SVGUnitTypes::SVGUnitType>::ToString(unitType);
      return ts;
    }

    TextStream &operator<<(TextStream &ts, const SVGMarkerUnitsType &markerUnit) noexcept
    {
      ts << SVGPropertyTraits<SVGMarkerUnitsType>::ToString(markerUnit);
      return ts;
    }

    // As SVG's `image-rendering` attribute writes it.
    TextStream &operator<<(TextStream &ts, css::computed::ImageRendering imageRendering) noexcept
    {
      switch (imageRendering)
      {
        case css::computed::ImageRendering::Auto:            return ts << u8"auto";
        case css::computed::ImageRendering::OptimizeSpeed:   return ts << u8"optimizeSpeed";
        case css::computed::ImageRendering::OptimizeQuality: return ts << u8"optimizeQuality";
        case css::computed::ImageRendering::CrispEdges:      return ts << u8"crispEdges";
        case css::computed::ImageRendering::Pixelated:       return ts << u8"pixelated";
      }
      return ts;
    }

    TextStream &operator<<(TextStream &ts, const SVGSpreadMethodType &type) noexcept
    {
      ts << text::ToASCIIUpper(SVGPropertyTraits<SVGSpreadMethodType>::ToString(type));
      return ts;
    }

    template <typename ValueType>
    void WriteNameValuePair(TextStream &ts, utf8_stringview name, const ValueType &value) noexcept
    {
      ts << u8" [" << name << '=' << value << ']';
    }

    template <typename ValueType>
    void WriteNameAndQuotedValue(TextStream &ts, utf8_stringview name, const ValueType &value) noexcept
    {
      ts << u8" [" << name << u8"=\"" << value << u8"\"]";
    }

    void WriteIfNotEmpty(TextStream &ts, utf8_stringview name, utf8_stringview value) noexcept
    {
      if (!value.empty())
      {
        WriteNameValuePair(ts, name, value);
      }
    }

    template <typename ValueType>
    void WriteIfNotDefault(TextStream &ts, utf8_stringview name, ValueType value,
                           ValueType defaultValue) noexcept
    {
      if (value != defaultValue)
      {
        WriteNameValuePair(ts, name, value);
      }
    }

    void WriteSVGPaintingResource(TextStream &ts, const LegacyRenderSVGResource &resource) noexcept
    {
      if (auto *solidColorResource = DynamicDowncast<LegacyRenderSVGResourceSolidColor>(resource))
      {
        ts << u8"[type=SOLID] [color=" << solidColorResource->GetColor() << ']';
        return;
      }

      auto resourceType = resource.ResourceType();
      if (resourceType == RenderSVGResourceType::PatternResourceType)
      {
        ts << u8"[type=PATTERN]";
      }
      else if (resourceType == RenderSVGResourceType::LinearGradientResourceType)
      {
        ts << u8"[type=LINEAR-GRADIENT]";
      }
      else if (resourceType == RenderSVGResourceType::RadialGradientResourceType)
      {
        ts << u8"[type=RADIAL-GRADIENT]";
      }

      // All other resources derive from LegacyRenderSVGResourceContainer.
      // FIXME: This should use a safe cast.
      const auto &container = static_cast<const LegacyRenderSVGResourceContainer &>(resource);
      ts << u8" [id=\"" << container.GetElement().Id() << u8"\"]";
    }

    void WriteSVGFillPaintingResource(TextStream &ts, const RenderElement &renderer,
                                      const LegacyRenderSVGResource &fillPaintingResource) noexcept
    {
      TextStreamSeparator s(' ');
      ts << u8" [fill={" << s;
      WriteSVGPaintingResource(ts, fillPaintingResource);

      const auto &style = renderer.Style();
      WriteIfNotDefault(ts, u8"opacity", style.FillOpacity().Value.Value, 1.0f);
      WriteIfNotDefault(ts, u8"fill rule", css::ConvertToPlatform(style.FillRule()), WindRule::NonZero);
      ts << u8"}]";
    }

    void WriteSVGStrokePaintingResource(TextStream &ts, const RenderElement &renderer,
                                        const LegacyRenderSVGResource &strokePaintingResource,
                                        const web::SVGGraphicsElement &shape) noexcept
    {
      TextStreamSeparator s(' ');
      ts << u8" [stroke={" << s;
      WriteSVGPaintingResource(ts, strokePaintingResource);

      const auto &style = renderer.Style();

      svg::LengthContext lengthContext(&shape);
      double dashOffset = lengthContext.ValueForLength(style.StrokeDashOffset(), style.UsedZoomForLength());
      double strokeWidth = lengthContext.ValueForLength(style.StrokeWidth(), style.UsedZoomForLength());
      auto dashArray = FixedList<float>(
        std::from_range, style.StrokeDashArray()
                           | std::views::transform(
                             [&](const auto &length) -> float
                             { return lengthContext.ValueForLength(length, style.UsedZoomForLength()); }));

      WriteIfNotDefault(ts, u8"opacity", style.StrokeOpacity().Value.Value, 1.0f);
      WriteIfNotDefault(ts, u8"stroke width", strokeWidth, 1.0);
      WriteIfNotDefault(ts, u8"miter limit", style.StrokeMiterLimit().Value.Value, 4.0f);
      WriteIfNotDefault(ts, u8"line cap", css::ConvertToPlatform(style.StrokeLinecap()), LineCap::Butt);
      WriteIfNotDefault(ts, u8"line join", css::ConvertToPlatform(style.StrokeLinejoin()), LineJoin::Miter);
      WriteIfNotDefault(ts, u8"dash offset", dashOffset, 0.0);
      if (!dashArray.empty())
      {
        WriteNameValuePair(ts, u8"dash array", dashArray);
      }

      if (auto *element = DynamicDowncast<SVGGeometryElement>(shape))
      {
        double pathLength = element->PathLength();
        WriteIfNotDefault(ts, u8"path length", pathLength, 0.0);
      }

      ts << u8"}]";
    }
  }

  void WriteSVGPaintingFeatures(TextStream &ts, const RenderElement &renderer,
                                EnumSet<RenderAsTextFlag>) noexcept
  {
    auto &style = renderer.Style();

    if (!renderer.LocalTransform().IsIdentity())
    {
      WriteNameValuePair(ts, u8"transform", renderer.LocalTransform());
    }
    WriteIfNotDefault(ts, u8"image rendering", style.ImageRendering(),
                      css::computed::InitialImageRendering());
    WriteIfNotDefault(ts, u8"opacity", style.Opacity().Value.Value, 1.0f);

    if (auto *shape = DynamicDowncast<LegacyRenderSVGShape>(renderer))
    {
      Colour fallbackColor;
      if (auto *strokePaintingResource = LegacyRenderSVGResource::StrokePaintingResource(
            const_cast<LegacyRenderSVGShape &>(*shape), shape->Style(), fallbackColor))
      {
        WriteSVGStrokePaintingResource(ts, renderer, *strokePaintingResource, shape->GraphicsElement());
      }

      if (auto *fillPaintingResource = LegacyRenderSVGResource::FillPaintingResource(
            const_cast<LegacyRenderSVGShape &>(*shape), shape->Style(), fallbackColor))
      {
        WriteSVGFillPaintingResource(ts, renderer, *fillPaintingResource);
      }

      WriteIfNotDefault(ts, u8"clip rule", css::ConvertToPlatform(style.ClipRule()), WindRule::NonZero);
    }

    auto writeMarker = [&](utf8_stringview name, const css::computed::SVGMarkerResource &value)
    {
      auto *element = renderer.GetElement();
      if (!element)
      {
        return;
      }

      auto fragment = SVGURIReference::FragmentIdentifierFromIRIString(value, element->NodeDocument());
      WriteIfNotEmpty(ts, name, fragment.View());
    };

    writeMarker(u8"start marker", style.MarkerStart());
    writeMarker(u8"middle marker", style.MarkerMid());
    writeMarker(u8"end marker", style.MarkerEnd());
  }

  namespace
  {
    TextStream &WritePositionAndStyle(TextStream &ts, const RenderElement &renderer,
                                      EnumSet<RenderAsTextFlag> behavior = {}) noexcept
    {
      if (behavior.contains(RenderAsTextFlag::ShowSVGGeometry))
      {
        if (auto *box = DynamicDowncast<RenderBox>(renderer))
        {
          ts << ' ' << EnclosingRectI(box->FrameRect());
        }
        ts << u8" clipped";
      }

      ts << ' ' << EnclosingRectI(renderer.AbsoluteClippedOverflowRectForRenderTreeAsText());

      WriteSVGPaintingFeatures(ts, renderer, behavior);
      return ts;
    }
  }

  void WriteSVGGraphicsElement(TextStream &ts, const web::SVGGraphicsElement &svgElement) noexcept
  {
    svg::LengthContext lengthContext(&svgElement);

    if (auto *element = DynamicDowncast<SVGRectElement>(svgElement))
    {
      WriteNameValuePair(ts, u8"x", element->X().Value(lengthContext));
      WriteNameValuePair(ts, u8"y", element->Y().Value(lengthContext));
      WriteNameValuePair(ts, u8"width", element->Width().Value(lengthContext));
      WriteNameValuePair(ts, u8"height", element->Height().Value(lengthContext));
    }
    else if (auto *line = DynamicDowncast<SVGLineElement>(svgElement))
    {
      WriteNameValuePair(ts, u8"x1", line->X1().Value(lengthContext));
      WriteNameValuePair(ts, u8"y1", line->Y1().Value(lengthContext));
      WriteNameValuePair(ts, u8"x2", line->X2().Value(lengthContext));
      WriteNameValuePair(ts, u8"y2", line->Y2().Value(lengthContext));
    }
    else if (auto *ellipse = DynamicDowncast<SVGEllipseElement>(svgElement))
    {
      WriteNameValuePair(ts, u8"cx", ellipse->Cx().Value(lengthContext));
      WriteNameValuePair(ts, u8"cy", ellipse->Cy().Value(lengthContext));
      WriteNameValuePair(ts, u8"rx", ellipse->Rx().Value(lengthContext));
      WriteNameValuePair(ts, u8"ry", ellipse->Ry().Value(lengthContext));
    }
    else if (auto *circle = DynamicDowncast<SVGCircleElement>(svgElement))
    {
      WriteNameValuePair(ts, u8"cx", circle->Cx().Value(lengthContext));
      WriteNameValuePair(ts, u8"cy", circle->Cy().Value(lengthContext));
      WriteNameValuePair(ts, u8"r", circle->R().Value(lengthContext));
    }
    else if (auto *poly = DynamicDowncast<SVGPolyElement>(svgElement))
    {
      WriteNameAndQuotedValue(ts, u8"points", poly->Points().ValueAsString());
    }
    else if (auto *path = DynamicDowncast<SVGPathElement>(svgElement))
    {
      DOMString pathString;
      // FIXME: We should switch to UnalteredParsing here - this will affect the path dumping output of dozens
      // of tests.
      (void)svg::BuildStringFromByteStream(path->PathByteStream(), pathString,
                                           svg::PathParsingMode::NormalisedParsing);
      WriteNameAndQuotedValue(ts, u8"data", pathString);
    }
    else
    {
      krys_debug_assert(false);
    }
  }

  namespace
  {
    TextStream &operator<<(TextStream &ts, const LegacyRenderSVGShape &shape) noexcept
    {
      WritePositionAndStyle(ts, shape);
      WriteSVGGraphicsElement(ts, shape.GraphicsElement());
      return ts;
    }

    enum class WriteIndentOrNot : bool
    {
      No,
      Yes,
    };

    void WriteStandardPrefix(TextStream &ts, const RenderObject &object, EnumSet<RenderAsTextFlag> behavior,
                             WriteIndentOrNot writeIndent = WriteIndentOrNot::Yes) noexcept
    {
      if (writeIndent == WriteIndentOrNot::Yes)
      {
        ts << Indent;
      }

      ts << object.RenderName();

      if (behavior.contains(RenderAsTextFlag::ShowAddresses))
      {
        ts << ' ' << static_cast<const void *>(&object);
      }

      if (object.GetNode())
      {
        ts << u8" {" << object.GetNode()->NodeName() << '}';
      }

      WriteDebugInfo(ts, object, behavior);
    }

    void WriteChildren(TextStream &ts, const RenderElement &parent,
                       EnumSet<RenderAsTextFlag> behavior) noexcept
    {
      TextStream::IndentScope indentScope(ts);

      for (const auto &child : ChildrenOfType<RenderObject>(parent))
      {
        Write(ts, child, behavior);
      }
    }
  }

  namespace
  {
    void WriteCommonGradientProperties(TextStream &ts, SVGSpreadMethodType spreadMethod,
                                       const AffineTransform &gradientTransform,
                                       SVGUnitTypes::SVGUnitType gradientUnits) noexcept
    {
      WriteNameValuePair(ts, u8"gradientUnits", gradientUnits);

      if (spreadMethod != SVGSpreadMethodPad)
      {
        ts << u8" [spreadMethod=" << spreadMethod << ']';
      }

      if (!gradientTransform.IsIdentity())
      {
        ts << u8" [gradientTransform=" << gradientTransform << ']';
      }
    }
  }

  void WriteSVGResourceContainer(TextStream &ts, const LegacyRenderSVGResourceContainer &resource,
                                 EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    WriteStandardPrefix(ts, resource, behavior);

    auto id = resource.GetElement().Id();
    WriteNameAndQuotedValue(ts, u8"id", id);

    if (auto *masker = DynamicDowncast<const LegacyRenderSVGResourceMasker>(resource))
    {
      WriteNameValuePair(ts, u8"maskUnits", masker->MaskUnits());
      WriteNameValuePair(ts, u8"maskContentUnits", masker->MaskContentUnits());
      ts << '\n';
    }
    else if (auto *filter = DynamicDowncast<const LegacyRenderSVGResourceFilter>(resource))
    {
      WriteNameValuePair(ts, u8"filterUnits", filter->FilterUnits());
      WriteNameValuePair(ts, u8"primitiveUnits", filter->PrimitiveUnits());
      ts << '\n';
      // The primitives, built for no target in particular.
      Ref<SVGFilterElement> filterElement = ShareRef(filter->FilterElement());
      NullGraphicsContext nullContext;
      if (auto graph = BuildFilterPrimitiveGraph(filterElement.get(), *filterElement, {}, nullContext))
      {
        TextStream::IndentScope indentScope(ts);
        WriteFilterPrimitiveGraph(ts, *graph);
      }
    }
    else if (auto *clipper = DynamicDowncast<const LegacyRenderSVGResourceClipper>(resource))
    {
      WriteNameValuePair(ts, u8"clipPathUnits", clipper->ClipPathUnits());
      ts << '\n';
    }
    else if (auto *marker = DynamicDowncast<const LegacyRenderSVGResourceMarker>(resource))
    {
      WriteNameValuePair(ts, u8"markerUnits", marker->MarkerUnits());
      ts << u8" [ref at " << marker->ReferencePoint() << ']';
      ts << u8" [angle=";
      if (auto angle = marker->Angle())
      {
        ts << *angle << u8"]\n";
      }
      else
      {
        ts << u8"auto" << u8"]\n";
      }
    }
    else if (auto *pattern = DynamicDowncast<const LegacyRenderSVGResourcePattern>(resource))
    {
      // Dump final results that are used for rendering. No use in asking SVGPatternElement for its
      // patternUnits(), as it may link to other patterns using xlink:href, we need to build the full
      // inheritance chain, aka. collectPatternProperties()
      svg::PatternAttributes attributes;
      pattern->CollectPatternAttributes(attributes);

      WriteNameValuePair(ts, u8"patternUnits", attributes.PatternUnits());
      WriteNameValuePair(ts, u8"patternContentUnits", attributes.PatternContentUnits());

      AffineTransform transform = attributes.PatternTransform();
      if (!transform.IsIdentity())
      {
        ts << u8" [patternTransform=" << transform << ']';
      }
      ts << '\n';
    }
    else if (auto *linearGradient = DynamicDowncast<const LegacyRenderSVGResourceLinearGradient>(resource))
    {
      // Dump final results that are used for rendering. No use in asking SVGGradientElement for its
      // gradientUnits(), as it may link to other gradients using xlink:href, we need to build the full
      // inheritance chain, aka. collectGradientProperties()
      svg::LinearGradientAttributes attributes;
      (void)linearGradient->LinearGradientElement().CollectGradientAttributes(attributes);
      WriteCommonGradientProperties(ts, attributes.SpreadMethod(), attributes.GradientTransform(),
                                    attributes.GradientUnits());

      ts << u8" [start=" << linearGradient->StartPoint(attributes) << u8"] [end="
         << linearGradient->EndPoint(attributes) << u8"]\n";
    }
    else if (auto *radialGradient = DynamicDowncast<const LegacyRenderSVGResourceRadialGradient>(resource))
    {
      // Dump final results that are used for rendering. No use in asking SVGGradientElement for its
      // gradientUnits(), as it may link to other gradients using xlink:href, we need to build the full
      // inheritance chain, aka. collectGradientProperties()
      svg::RadialGradientAttributes attributes;
      (void)radialGradient->RadialGradientElement().CollectGradientAttributes(attributes);
      WriteCommonGradientProperties(ts, attributes.SpreadMethod(), attributes.GradientTransform(),
                                    attributes.GradientUnits());

      PointF focalPoint = radialGradient->FocalPoint(attributes);
      PointF centerPoint = radialGradient->CenterPoint(attributes);
      float radius = radialGradient->Radius(attributes);
      float focalRadius = radialGradient->FocalRadius(attributes);

      ts << u8" [center=" << centerPoint << u8"] [focal=" << focalPoint << u8"] [radius=" << radius
         << u8"] [focalRadius=" << focalRadius << u8"]\n";
    }
    else
    {
      ts << '\n';
    }
    WriteChildren(ts, resource, behavior);
  }

  void WriteSVGGradientStop(TextStream &ts, const RenderSVGGradientStop &stop,
                            EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    WriteStandardPrefix(ts, stop, behavior);

    ts << u8" [offset=" << stop.GetElement().Offset() << u8"] [color="
       << stop.GetElement().StopColorIncludingOpacity() << u8"]\n";
  }

  void WriteSVGContainer(TextStream &ts, const LegacyRenderSVGContainer &container,
                         EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    // Currently RenderSVGResourceFilterPrimitive has no meaningful output.
    if (container.IsLegacyRenderSVGResourceFilterPrimitive())
    {
      return;
    }
    WriteStandardPrefix(ts, container, behavior);
    WritePositionAndStyle(ts, container, behavior);
    ts << '\n';
    WriteResources(ts, container, behavior);
    WriteChildren(ts, container, behavior);
  }

  namespace
  {
    void WriteRenderSVGTextBox(TextStream &ts, const RenderSVGText &text) noexcept
    {
      auto box = inline_iterator::FirstRootInlineBoxFor(text);
      if (!box)
      {
        return;
      }

      ts << ' '
         << EnclosingRectI(RectF(PointF(text.Location()), SizeF(box->LogicalWidth(), box->LogicalHeight())));

      // FIXME: Remove this hack, once the new text layout engine is completly landed. We want to preserve the
      // old layout test results for now.
      ts << u8" contains 1 chunk(s)";

      if (text.Parent()
          && (text.Parent()->Style().ColorResolvingCurrentColor(css::PropertyId::Color)
              != text.Style().ColorResolvingCurrentColor(css::PropertyId::Color)))
      {
        WriteNameValuePair(
          ts, u8"color",
          SerialisationForRenderTreeAsText(text.Style().ColorResolvingCurrentColor(css::PropertyId::Color)));
      }
    }

    void WriteSVGInlineTextBox(TextStream &ts, const inline_iterator::SVGTextBox &textBox) noexcept
    {
      auto &fragments = textBox.TextFragments();
      if (fragments.empty())
      {
        return;
      }

      auto &style = textBox.Renderer().Style();
      utf8_stringview text = textBox.Renderer().Text();

      TextStream::IndentScope indentScope(ts);

      auto fragmentsSize = static_cast<uint32>(fragments.size());
      for (uint32 i = 0; i < fragmentsSize; ++i)
      {
        auto &fragment = fragments[i];
        ts << Indent;

        uint32 startOffset = fragment.CharacterOffset;
        uint32 endOffset = fragment.CharacterOffset + fragment.Length;

        // FIXME: Remove this hack, once the new text layout engine is completly landed. We want to preserve
        // the old layout test results for now.
        ts << u8"chunk 1 ";
        auto anchor = style.TextAnchor();
        bool isVerticalText = textBox.Renderer().GetWritingMode().IsVertical();
        if (anchor == css::computed::TextAnchor::Middle)
        {
          ts << u8"(middle anchor";
          if (isVerticalText)
          {
            ts << u8", vertical";
          }
          ts << u8") ";
        }
        else if (anchor == css::computed::TextAnchor::End)
        {
          ts << u8"(end anchor";
          if (isVerticalText)
          {
            ts << u8", vertical";
          }
          ts << u8") ";
        }
        else if (isVerticalText)
        {
          ts << u8"(vertical) ";
        }
        startOffset -= textBox.Start();
        endOffset -= textBox.Start();
        // </hack>

        ts << u8"text run " << i + 1 << u8" at (" << fragment.X << ',' << fragment.Y << ')';
        ts << u8" startOffset " << startOffset << u8" endOffset " << endOffset;
        if (isVerticalText)
        {
          ts << u8" height " << fragment.Height;
        }
        else
        {
          ts << u8" width " << fragment.Width;
        }

        if (!textBox.IsLeftToRightDirection())
        {
          ts << u8" RTL";
        }

        ts << u8": " << QuoteAndEscapeNonPrintables(text.substr(fragment.CharacterOffset, fragment.Length))
           << '\n';
      }
    }

    void WriteSVGInlineTextBoxes(TextStream &ts, const RenderSVGInlineText &text) noexcept
    {
      for (auto &box : inline_iterator::SVGTextBoxesFor(text))
      {
        WriteSVGInlineTextBox(ts, box);
      }
    }
  }

  void WriteSVGText(TextStream &ts, const RenderSVGText &text, EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    WriteStandardPrefix(ts, text, behavior);
    WriteRenderSVGTextBox(ts, text);
    ts << '\n';
    WriteResources(ts, text, behavior);
    WriteChildren(ts, text, behavior);
  }

  void WriteSVGInlineText(TextStream &ts, const RenderSVGInlineText &text,
                          EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    WriteStandardPrefix(ts, text, behavior);
    ts << ' ' << EnclosingRectI(RectF(PointF(text.FirstRunLocation()), text.FloatLinesBoundingBox().Size()))
       << '\n';
    WriteResources(ts, text, behavior);
    WriteSVGInlineTextBoxes(ts, text);
  }

  void WriteSVGImage(TextStream &ts, const LegacyRenderSVGImage &image,
                     EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    WriteStandardPrefix(ts, image, behavior);
    WritePositionAndStyle(ts, image, behavior);
    ts << '\n';
    WriteResources(ts, image, behavior);
  }

  void Write(TextStream &ts, const LegacyRenderSVGShape &shape, EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    WriteStandardPrefix(ts, shape, behavior);
    ts << shape << '\n';
    WriteResources(ts, shape, behavior);
  }

  void Write(TextStream &ts, const LegacyRenderSVGRoot &root, EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    WriteStandardPrefix(ts, root, behavior);
    WritePositionAndStyle(ts, root, behavior);
    ts << '\n';
    WriteChildren(ts, root, behavior);
  }

  void WriteResources(TextStream &ts, const RenderObject &renderer,
                      EnumSet<RenderAsTextFlag> behavior) noexcept
  {
    const css::ComputedStyle &style = renderer.Style();

    // FIXME: We want to use SVGResourcesCache to determine which resources are present, instead of quering
    // the resource <-> id cache. For now leave the DRT output as is, but later on we should change this so
    // cycles are properly ignored in the DRT output.
    if (css::computed::HasPositionedMask(style))
    {
      if (auto maskImage = style.MaskLayers().UsedFirst().GetImage().TryStyleImage())
      {
        auto &document = renderer.GetDocument();
        auto resourceID = SVGURIReference::FragmentIdentifierFromIRIString(maskImage->Url(), document);
        if (auto *masker = GetRenderSVGResourceById<LegacyRenderSVGResourceMasker>(
              renderer.TreeScopeForSVGReferences(), resourceID))
        {
          ts << Indent << ' ';
          WriteNameAndQuotedValue(ts, u8"masker", resourceID.View());
          ts << ' ';
          WriteStandardPrefix(ts, *masker, behavior, WriteIndentOrNot::No);
          ts << ' ' << masker->ResourceBoundingBox(renderer, RepaintRectCalculation::Accurate) << '\n';
        }
      }
    }
    if (auto clipPath = style.ClipPath().TryReference())
    {
      auto id = clipPath->Fragment();
      if (auto *clipper = GetRenderSVGResourceById<LegacyRenderSVGResourceClipper>(
            renderer.TreeScopeForSVGReferences(), id))
      {
        ts << Indent << ' ';
        WriteNameAndQuotedValue(ts, u8"clipPath", id.View());
        ts << ' ';
        WriteStandardPrefix(ts, *clipper, behavior, WriteIndentOrNot::No);
        ts << ' ' << clipper->ResourceBoundingBox(renderer, RepaintRectCalculation::Accurate) << '\n';
      }
    }
    if (!style.Filter().IsNone())
    {
      const auto &filterValues = style.Filter();
      if (filterValues.size() == 1)
      {
        if (const auto *reference = filterValues.front().Reference())
        {
          auto id = reference->Fragment;
          if (auto *filter = GetRenderSVGResourceById<LegacyRenderSVGResourceFilter>(
                renderer.TreeScopeForSVGReferences(), id))
          {
            ts << Indent << ' ';
            WriteNameAndQuotedValue(ts, u8"filter", id.View());
            ts << ' ';
            WriteStandardPrefix(ts, *filter, behavior, WriteIndentOrNot::No);
            ts << ' ' << filter->ResourceBoundingBox(renderer, RepaintRectCalculation::Accurate) << '\n';
          }
        }
      }
    }
  }
}
