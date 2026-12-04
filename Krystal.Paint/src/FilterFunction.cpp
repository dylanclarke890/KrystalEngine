#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Colour/ColourMatrix.hpp"
#include "Krystal.Core/Assert.hpp"
#include <algorithm>

namespace krys
{
  namespace
  {
    /// @brief A colour matrix's rows as a layer filter's: four of five, each row's last value added.
    template <size_t ColumnCount, size_t RowCount>
    KRYS_NODISCARD LayerFilter ColourMatrixFilter(const ColourMatrix<ColumnCount, RowCount> &matrix) noexcept
    {
      const ColourMatrix<5, 4> rowMatrix(matrix);
      Array<float, 20> rows {};
      std::ranges::copy(rowMatrix.data(), rows.begin());
      return LayerFilter::ColourMatrix(rows);
    }
  }

  double IdentityAmount(FilterFunction::Kind type) noexcept
  {
    using Kind = FilterFunction::Kind;
    switch (type)
    {
      case Kind::Saturate:
      case Kind::Opacity:
      case Kind::Brightness:
      case Kind::Contrast:   return 1;
      default:               return 0;
    }
  }

  bool IsIdentity(const FilterFunction &function) noexcept
  {
    using Kind = FilterFunction::Kind;
    switch (function.Type)
    {
      case Kind::Blur: return function.Amount <= 0;
      case Kind::DropShadow:
        return function.Amount < 0 || (!function.Amount && !function.Offset.X() && !function.Offset.Y());
      default: return function.Amount == IdentityAmount(function.Type);
    }
  }

  bool AffectsOpacity(const FilterFunction &function) noexcept
  {
    using Kind = FilterFunction::Kind;
    return function.Type == Kind::Opacity || function.Type == Kind::Blur || function.Type == Kind::DropShadow;
  }

  bool MovesPixels(const FilterFunction &function) noexcept
  {
    using Kind = FilterFunction::Kind;
    return function.Type == Kind::Blur || function.Type == Kind::DropShadow;
  }

  LayerFilter ToLayerFilter(const FilterFunction &function, float scale, FilterEdgeMode blurEdgeMode) noexcept
  {
    using Kind = FilterFunction::Kind;
    const auto amount = static_cast<float>(function.Amount);
    switch (function.Type)
    {
      case Kind::Grayscale:  return ColourMatrixFilter(GrayscaleColourMatrix(amount));
      case Kind::Sepia:      return ColourMatrixFilter(SepiaColourMatrix(amount));
      case Kind::Saturate:   return ColourMatrixFilter(SaturationColourMatrix(amount));
      case Kind::HueRotate:  return ColourMatrixFilter(HueRotateColourMatrix(amount));
      case Kind::Invert:     return ColourMatrixFilter(InvertColourMatrix(amount));
      case Kind::Opacity:    return ColourMatrixFilter(OpacityColourMatrix(amount));
      case Kind::Brightness: return ColourMatrixFilter(BrightnessColourMatrix(amount));
      case Kind::Contrast:   return ColourMatrixFilter(ContrastColourMatrix(amount));
      // A layer filter's blur radius is twice the standard deviation.
      case Kind::Blur:       return LayerFilter::Blur(amount * 2.f * scale, blurEdgeMode);
      case Kind::DropShadow:
      {
        const float blur = static_cast<float>(function.ShadowStandardDeviation()) * 2.f * scale;
        return LayerFilter::DropShadow({.Offset = {static_cast<float>(function.Offset.X()) * scale,
                                                   static_cast<float>(function.Offset.Y()) * scale},
                                        .BlurRadius = {blur, blur},
                                        .Colour = function.ShadowColour.ToColourTypeLossy<SRGBA<uint8>>()});
      }
    }
    krys_debug_assert(false);
    return {};
  }
}
