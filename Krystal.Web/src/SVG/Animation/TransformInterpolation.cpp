#include "Krystal.Web/SVG/Animation/TransformInterpolation.hpp"
#include <array>
#include <cmath>

namespace krys::web::svg
{
  namespace
  {
    // A transform's parameters: tx and ty, sx and sy, angle, cx and cy, or the angle; 0 for the rest.
    using TransformParameters = std::array<float, 3>;

    KRYS_NODISCARD TransformParameters ParametersOf(const Transform &transform) noexcept
    {
      switch (transform.Type())
      {
        case TransformType::Translate:
        {
          auto translation = transform.Translate();
          return {translation.X(), translation.Y(), 0};
        }
        case TransformType::Scale:
        {
          auto scale = transform.Scale();
          return {scale.Width(), scale.Height(), 0};
        }
        case TransformType::Rotate:
        {
          auto centre = transform.RotationCenter();
          return {transform.Angle(), centre.X(), centre.Y()};
        }
        case TransformType::SkewX:
        case TransformType::SkewY:   return {transform.Angle(), 0, 0};
        case TransformType::Matrix:
        case TransformType::Unknown: break;
      }
      return {0, 0, 0};
    }

    // The transform of @p type with @p parameters; for `matrix` or an unknown type, the identity matrix.
    KRYS_NODISCARD Transform TransformWithParameters(TransformType type,
                                                     const TransformParameters &parameters) noexcept
    {
      Transform transform;
      switch (type)
      {
        case TransformType::Translate: transform.SetTranslate(parameters[0], parameters[1]); break;
        case TransformType::Scale:     transform.SetScale(parameters[0], parameters[1]); break;
        case TransformType::Rotate:    transform.SetRotate(parameters[0], parameters[1], parameters[2]); break;
        case TransformType::SkewX:     transform.SetSkewX(parameters[0]); break;
        case TransformType::SkewY:     transform.SetSkewY(parameters[0]); break;
        case TransformType::Matrix:
          krys_debug_assert_msg(false, "Matrix transforms aren't interpolated");
          break;
        case TransformType::Unknown: break;
      }
      return transform;
    }
  }

  Transform InterpolateTransforms(const Transform &from, const Transform &to, float progress) noexcept
  {
    krys_debug_assert(from.Type() == to.Type());
    auto a = ParametersOf(from);
    auto b = ParametersOf(to);
    TransformParameters result;
    for (size_t i = 0; i < result.size(); ++i)
    {
      result[i] = a[i] + (b[i] - a[i]) * progress;
    }
    return TransformWithParameters(from.Type(), result);
  }

  Transform AddTransforms(const Transform &first, const Transform &second, uint32 count) noexcept
  {
    krys_debug_assert(first.Type() == second.Type());
    auto a = ParametersOf(first);
    auto b = ParametersOf(second);
    TransformParameters result;
    for (size_t i = 0; i < result.size(); ++i)
    {
      result[i] = a[i] + b[i] * static_cast<float>(count);
    }
    return TransformWithParameters(first.Type(), result);
  }

  float TransformDistance(const Transform &from, const Transform &to) noexcept
  {
    krys_debug_assert(from.Type() == to.Type());
    auto a = ParametersOf(from);
    auto b = ParametersOf(to);
    switch (from.Type())
    {
      case TransformType::Translate:
      case TransformType::Scale:     return std::hypot(b[0] - a[0], b[1] - a[1]);
      case TransformType::Rotate:
      case TransformType::SkewX:
      case TransformType::SkewY:     return std::abs(b[0] - a[0]);
      case TransformType::Matrix:
      case TransformType::Unknown:   break;
    }
    return 0;
  }
}
