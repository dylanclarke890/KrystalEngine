#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Colour/ColourInterpolation.hpp"
#include "Krystal.Core/Assert.hpp"

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD bool RequiresLegacyInterpolationRules(const Colour &color) noexcept
    {
      return color.CallOnUnderlyingType(
        [&]<typename ColorType>(const ColorType &)
        {
          if constexpr (SameAsAnyOf<ColorType, SRGBA<uint8>, SRGBA<float>, HSLA<float>, HWBA<float>>)
          {
            return true;
          }
          else if constexpr (SameType<ColorType, ExtendedSRGBA<float>>)
          {
            return !color.UsesColorFunctionSerialisation();
          }
          else
          {
            return false;
          }
        });
    }
  }

  Colour Blend(const Colour &from, const Colour &to, const BlendingContext &context) noexcept
  {
    // We need to preserve the state of the valid flag at the end of the animation
    if (context.Progress == 1 && !to.IsValid())
    {
      return {};
    }

    if (RequiresLegacyInterpolationRules(from) && RequiresLegacyInterpolationRules(to))
    {
      using InterpolationColourSpace = ColourInterpolationMethod::SRGB;

      auto fromComponents =
        from.ToColourTypeLossyCarryingForwardMissing<typename InterpolationColourSpace::ColourType>();
      auto toComponents =
        to.ToColourTypeLossyCarryingForwardMissing<typename InterpolationColourSpace::ColourType>();

      switch (context.CompositeOperation)
      {
        case CompositeOperation::Replace:
        {
          auto interpolatedColor = InterpolateColourComponents<AlphaPremultiplication::Premultiplied>(
            InterpolationColourSpace {}, fromComponents, 1.0 - context.Progress, toComponents,
            context.Progress);
          return ConvertColour<SRGBA<uint8>>(ClipToGamut<SRGBA<float>>(interpolatedColor));
        }
        case CompositeOperation::Add:
        case CompositeOperation::Accumulate:
        {
          krys_assert(context.Progress == 1.0);
          return AddColourComponents<AlphaPremultiplication::Premultiplied>(InterpolationColourSpace {},
                                                                            fromComponents, toComponents);
        }
      }
    }
    else
    {
      using InterpolationColourSpace = ColourInterpolationMethod::OKLab;

      auto fromComponents =
        from.ToColourTypeLossyCarryingForwardMissing<typename InterpolationColourSpace::ColourType>();
      auto toComponents =
        to.ToColourTypeLossyCarryingForwardMissing<typename InterpolationColourSpace::ColourType>();

      switch (context.CompositeOperation)
      {
        case CompositeOperation::Replace:
        {
          return InterpolateColourComponents<AlphaPremultiplication::Premultiplied>(
            InterpolationColourSpace {}, fromComponents, 1.0 - context.Progress, toComponents,
            context.Progress);
        }
        case CompositeOperation::Add:
        case CompositeOperation::Accumulate:
        {
          krys_assert(context.Progress == 1.0);
          return AddColourComponents<AlphaPremultiplication::Premultiplied>(InterpolationColourSpace {},
                                                                            fromComponents, toComponents);
        }
      }
    }

    krys_unreachable();
  }

  Colour BlendWithoutPremultiply(const Colour &from, const Colour &to,
                                 const BlendingContext &context) noexcept
  {
    // FIXME: ExtendedColor - needs to handle color spaces.
    // We need to preserve the state of the valid flag at the end of the animation
    if (context.Progress == 1 && !to.IsValid())
    {
      return {};
    }

    auto [fromRed, fromGreen, fromBlue, fromAlpha] = from.ToColourTypeLossy<SRGBA<float>>().Resolved();
    auto [toRed, toGreen, toBlue, toAlpha] = to.ToColourTypeLossy<SRGBA<float>>().Resolved();

    auto blended = CreateFromComponentsClamping<SRGBA<float>>(
      Blend(fromRed, toRed, context), Blend(fromGreen, toGreen, context), Blend(fromBlue, toBlue, context),
      Blend(fromAlpha, toAlpha, context));

    return ConvertColour<SRGBA<uint8>>(blended);
  }
}
