/*
 * Copyright (C) 2007-2022 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Fonts/FontTechnology.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TraverseSubresourcesIn.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceHandle.hpp"

namespace krys::web
{
  class CachedFont;
  class Document;
  class FontLoadRequest;
}

namespace krys::web::css::specified
{
  // local( <family-name> )
  struct FontFaceSrcLocal : Function<keywords::Local, CSSOMStringAtom>
  {
  };

  // <url> [ format( <font-format> ) ]? [ tech( <font-tech># ) ]?
  /// @brief A font file, with its format (empty if not given) and technologies. It keeps the font loaded for
  /// it, so the rule that has it does.
  class FontFaceSrcUrl
  {
  private:
    Url _location;
    CSSOMString _format;
    List<FontTechnology> _technologies;
    // Not part of the value.
    mutable CachedResourceHandle<CachedFont> _cachedFont;

  public:
    /// @param location Resolved if it wasn't against a base URL.
    FontFaceSrcUrl(Url location, CSSOMString format, List<FontTechnology> technologies) noexcept;

    FontFaceSrcUrl(const FontFaceSrcUrl &other) noexcept;

    FontFaceSrcUrl(FontFaceSrcUrl &&other) noexcept;

    FontFaceSrcUrl &operator=(const FontFaceSrcUrl &other) noexcept;

    FontFaceSrcUrl &operator=(FontFaceSrcUrl &&other) noexcept;

    ~FontFaceSrcUrl() noexcept;

    KRYS_NODISCARD const Url &Location() const noexcept KRYS_LIFETIME_BOUND
    {
      return _location;
    }

    KRYS_NODISCARD const CSSOMString &Format() const noexcept KRYS_LIFETIME_BOUND
    {
      return _format;
    }

    KRYS_NODISCARD const List<FontTechnology> &Technologies() const noexcept KRYS_LIFETIME_BOUND
    {
      return _technologies;
    }

    /// @brief The font loaded for it, if there's one.
    KRYS_NODISCARD const CachedFont *LoadedFont() const noexcept
    {
      return _cachedFont.get();
    }

    /// @brief A request for the font file, or null if its format or technologies aren't supported.
    KRYS_NODISCARD RefPtr<FontLoadRequest>
      GetFontLoadRequest(web::Document &context,
                         bool isInitiatingElementInUserAgentShadowTree) const noexcept;

    KRYS_NODISCARD bool operator==(const FontFaceSrcUrl &other) const noexcept;
  };

  // <font-src-list> = <font-src>#
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-src
  struct FontFaceSources
  {
    CommaSeparated<SmallList<Variant<FontFaceSrcLocal, FontFaceSrcUrl>, 0>> Value;

    KRYS_NODISCARD bool operator==(const FontFaceSources &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(FontFaceSources, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FontFaceSources>
  {
    KRYS_NODISCARD Maybe<specified::FontFaceSources> operator()(TokenRange &, PropertyParserState &,
                                                                const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::FontFaceSrcUrl>
  {
    void operator()(StringBuilder &builder, const specified::FontFaceSrcUrl &value) noexcept;
  };

  template <>
  struct CollectDependencies<specified::FontFaceSrcUrl>
  {
    constexpr void operator()(ComputedStyleDependencies &, const specified::FontFaceSrcUrl &) noexcept
    {
    }
  };

  template <>
  struct MayDependOnBaseUrlIn<specified::FontFaceSrcUrl>
  {
    KRYS_NODISCARD bool operator()(const specified::FontFaceSrcUrl &value) const noexcept
    {
      return specified::MayDependOnBaseUrl(value.Location());
    }
  };

  template <>
  struct TraverseSubresourcesIn<specified::FontFaceSrcUrl>
  {
    KRYS_NODISCARD bool operator()(const Func<bool(const CachedResource &)> &handler,
                                   const specified::FontFaceSrcUrl &value) const noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::FontFaceSources);
