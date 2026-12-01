#include "Krystal.Net/MimeType.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include <algorithm>

namespace krys::net
{
  namespace
  {
    /// @see https://fetch.spec.whatwg.org/#http-whitespace
    KRYS_NODISCARD constexpr bool IsHTTPWhitespace(char8 c) noexcept
    {
      return c == u8'\n' || c == u8'\r' || c == u8'\t' || c == u8' ';
    }

    /// @see https://mimesniff.spec.whatwg.org/#http-token-code-point
    KRYS_NODISCARD constexpr bool IsHTTPTokenCodePoint(char8 c) noexcept
    {
      return text::IsASCIIAlphanumeric(c)
             || utf8_stringview(u8"!#$%&'*+-.^_`|~").find(c) != utf8_stringview::npos;
    }

    KRYS_NODISCARD bool SolelyContainsHTTPTokenCodePoints(utf8_stringview string) noexcept
    {
      return std::ranges::all_of(string, IsHTTPTokenCodePoint);
    }

    /// @brief Whether @p string solely contains HTTP quoted-string token code points: a tab, U+0020 to U+007E
    /// and U+0080 to U+00FF.
    /// @see https://mimesniff.spec.whatwg.org/#http-quoted-string-token-code-point
    KRYS_NODISCARD bool SolelyContainsHTTPQuotedStringTokenCodePoints(utf8_stringview string) noexcept
    {
      Span<const char8> remaining(string.data(), string.size());
      while (!remaining.empty())
      {
        auto decoded = text::DecodeUTF8(remaining);
        char32 c = decoded.CodePoint;
        if (!decoded.IsValid || !(c == U'\t' || (c >= 0x20 && c <= 0x7E) || (c >= 0x80 && c <= 0xFF)))
        {
          return false;
        }
        remaining = remaining.subspan(decoded.Length);
      }
      return true;
    }

    KRYS_NODISCARD utf8_stringview TrimHTTPWhitespace(utf8_stringview string) noexcept
    {
      while (!string.empty() && IsHTTPWhitespace(string.front()))
      {
        string.remove_prefix(1);
      }
      while (!string.empty() && IsHTTPWhitespace(string.back()))
      {
        string.remove_suffix(1);
      }
      return string;
    }

    KRYS_NODISCARD utf8_stringview TrimTrailingHTTPWhitespace(utf8_stringview string) noexcept
    {
      while (!string.empty() && IsHTTPWhitespace(string.back()))
      {
        string.remove_suffix(1);
      }
      return string;
    }

    /// @brief Collects the code points from @p position up to the first that @p stop matches.
    /// @see https://infra.spec.whatwg.org/#collect-a-sequence-of-code-points
    template <typename TStop>
    KRYS_NODISCARD utf8_stringview CollectCodePointsUntil(utf8_stringview input, size_t &position,
                                                          TStop stop) noexcept
    {
      size_t start = position;
      while (position < input.size() && !stop(input[position]))
      {
        ++position;
      }
      return input.substr(start, position - start);
    }

    /// @brief Collects an HTTP quoted string from @p input at @p position, with extract-value true.
    /// @see https://fetch.spec.whatwg.org/#collect-an-http-quoted-string
    KRYS_NODISCARD utf8_string CollectHTTPQuotedString(utf8_stringview input, size_t &position) noexcept
    {
      // 1. Let positionStart be position.
      // 2. Let value be the empty string.
      utf8_string value;

      // 3. Assert: the code point at position within input is U+0022 (").
      krys_debug_assert(input[position] == u8'"');

      // 4. Advance position by 1.
      ++position;

      // 5. While true:
      while (true)
      {
        // 5a. Append the result of collecting a sequence of code points that are not U+0022 (") or U+005C (\)
        //     from input, given position, to value.
        value += CollectCodePointsUntil(input, position, [](char8 c) { return c == u8'"' || c == u8'\\'; });

        // 5b. If position is past the end of input, then break.
        if (position >= input.size())
        {
          break;
        }

        // 5c. Let quoteOrBackslash be the code point at position within input.
        char8 quoteOrBackslash = input[position];

        // 5d. Advance position by 1.
        ++position;

        // 5e. If quoteOrBackslash is U+005C (\), then:
        if (quoteOrBackslash == u8'\\')
        {
          // 5e.i. If position is past the end of input, then append U+005C (\) to value and break.
          if (position >= input.size())
          {
            value.push_back(u8'\\');
            break;
          }

          // 5e.ii. Append the code point at position within input to value.
          // 5e.iii. Advance position by 1.
          auto decoded =
            text::DecodeUTF8(Span<const char8>(input.data() + position, input.size() - position));
          value += input.substr(position, decoded.Length);
          position += decoded.Length;
        }
        // 5f. Otherwise:
        else
        {
          // 5f.i. Assert: quoteOrBackslash is U+0022 (").
          // 5f.ii. Break.
          break;
        }
      }

      // 6. If extract-value is true, then return value.
      return value;
    }
  }

  Maybe<MimeType> MimeType::Parse(utf8_stringview input) noexcept
  {
    // 1. Remove any leading and trailing HTTP whitespace from input.
    input = TrimHTTPWhitespace(input);

    // 2. Let position be a position variable for input, initially pointing at the start of input.
    size_t position = 0;

    // 3. Let type be the result of collecting a sequence of code points that are not U+002F (/) from input,
    //    given position.
    auto type = CollectCodePointsUntil(input, position, [](char8 c) { return c == u8'/'; });

    // 4. If type is the empty string or does not solely contain HTTP token code points, then return failure.
    if (type.empty() || !SolelyContainsHTTPTokenCodePoints(type))
    {
      return null;
    }

    // 5. If position is past the end of input, then return failure.
    if (position >= input.size())
    {
      return null;
    }

    // 6. Advance position by 1. (This skips past U+002F (/).)
    ++position;

    // 7. Let subtype be the result of collecting a sequence of code points that are not U+003B (;) from
    //    input, given position.
    auto subtype = CollectCodePointsUntil(input, position, [](char8 c) { return c == u8';'; });

    // 8. Remove any trailing HTTP whitespace from subtype.
    subtype = TrimTrailingHTTPWhitespace(subtype);

    // 9. If subtype is the empty string or does not solely contain HTTP token code points, then return
    //    failure.
    if (subtype.empty() || !SolelyContainsHTTPTokenCodePoints(subtype))
    {
      return null;
    }

    // 10. Let mimeType be a new MIME type record whose type is type, in ASCII lowercase, and subtype is
    //     subtype, in ASCII lowercase.
    MimeType mimeType {text::ToASCIILower(type), text::ToASCIILower(subtype), {}};

    // 11. While position is not past the end of input:
    while (position < input.size())
    {
      // 11a. Advance position by 1. (This skips past U+003B (;).)
      ++position;

      // 11b. Collect a sequence of code points that are HTTP whitespace from input given position.
      (void)CollectCodePointsUntil(input, position, [](char8 c) { return !IsHTTPWhitespace(c); });

      // 11c. Let parameterName be the result of collecting a sequence of code points that are not U+003B (;)
      //      or U+003D (=) from input, given position.
      // 11d. Set parameterName to parameterName, in ASCII lowercase.
      auto parameterName = text::ToASCIILower(
        CollectCodePointsUntil(input, position, [](char8 c) { return c == u8';' || c == u8'='; }));

      // 11e. If position is not past the end of input, then:
      if (position < input.size())
      {
        // 11e.i. If the code point at position within input is U+003B (;), then continue.
        if (input[position] == u8';')
        {
          continue;
        }

        // 11e.ii. Advance position by 1. (This skips past U+003D (=).)
        ++position;
      }

      // 11f. If position is past the end of input, then break.
      if (position >= input.size())
      {
        break;
      }

      // 11g. Let parameterValue be null.
      utf8_string parameterValue;

      // 11h. If the code point at position within input is U+0022 ("), then:
      if (input[position] == u8'"')
      {
        // 11h.i. Set parameterValue to the result of collecting an HTTP quoted string from input, given
        //        position and true.
        parameterValue = CollectHTTPQuotedString(input, position);

        // 11h.ii. Collect a sequence of code points that are not U+003B (;) from input, given position.
        (void)CollectCodePointsUntil(input, position, [](char8 c) { return c == u8';'; });
      }
      // 11i. Otherwise:
      else
      {
        // 11i.i. Set parameterValue to the result of collecting a sequence of code points that are not U+003B
        //        (;) from input, given position.
        // 11i.ii. Remove any trailing HTTP whitespace from parameterValue.
        parameterValue = utf8_string(TrimTrailingHTTPWhitespace(
          CollectCodePointsUntil(input, position, [](char8 c) { return c == u8';'; })));

        // 11i.iii. If parameterValue is the empty string, then continue.
        if (parameterValue.empty())
        {
          continue;
        }
      }

      // 11j. If all of the following are true
      //      - parameterName is not the empty string
      //      - parameterName solely contains HTTP token code points
      //      - parameterValue solely contains HTTP quoted-string token code points
      //      - mimeType's parameters[parameterName] does not exist
      //      then set mimeType's parameters[parameterName] to parameterValue.
      if (!parameterName.empty() && SolelyContainsHTTPTokenCodePoints(parameterName)
          && SolelyContainsHTTPQuotedStringTokenCodePoints(parameterValue)
          && std::ranges::find(mimeType.Parameters, parameterName, &Pair<utf8_string, utf8_string>::first)
               == mimeType.Parameters.end())
      {
        mimeType.Parameters.emplace_back(krys::move(parameterName), krys::move(parameterValue));
      }
    }

    // 12. Return mimeType.
    return mimeType;
  }

  utf8_string MimeType::Essence() const noexcept
  {
    // A MIME type's essence is its type, followed by U+002F (/), followed by its subtype.
    return Type + u8"/" + Subtype;
  }

  utf8_string MimeType::Serialize() const noexcept
  {
    // 1. Let serialization be the concatenation of mimeType's type, U+002F (/), and mimeType's subtype.
    auto serialization = Essence();

    // 2. For each name → value of mimeType's parameters:
    for (const auto &[name, value] : Parameters)
    {
      // 2a. Append U+003B (;) to serialization.
      // 2b. Append name to serialization.
      // 2c. Append U+003D (=) to serialization.
      serialization += u8";";
      serialization += name;
      serialization += u8"=";

      // 2d. If value does not solely contain HTTP token code points or value is the empty string, then:
      if (value.empty() || !SolelyContainsHTTPTokenCodePoints(value))
      {
        // 2d.i. Precede each occurrence of U+0022 (") or U+005C (\) in value with U+005C (\).
        // 2d.ii. Prepend U+0022 (") to value.
        // 2d.iii. Append U+0022 (") to value.
        serialization += u8"\"";
        for (auto c : value)
        {
          if (c == u8'"' || c == u8'\\')
          {
            serialization.push_back(u8'\\');
          }
          serialization.push_back(c);
        }
        serialization += u8"\"";
      }
      // 2e. Append value to serialization.
      else
      {
        serialization += value;
      }
    }

    // 3. Return serialization.
    return serialization;
  }
}
