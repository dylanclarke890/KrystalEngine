/*
 * Copyright (C) 2004, 2005, 2006, 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005 Rob Buis <buis@kde.org>
 * Copyright (C) 2005 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2009 Dirk Schulze <krit@webkit.org>
 * Copyright (C) 2010 Zoltan Herczeg <zherczeg@webkit.org>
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

#include "Krystal.Web/Graphics/Filters/FEConvolveMatrix.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Graphics/Filters/Filter.hpp"
#include "Krystal.Web/Graphics/Filters/FilterGraphBuilder.hpp"

namespace krys::web
{
  Ref<FEConvolveMatrix> FEConvolveMatrix::Create(const SizeI &kernelSize, float divisor, float bias,
                                                 const PointI &targetOffset, EdgeModeType edgeMode,
                                                 const PointF &kernelUnitLength, bool preserveAlpha,
                                                 const List<float> &kernelMatrix,
                                                 const DestinationColorSpace &colorSpace) noexcept
  {
    return AdoptRef(*new FEConvolveMatrix(kernelSize, divisor, bias, targetOffset, edgeMode, kernelUnitLength,
                                          preserveAlpha, kernelMatrix, colorSpace));
  }

  FEConvolveMatrix::FEConvolveMatrix(const SizeI &kernelSize, float divisor, float bias,
                                     const PointI &targetOffset, EdgeModeType edgeMode,
                                     const PointF &kernelUnitLength, bool preserveAlpha,
                                     const List<float> &kernelMatrix,
                                     const DestinationColorSpace &colorSpace) noexcept
      : FilterEffect(FilterEffect::Type::FEConvolveMatrix, colorSpace), _kernelSize(kernelSize),
        _divisor(divisor), _bias(bias), _targetOffset(targetOffset), _edgeMode(edgeMode),
        _kernelUnitLength(kernelUnitLength), _preserveAlpha(preserveAlpha), _kernelMatrix(kernelMatrix)
  {
    krys_debug_assert(_kernelSize.Width() > 0);
    krys_debug_assert(_kernelSize.Height() > 0);
    krys_debug_assert(RectI(PointI(), kernelSize).Contains(targetOffset));
  }

  bool FEConvolveMatrix::operator==(const FEConvolveMatrix &other) const noexcept
  {
    return FilterEffect::operator==(other) && _kernelSize == other._kernelSize && _divisor == other._divisor
           && _bias == other._bias && _targetOffset == other._targetOffset && _edgeMode == other._edgeMode
           && _kernelUnitLength == other._kernelUnitLength && _preserveAlpha == other._preserveAlpha
           && _kernelMatrix == other._kernelMatrix;
  }

  void FEConvolveMatrix::SetKernelSize(const SizeI &kernelSize) noexcept
  {
    krys_debug_assert(kernelSize.Width() > 0);
    krys_debug_assert(kernelSize.Height() > 0);
    _kernelSize = kernelSize;
  }

  void FEConvolveMatrix::SetKernel(const List<float> &kernel) noexcept
  {
    _kernelMatrix = kernel;
  }

  bool FEConvolveMatrix::SetDivisor(float divisor) noexcept
  {
    krys_debug_assert(divisor);
    if (_divisor == divisor)
    {
      return false;
    }
    _divisor = divisor;
    return true;
  }

  bool FEConvolveMatrix::SetBias(float bias) noexcept
  {
    if (_bias == bias)
    {
      return false;
    }
    _bias = bias;
    return true;
  }

  bool FEConvolveMatrix::SetTargetOffset(const PointI &targetOffset) noexcept
  {
    if (_targetOffset == targetOffset)
    {
      return false;
    }
    _targetOffset = targetOffset;
    return true;
  }

  bool FEConvolveMatrix::SetEdgeMode(EdgeModeType edgeMode) noexcept
  {
    if (_edgeMode == edgeMode)
    {
      return false;
    }
    _edgeMode = edgeMode;
    return true;
  }

  bool FEConvolveMatrix::SetKernelUnitLength(const PointF &kernelUnitLength) noexcept
  {
    krys_debug_assert(kernelUnitLength.X() > 0);
    krys_debug_assert(kernelUnitLength.Y() > 0);
    if (_kernelUnitLength == kernelUnitLength)
    {
      return false;
    }
    _kernelUnitLength = kernelUnitLength;
    return true;
  }

  bool FEConvolveMatrix::SetPreserveAlpha(bool preserveAlpha) noexcept
  {
    if (_preserveAlpha == preserveAlpha)
    {
      return false;
    }
    _preserveAlpha = preserveAlpha;
    return true;
  }

  RectF FEConvolveMatrix::CalculateImageRect(const Filter &filter, Span<const RectF>,
                                             const RectF &primitiveSubregion) const noexcept
  {
    return filter.MaxEffectRect(primitiveSubregion);
  }

  TextStream &operator<<(TextStream &ts, const EdgeModeType &type) noexcept
  {
    switch (type)
    {
      case EdgeModeType::Unknown:   ts << u8"UNKNOWN"; break;
      case EdgeModeType::Duplicate: ts << u8"DUPLICATE"; break;
      case EdgeModeType::Wrap:      ts << u8"WRAP"; break;
      case EdgeModeType::None:      ts << u8"NONE"; break;
    }
    return ts;
  }

  TextStream &FEConvolveMatrix::ExternalRepresentation(TextStream &ts,
                                                       FilterRepresentation representation) const noexcept
  {
    ts << Indent << u8"[feConvolveMatrix";
    FilterEffect::ExternalRepresentation(ts, representation);

    ts << u8" order=\"" << _kernelSize << u8'"';
    ts << u8" kernelMatrix=\"" << _kernelMatrix << u8'"';
    ts << u8" divisor=\"" << _divisor << u8'"';
    ts << u8" bias=\"" << _bias << u8'"';
    ts << u8" target=\"" << _targetOffset << u8'"';
    ts << u8" edgeMode=\"" << _edgeMode << u8'"';
    ts << u8" kernelUnitLength=\"" << _kernelUnitLength << u8'"';
    ts << u8" preserveAlpha=\"" << _preserveAlpha << u8'"';

    ts << u8"]\n";
    return ts;
  }

  FilterEdgeMode ToFilterEdgeMode(EdgeModeType edgeMode) noexcept
  {
    switch (edgeMode)
    {
      case EdgeModeType::Duplicate: return FilterEdgeMode::Duplicate;
      case EdgeModeType::Wrap:      return FilterEdgeMode::Wrap;
      default:                      return FilterEdgeMode::None;
    }
  }

  bool FEConvolveMatrix::BuildFilterNode(FilterGraphBuilder &, const Filter &, Span<const Ref<FilterImage>>,
                                         Span<const FilterInput>, const FilterImage &,
                                         FilterNode &node) const noexcept
  {
    const auto kernelSize = KernelSize();
    node.Type = FilterNode::Kind::ConvolveMatrix;
    node.Order = {static_cast<uint32>(std::max(kernelSize.Width(), 0)),
                  static_cast<uint32>(std::max(kernelSize.Height(), 0))};
    node.Kernel = Kernel();
    node.Target = {TargetOffset().X(), TargetOffset().Y()};
    node.Divisor = Divisor();
    node.Bias = Bias();
    node.PreserveAlpha = PreserveAlpha();
    node.EdgeMode = ToFilterEdgeMode(EdgeMode());
    return true;
  }
}
