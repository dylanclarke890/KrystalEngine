#pragma once

#include <catch2/catch_tostring.hpp>
#include <string>
#include <string_view>

// Catch2 can't print UTF-8 strings (std::u8string, and so utf8_string and DOMString): these print them as their
// bytes, which the console shows as UTF-8 text.
namespace Catch
{
  template <>
  struct StringMaker<std::u8string_view>
  {
    static std::string convert(std::u8string_view value)
    {
      return StringMaker<std::string_view>::convert(
        std::string_view {reinterpret_cast<const char *>(value.data()), value.size()});
    }
  };

  template <>
  struct StringMaker<std::u8string>
  {
    static std::string convert(const std::u8string &value)
    {
      return StringMaker<std::u8string_view>::convert(value);
    }
  };

  template <>
  struct StringMaker<const char8_t *>
  {
    static std::string convert(const char8_t *value)
    {
      return value ? StringMaker<std::u8string_view>::convert(value) : std::string {"{null string}"};
    }
  };

  template <>
  struct StringMaker<char8_t *> : StringMaker<const char8_t *>
  {
  };

  template <size_t N>
  struct StringMaker<char8_t[N]>
  {
    static std::string convert(const char8_t (&value)[N])
    {
      // A literal's array includes its terminator.
      return StringMaker<std::u8string_view>::convert(std::u8string_view {value, N > 0 && !value[N - 1] ? N - 1 : N});
    }
  };

  template <>
  struct StringMaker<char8_t>
  {
    static std::string convert(char8_t value)
    {
      return StringMaker<std::u8string_view>::convert(std::u8string_view {&value, 1});
    }
  };
}
