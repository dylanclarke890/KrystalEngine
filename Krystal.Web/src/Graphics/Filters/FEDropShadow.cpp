/*
 * Copyright (C) Research In Motion Limited 2011. All rights reserved.
 * Copyright (C) 2021-2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Graphics/Filters/FEDropShadow.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Web/Graphics/Filters/FEGaussianBlur.hpp"
#include "Krystal.Web/Graphics/Filters/Filter.hpp"
#include "Krystal.Web/Graphics/Filters/FilterGraphBuilder.hpp"
#include <algorithm>

namespace krys::web
{
  Ref<FEDropShadow> FEDropShadow::Create(float stdX, float stdY, float dx, float dy,
                                         const Colour &shadowColor, float shadowOpacity) noexcept
  {
    return AdoptRef(*new FEDropShadow(stdX, stdY, dx, dy, shadowColor, shadowOpacity));
  }

  FEDropShadow::FEDropShadow(float stdX, float stdY, float dx, float dy, Colour shadowColor,
                             float shadowOpacity) noexcept
      : FilterEffect(FilterEffect::Type::FEDropShadow), _stdX(stdX), _stdY(stdY), _dx(dx), _dy(dy),
        _shadowColor(krys::move(shadowColor)), _shadowOpacity(shadowOpacity)
  {
  }

  bool FEDropShadow::operator==(const FEDropShadow &other) const noexcept
  {
    return FilterEffect::operator==(other) && _stdX == other._stdX && _stdY == other._stdY && _dx == other._dx
           && _dy == other._dy && _shadowColor == other._shadowColor
           && _shadowOpacity == other._shadowOpacity;
  }

  bool FEDropShadow::SetStdDeviationX(float stdX) noexcept
  {
    if (_stdX == stdX)
    {
      return false;
    }
    _stdX = stdX;
    return true;
  }

  bool FEDropShadow::SetStdDeviationY(float stdY) noexcept
  {
    if (_stdY == stdY)
    {
      return false;
    }
    _stdY = stdY;
    return true;
  }

  bool FEDropShadow::SetDx(float dx) noexcept
  {
    if (_dx == dx)
    {
      return false;
    }
    _dx = dx;
    return true;
  }

  bool FEDropShadow::SetDy(float dy) noexcept
  {
    if (_dy == dy)
    {
      return false;
    }
    _dy = dy;
    return true;
  }

  bool FEDropShadow::SetShadowColor(const Colour &shadowColor) noexcept
  {
    if (_shadowColor == shadowColor)
    {
      return false;
    }
    _shadowColor = shadowColor;
    return true;
  }

  bool FEDropShadow::SetShadowOpacity(float shadowOpacity) noexcept
  {
    if (_shadowOpacity == shadowOpacity)
    {
      return false;
    }
    _shadowOpacity = shadowOpacity;
    return true;
  }

  RectF FEDropShadow::CalculateImageRect(const Filter &filter, Span<const RectF> inputImageRects,
                                         const RectF &primitiveSubregion) const noexcept
  {
    auto imageRect = inputImageRects[0];
    auto imageRectWithOffset(imageRect);
    imageRectWithOffset.Move(filter.ResolvedSize({_dx, _dy}));
    imageRect.Unite(imageRectWithOffset);

    auto kernelSize = FEGaussianBlur::CalculateUnscaledKernelSize(filter.ResolvedSize({_stdX, _stdY}));

    // We take the half kernel size and multiply it with three, because we run box blur three times.
    imageRect.InflateX(3 * static_cast<float>(kernelSize.Width()) * 0.5f);
    imageRect.InflateY(3 * static_cast<float>(kernelSize.Height()) * 0.5f);

    return filter.ClipToMaxEffectRect(imageRect, primitiveSubregion);
  }

  IntOutsets FEDropShadow::CalculateOutsets(const SizeF &offset, const SizeF &stdDeviation) noexcept
  {
    SizeI outsetSize = FEGaussianBlur::CalculateOutsetSize(stdDeviation);

    int top = std::max<int>(0, static_cast<int>(outsetSize.Height() - offset.Height()));
    int right = std::max<int>(0, static_cast<int>(outsetSize.Width() + offset.Width()));
    int bottom = std::max<int>(0, static_cast<int>(outsetSize.Height() + offset.Height()));
    int left = std::max<int>(0, static_cast<int>(outsetSize.Width() - offset.Width()));

    return {top, right, bottom, left};
  }

  EnumSet<FilterRenderingMode> FEDropShadow::SupportedFilterRenderingModes(
    EnumSet<FilterRenderingMode> preferredFilterRenderingModes) const noexcept
  {
    // Both draw any shadow.
    return EnumSet<FilterRenderingMode> {FilterRenderingMode::Accelerated,
                                         FilterRenderingMode::GraphicsContext}
           & preferredFilterRenderingModes;
  }

  Maybe<LayerFilter> FEDropShadow::CreateLayerFilter(GraphicsContext &, const Filter &filter) const noexcept
  {
    // The blur radius, twice the standard deviations, as shadows have it.
    auto offset = filter.ResolvedSize({_dx, _dy});
    auto stdDeviation = filter.ResolvedSize({_stdX, _stdY});

    return LayerFilter::DropShadow(
      {.Offset = offset,
       .BlurRadius = stdDeviation * 2.f,
       .Colour = _shadowColor.ColourWithAlphaMultipliedBy(_shadowOpacity).ToColourTypeLossy<SRGBA<uint8>>()});
  }

  TextStream &FEDropShadow::ExternalRepresentation(TextStream &ts,
                                                   FilterRepresentation representation) const noexcept
  {
    ts << Indent << u8"[feDropShadow";
    FilterEffect::ExternalRepresentation(ts, representation);

    ts << u8" stdDeviation=\"" << _stdX << u8", " << _stdY << u8'"';
    ts << u8" dx=\"" << _dx << u8"\" dy=\"" << _dy << u8'"';
    ts << u8" flood-color=\"" << SerialisationForRenderTreeAsText(_shadowColor) << u8'"';
    ts << u8" flood-opacity=\"" << _shadowOpacity << u8'"';

    ts << u8"]\n";
    return ts;
  }

  bool FEDropShadow::BuildFilterNode(FilterGraphBuilder &builder, const Filter &filter,
                                     Span<const Ref<FilterImage>>, Span<const FilterInput> reads,
                                     const FilterImage &result, FilterNode &node) const noexcept
  {
    // The input's alpha in the shadow's colour, blurred and moved, under the input.
    const auto colour = FilterGraphBuilder::ComponentsOf(ShadowColor(), result.ColorSpace());
    auto alpha = node;
    alpha.Type = FilterNode::Kind::ColourMatrix;
    alpha.Matrix = {0.f,
                    0.f,
                    0.f,
                    0.f,
                    colour[0],
                    0.f,
                    0.f,
                    0.f,
                    0.f,
                    colour[1],
                    0.f,
                    0.f,
                    0.f,
                    0.f,
                    colour[2],
                    0.f,
                    0.f,
                    0.f,
                    colour[3] * ShadowOpacity(),
                    0.f};
    const auto alphaIndex = builder.AddNode(krys::move(alpha));

    const auto stdDeviation =
      filter.ScaledByFilterScale(filter.ResolvedSize({StdDeviationX(), StdDeviationY()}));
    auto blur = FilterGraphBuilder::NodeFor(FilterNode::Kind::Blur, result);
    blur.Inputs = {FilterInput::Node(alphaIndex)};
    blur.StandardDeviation = {stdDeviation.Width(), stdDeviation.Height()};
    const auto blurIndex = builder.AddNode(krys::move(blur));

    const auto offset = filter.ScaledByFilterScale(filter.ResolvedSize({Dx(), Dy()}));
    auto moved = FilterGraphBuilder::NodeFor(FilterNode::Kind::Offset, result);
    moved.Inputs = {FilterInput::Node(blurIndex)};
    moved.Offset = {offset.Width(), offset.Height()};
    const auto movedIndex = builder.AddNode(krys::move(moved));

    node.Type = FilterNode::Kind::Composite;
    node.Inputs = {reads.empty() ? FilterInput {} : reads[0], FilterInput::Node(movedIndex)};
    return true;
  }
}
