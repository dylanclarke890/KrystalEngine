#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include <utility>

namespace krys::web::svg
{
  // The parsers for SVG's own microsyntaxes (path data, point and number lists) read from the front of the
  // buffer they're given and consume what they read. The syntax is ASCII, so UTF-8 bytes compare directly.

  /// @brief Whether a number parser skips the `comma_wsp` after the number.
  enum class SuffixSkippingPolicy : uint8
  {
    DontSkip,
    Skip,
  };

  /// @brief Parses a `coordinate` (a sign and a number) from the start of @p buffer.
  /// @return The number, or null if @p buffer doesn't start with one or it's beyond a float's range.
  /// @see https://svgwg.org/svg2-draft/paths.html#PathDataBNF
  KRYS_NODISCARD Maybe<float> ParseNumber(DOMStringView &buffer,
                                          SuffixSkippingPolicy skip = SuffixSkippingPolicy::Skip) noexcept;

  /// @brief As ParseNumber, in double precision.
  KRYS_NODISCARD Maybe<double>
    ParseNumberDouble(DOMStringView &buffer, SuffixSkippingPolicy skip = SuffixSkippingPolicy::Skip) noexcept;

  /// @brief Parses the whole of @p string as a number.
  KRYS_NODISCARD Maybe<float>
    ParseNumberFromString(DOMStringView string,
                          SuffixSkippingPolicy skip = SuffixSkippingPolicy::Skip) noexcept;

  /// @brief Parses `<number-optional-number>`: one number, or two; one number is used for both.
  KRYS_NODISCARD Maybe<std::pair<float, float>> ParseNumberOptionalNumber(DOMStringView string) noexcept;

  /// @brief A `<number>` attribute's value, whitespace around it allowed; @p initial when it's absent or
  /// isn't one, as an error leaves an attribute as if it weren't specified.
  KRYS_NODISCARD float NumberFromAttribute(Maybe<DOMStringView> value, float initial) noexcept;

  /// @brief An `<integer>` attribute's value, whitespace around it allowed; @p initial when it's absent or
  /// isn't one.
  KRYS_NODISCARD int32 IntegerFromAttribute(Maybe<DOMStringView> value, int32 initial) noexcept;

  /// @brief A `<number-optional-number>` attribute's value, the second number the first when it's left out;
  /// @p initial for both when it's absent or isn't one.
  KRYS_NODISCARD std::pair<float, float> NumberOptionalNumberFromAttribute(Maybe<DOMStringView> value,
                                                                           float initial) noexcept;

  /// @brief @p first and @p second as a `<number-optional-number>`.
  KRYS_NODISCARD DOMString NumberOptionalNumberToString(float first, float second) noexcept;

  /// @brief The number @p string is, after any leading whitespace; 0 if it isn't one.
  KRYS_NODISCARD float ToFloatOrZero(DOMStringView string) noexcept;

  /// @brief The number @p string spells, after any leading whitespace; null if anything else follows it.
  KRYS_NODISCARD Maybe<double> ToDouble(DOMStringView string) noexcept;

  /// @brief Parses a `flag` (`0` or `1`) from the start of @p buffer, and the `comma_wsp` after it.
  /// @see https://svgwg.org/svg2-draft/paths.html#PathDataBNF
  KRYS_NODISCARD Maybe<bool> ParseArcFlag(DOMStringView &buffer) noexcept;

  /// @brief Parses a `coordinate_pair` from the start of @p buffer, and the `comma_wsp` after each number.
  KRYS_NODISCARD Maybe<PointF> ParsePointF(DOMStringView &buffer) noexcept;

  /// @brief Parses the whole of @p string, after leading whitespace, as a point.
  KRYS_NODISCARD Maybe<PointF> ParsePoint(DOMStringView string) noexcept;

  /// @brief Parses @p string, after leading whitespace, as four numbers: x, y, width and height.
  KRYS_NODISCARD Maybe<RectF> ParseRect(DOMStringView string) noexcept;

  /// @brief Whether @p c is a `wsp` or a comma.
  template <typename TChar>
  KRYS_NODISCARD constexpr bool IsWhitespaceOrComma(TChar c) noexcept
  {
    return text::IsASCIIWhitespace(c) || c == ',';
  }

  /// @brief Skips the `wsp` at the start of @p buffer.
  /// @return Whether anything is left.
  constexpr bool SkipWhitespace(DOMStringView &buffer) noexcept
  {
    while (!buffer.empty() && text::IsASCIIWhitespace(buffer.front()))
    {
      buffer.remove_prefix(1);
    }
    return !buffer.empty();
  }

  /// @brief Skips a `comma_wsp` (with @p delimiter for the comma) at the start of @p buffer.
  /// @return Whether one was skipped and anything is left.
  /// @see https://svgwg.org/svg2-draft/paths.html#PathDataBNF
  constexpr bool SkipCommaWhitespace(DOMStringView &buffer, char delimiter = ',') noexcept
  {
    if (buffer.empty() || (!text::IsASCIIWhitespace(buffer.front()) && buffer.front() != delimiter))
    {
      return false;
    }
    if (!SkipWhitespace(buffer))
    {
      return false;
    }
    if (buffer.front() == delimiter)
    {
      buffer.remove_prefix(1);
      return SkipWhitespace(buffer);
    }
    return true;
  }
}
