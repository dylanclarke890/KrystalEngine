#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Fonts/FontTechnology.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TraverseSubresourcesIn.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceHandle.hpp"

namespace krys::web
{
  class CachedFont;
  class Document;
  class FontLoadRequest;
}

namespace krys::web::css::specified
{
  /// @grammar <url> [ format( <font-format> ) ]? [ tech( <font-tech># ) ]?
  /// @see https://drafts.csswg.org/css-fonts-4/#descdef-font-face-src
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
}

namespace krys::web::css::traits
{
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
