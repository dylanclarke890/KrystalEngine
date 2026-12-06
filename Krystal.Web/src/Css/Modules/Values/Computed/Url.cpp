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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Values/Computed/Url.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/UrlValue.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // Possible states/transitions:
  //
  // 1. empty (empty string)
  //      CSS:    [.specified = "", .resolved = "" ]
  //      Style:  [.resolved = ""]
  // 2. local (starts with #)
  //      CSS:    [.specified = "#foo", .resolved = "#foo"]
  //      Style:  [.resolved = "#foo"]
  // 3. relative, in stylesheet
  //      CSS:    [.specified = "foo/bar.png", .resolved = { stylesheet-base-url, "foo/bar.png" }]
  //      Style:  [.resolved = { stylesheet-base-url, "foo/bar.png" }]
  // 4. relative, in document with base-url
  //      CSS:    [.specified = "foo/bar.png", .resolved = { "foo/bar.png", document-base-url }]
  //      Style:  [.resolved = { document-base-url, "foo/bar.png" }]
  // 5. relative, in document without base-url
  //      CSS:    [.specified = "foo/bar.png", .resolved = null-url]
  //      Style:  [.resolved = "foo/bar.png"]

  css::computed::Url ToStyleWithScriptExecutionContext(const css::specified::Url &url,
                                                       const Document &context) noexcept
  {
    if (url.Resolved.IsNull())
    {
      return {
        .Resolved = context.CompleteUrl(url.Specified),
        .Modifiers = url.Modifiers,
      };
    }

    return {
      .Resolved = url.Resolved,
      .Modifiers = url.Modifiers,
    };
  }

  css::specified::Url ToCSS<css::computed::Url>::operator()(const css::computed::Url &url,
                                                            const RenderStyle &) noexcept
  {
    return {
      .Specified = url.Resolved.String(),
      .Resolved = url.Resolved,
      .Modifiers = url.Modifiers,
    };
  }

  css::computed::Url ToStyle<css::specified::Url>::operator()(const css::specified::Url &url,
                                                              const BuilderState &state) noexcept
  {
    return ToStyleWithScriptExecutionContext(url, state.GetDocument());
  }

  Ref<css::Value> CSSValueCreation<css::computed::Url>::operator()(css::ValuePool &, const RenderStyle &style,
                                                                   const css::computed::Url &value) noexcept
  {
    return css::UrlValue::Create(ConvertToCSS(value, style));
  }

  css::computed::Url CSSValueConversion<css::computed::Url>::operator()(BuilderState &state,
                                                                        const css::Value &value) noexcept
  {
    if (auto *url = RequiredDowncast<css::UrlValue>(state, value))
    {
      return ConvertToStyle(url->Url(), state);
    }
    return {.Resolved = net::Url {u8""}, .Modifiers = {}};
  }

  // MARK: - Serialisation

  void Serialiser<css::computed::Url>::operator()(StringBuilder &builder,
                                                  const css::SerialisationContext &context,
                                                  const RenderStyle &style,
                                                  const css::computed::Url &value) noexcept
  {
    css::Serialise(builder, context, ConvertToCSS(value, style));
  }
}
