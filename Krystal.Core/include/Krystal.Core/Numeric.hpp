#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

namespace krys
{
  using std::byte;

  using int8 = int8_t;
  using int16 = int16_t;
  using int32 = int32_t;
  using int64 = int64_t;

  using uint8 = uint8_t;
  using uint16 = uint16_t;
  using uint32 = uint32_t;
  using uint64 = uint64_t;

  using char8 = char8_t;
  using char16 = char16_t;
  using char32 = char32_t;

  using uchar8 = char8_t;
  using uchar16 = char16_t;
  using uchar32 = char32_t;

  using wchar = wchar_t;

  using uchar = unsigned char;
  using ushort = unsigned short;
  using uint = unsigned int;
  using ulong = unsigned long;
  using ullong = unsigned long long;

  using schar = signed char;
  using sshort = signed short;
  using sint = signed int;
  using slong = signed long;
  using sllong = signed long long;

  using std::size_t;

  template <typename T>
  using Limits = std::numeric_limits<T>;
}
