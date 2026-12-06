/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Shapes/Computed/PathFunction.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

#include "Krystal.Core/Containers/TinyLRUCache.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Css/Values/PathValue.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Svg/Internals/SVGPathUtilities.hpp"

namespace krys::web::style
{
  // MARK: - Path Caching
  struct SVGPathTransformedByteStream
  {
    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return RawStream.IsEmpty();
    }

    KRYS_NODISCARD web::Path GetPath() const noexcept
    {
      auto path = svg::BuildPathFromByteStream(RawStream);
      if (Zoom != 1)
      {
        path.Transform(AffineTransform().Scale(Zoom));
      }
      path.Translate(ToSizeF(Offset));
      return path;
    }

    KRYS_NODISCARD bool operator==(const SVGPathTransformedByteStream &) const noexcept = default;

    SVGPathByteStream RawStream;
    float Zoom;
    PointF Offset;
  };

  struct TransformedByteStreamPathPolicy : TinyLRUCachePolicy<SVGPathTransformedByteStream, web::Path>
  {
    KRYS_NODISCARD static bool IsKeyNull(const SVGPathTransformedByteStream &stream) noexcept
    {
      return stream.IsEmpty();
    }

    KRYS_NODISCARD static web::Path CreateValueForKey(const SVGPathTransformedByteStream &stream) noexcept
    {
      return stream.GetPath();
    }
  };

  KRYS_NODISCARD static const web::Path &CachedTransformedByteStreamPath(const SVGPathByteStream &stream,
                                                                         float zoom,
                                                                         const PointF &offset) noexcept
  {
    static NeverDestroyed<
      TinyLRUCache<SVGPathTransformedByteStream, web::Path, 4, TransformedByteStreamPathPolicy>>
      cache;
    return cache->Get(SVGPathTransformedByteStream {stream, zoom, offset});
  }

  // MARK: - Conversion
  KRYS_NODISCARD static SVGPathByteStream
    CopySVGPathByteStream(const SVGPathByteStream &source, css::computed::PathConversion conversion) noexcept
  {
    if (conversion == css::computed::PathConversion::ForceAbsolute)
    {
      // Only returns the resulting absolute path if the conversion succeeds.
      if (auto result = svg::ConvertSVGPathByteStreamToAbsoluteCoordinates(source))
      {
        return *result;
      }
    }
    return source;
  }

  css::specified::Path::PathData
    ToCSS<css::computed::Path::PathData>::operator()(const css::computed::Path::PathData &value,
                                                     const RenderStyle &,
                                                     css::computed::PathConversion conversion) noexcept
  {
    return {CopySVGPathByteStream(value.ByteStream, conversion)};
  }

  css::computed::Path::PathData
    ToStyle<css::specified::Path::PathData>::operator()(const css::specified::Path::PathData &value,
                                                        const BuilderState &) noexcept
  {
    return {CopySVGPathByteStream(value.ByteStream, css::computed::PathConversion::None)};
  }

  css::specified::Path
    ToCSS<css::computed::Path>::operator()(const css::computed::Path &value, const RenderStyle &style,
                                           css::computed::PathConversion conversion) noexcept
  {
    return {.FillRule = ConvertToCSS(value.FillRule, style),
            .Data = ConvertToCSS(value.Data, style, conversion)};
  }

  css::computed::Path ToStyle<css::specified::Path>::operator()(const css::specified::Path &value,
                                                                const BuilderState &state,
                                                                Maybe<float> zoom) noexcept
  {
    return {.FillRule = ConvertToStyle(value.FillRule, state),
            .Data = ConvertToStyle(value.Data, state),
            .Zoom = zoom.value_or(state.Style().UsedZoom())};
  }

  Ref<css::Value> CSSValueCreation<css::computed::PathFunction>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::PathFunction &value,
    css::computed::PathConversion conversion) noexcept
  {
    return css::PathValue::Create(ConvertToCSS(value, style, conversion));
  }

  // MARK: - Serialization
  void Serialiser<css::computed::Path>::operator()(StringBuilder &builder,
                                                   const css::SerialisationContext &context,
                                                   const RenderStyle &style, const css::computed::Path &value,
                                                   css::computed::PathConversion conversion) noexcept
  {
    css::Serialise(builder, context, ConvertToCSS(value, style, conversion));
  }

  // MARK: - Path
  web::Path PathComputation<css::computed::Path>::operator()(const css::computed::Path &value,
                                                             const RectF &boundingBox) noexcept
  {
    return CachedTransformedByteStreamPath(value.Data.ByteStream, value.Zoom, boundingBox.Location());
  }

  // MARK: - Wind Rule
  WindRule WindRuleComputation<css::computed::Path>::operator()(const css::computed::Path &value) noexcept
  {
    return (!value.FillRule || std::holds_alternative<css::keywords::Nonzero>(*value.FillRule))
             ? WindRule::NonZero
             : WindRule::EvenOdd;
  }

  // MARK: - Blending
  bool Blending<css::computed::Path>::CanBlend(const css::computed::Path &a,
                                               const css::computed::Path &b) noexcept
  {
    return ComputeWindRule(a) == ComputeWindRule(b)
           && svg::CanBlendSVGPathByteStreams(a.Data.ByteStream, b.Data.ByteStream);
  }

  css::computed::Path Blending<css::computed::Path>::Blend(const css::computed::Path &a,
                                                           const css::computed::Path &b,
                                                           const BlendingContext &context) noexcept
  {
    SVGPathByteStream resultingPathBytes;
    (void)svg::BuildAnimatedSVGPathByteStream(a.Data.ByteStream, b.Data.ByteStream, resultingPathBytes,
                                              static_cast<float>(context.Progress));

    return {.FillRule = a.FillRule, .Data = {krys::move(resultingPathBytes)}, .Zoom = a.Zoom};
  }
}
