/*
 * Copyright (C) 2004, 2005, 2006, 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005 Rob Buis <buis@kde.org>
 * Copyright (C) 2005 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2009 Dirk Schulze <krit@webkit.org>
 * Copyright (C) 2010 Igalia, S.L.
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
 * Copyright (C) 2015-2022 Apple, Inc. All rights reserved.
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

#include "Krystal.Web/Graphics/Filters/FEGaussianBlur.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/Graphics/Filters/Filter.hpp"
#include "Krystal.Web/Graphics/Filters/FilterGraphBuilder.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD float GaussianKernelFactor() noexcept
    {
      return 3 / 4.f * std::sqrt(2 * std::numbers::pi_v<float>);
    }

    KRYS_NODISCARD int ClampedToKernelSize(float value) noexcept
    {
      constexpr unsigned MaxKernelSize = 500;

      // Limit the kernel size to 500. A bigger radius won't make a big difference for the result image but
      // inflates the absolute paint rect too much. This is compatible with Firefox' behavior.
      unsigned size =
        std::max<unsigned>(2, static_cast<unsigned>(std::floor(value * GaussianKernelFactor() + 0.5f)));
      return ClampTo<int>(std::min(size, MaxKernelSize));
    }
  }

  Ref<FEGaussianBlur> FEGaussianBlur::Create(float x, float y, EdgeModeType edgeMode) noexcept
  {
    return AdoptRef(*new FEGaussianBlur(x, y, edgeMode));
  }

  FEGaussianBlur::FEGaussianBlur(float x, float y, EdgeModeType edgeMode) noexcept
      : FilterEffect(FilterEffect::Type::FEGaussianBlur), _stdX(x), _stdY(y), _edgeMode(edgeMode)
  {
  }

  bool FEGaussianBlur::operator==(const FEGaussianBlur &other) const noexcept
  {
    return FilterEffect::operator==(other) && _stdX == other._stdX && _stdY == other._stdY
           && _edgeMode == other._edgeMode;
  }

  bool FEGaussianBlur::SetStdDeviationX(float stdX) noexcept
  {
    if (_stdX == stdX)
    {
      return false;
    }
    _stdX = stdX;
    return true;
  }

  bool FEGaussianBlur::SetStdDeviationY(float stdY) noexcept
  {
    if (_stdY == stdY)
    {
      return false;
    }
    _stdY = stdY;
    return true;
  }

  bool FEGaussianBlur::SetEdgeMode(EdgeModeType edgeMode) noexcept
  {
    if (_edgeMode == edgeMode)
    {
      return false;
    }
    _edgeMode = edgeMode;
    return true;
  }

  SizeI FEGaussianBlur::CalculateUnscaledKernelSize(SizeF stdDeviation) noexcept
  {
    krys_debug_assert(stdDeviation.Width() >= 0 && stdDeviation.Height() >= 0);
    SizeI kernelSize;

    if (stdDeviation.Width())
    {
      kernelSize.SetWidth(ClampedToKernelSize(stdDeviation.Width()));
    }

    if (stdDeviation.Height())
    {
      kernelSize.SetHeight(ClampedToKernelSize(stdDeviation.Height()));
    }

    return kernelSize;
  }

  SizeI FEGaussianBlur::CalculateKernelSize(const Filter &filter, SizeF stdDeviation) noexcept
  {
    stdDeviation = filter.ResolvedSize(stdDeviation);
    return CalculateUnscaledKernelSize(filter.ScaledByFilterScale(stdDeviation));
  }

  SizeI FEGaussianBlur::CalculateOutsetSize(SizeF stdDeviation) noexcept
  {
    auto kernelSize = CalculateUnscaledKernelSize(stdDeviation);

    // We take the half kernel size and multiply it with three, because we run box blur three times.
    return {3 * kernelSize.Width() / 2, 3 * kernelSize.Height() / 2};
  }

  RectF FEGaussianBlur::CalculateImageRect(const Filter &filter, Span<const RectF> inputImageRects,
                                           const RectF &primitiveSubregion) const noexcept
  {
    auto imageRect = inputImageRects[0];

    // Edge modes other than 'none' do not inflate the affected paint rect.
    if (_edgeMode != EdgeModeType::None)
    {
      return RectF(EnclosingRectI(imageRect));
    }

    auto kernelSize = CalculateUnscaledKernelSize(filter.ResolvedSize({_stdX, _stdY}));

    // We take the half kernel size and multiply it with three, because we run box blur three times.
    imageRect.InflateX(3 * static_cast<float>(kernelSize.Width()) * 0.5f);
    imageRect.InflateY(3 * static_cast<float>(kernelSize.Height()) * 0.5f);

    return filter.ClipToMaxEffectRect(imageRect, primitiveSubregion);
  }

  IntOutsets FEGaussianBlur::CalculateOutsets(const SizeF &stdDeviation) noexcept
  {
    SizeI outsetSize = CalculateOutsetSize(stdDeviation);
    return {outsetSize.Height(), outsetSize.Width(), outsetSize.Height(), outsetSize.Width()};
  }

  bool FEGaussianBlur::ResultIsAlphaImage(Span<const Ref<FilterImage>> inputs) const noexcept
  {
    return inputs[0]->IsAlphaImage();
  }

  EnumSet<FilterRenderingMode> FEGaussianBlur::SupportedFilterRenderingModes(
    EnumSet<FilterRenderingMode> preferredFilterRenderingModes) const noexcept
  {
    // The accelerated backend blurs with any edge mode, the graphics context only without one.
    EnumSet<FilterRenderingMode> modes = FilterRenderingMode::Accelerated;
    if (_edgeMode == EdgeModeType::None)
    {
      modes.Add(FilterRenderingMode::GraphicsContext);
    }
    return modes & preferredFilterRenderingModes;
  }

  Maybe<LayerFilter> FEGaussianBlur::CreateLayerFilter(GraphicsContext &, const Filter &filter) const noexcept
  {
    // The blur radius, twice the standard deviations, as shadows have it.
    auto stdDeviation = filter.ResolvedSize({_stdX, _stdY});
    return LayerFilter::Blur(stdDeviation * 2.f);
  }

  TextStream &FEGaussianBlur::ExternalRepresentation(TextStream &ts,
                                                     FilterRepresentation representation) const noexcept
  {
    ts << Indent << u8"[feGaussianBlur";
    FilterEffect::ExternalRepresentation(ts, representation);

    ts << u8" stdDeviation=\"" << _stdX << u8", " << _stdY << u8'"';

    ts << u8"]\n";
    return ts;
  }

  bool FEGaussianBlur::BuildFilterNode(FilterGraphBuilder &, const Filter &filter,
                                       Span<const Ref<FilterImage>>, Span<const FilterInput>,
                                       const FilterImage &, FilterNode &node) const noexcept
  {
    const auto stdDeviation =
      filter.ScaledByFilterScale(filter.ResolvedSize({StdDeviationX(), StdDeviationY()}));
    node.Type = FilterNode::Kind::Blur;
    node.StandardDeviation = {stdDeviation.Width(), stdDeviation.Height()};
    node.EdgeMode = ToFilterEdgeMode(EdgeMode());
    return true;
  }
}
