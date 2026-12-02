/*
 * Copyright (C) 2006 Apple Inc. All rights reserved.
 * Copyright (C) 2012 Rik Cabanier (cabanier@adobe.com)
 * Copyright (C) 2014 Adobe Systems Incorporated. All rights reserved.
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

#include "Krystal.Paint/PaintTextStream.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Colour/ColourTextStream.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Paint/DropShadow.hpp"
#include "Krystal.Paint/Gradient.hpp"
#include "Krystal.Paint/LayerFilter.hpp"

namespace krys
{
  TextStream &operator<<(TextStream &ts, BlendMode blendMode) noexcept
  {
    return ts << BlendModeName(blendMode);
  }

  TextStream &operator<<(TextStream &ts, GradientSpreadMethod spreadMethod) noexcept
  {
    switch (spreadMethod)
    {
      case GradientSpreadMethod::Pad:     ts << "pad"; break;
      case GradientSpreadMethod::Reflect: ts << "reflect"; break;
      case GradientSpreadMethod::Repeat:  ts << "repeat"; break;
    }
    return ts;
  }

  TextStream &operator<<(TextStream &ts, CompositeOperator op) noexcept
  {
    switch (op)
    {
      case CompositeOperator::Clear:           ts << "clear"; break;
      case CompositeOperator::Copy:            ts << "copy"; break;
      case CompositeOperator::SourceOver:      ts << "source-over"; break;
      case CompositeOperator::SourceIn:        ts << "source-in"; break;
      case CompositeOperator::SourceOut:       ts << "source-out"; break;
      case CompositeOperator::SourceAtop:      ts << "source-atop"; break;
      case CompositeOperator::DestinationOver: ts << "destination-over"; break;
      case CompositeOperator::DestinationIn:   ts << "destination-in"; break;
      case CompositeOperator::DestinationOut:  ts << "destination-out"; break;
      case CompositeOperator::DestinationAtop: ts << "destination-atop"; break;
      case CompositeOperator::Xor:             ts << "xor"; break;
      case CompositeOperator::PlusDarker:      ts << "darker"; break;
      case CompositeOperator::PlusLighter:     ts << "lighter"; break;
      case CompositeOperator::Difference:      ts << "difference"; break;
    }
    return ts;
  }

  TextStream &operator<<(TextStream &ts, CompositeMode compositeMode) noexcept
  {
    ts.DumpProperty(u8"composite-operation", compositeMode.Operation);
    ts.DumpProperty(u8"blend-mode", compositeMode.BlendMode);
    return ts;
  }

  TextStream &operator<<(TextStream &ts, WindRule rule) noexcept
  {
    switch (rule)
    {
      case WindRule::NonZero: ts << "NON-ZERO"; break;
      case WindRule::EvenOdd: ts << "EVEN-ODD"; break;
    }
    return ts;
  }

  TextStream &operator<<(TextStream &ts, LineCap capStyle) noexcept
  {
    switch (capStyle)
    {
      case LineCap::Butt:   ts << "BUTT"; break;
      case LineCap::Round:  ts << "ROUND"; break;
      case LineCap::Square: ts << "SQUARE"; break;
    }
    return ts;
  }

  TextStream &operator<<(TextStream &ts, LineJoin joinStyle) noexcept
  {
    switch (joinStyle)
    {
      case LineJoin::Miter: ts << "MITER"; break;
      case LineJoin::Round: ts << "ROUND"; break;
      case LineJoin::Bevel: ts << "BEVEL"; break;
    }
    return ts;
  }

  TextStream &operator<<(TextStream &ts, FilterColourSpace colourSpace) noexcept
  {
    switch (colourSpace)
    {
      case FilterColourSpace::SRGB:       ts << "srgb"; break;
      case FilterColourSpace::LinearSRGB: ts << "linear-srgb"; break;
    }
    return ts;
  }

  TextStream &operator<<(TextStream &ts, FilterEdgeMode edgeMode) noexcept
  {
    switch (edgeMode)
    {
      case FilterEdgeMode::None:      ts << "none"; break;
      case FilterEdgeMode::Duplicate: ts << "duplicate"; break;
      case FilterEdgeMode::Wrap:      ts << "wrap"; break;
    }
    return ts;
  }

  TextStream &operator<<(TextStream &ts, const GradientStop &stop) noexcept
  {
    return ts << Colour {stop.Colour} << " at " << stop.Offset;
  }

  TextStream &operator<<(TextStream &ts, const Gradient &gradient) noexcept
  {
    SwitchOn(
      gradient.Shape,
      [&](const LinearGradient &linear)
      {
        ts.DumpProperty(u8"p0", linear.Point0);
        ts.DumpProperty(u8"p1", linear.Point1);
      },
      [&](const RadialGradient &radial)
      {
        ts.DumpProperty(u8"p0", radial.Point0);
        ts.DumpProperty(u8"p1", radial.Point1);
        ts.DumpProperty(u8"start-radius", radial.StartRadius);
        ts.DumpProperty(u8"end-radius", radial.EndRadius);
        ts.DumpProperty(u8"aspect-ratio", radial.AspectRatio);
      },
      [&](const ConicGradient &conic)
      {
        ts.DumpProperty(u8"p0", conic.Point0);
        ts.DumpProperty(u8"angle-radians", conic.AngleRadians);
      });
    ts.DumpProperty(u8"interpolation", gradient.Interpolation);
    ts.DumpProperty(u8"spread", gradient.Spread);
    ts.DumpProperty(u8"stops", Span<const GradientStop> {gradient.Stops});
    return ts;
  }

  TextStream &operator<<(TextStream &ts, const DropShadow &shadow) noexcept
  {
    ts.DumpProperty(u8"offset", shadow.Offset);
    ts.DumpProperty(u8"blur-radius", shadow.BlurRadius);
    ts.DumpProperty(u8"colour", Colour {shadow.Colour});
    return ts;
  }

  TextStream &operator<<(TextStream &ts, const LayerFilter &filter) noexcept
  {
    switch (filter.Type)
    {
      case LayerFilter::Kind::ColourMatrix:
        ts.DumpProperty(u8"type", u8"colour-matrix");
        ts.DumpProperty(u8"values", Span<const float> {filter.Matrix});
        ts.DumpProperty(u8"on-premultiplied", filter.MatrixOnPremultiplied);
        ts.DumpProperty(u8"colour-space", filter.MatrixColourSpace);
        break;
      case LayerFilter::Kind::Blur:
        ts.DumpProperty(u8"type", u8"blur");
        ts.DumpProperty(u8"blur-radius", filter.BlurRadius);
        ts.DumpProperty(u8"edge-mode", filter.BlurEdgeMode);
        break;
      case LayerFilter::Kind::DropShadow:
        ts.DumpProperty(u8"type", u8"drop-shadow");
        ts << filter.Shadow;
        break;
    }
    return ts;
  }

  TextStream &operator<<(TextStream &ts, InterpolationQuality interpolationQuality) noexcept
  {
    switch (interpolationQuality)
    {
      case InterpolationQuality::Default:          ts << "default"; break;
      case InterpolationQuality::DoNotInterpolate: ts << "do-not-interpolate"; break;
      case InterpolationQuality::Low:              ts << "low"; break;
      case InterpolationQuality::Medium:           ts << "medium"; break;
      case InterpolationQuality::High:             ts << "high"; break;
    }
    return ts;
  }
}
