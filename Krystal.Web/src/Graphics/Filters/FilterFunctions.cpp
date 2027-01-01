#include "Krystal.Web/Graphics/Filters/FilterFunctions.hpp"
#include "Krystal.Colour/ColourMatrix.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Filters/FilterOutsets.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    /// @brief A colour function's amounts blended, accumulated as Filter Effects says for the functions
    /// whose identity is 1, and kept in the function's range.
    /// @see https://drafts.csswg.org/filter-effects-1/#accumulation
    KRYS_NODISCARD double BlendFilterAmounts(krys::FilterFunction::Kind type, double from, double to,
                                             const BlendingContext &context) noexcept
    {
      using Kind = krys::FilterFunction::Kind;
      const bool identityIsOne = krys::IdentityAmount(type) == 1;
      const double amount = context.CompositeOperation == CompositeOperation::Accumulate && identityIsOne
                              ? from + to - 1
                              : Blend(from, to, context);
      switch (type)
      {
        case Kind::Grayscale:
        case Kind::Invert:
        case Kind::Opacity:
        case Kind::Sepia:      return std::clamp(amount, 0.0, 1.0);
        case Kind::Brightness:
        case Kind::Contrast:
        case Kind::Saturate:   return std::max(amount, 0.0);
        default:               return amount;
      }
    }

    /// @brief A matrix as `feColorMatrix`'s values: four rows of five.
    template <size_t ColumnCount, size_t RowCount>
    KRYS_NODISCARD FilterPrimitive::ColourMatrix
      ColourMatrixPrimitive(const ColourMatrix<ColumnCount, RowCount> &matrix) noexcept
    {
      if constexpr (ColumnCount == 3 && RowCount == 3)
      {
        // Alpha kept.
        return {ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX,
                {matrix.at(0, 0),
                 matrix.at(0, 1),
                 matrix.at(0, 2),
                 0,
                 0,
                 matrix.at(1, 0),
                 matrix.at(1, 1),
                 matrix.at(1, 2),
                 0,
                 0,
                 matrix.at(2, 0),
                 matrix.at(2, 1),
                 matrix.at(2, 2),
                 0,
                 0,
                 0,
                 0,
                 0,
                 1,
                 0}};
      }
      else
      {
        const auto &data = ColourMatrix<5, 4>(matrix).data();
        return {ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX, List<float>(data.begin(), data.end())};
      }
    }
  }

  FilterPrimitive::Effect ToFilterPrimitive(const krys::FilterFunction &function) noexcept
  {
    using Kind = krys::FilterFunction::Kind;
    const auto amount = static_cast<float>(function.Amount);
    switch (function.Type)
    {
      case Kind::Blur:       return FilterPrimitive::GaussianBlur {{amount, amount}, EdgeModeType::None};
      case Kind::Brightness: return ColourMatrixPrimitive(BrightnessColourMatrix(amount));
      case Kind::Contrast:   return ColourMatrixPrimitive(ContrastColourMatrix(amount));
      case Kind::Grayscale:  return ColourMatrixPrimitive(GrayscaleColourMatrix(amount));
      case Kind::Sepia:      return ColourMatrixPrimitive(SepiaColourMatrix(amount));
      case Kind::Invert:     return ColourMatrixPrimitive(InvertColourMatrix(amount));
      case Kind::Opacity:    return ColourMatrixPrimitive(OpacityColourMatrix(amount));
      case Kind::HueRotate:
        return FilterPrimitive::ColourMatrix {ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE, {amount}};
      case Kind::Saturate:
        return FilterPrimitive::ColourMatrix {ColorMatrixType::FECOLORMATRIX_TYPE_SATURATE, {amount}};
      case Kind::DropShadow:
      {
        const auto deviation = static_cast<float>(function.ShadowStandardDeviation());
        return FilterPrimitive::DropShadow {
          {deviation, deviation},
          {static_cast<float>(function.Offset.X()), static_cast<float>(function.Offset.Y())},
          function.ShadowColour,
          1};
      }
    }
    krys_unreachable();
  }

  IntOutsets Outsets(const krys::FilterFunction &function) noexcept
  {
    using Kind = krys::FilterFunction::Kind;
    switch (function.Type)
    {
      case Kind::Blur:
      {
        const auto deviation = static_cast<float>(function.Amount);
        return BlurOutsets({deviation, deviation});
      }
      case Kind::DropShadow:
      {
        const auto deviation = static_cast<float>(function.ShadowStandardDeviation());
        return DropShadowOutsets(
          {static_cast<float>(function.Offset.X()), static_cast<float>(function.Offset.Y())},
          {deviation, deviation});
      }
      default: return {};
    }
  }

  IntOutsets Outsets(Span<const krys::FilterFunction> functions) noexcept
  {
    IntOutsets outsets;
    for (const auto &function : functions)
    {
      outsets += Outsets(function);
    }
    return outsets;
  }

  bool FunctionKindsMatch(Span<const krys::FilterFunction> a, Span<const krys::FilterFunction> b) noexcept
  {
    return std::ranges::equal(a, b, [](const auto &x, const auto &y) { return x.Type == y.Type; });
  }

  krys::FilterFunction Blend(const krys::FilterFunction *from, const krys::FilterFunction *to,
                             const BlendingContext &context) noexcept
  {
    using Kind = krys::FilterFunction::Kind;
    krys_debug_assert(from || to);
    if (from && to && from->Type != to->Type)
    {
      return *to;
    }

    const auto type = to ? to->Type : from->Type;
    switch (type)
    {
      case Kind::Blur:
      {
        const auto fromDeviation = from ? static_cast<float>(from->Amount) : 0.f;
        const auto toDeviation = to ? static_cast<float>(to->Amount) : 0.f;
        return krys::FilterFunction::Blur(std::max(0.f, Blend(fromDeviation, toDeviation, context)));
      }
      case Kind::DropShadow:
      {
        const auto fromShadow =
          from ? *from : krys::FilterFunction::DropShadow({}, 0, Colour::transparentBlack);
        const auto toShadow = to ? *to : krys::FilterFunction::DropShadow({}, 0, Colour::transparentBlack);
        const auto deviation = std::max(
          Blend(fromShadow.ShadowStandardDeviation(), toShadow.ShadowStandardDeviation(), context), 0);
        return krys::FilterFunction::DropShadow(
          Blend(fromShadow.Offset, toShadow.Offset, context), deviation,
          Blend(fromShadow.ShadowColour, toShadow.ShadowColour, context));
      }
      default:
      {
        const auto identity = krys::IdentityAmount(type);
        return krys::FilterFunction::ColourFunction(
          type,
          BlendFilterAmounts(type, from ? from->Amount : identity, to ? to->Amount : identity, context));
      }
    }
  }
}
