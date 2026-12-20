#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Strings/StringToIntegerConversion.hpp"
#include "Krystal.Maths/Extras.hpp"
#include <charconv>
#include <cmath>

namespace krys::web::svg
{
  namespace
  {
    KRYS_NODISCARD bool StartsWithSVGDigit(DOMStringView buffer) noexcept
    {
      return !buffer.empty() && text::IsASCIIDigit(buffer.front());
    }

    /// @brief Consumes the `digit`s at the start of @p buffer, accumulating them onto @p value.
    template <typename TFloat>
    void ConsumeSVGDigits(DOMStringView &buffer, TFloat &value, int32 &digitCount) noexcept
    {
      while (StartsWithSVGDigit(buffer))
      {
        value = value * 10 + static_cast<TFloat>(buffer.front() - '0');
        ++digitCount;
        buffer.remove_prefix(1);
      }
    }

    /// @brief Parses `sign? number` from the start of @p buffer, where `number` is `fractional-constant
    /// exponent?` and `fractional-constant` is `(digit* "." digit+) | digit+`, consuming as much as the
    /// grammar allows.
    /// @see https://svgwg.org/svg2-draft/paths.html#PathDataBNF
    template <typename TFloat>
    KRYS_NODISCARD Maybe<TFloat> ParseSVGCoordinate(DOMStringView &buffer, SuffixSkippingPolicy skip) noexcept
    {
      auto rest = buffer;
      TFloat sign = 1;
      if (!rest.empty() && (rest.front() == '+' || rest.front() == '-'))
      {
        sign = rest.front() == '-' ? TFloat {-1} : TFloat {1};
        rest.remove_prefix(1);
      }

      // fractional-constant: the integer digits, then a "." only if a digit follows it.
      TFloat integer = 0;
      int32 integerDigits = 0;
      ConsumeSVGDigits(rest, integer, integerDigits);
      TFloat fraction = 0;
      int32 fractionDigits = 0;
      if (rest.size() > 1 && rest.front() == '.' && text::IsASCIIDigit(rest[1]))
      {
        rest.remove_prefix(1);
        ConsumeSVGDigits(rest, fraction, fractionDigits);
      }
      if (!integerDigits && !fractionDigits)
      {
        return null;
      }
      TFloat number = integer + fraction / static_cast<TFloat>(std::pow(10.0, fractionDigits));

      // exponent: only if a digit follows the "e" and its sign, so that "2em" is 2 followed by "em".
      if (rest.size() > 1 && (rest.front() == 'e' || rest.front() == 'E'))
      {
        auto exponentPart = rest.substr(1);
        bool negative = false;
        if (!exponentPart.empty() && (exponentPart.front() == '+' || exponentPart.front() == '-'))
        {
          negative = exponentPart.front() == '-';
          exponentPart.remove_prefix(1);
        }
        if (StartsWithSVGDigit(exponentPart))
        {
          double exponent = 0;
          int32 exponentDigits = 0;
          ConsumeSVGDigits(exponentPart, exponent, exponentDigits);
          exponent = negative ? -exponent : exponent;
          // Beyond the largest power of ten the type holds, the number can't be represented.
          if (exponent > Limits<TFloat>::max_exponent10)
          {
            return null;
          }
          number *= static_cast<TFloat>(std::pow(10.0, exponent));
          rest = exponentPart;
        }
      }

      number *= sign;
      if (!std::isfinite(number) || std::abs(number) > Limits<TFloat>::max())
      {
        return null;
      }
      buffer = rest;
      if (skip == SuffixSkippingPolicy::Skip)
      {
        SkipCommaWhitespace(buffer);
      }
      return number;
    }

    /// @brief Parses the number @p string is from its start, after any leading whitespace and a "+".
    template <typename TFloat>
    KRYS_NODISCARD Maybe<TFloat> FromCharsAfterSVGWhitespace(DOMStringView string) noexcept
    {
      SkipWhitespace(string);
      if (!string.empty() && string.front() == u8'+')
      {
        string.remove_prefix(1);
      }
      TFloat value = 0;
      auto first = reinterpret_cast<const char *>(string.data());
      auto last = first + string.size();
      auto result = std::from_chars(first, last, value);
      if (result.ec != std::errc {} || result.ptr != last)
      {
        return null;
      }
      return value;
    }
  }

  Maybe<float> ParseNumber(DOMStringView &buffer, SuffixSkippingPolicy skip) noexcept
  {
    return ParseSVGCoordinate<float>(buffer, skip);
  }

  Maybe<double> ParseNumberDouble(DOMStringView &buffer, SuffixSkippingPolicy skip) noexcept
  {
    return ParseSVGCoordinate<double>(buffer, skip);
  }

  Maybe<float> ParseNumberFromString(DOMStringView string, SuffixSkippingPolicy skip) noexcept
  {
    auto number = ParseNumber(string, skip);
    return string.empty() ? number : null;
  }

  Maybe<std::pair<float, float>> ParseNumberOptionalNumber(DOMStringView string) noexcept
  {
    auto x = ParseNumber(string);
    if (!x)
    {
      return null;
    }
    if (string.empty())
    {
      return std::make_pair(*x, *x);
    }
    auto y = ParseNumber(string, SuffixSkippingPolicy::DontSkip);
    if (!y || !string.empty())
    {
      return null;
    }
    return std::make_pair(*x, *y);
  }

  float NumberFromAttribute(Maybe<DOMStringView> value, float initial) noexcept
  {
    if (!value)
    {
      return initial;
    }
    auto string = *value;
    SkipWhitespace(string);
    auto number = ParseNumber(string, SuffixSkippingPolicy::DontSkip);
    return number && !SkipWhitespace(string) ? *number : initial;
  }

  int32 IntegerFromAttribute(Maybe<DOMStringView> value, int32 initial) noexcept
  {
    if (!value)
    {
      return initial;
    }
    auto string = *value;
    SkipWhitespace(string);
    while (!string.empty() && text::IsASCIIWhitespace(string.back()))
    {
      string.remove_suffix(1);
    }
    return text::ParseInteger<int32>(string).value_or(initial);
  }

  std::pair<float, float> NumberOptionalNumberFromAttribute(Maybe<DOMStringView> value,
                                                            float initial) noexcept
  {
    if (!value)
    {
      return {initial, initial};
    }
    auto string = *value;
    SkipWhitespace(string);
    while (!string.empty() && text::IsASCIIWhitespace(string.back()))
    {
      string.remove_suffix(1);
    }
    return ParseNumberOptionalNumber(string).value_or(std::pair {initial, initial});
  }

  DOMString NumberOptionalNumberToString(float first, float second) noexcept
  {
    StringBuilder builder;
    builder.Append(first);
    builder.Append(u8" ");
    builder.Append(second);
    return krys::move(builder).ToString();
  }

  float ToFloatOrZero(DOMStringView string) noexcept
  {
    return FromCharsAfterSVGWhitespace<float>(string).value_or(0);
  }

  Maybe<double> ToDouble(DOMStringView string) noexcept
  {
    return FromCharsAfterSVGWhitespace<double>(string);
  }

  Maybe<bool> ParseArcFlag(DOMStringView &buffer) noexcept
  {
    if (buffer.empty() || (buffer.front() != '0' && buffer.front() != '1'))
    {
      return null;
    }
    bool flag = buffer.front() == '1';
    buffer.remove_prefix(1);
    SkipCommaWhitespace(buffer);
    return flag;
  }

  Maybe<PointF> ParsePointF(DOMStringView &buffer) noexcept
  {
    auto x = ParseNumber(buffer);
    if (!x)
    {
      return null;
    }
    auto y = ParseNumber(buffer);
    if (!y)
    {
      return null;
    }
    return PointF {*x, *y};
  }

  Maybe<PointF> ParsePoint(DOMStringView string) noexcept
  {
    if (!SkipWhitespace(string))
    {
      return null;
    }
    return ParsePointF(string);
  }

  Maybe<RectF> ParseRect(DOMStringView string) noexcept
  {
    SkipWhitespace(string);
    auto x = ParseNumber(string);
    auto y = x ? ParseNumber(string) : null;
    auto width = y ? ParseNumber(string) : null;
    auto height = width ? ParseNumber(string, SuffixSkippingPolicy::DontSkip) : null;
    if (!height)
    {
      return null;
    }
    return RectF {*x, *y, *width, *height};
  }
}
