#include "Krystal.Web/Graphics/Filters/FilterFunctions.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Filters/FEDropShadow.hpp"
#include "Krystal.Web/Graphics/Filters/FEGaussianBlur.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    /// @brief A colour function's amounts blended, accumulated as Filter Effects says for the functions
    /// whose identity is 1, and kept in the function's range.
    /// @see https://drafts.fxtf.org/filter-effects/#accumulation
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
  }

  IntOutsets Outsets(const krys::FilterFunction &function) noexcept
  {
    using Kind = krys::FilterFunction::Kind;
    switch (function.Type)
    {
      case Kind::Blur:
      {
        const auto deviation = static_cast<float>(function.Amount);
        return FEGaussianBlur::CalculateOutsets({deviation, deviation});
      }
      case Kind::DropShadow:
      {
        const auto deviation = static_cast<float>(function.ShadowStandardDeviation());
        return FEDropShadow::CalculateOutsets(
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
