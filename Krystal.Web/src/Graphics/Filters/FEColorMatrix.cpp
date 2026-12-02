/*
 * Copyright (C) 2004, 2005, 2006, 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005 Rob Buis <buis@kde.org>
 * Copyright (C) 2005 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2009 Dirk Schulze <krit@webkit.org>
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

#include "Krystal.Web/Graphics/Filters/FEColorMatrix.hpp"
#include "Krystal.Colour/ColourMatrix.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Web/Graphics/Filters/Filter.hpp"
#include "Krystal.Web/Graphics/Filters/FilterGraphBuilder.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace krys::web
{
  namespace
  {
    /// @brief The value as a finite float: infinities become the largest finite floats.
    KRYS_NODISCARD float NormalizedFloat(float value) noexcept
    {
      constexpr float max = std::numeric_limits<float>::max();
      if (value > max)
      {
        return max;
      }
      if (value < -max)
      {
        return -max;
      }
      return value;
    }
  }

  Ref<FEColorMatrix> FEColorMatrix::Create(ColorMatrixType type, List<float> &&values) noexcept
  {
    return AdoptRef(*new FEColorMatrix(type, krys::move(values)));
  }

  FEColorMatrix::FEColorMatrix(ColorMatrixType type, List<float> &&values) noexcept
      : FilterEffect(FilterEffect::Type::FEColorMatrix), _type(type), _values(krys::move(values))
  {
  }

  bool FEColorMatrix::operator==(const FEColorMatrix &other) const noexcept
  {
    return FilterEffect::operator==(other) && _type == other._type && _values == other._values;
  }

  bool FEColorMatrix::SetType(ColorMatrixType type) noexcept
  {
    if (_type == type)
    {
      return false;
    }
    _type = type;
    return true;
  }

  bool FEColorMatrix::SetValues(const List<float> &values) noexcept
  {
    if (_values == values)
    {
      return false;
    }
    _values = values;
    return true;
  }

  void FEColorMatrix::CalculateSaturateComponents(Span<float, 9> components, float value) noexcept
  {
    auto saturationMatrix = SaturationColourMatrix(value);

    components[0] = saturationMatrix.at(0, 0);
    components[1] = saturationMatrix.at(0, 1);
    components[2] = saturationMatrix.at(0, 2);

    components[3] = saturationMatrix.at(1, 0);
    components[4] = saturationMatrix.at(1, 1);
    components[5] = saturationMatrix.at(1, 2);

    components[6] = saturationMatrix.at(2, 0);
    components[7] = saturationMatrix.at(2, 1);
    components[8] = saturationMatrix.at(2, 2);
  }

  void FEColorMatrix::CalculateHueRotateComponents(Span<float, 9> components, float angleInDegrees) noexcept
  {
    auto hueRotateMatrix = HueRotateColourMatrix(angleInDegrees);

    components[0] = hueRotateMatrix.at(0, 0);
    components[1] = hueRotateMatrix.at(0, 1);
    components[2] = hueRotateMatrix.at(0, 2);

    components[3] = hueRotateMatrix.at(1, 0);
    components[4] = hueRotateMatrix.at(1, 1);
    components[5] = hueRotateMatrix.at(1, 2);

    components[6] = hueRotateMatrix.at(2, 0);
    components[7] = hueRotateMatrix.at(2, 1);
    components[8] = hueRotateMatrix.at(2, 2);
  }

  List<float> FEColorMatrix::NormalizedFloats(const List<float> &values) noexcept
  {
    List<float> normalizedValues(values.size());
    for (size_t i = 0; i < values.size(); ++i)
    {
      normalizedValues[i] = NormalizedFloat(values[i]);
    }
    return normalizedValues;
  }

  bool FEColorMatrix::ResultIsAlphaImage(Span<const Ref<FilterImage>>) const noexcept
  {
    return _type == ColorMatrixType::FECOLORMATRIX_TYPE_LUMINANCETOALPHA;
  }

  EnumSet<FilterRenderingMode> FEColorMatrix::SupportedFilterRenderingModes(
    EnumSet<FilterRenderingMode> preferredFilterRenderingModes) const noexcept
  {
    // The accelerated backend applies every type. The graphics context applies a matrix, a saturation or a
    // hue rotation; luminance to alpha needs an image.
    EnumSet<FilterRenderingMode> modes = FilterRenderingMode::Accelerated;
    if (_type == ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX
        || _type == ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE
        || _type == ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE)
    {
      modes.Add(FilterRenderingMode::GraphicsContext);
    }
    return modes & preferredFilterRenderingModes;
  }

  Maybe<LayerFilter> FEColorMatrix::CreateLayerFilter(GraphicsContext &, const Filter &) const noexcept
  {
    switch (_type)
    {
      case ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX:
      case ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE:
      case ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE: return LayerFilter::ColourMatrix(MatrixRows());
      default:                                            krys_debug_assert(false); return null;
    }
  }

  namespace
  {
    TextStream &operator<<(TextStream &ts, const ColorMatrixType &type) noexcept
    {
      switch (type)
      {
        case ColorMatrixType::FECOLORMATRIX_TYPE_UNKNOWN:          ts << u8"UNKNOWN"; break;
        case ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX:           ts << u8"MATRIX"; break;
        case ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE:         ts << u8"SATURATE"; break;
        case ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE:        ts << u8"HUEROTATE"; break;
        case ColorMatrixType::FECOLORMATRIX_TYPE_LUMINANCETOALPHA: ts << u8"LUMINANCETOALPHA"; break;
      }
      return ts;
    }
  }

  TextStream &FEColorMatrix::ExternalRepresentation(TextStream &ts,
                                                    FilterRepresentation representation) const noexcept
  {
    ts << Indent << u8"[feColorMatrix";
    FilterEffect::ExternalRepresentation(ts, representation);

    ts << u8" type=\"" << _type << u8'"';
    if (!_values.empty())
    {
      ts << u8" values=\"";
      bool isFirst = true;
      for (auto value : _values)
      {
        if (isFirst)
        {
          isFirst = false;
        }
        else
        {
          ts << u8' ';
        }
        ts << value;
      }
      ts << u8'"';
    }

    ts << u8"]\n";
    return ts;
  }

  Array<float, 20> FEColorMatrix::MatrixRows() const noexcept
  {
    switch (_type)
    {
      case ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX:
      {
        if (_values.size() != 20u)
        {
          break;
        }
        Array<float, 20> rows {};
        std::copy_n(_values.begin(), 20u, rows.begin());
        return rows;
      }
      case ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE:
        return ColourMatrix<5, 4>(SaturationColourMatrix(_values.empty() ? 1.f : _values[0])).data();
      case ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE:
        return ColourMatrix<5, 4>(HueRotateColourMatrix(_values.empty() ? 0.f : _values[0])).data();
      case ColorMatrixType::FECOLORMATRIX_TYPE_LUMINANCETOALPHA:
        return {0.f, 0.f, 0.f, 0.f, 0.f, 0.f,     0.f,     0.f,     0.f, 0.f,
                0.f, 0.f, 0.f, 0.f, 0.f, 0.2125f, 0.7154f, 0.0721f, 0.f, 0.f};
      default: break;
    }
    // The identity.
    return LayerFilter {}.Matrix;
  }

  bool FEColorMatrix::BuildFilterNode(FilterGraphBuilder &, const Filter &, Span<const Ref<FilterImage>>,
                                      Span<const FilterInput>, const FilterImage &,
                                      FilterNode &node) const noexcept
  {
    node.Type = FilterNode::Kind::ColourMatrix;
    node.Matrix = MatrixRows();
    return true;
  }
}
