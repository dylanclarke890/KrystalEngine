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

#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFaceSources.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Markup.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Fonts/WebFonts/WebFontData.hpp"
#include "Krystal.Web/Loader/Cache/CachedFont.hpp"
#include "Krystal.Web/Loader/Cache/CachedFontLoadRequest.hpp"

namespace krys::web::css::specified
{
  FontFaceSrcUrl::FontFaceSrcUrl(Url location, CSSOMString format, List<FontTechnology> technologies) noexcept
      : _location(Resolve(krys::move(location))), _format(krys::move(format)),
        _technologies(krys::move(technologies))
  {
  }

  FontFaceSrcUrl::FontFaceSrcUrl(const FontFaceSrcUrl &other) noexcept = default;

  FontFaceSrcUrl::FontFaceSrcUrl(FontFaceSrcUrl &&other) noexcept = default;

  FontFaceSrcUrl &FontFaceSrcUrl::operator=(const FontFaceSrcUrl &other) noexcept = default;

  FontFaceSrcUrl &FontFaceSrcUrl::operator=(FontFaceSrcUrl &&other) noexcept = default;

  FontFaceSrcUrl::~FontFaceSrcUrl() noexcept = default;

  RefPtr<FontLoadRequest>
    FontFaceSrcUrl::GetFontLoadRequest(web::Document &context,
                                       bool isInitiatingElementInUserAgentShadowTree) const noexcept
  {
    if (_cachedFont)
    {
      return CachedFontLoadRequest::Create(*_cachedFont);
    }

    if (_format.empty())
    {
      // In order to avoid conflicts with the old WinIE style of font-face, if there is no format specified,
      // we check to see if the URL ends with .eot. We will not try to load those.
      auto lastPathComponent = _location.Resolved.LastPathComponent();
      constexpr utf8_stringview eot = u8".eot";
      if (lastPathComponent.size() >= eot.size()
          && text::IsASCIICaselessEqual(lastPathComponent.substr(lastPathComponent.size() - eot.size()), eot)
          && !_location.Resolved.ProtocolIsData())
      {
        return nullptr;
      }
    }
    else
    {
      if (!WebFontData::SupportsFormat(_format))
      {
        return nullptr;
      }
    }

    for (auto technology : _technologies)
    {
      if (!WebFontData::SupportsTechnology(technology))
      {
        return nullptr;
      }
    }

    RefPtr<FontLoadRequest> request =
      context.GetFontLoadRequest(_location.Resolved.String(), isInitiatingElementInUserAgentShadowTree);
    if (auto *cachedRequest = DynamicDowncast<CachedFontLoadRequest>(request.get()))
    {
      _cachedFont = &cachedRequest->GetCachedFont();
    }

    return request;
  }

  bool FontFaceSrcUrl::operator==(const FontFaceSrcUrl &other) const noexcept
  {
    return _location == other._location && _format == other._format && _technologies == other._technologies;
  }
}

namespace krys::web::css
{
  void Serialiser<specified::FontFaceSrcUrl>::operator()(StringBuilder &builder,
                                                         const SerialisationContext &context,
                                                         const specified::FontFaceSrcUrl &value) noexcept
  {
    Serialise(builder, context, value.Location());

    if (!value.Format().empty())
    {
      builder.Append(u8" format(");
      SerialiseString(value.Format(), builder);
      builder.Append(u8')');
    }
    const auto &technologies = value.Technologies();
    if (!technologies.empty())
    {
      builder.Append(u8" tech(");
      for (size_t i = 0uz; i < technologies.size(); ++i)
      {
        if (i)
        {
          builder.Append(u8", ");
        }
        builder.Append(CssTextFromFontTech(technologies[i]));
      }
      builder.Append(u8')');
    }
  }

  bool SubresourceTraversal<specified::FontFaceSrcUrl>::operator()(
    const Func<bool(const CachedResource &)> &handler, const specified::FontFaceSrcUrl &value) const noexcept
  {
    const auto *font = value.LoadedFont();
    return font && handler(*font);
  }

  template class TypedValue<specified::FontFaceSources>;
}
