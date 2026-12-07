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

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontTechnology.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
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
  using FontFaceSrcLocal = FunctionNotation<ValueId::Local, CSSOMStringAtom>;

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
  using FontFaceSources = CommaSeparatedList<Variant<FontFaceSrcLocal, FontFaceSrcUrl>>;
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::FontFaceSrcUrl>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::FontFaceSrcUrl &value) noexcept;
  };

  template <>
  struct ComputedStyleDependenciesCollector<specified::FontFaceSrcUrl>
  {
    constexpr void operator()(ComputedStyleDependencies &, const specified::FontFaceSrcUrl &) noexcept
    {
    }
  };

  template <>
  struct ValueChildrenVisitor<specified::FontFaceSrcUrl>
  {
    KRYS_NODISCARD constexpr IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &,
                                                        const specified::FontFaceSrcUrl &) noexcept
    {
      return IterationStatus::Continue;
    }
  };

  template <>
  struct BaseUrlDependency<specified::FontFaceSrcUrl>
  {
    KRYS_NODISCARD bool operator()(const specified::FontFaceSrcUrl &value) const noexcept
    {
      return specified::MayDependOnBaseUrl(value.Location());
    }
  };

  template <>
  struct SubresourceTraversal<specified::FontFaceSrcUrl>
  {
    KRYS_NODISCARD bool operator()(const Func<bool(const CachedResource &)> &handler,
                                   const specified::FontFaceSrcUrl &value) const noexcept;
  };

  // Instantiated in FontFaceSources.cpp.
  extern template class TypedValue<specified::FontFaceSources>;
}
