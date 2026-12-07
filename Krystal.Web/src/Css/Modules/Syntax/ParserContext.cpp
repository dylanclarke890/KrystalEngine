/*
 * Copyright (C) 2018-2023 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/Dom/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/Page/Settings.hpp"

namespace krys::web::css
{
  namespace
  {
    void ApplyUASheetBehaviorsToContext(ParserContext &context) noexcept
    {
      context.cssInternalAutoBaseParsingEnabled = true;
    }
  }

  const ParserContext &StrictParserContext() noexcept
  {
    static MainThreadNeverDestroyed<ParserContext> strictContext(ParserMode::HTMLStandard);
    return strictContext;
  }

  const ParserContext &UASheetParserContext() noexcept
  {
    static MainThreadNeverDestroyed<ParserContext> uaSheetContext(ParserMode::UASheet);
    return uaSheetContext;
  }

  ParserContext::ParserContext(ParserMode mode, net::Url baseUrl) noexcept
      : BaseUrl(krys::move(baseUrl)), Mode(mode)
  {
    if (IsUASheetBehavior(mode))
    {
      ApplyUASheetBehaviorsToContext(*this);
    }
  }

  ParserContext::ParserContext(const Document &document) noexcept : ParserContext(document.CssParserContext())
  {
  }

  ParserContext::ParserContext(const Document &document, const net::Url &sheetBaseUrl,
                               utf8_stringview charset) noexcept
      : ParserContext(ParserMode::HTMLStandard)
  {
    BaseUrl = sheetBaseUrl.IsNull() ? document.BaseUrl() : sheetBaseUrl;
    Charset = charset;
    Mode = document.InQuirksMode() ? ParserMode::HTMLQuirks : ParserMode::HTMLStandard;
    IsHTMLDocument = Is<HTMLDocument>(document);

    PropertySettings = css::PropertySettings(document.GetSettings());
    // FIXME: The media text track display quirk, once documents have quirks.
  }

  void ParserContext::SetUASheetMode() noexcept
  {
    Mode = ParserMode::UASheet;
    ApplyUASheetBehaviorsToContext(*this);
  }

  size_t ParserContext::Hash() const noexcept
  {
    uint32 bits = static_cast<uint32>(IsHTMLDocument) << 0
                  | static_cast<uint32>(cssInternalAutoBaseParsingEnabled) << 1
                  | static_cast<uint32>(webkitMediaTextTrackDisplayQuirkEnabled) << 2;
    return krys::CombineFastHashes(BaseUrl, Charset, PropertySettings, Mode, bits);
  }
}
