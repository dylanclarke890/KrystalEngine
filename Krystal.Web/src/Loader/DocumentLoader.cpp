/*
 * Copyright (C) 2006-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2011 Google Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 * 3.  Neither the name of Apple Inc. ("Apple") nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Loader/DocumentLoader.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Types/SharedBuffer.hpp"
#include "Krystal.Net/DataUrlDecoder.hpp"
#include "Krystal.Web/Dom/Nodes/Algorithms/DocumentAlgorithms.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/FileApi/BlobUrlStore.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Loader/FrameLoader.hpp"
#include "Krystal.Web/Loader/FrameLoaderClient.hpp"
#include "Krystal.Web/Loader/Icons/IconLoader.hpp"
#include "Krystal.Web/Loader/Icons/LinkIconCollector.hpp"
#include "Krystal.Web/Loader/LoaderStrategy.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Platform/PlatformStrategies.hpp"

namespace krys::web
{
  DocumentLoader::DocumentLoader(net::ResourceRequest &&request,
                                 Maybe<SubstituteData> &&substituteData) noexcept
      : _request(krys::move(request)), _substituteData(krys::move(substituteData))
  {
  }

  DocumentLoader::~DocumentLoader() noexcept = default;

  Ref<DocumentLoader> DocumentLoader::Create(net::ResourceRequest &&request,
                                             Maybe<SubstituteData> &&substituteData) noexcept
  {
    return AdoptRef(*new DocumentLoader(krys::move(request), krys::move(substituteData)));
  }

  void DocumentLoader::AttachToFrame(web::Frame &frame) noexcept
  {
    _frame = CreateWeakPtr(&frame);
    _writer.SetFrame(frame);
  }

  void DocumentLoader::DetachFromFrame() noexcept
  {
    // Detached, the loader tells no one it stopped.
    _frame = nullptr;
    StopLoading();
    StopLoadingIcons();
  }

  void DocumentLoader::StartIconLoading() noexcept
  {
    RefPtr<web::Frame> frame = ShareRefPtr(_frame.get());
    auto *document = frame ? frame->Document() : nullptr;
    if (!document || !document->GetSettings().IconLoadingEnabled)
    {
      return;
    }

    if (document->GetUrl().IsEmpty() || document->GetUrl().ProtocolIsAbout())
    {
      return;
    }

    auto icons = CollectLinkIcons(*document);
    if (icons.empty() && document->GetUrl().ProtocolIsInHttpFamily())
    {
      icons.push_back({document->CompleteUrl(u8"/favicon.ico"), {}, null});
    }
    if (icons == _linkIcons)
    {
      return;
    }
    _linkIcons = icons;

    // The client may decide at once, or later.
    List<LinkIconLoadDecision> decisions;
    decisions.reserve(icons.size());
    for (const auto &icon : icons)
    {
      auto identifier = _nextIconLoadIdentifier++;
      _iconsPendingLoadDecision.emplace(identifier, icon);
      decisions.push_back({icon, identifier});
    }
    Ref<DocumentLoader> protectedThis = ShareRef(*this);
    frame->Loader().Client().GetLoadDecisionForIcons(decisions);
  }

  void DocumentLoader::DidGetLoadDecisionForIcon(bool decision, uint64 loadIdentifier,
                                                 Func<void(const SharedBuffer *)> completionHandler) noexcept
  {
    auto pending = _iconsPendingLoadDecision.find(loadIdentifier);
    // Not to load, or the loads stopped while the decision was pending: there's no load to perform.
    if (!decision || !_frame || pending == _iconsPendingLoadDecision.end())
    {
      if (pending != _iconsPendingLoadDecision.end())
      {
        _iconsPendingLoadDecision.erase(pending);
      }
      completionHandler(nullptr);
      return;
    }
    auto icon = krys::move(pending->second);
    _iconsPendingLoadDecision.erase(pending);

    auto iconLoader = IconLoader::Create(*this, krys::move(icon.Url));
    _iconLoaders.emplace_back(iconLoader, krys::move(completionHandler));
    iconLoader->StartLoading();
  }

  void DocumentLoader::FinishedLoadingIcon(IconLoader &loader, const SharedBuffer *data) noexcept
  {
    auto found =
      std::ranges::find_if(_iconLoaders, [&](const auto &entry) { return entry.first.get() == &loader; });
    if (found == _iconLoaders.end())
    {
      return;
    }
    auto completionHandler = krys::move(found->second);
    _iconLoaders.erase(found);
    completionHandler(data);
  }

  void DocumentLoader::StopLoadingIcons() noexcept
  {
    _iconsPendingLoadDecision.clear();
    auto iconLoaders = std::exchange(_iconLoaders, {});
    for (auto &[iconLoader, completionHandler] : iconLoaders)
    {
      iconLoader->StopLoading();
      completionHandler(nullptr);
    }
  }

  const net::Url &DocumentLoader::DocumentUrl() const noexcept
  {
    if (_substituteData && !_substituteData->ResponseUrl().IsNull())
    {
      return _substituteData->ResponseUrl();
    }
    if (!_response.IsNull())
    {
      return _response.Url();
    }
    return _request.Url();
  }

  void DocumentLoader::StartLoadingMainResource() noexcept
  {
    RefPtr<web::Frame> frame = ShareRefPtr(_frame.get());
    if (!frame)
    {
      return;
    }

    _isLoadingMainResource = true;
    _isStopping = false;

    // The main resource arrives as a networking task, whoever loads it.
    auto finish = [weakThis = CreateWeakPtr(this)](LoadResult &&result)
    {
      html::EventLoop::Current().QueueTask(html::TaskSource::Networking,
                                           [weakThis, result = krys::move(result)]() mutable
                                           {
                                             RefPtr<DocumentLoader> loader = ShareRefPtr(weakThis.get());
                                             if (!loader || !loader->_isLoadingMainResource)
                                             {
                                               return;
                                             }
                                             if (!result)
                                             {
                                               loader->MainReceivedError(net::ResourceError(result.error()));
                                               return;
                                             }
                                             loader->ContinueAfterMainResourceLoad(
                                               krys::move(result->Response), result->Data->GetSpan());
                                           });
    };

    // Substitute data: the host's content, in place of the URL's.
    if (_substituteData)
    {
      auto &content = _substituteData->Content();
      auto data = SharedBuffer::Create(
        Span<const uint8>(reinterpret_cast<const uint8 *>(content.data()), content.size()));
      finish(LoadedResource {.Response = net::ResourceResponse(DocumentUrl(), _substituteData->MimeType(),
                                                               static_cast<int64>(content.size()), u8"UTF-8"),
                             .Data = krys::move(data)});
      return;
    }

    auto &url = _request.Url();

    // about:blank, and the other about: URLs, are empty documents.
    if (url.ProtocolIsAbout())
    {
      finish(LoadedResource {.Response = net::ResourceResponse(url, u8"text/html", 0, u8"UTF-8"),
                             .Data = SharedBuffer::Create(Span<const uint8>())});
      return;
    }

    // Data URLs are decoded here, rather than by the host.
    if (url.ProtocolIsData())
    {
      auto decoded = net::data_url_decoder::Decode(url);
      if (!decoded)
      {
        finish(Unexpected<net::ResourceError>(
          net::ResourceError(utf8_string(ErrorDomainWebInternal), 0, url, u8"Invalid data URL")));
        return;
      }
      auto size = static_cast<int64>(decoded->Data.size());
      finish(LoadedResource {.Response = net::ResourceResponse(url, krys::move(decoded->MimeType), size,
                                                               krys::move(decoded->Charset)),
                             .Data = SharedBuffer::Create(krys::move(decoded->Data))});
      return;
    }

    // Blob URLs read the blob their entry in the blob URL store is for.
    if (url.ProtocolIsBlob())
    {
      auto response = BlobUrlStore::Fetch(url);
      if (!response)
      {
        finish(Unexpected<net::ResourceError>(
          net::ResourceError(utf8_string(ErrorDomainWebInternal), 0, url, u8"Invalid blob URL")));
        return;
      }
      auto size = static_cast<int64>(response->Data->Size());
      finish(LoadedResource {.Response = net::ResourceResponse(url, krys::move(response->MimeType), size,
                                                               krys::move(response->Charset)),
                             .Data = krys::move(response->Data)});
      return;
    }

    auto *loaderStrategy = PlatformStrategies::Singleton().GetLoaderStrategy();
    if (!loaderStrategy)
    {
      finish(Unexpected<net::ResourceError>(
        net::ResourceError(utf8_string(ErrorDomainWebInternal), 0, url, u8"No loader strategy")));
      return;
    }

    ResourceLoaderOptions options;
    loaderStrategy->LoadResource(*frame, _request, options, krys::move(finish));
  }

  void DocumentLoader::StopLoading() noexcept
  {
    if (!_isLoadingMainResource || _isStopping)
    {
      return;
    }

    // The data, if it arrives, is dropped.
    _isStopping = true;
    _isLoadingMainResource = false;
    if (RefPtr<web::Frame> frame = ShareRefPtr(_frame.get()))
    {
      net::ResourceError cancelled(utf8_string(ErrorDomainWebInternal), 0, _request.Url(), u8"Cancelled",
                                   net::ResourceError::Type::Cancellation);
      _mainDocumentError = cancelled;
      Ref<DocumentLoader> protectedThis = ShareRef(*this);
      frame->Loader().ReceivedMainResourceError(*this, cancelled);
    }
  }

  void DocumentLoader::MainReceivedError(net::ResourceError &&error) noexcept
  {
    _isLoadingMainResource = false;
    _mainDocumentError = krys::move(error);
    if (RefPtr<web::Frame> frame = ShareRefPtr(_frame.get()))
    {
      Ref<DocumentLoader> protectedThis = ShareRef(*this);
      frame->Loader().ReceivedMainResourceError(*this, _mainDocumentError);
    }
  }

  void DocumentLoader::ContinueAfterMainResourceLoad(net::ResourceResponse &&response,
                                                     Span<const uint8> data) noexcept
  {
    _response = krys::move(response);

    CommitLoad(data);
  }

  void DocumentLoader::CommitLoad(Span<const uint8> data) noexcept
  {
    RefPtr<web::Frame> frame = ShareRefPtr(_frame.get());
    if (!frame)
    {
      return;
    }

    Ref<DocumentLoader> protectedThis = ShareRef(*this);
    frame->Loader().CommitProvisionalLoad();
    // The old document's unload handlers may have started another load, which stopped this one.
    if (frame->Loader().GetDocumentLoader() != this)
    {
      return;
    }
    _committed = true;

    _writer.SetMimeType(_response.MimeType());
    if (!_writer.Begin(DocumentUrl()))
    {
      _isLoadingMainResource = false;
      return;
    }
    if (RefPtr<web::Document> document = ShareRefPtr(frame->Document()))
    {
      document->SetLastModified(_response.LastModified());
      // The Content-Language header's first language is the document's language until a content-language
      // pragma sets one, as Chrome takes it.
      auto contentLanguage = _response.HttpHeaderField(u8"Content-Language");
      contentLanguage = contentLanguage.substr(0, contentLanguage.find(u8','));
      while (!contentLanguage.empty() && text::IsASCIIWhitespace(contentLanguage.front()))
      {
        contentLanguage.remove_prefix(1);
      }
      while (!contentLanguage.empty() && text::IsASCIIWhitespace(contentLanguage.back()))
      {
        contentLanguage.remove_suffix(1);
      }
      if (!contentLanguage.empty())
      {
        document->SetContentLanguage(DOMString(contentLanguage));
      }
    }
    _writer.AddData(data);

    // The data is all there.
    _isLoadingMainResource = false;
    _writer.End();
    frame->Loader().FinishedLoading(*this);
  }

  void DocumentLoader::CommitInitialEmptyDocument() noexcept
  {
    _committed = true;
    _response = net::ResourceResponse(net::Url(u8"about:blank"), u8"text/html", 0, u8"UTF-8");
    _writer.SetMimeType(u8"text/html");
    if (!_writer.Begin(net::Url(u8"about:blank")))
    {
      return;
    }
    _writer.End();

    // https://html.spec.whatwg.org/multipage/document-sequences.html#creating-a-new-browsing-context
    // 26. Completely finish loading document.
    // (The document is never parsed, so its readiness is "complete", and it gets no load event.)
    if (RefPtr<web::Document> document = ShareRefPtr(_frame ? _frame->Document() : nullptr))
    {
      dom::DocumentAlgorithms::UpdateCurrentDocumentReadiness(*document, html::DocumentReadyState::Complete);
    }
  }
}
