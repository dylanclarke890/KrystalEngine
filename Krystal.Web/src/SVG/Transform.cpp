#include "Krystal.Web/SVG/Transform.hpp"
#include "Krystal.Core/Strings/NumberFormatting.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"

namespace krys::web::svg
{
  namespace
  {
    /// @brief @p numbers, separated by spaces, and the closing parenthesis.
    // FIXME: The shortest form; fixed precision hides the float-to-double rounding the matrix storage adds.
    void AppendTransformFunctionArguments(StringBuilder &builder,
                                          std::initializer_list<double> numbers) noexcept
    {
      bool first = true;
      for (auto number : numbers)
      {
        if (!std::exchange(first, false))
        {
          builder.Append(u8' ');
        }
        FormatNumberFixedPrecision(builder, number);
      }
      builder.Append(u8')');
    }
  }

  utf8_stringview Transform::FunctionPrefix(TransformType type) noexcept
  {
    switch (type)
    {
      case TransformType::Unknown:   return u8"";
      case TransformType::Matrix:    return u8"matrix(";
      case TransformType::Translate: return u8"translate(";
      case TransformType::Scale:     return u8"scale(";
      case TransformType::Rotate:    return u8"rotate(";
      case TransformType::SkewX:     return u8"skewX(";
      case TransformType::SkewY:     return u8"skewY(";
    }
    krys_unreachable();
  }

  DOMString Transform::ToString() const noexcept
  {
    StringBuilder builder;
    builder.Append(FunctionPrefix(_type));
    auto &m = *_matrix;
    switch (_type)
    {
      case TransformType::Unknown: break;
      case TransformType::Matrix:
        AppendTransformFunctionArguments(builder, {m.A(), m.B(), m.C(), m.D(), m.E(), m.F()});
        break;
      case TransformType::Translate: AppendTransformFunctionArguments(builder, {m.E(), m.F()}); break;
      case TransformType::Scale:     AppendTransformFunctionArguments(builder, {m.A(), m.D()}); break;
      case TransformType::Rotate:
        if (_rotationCenter.X() || _rotationCenter.Y())
        {
          AppendTransformFunctionArguments(builder, {_angle, _rotationCenter.X(), _rotationCenter.Y()});
        }
        else
        {
          AppendTransformFunctionArguments(builder, {_angle});
        }
        break;
      case TransformType::SkewX:
      case TransformType::SkewY: AppendTransformFunctionArguments(builder, {_angle}); break;
    }
    return krys::move(builder).ToString();
  }
}
