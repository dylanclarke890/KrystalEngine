/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontFamilyName.hpp"
#include "Krystal.Web/CSS/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontFamily.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include <iterator>

namespace krys::web::css::computed
{
  enum class FontFamilyKind : bool
  {
    Specified,
    Generic,
  };

  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-family
  struct SingleFontFamily
  {
    CSSOMStringAtom Value;

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      using namespace generic_font_family_names;

      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      // <generic-family>
      if (Value == CursiveFamily())
      {
        return visitor(keywords::Cursive {});
      }
      if (Value == FantasyFamily())
      {
        return visitor(keywords::Fantasy {});
      }
      if (Value == MonospaceFamily())
      {
        return visitor(keywords::Monospace {});
      }
      if (Value == MathFamily())
      {
        return visitor(keywords::Math {});
      }
      if (Value == SansSerifFamily())
      {
        return visitor(keywords::SansSerif {});
      }
      if (Value == SerifFamily())
      {
        return visitor(keywords::Serif {});
      }
      if (Value == SystemUiFamily())
      {
        return visitor(keywords::SystemUi {});
      }
      // <family-name>
      return visitor(FontFamilyName {Value});
    }

    KRYS_NODISCARD bool operator==(const SingleFontFamily &) const noexcept = default;
  };

  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-family
  struct FontFamily
  {
  private:
    List<CSSOMStringAtom> _families;
    FontFamilyKind _firstFontKind {FontFamilyKind::Generic};

  public:
    FontFamily(List<CSSOMStringAtom> &&families, FontFamilyKind firstFontKind) noexcept
        : _families {krys::move(families)}, _firstFontKind {firstFontKind}
    {
    }

    FontFamily(List<CSSOMStringAtom> &&families, bool isSpecifiedFont) noexcept
        : FontFamily {krys::move(families),
                      isSpecifiedFont ? FontFamilyKind::Specified : FontFamilyKind::Generic}
    {
    }

    FontFamily(CSSOMStringAtom family, FontFamilyKind firstFontKind) noexcept
        : FontFamily {List<CSSOMStringAtom> {krys::move(family)}, firstFontKind}
    {
    }

    class const_iterator
    {
    public:
      using inner_iterator = List<CSSOMStringAtom>::const_iterator;
      using iterator_category = std::forward_iterator_tag;
      using value_type = SingleFontFamily;
      using difference_type = std::ptrdiff_t;

    private:
      inner_iterator _it;

    public:
      const_iterator() noexcept = default;

      const_iterator(inner_iterator it) noexcept : _it {krys::move(it)}
      {
      }

      KRYS_NODISCARD value_type operator*() const noexcept
      {
        return SingleFontFamily {*_it};
      }

      const_iterator &operator++() noexcept
      {
        ++_it;
        return *this;
      }

      const_iterator operator++(int) noexcept
      {
        auto result = *this;
        ++(*this);
        return result;
      }

      KRYS_NODISCARD bool operator==(const const_iterator &) const noexcept = default;
    };

    KRYS_NODISCARD const_iterator begin() const noexcept KRYS_LIFETIME_BOUND
    {
      return const_iterator(_families.begin());
    }

    KRYS_NODISCARD const_iterator end() const noexcept KRYS_LIFETIME_BOUND
    {
      return const_iterator(_families.end());
    }

    KRYS_NODISCARD uint32 size() const noexcept
    {
      return static_cast<uint32>(_families.size());
    }

    KRYS_NODISCARD SingleFontFamily First() const noexcept
    {
      return SingleFontFamily {_families.front()};
    }

    KRYS_NODISCARD SingleFontFamily Last() const noexcept
    {
      return SingleFontFamily {_families.back()};
    }

    KRYS_NODISCARD List<CSSOMStringAtom> &ToPlatform() noexcept KRYS_LIFETIME_BOUND
    {
      return _families;
    }

    KRYS_NODISCARD const List<CSSOMStringAtom> &ToPlatform() const noexcept KRYS_LIFETIME_BOUND
    {
      return _families;
    }

    KRYS_NODISCARD List<CSSOMStringAtom> TakePlatform() noexcept
    {
      return krys::move(_families);
    }

    KRYS_NODISCARD FontFamilyKind FirstFontKind() const noexcept
    {
      return _firstFontKind;
    }

    KRYS_NODISCARD bool IsSpecifiedFont() const noexcept
    {
      return _firstFontKind == FontFamilyKind::Specified;
    }

    KRYS_NODISCARD bool operator==(const FontFamily &) const noexcept = default;
  };

  KRYS_NODISCARD inline FontFamily InitialFontFamily() noexcept
  {
    return {generic_font_family_names::StandardFamily(), FontFamilyKind::Generic};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::FontFamily> : SerialiseSeparated<ValueSeparator::Comma>
  {
  };

  template <>
  struct ToComputed<computed::FontFamily>
  {
    KRYS_NODISCARD computed::FontFamily operator()(const specified::FontFamily &) noexcept;
  };

  template <>
  struct Shape<computed::FontFamily> : RangeShape
  {
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::SingleFontFamily> : VariantShape
  {
  };
}
