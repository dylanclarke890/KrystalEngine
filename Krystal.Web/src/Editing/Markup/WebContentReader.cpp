/*
 * Copyright (C) 2013-2017 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Editing/Markup/WebContentReader.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/DocumentFragment.hpp"
#include "Krystal.Web/Editing/Markup/Markup.hpp"
#include "Krystal.Web/Page/Frame.hpp"

namespace krys::web
{
  FrameWebContentReader::FrameWebContentReader(web::Frame &frame) noexcept : _frame(CreateWeakPtr(&frame))
  {
  }

  bool FrameWebContentReader::ShouldSanitize() const noexcept
  {
    auto *document = _frame->Document();
    krys_debug_assert(document);
    return document->OriginIdentifierForPasteboard() != ContentOrigin();
  }

  MSOListQuirks FrameWebContentReader::MSOListQuirksForMarkup() const noexcept
  {
    return ContentOrigin().empty() ? MSOListQuirks::CheckIfNeeded : MSOListQuirks::Disabled;
  }

  WebContentReader::WebContentReader(web::Frame &frame, dom::SimpleRange context,
                                     bool allowPlainText) noexcept
      : FrameWebContentReader(frame), _context(krys::move(context)), _allowPlainText(allowPlainText)
  {
  }

  WebContentReader::~WebContentReader() noexcept = default;

  void WebContentReader::AddFragment(Ref<DocumentFragment> &&newFragment) noexcept
  {
    if (!_fragment)
    {
      _fragment = krys::move(newFragment);
    }
    else
    {
      (void)_fragment->AppendChild(*newFragment);
    }
  }

  RefPtr<DocumentFragment> WebContentReader::TakeFragment() noexcept
  {
    return std::exchange(_fragment, nullptr);
  }

  bool WebContentReader::ReadFilePaths(const List<utf8_string> &paths) noexcept
  {
    if (paths.empty() || !Frame().Document())
    {
      return false;
    }

    for (auto &path : paths)
    {
      ReadFilePath(path);
    }

    return true;
  }

  bool WebContentReader::ReadFilePath(utf8_stringview path, utf8_stringview) noexcept
  {
    auto *document = Frame().Document();
    if (path.empty() || !document)
    {
      return false;
    }

    auto markup = UrlToMarkup(net::Url::FileUrlWithFileSystemPath(path).String(), path);
    AddFragment(CreateFragmentFromMarkup(*document, markup, u8"file://"));

    return true;
  }

  // FIXME: Preferring images' MIME types to their markup (preferMIMETypeForImages), with images on the
  // pasteboard.
  bool WebContentReader::ReadHTML(utf8_stringview markup) noexcept
  {
    auto *document = Frame().Document();
    if (!document)
    {
      return false;
    }

    AddFragment(CreateFragmentFromMarkup(*document, markup, {}));
    return true;
  }

  bool WebContentReader::ReadPlainText(utf8_stringview text) noexcept
  {
    if (!_allowPlainText)
    {
      return false;
    }

    AddFragment(CreateFragmentFromText(_context, text));

    _madeFragmentFromPlainText = true;
    return true;
  }

  bool WebContentReader::ReadUrl(const net::Url &, utf8_stringview) noexcept
  {
    return false;
  }

  // FIXME: Removing the attributes of subresource URLs that aren't HTTP or data URLs
  // (removeSubresourceURLAttributes), with URL attributes.
  // A paste event's text/html data is read with it.
  // @see https://w3c.github.io/clipboard-apis/#process-an-html-paste-event
  bool WebContentMarkupReader::ReadHTML(utf8_stringview markup) noexcept
  {
    auto *document = Frame().Document();
    if (!document)
    {
      return false;
    }

    // 1. Let new-data be a new DataTransferItem with drag data item kind set to Plain Unicode string, drag
    // data
    //    item type string set to text/html or application/xhtml+xml accordingly.
    // (The markup is the data of the paste's text/html item.)
    // 2. Extract the markup from clipboard-part and use the relevant parser to construct a DOM tree.
    // 3. If the markup's source URL is known, then resolve all relative URLs in HREF and SRC attributes using
    //    the source URL as base URL, and set the respective attributes to the resolved absolute URL.
    // (Skipped: the system clipboard's source URL isn't read; DIFFERENCES.md.)
    // 4. If the markup's origin is from a local application, then check whether there are references to local
    //    files and/or other parts of the OS clipboard's contents. ...
    // (Skipped: references to local files aren't replaced with cid: URLs; DIFFERENCES.md.)
    // 5. Serialize the processed DOM and update new-data with the resulting HTML code.
    // Markup from another origin is parsed, sanitized and serialized; the page's own is given as it wrote it.
    if (ShouldSanitize())
    {
      _markup = SanitizeMarkup(markup, document, MSOListQuirks::Disabled).value_or(utf8_string());
    }
    else
    {
      _markup = utf8_string(markup);
    }

    // 6. Add new-data to clipboard-event-data's items.
    return !_markup.empty();
  }
}
