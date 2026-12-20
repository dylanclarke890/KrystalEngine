#include "Krystal.Web/SVG/Transform.hpp"
#include "Krystal.Core/Strings/NumberFormatting.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include <utility>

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

  namespace
  {
    /// @brief The number of parameters @p type's function takes: at least the first, at most the second.
    KRYS_NODISCARD constexpr std::pair<uint32, uint32> TransformParameterCounts(TransformType type) noexcept
    {
      switch (type)
      {
        case TransformType::Matrix:    return {6, 6};
        case TransformType::Translate:
        case TransformType::Scale:     return {1, 2};
        case TransformType::Rotate:    return {1, 3};
        case TransformType::SkewX:
        case TransformType::SkewY:     return {1, 1};
        case TransformType::Unknown:   break;
      }
      return {0, 0};
    }

    /// @brief Parses `( number [commawsp number]* )` with @p type's number of parameters.
    KRYS_NODISCARD Maybe<Transform> ParseTransformParameters(TransformType type,
                                                             DOMStringView &buffer) noexcept
    {
      (void)SkipWhitespace(buffer);
      if (buffer.empty() || buffer.front() != u8'(')
      {
        return null;
      }
      buffer.remove_prefix(1);
      (void)SkipWhitespace(buffer);

      auto [required, allowed] = TransformParameterCounts(type);
      float values[6] {};
      uint32 count = 0;
      // Numbers are separated by whitespace, a comma, or both.
      bool afterComma = false;
      while (!buffer.empty() && buffer.front() != u8')')
      {
        if (count == allowed)
        {
          return null;
        }
        if (count && !afterComma && buffer.front() == u8',')
        {
          buffer.remove_prefix(1);
          (void)SkipWhitespace(buffer);
          afterComma = true;
          continue;
        }
        auto number = ParseNumber(buffer, SuffixSkippingPolicy::DontSkip);
        if (!number)
        {
          return null;
        }
        values[count++] = *number;
        afterComma = false;
        (void)SkipWhitespace(buffer);
      }
      if (buffer.empty() || count < required || afterComma)
      {
        return null;
      }
      buffer.remove_prefix(1);

      Transform transform;
      switch (type)
      {
        case TransformType::Matrix:
          transform.SetMatrix(
            AffineTransform(values[0], values[1], values[2], values[3], values[4], values[5]));
          break;
        // A missing second number is 0 for a translation and the first for a scale.
        case TransformType::Translate: transform.SetTranslate(values[0], count == 2 ? values[1] : 0); break;
        case TransformType::Scale:     transform.SetScale(values[0], count == 2 ? values[1] : values[0]); break;
        case TransformType::Rotate:
          // A rotation takes an angle, or an angle and a centre.
          if (count == 2)
          {
            return null;
          }
          transform.SetRotate(values[0], values[1], values[2]);
          break;
        case TransformType::SkewX:   transform.SetSkewX(values[0]); break;
        case TransformType::SkewY:   transform.SetSkewY(values[0]); break;
        case TransformType::Unknown: return null;
      }
      return transform;
    }
  }

  Maybe<TransformType> ParseTransformType(DOMStringView &buffer) noexcept
  {
    constexpr std::pair<utf8_stringview, TransformType> names[] {
      {u8"matrix", TransformType::Matrix}, {u8"translate", TransformType::Translate},
      {u8"scale", TransformType::Scale},   {u8"rotate", TransformType::Rotate},
      {u8"skewX", TransformType::SkewX},   {u8"skewY", TransformType::SkewY},
    };
    for (const auto &[name, type] : names)
    {
      if (buffer.starts_with(name))
      {
        buffer.remove_prefix(name.size());
        return type;
      }
    }
    return null;
  }

  Maybe<List<Transform>> ParseTransforms(DOMStringView &buffer) noexcept
  {
    List<Transform> transforms;
    bool afterComma = false;
    while (true)
    {
      auto type = ParseTransformType(buffer);
      if (!type)
      {
        break;
      }
      auto transform = ParseTransformParameters(*type, buffer);
      if (!transform)
      {
        return null;
      }
      transforms.push_back(krys::move(*transform));

      afterComma = false;
      (void)SkipWhitespace(buffer);
      if (!buffer.empty() && buffer.front() == u8',')
      {
        buffer.remove_prefix(1);
        afterComma = true;
        (void)SkipWhitespace(buffer);
      }
    }
    if (afterComma)
    {
      return null;
    }
    return transforms;
  }

  Maybe<List<Transform>> ParseTransformList(DOMStringView string) noexcept
  {
    (void)SkipWhitespace(string);
    auto transforms = ParseTransforms(string);
    if (!transforms || !string.empty())
    {
      return null;
    }
    return transforms;
  }
}
