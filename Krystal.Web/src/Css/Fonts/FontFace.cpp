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

#include "Krystal.Web/Css/Fonts/FontFace.hpp"
#include "Krystal.Web/Css/CSSOM/Rule.hpp"
#include "Krystal.Web/Css/Fonts/Computed/FontDisplay.hpp"
#include "Krystal.Web/Css/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/Css/Fonts/FontFaceSource.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontRanges.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/Fonts/FontCache.hpp"
#include "Krystal.Web/Graphics/Fonts/FontCreationContext.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDescription.hpp"
#include <algorithm>
#include <utility>

namespace krys::web::css
{
  namespace
  {
    constexpr MonotonicTime::duration InfinitePeriod = MonotonicTime::duration::max();
  }

  template <typename TFunc>
  void CSSFontFace::IterateClients(TFunc callback) noexcept
  {
    auto clients = _clients;
    for (auto &client : clients)
    {
      if (auto *liveClient = client.get())
      {
        callback(*liveClient);
      }
    }
  }

  Ref<CSSFontFace> CSSFontFace::Create(CSSFontSelector &fontSelector, FontFaceRule *cssConnection,
                                       bool isLocalFallback) noexcept
  {
    auto result = AdoptRef(*new CSSFontFace(cssConnection, isLocalFallback));
    result->AddClient(fontSelector.FontFaceClient());
    return result;
  }

  CSSFontFace::CSSFontFace(FontFaceRule *connection, bool isLocalFallback) noexcept
      : _cssConnection(ShareRefPtr(connection)), _isLocalFallback(isLocalFallback),
        _timeoutTimer(*this, &CSSFontFace::TimeoutFired)
  {
  }

  CSSFontFace::~CSSFontFace() noexcept = default;

  FontFaceRule *CSSFontFace::CssConnection() const noexcept
  {
    return _cssConnection.get();
  }

  void CSSFontFace::SetFamily(StringAtom family) noexcept
  {
    auto oldFamily = std::exchange(_family, krys::move(family));

    IterateClients([&](CSSFontFaceClient &client) { client.FontFamilyChanged(*this, oldFamily); });
  }

  void CSSFontFace::SetWeight(FontSelectionRange weight) noexcept
  {
    if (_fontSelectionCapabilities.Weight == weight)
    {
      return;
    }

    _fontSelectionCapabilities.Weight = weight;

    IterateClients([&](CSSFontFaceClient &client) { client.FontPropertyChanged(*this); });
  }

  void CSSFontFace::SetWidth(FontSelectionRange width) noexcept
  {
    if (_fontSelectionCapabilities.Width == width)
    {
      return;
    }

    _fontSelectionCapabilities.Width = width;

    IterateClients([&](CSSFontFaceClient &client) { client.FontPropertyChanged(*this); });
  }

  void CSSFontFace::SetSlope(FontSelectionRange slope) noexcept
  {
    if (_fontSelectionCapabilities.Slope == slope)
    {
      return;
    }

    _fontSelectionCapabilities.Slope = slope;

    IterateClients([&](CSSFontFaceClient &client) { client.FontPropertyChanged(*this); });
  }

  void CSSFontFace::SetUnicodeRanges(List<UnicodeRange> ranges) noexcept
  {
    if (_ranges == ranges)
    {
      return;
    }

    _ranges = krys::move(ranges);

    IterateClients([&](CSSFontFaceClient &client) { client.FontPropertyChanged(*this); });
  }

  void CSSFontFace::SetFeatureSettings(FontFeatureSettings settings) noexcept
  {
    if (_featureSettings == settings)
    {
      return;
    }

    _featureSettings = krys::move(settings);

    IterateClients([&](CSSFontFaceClient &client) { client.FontPropertyChanged(*this); });
  }

  void CSSFontFace::SetSizeAdjust(float sizeAdjust) noexcept
  {
    if (_sizeAdjust == sizeAdjust)
    {
      return;
    }

    _sizeAdjust = sizeAdjust;

    IterateClients([&](CSSFontFaceClient &client) { client.FontPropertyChanged(*this); });
  }

  void CSSFontFace::SetDisplay(css::computed::FontDisplay loadingBehavior) noexcept
  {
    if (_loadingBehavior == loadingBehavior)
    {
      return;
    }

    _loadingBehavior = loadingBehavior;

    IterateClients([&](CSSFontFaceClient &client) { client.FontPropertyChanged(*this); });
  }

  bool CSSFontFace::RangesMatchCodePoint(char32 character) const noexcept
  {
    if (_ranges.empty())
    {
      return true;
    }

    return std::ranges::any_of(_ranges, [character](const UnicodeRange &range)
                               { return range.From <= character && character <= range.To; });
  }

  void CSSFontFace::FontLoadEventOccurred() noexcept
  {
    // If the font is already in the cache, CSSFontFaceSource may report it's loaded before it is added here
    // as a source. Let's not pump the state machine until we've got all our sources. font() and load() are
    // smart enough to act correctly when a source is failed or succeeded before we have asked it to load.
    if (_sourcesPopulated)
    {
      Pump(ExternalResourceDownloadPolicy::Forbid);
    }

    IterateClients([&](CSSFontFaceClient &client) { client.FontLoaded(*this); });
  }

  void CSSFontFace::TimeoutFired() noexcept
  {
    Ref<CSSFontFace> protectedThis = ShareRef(*this);

    switch (GetStatus())
    {
      case Status::Loading: SetStatus(Status::TimedOut); break;
      case Status::TimedOut:
        // Cancelling the network request here could lead to a situation where a site's font never gets
        // shown as the user navigates around to different pages on the site. This would occur if the
        // download always takes longer than the timeout (even though the user may spend substantial time
        // on each page). Therefore, we shouldn't cancel the network request here, but should use the
        // loading infrastructure's timeout policies instead.
        SetStatus(Status::Failure);
        break;
      default: krys_debug_assert(false); break;
    }

    FontLoadEventOccurred();
  }

  bool CSSFontFace::ComputeFailureState() const noexcept
  {
    if (GetStatus() == Status::Failure)
    {
      return true;
    }
    return std::ranges::all_of(_sources, [](const UniquePtr<CSSFontFaceSource> &source)
                               { return source->GetStatus() == CSSFontFaceSource::Status::Failure; });
  }

  void CSSFontFace::AddClient(CSSFontFaceClient &client) noexcept
  {
    _clients.push_back(CreateWeakPtr(&client));
  }

  void CSSFontFace::RemoveClient(CSSFontFaceClient &client) noexcept
  {
    auto found = std::ranges::find_if(_clients, [&](const WeakPtr<CSSFontFaceClient> &existing)
                                      { return existing.get() == &client; });
    krys_debug_assert(found != _clients.end());
    if (found != _clients.end())
    {
      _clients.erase(found);
    }
  }

  void CSSFontFace::AdoptSource(UniquePtr<CSSFontFaceSource> &&source) noexcept
  {
    _sources.push_back(krys::move(source));

    // We should never add sources in the middle of loading.
    krys_debug_assert(!_sourcesPopulated);
  }

  CSSFontFace::FontLoadTiming CSSFontFace::GetFontLoadTiming() const noexcept
  {
    using namespace std::chrono_literals;

    switch (_loadingBehavior)
    {
      case css::computed::FontDisplay::Auto:
      case css::computed::FontDisplay::Block:    return {3s, InfinitePeriod};
      case css::computed::FontDisplay::Swap:     return {0s, InfinitePeriod};
      case css::computed::FontDisplay::Fallback: return {100ms, 3s};
      case css::computed::FontDisplay::Optional: return {100ms, 0s};
    }
    krys_assert_msg(false, "Not reached");
    return {3s, InfinitePeriod};
  }

  void CSSFontFace::SetStatus(Status newStatus) noexcept
  {
    switch (newStatus)
    {
      case Status::Pending:  krys_debug_assert(false); break;
      case Status::Loading:  krys_debug_assert(_status == Status::Pending); break;
      case Status::TimedOut: krys_debug_assert(_status == Status::Loading); break;
      case Status::Success:
      case Status::Failure:
        krys_debug_assert(_status == Status::Loading || _status == Status::TimedOut);
        break;
    }

    IterateClients([&](CSSFontFaceClient &client) { client.FontStateChanged(*this, _status, newStatus); });

    _status = newStatus;

    auto timeouts = GetFontLoadTiming();
    auto blockPeriodTimeout = timeouts.BlockPeriod;
    auto swapPeriodTimeout = timeouts.SwapPeriod;

    // Transfer across 0-delay timers synchronously. Layouts/script may
    // take arbitrarily long time, and we shouldn't be in a 0-duration
    // state for an arbitrarily long time. Also it's necessary for
    // testing so we don't have a race with the font load.
    switch (newStatus)
    {
      case Status::Pending: krys_debug_assert(false); break;
      case Status::Loading:
        if (blockPeriodTimeout == MonotonicTime::duration::zero())
        {
          SetStatus(Status::TimedOut);
        }
        else if (blockPeriodTimeout != InfinitePeriod)
        {
          _timeoutTimer.StartOneShot(blockPeriodTimeout);
        }
        break;
      case Status::TimedOut:
        if (swapPeriodTimeout == MonotonicTime::duration::zero())
        {
          SetStatus(Status::Failure);
        }
        else if (swapPeriodTimeout != InfinitePeriod)
        {
          _timeoutTimer.StartOneShot(swapPeriodTimeout);
        }
        break;
      case Status::Success:
      case Status::Failure: _timeoutTimer.Stop(); break;
    }
  }

  void CSSFontFace::FontLoaded(CSSFontFaceSource &) noexcept
  {
    Ref<CSSFontFace> protectedThis = ShareRef(*this);

    FontLoadEventOccurred();
  }

  void CSSFontFace::OpportunisticallyStartFontDataUrlLoading() noexcept
  {
    // We don't want to go crazy here and blow the cache. Usually these data URLs are the first item in the
    // src: list, so let's just check that one.
    if (!_sources.empty())
    {
      _sources[0]->OpportunisticallyStartFontDataUrlLoading();
    }
  }

  size_t CSSFontFace::Pump(ExternalResourceDownloadPolicy policy) noexcept
  {
    if (GetStatus() == Status::Failure)
    {
      return 0;
    }

    size_t i;
    for (i = 0; i < _sources.size(); ++i)
    {
      auto &source = _sources[i];

      if (source->GetStatus() == CSSFontFaceSource::Status::Pending)
      {
        krys_debug_assert(_status == Status::Pending || _status == Status::Loading
                          || _status == Status::TimedOut);
        // This is a little tricky. After calling CSSFontFace::font(Forbid), a font must never fail later in
        // this turn of the runloop because the return value of CSSFontFace::font() shouldn't get nulled out
        // from under an existing FontRanges object. Remote fonts are all downloaded asynchronously, so this
        // isn't a problem for them because CSSFontFace::font() will always return the interstitial font.
        // However, local fonts may synchronously fail when you call load() on them. Therefore, we have to
        // call load() here in order to guarantee that, if the font synchronously fails, it happens now during
        // the first call to CSSFontFace::font() and the FontRanges object sees a consistent view of the
        // CSSFontFace. This means we eagerly create some internal font objects when they may not be needed,
        // but it seems that this behavior is a requirement of the design of FontRanges. FIXME: Perhaps
        // rethink this design.
        if (policy == ExternalResourceDownloadPolicy::Allow || !source->RequiresExternalResource())
        {
          if (policy == ExternalResourceDownloadPolicy::Allow && _status == Status::Pending)
          {
            SetStatus(Status::Loading);
          }
          source->Load();
        }
      }

      switch (source->GetStatus())
      {
        case CSSFontFaceSource::Status::Pending:
          krys_debug_assert(policy == ExternalResourceDownloadPolicy::Forbid);
          return i;
        case CSSFontFaceSource::Status::Loading:
          krys_debug_assert(_status == Status::Pending || _status == Status::Loading
                            || _status == Status::TimedOut || _status == Status::Failure);
          if (policy == ExternalResourceDownloadPolicy::Allow && _status == Status::Pending)
          {
            SetStatus(Status::Loading);
          }
          return i;
        case CSSFontFaceSource::Status::Success:
          krys_debug_assert(_status == Status::Pending || _status == Status::Loading
                            || _status == Status::TimedOut || _status == Status::Success
                            || _status == Status::Failure);
          if (_status == Status::Pending)
          {
            SetStatus(Status::Loading);
          }
          if (_status == Status::Loading || _status == Status::TimedOut)
          {
            SetStatus(Status::Success);
          }
          return i;
        case CSSFontFaceSource::Status::Failure:
          if (policy == ExternalResourceDownloadPolicy::Allow && _status == Status::Pending)
          {
            SetStatus(Status::Loading);
          }
          break;
      }
    }
    if (_sources.empty() && _status == Status::Pending)
    {
      SetStatus(Status::Loading);
    }
    if (_status == Status::Loading || _status == Status::TimedOut)
    {
      SetStatus(Status::Failure);
    }
    return _sources.size();
  }

  void CSSFontFace::Load() noexcept
  {
    Pump(ExternalResourceDownloadPolicy::Allow);
  }

  namespace
  {
    KRYS_NODISCARD FontVisibility GetVisibility(CSSFontFace::Status status,
                                                CSSFontFace::FontLoadTiming timing) noexcept
    {
      switch (status)
      {
        case CSSFontFace::Status::Pending:
          return timing.BlockPeriod == MonotonicTime::duration::zero() ? FontVisibility::Visible
                                                                       : FontVisibility::Invisible;
        case CSSFontFace::Status::Loading:  return FontVisibility::Invisible;
        case CSSFontFace::Status::TimedOut:
        case CSSFontFace::Status::Failure:
        case CSSFontFace::Status::Success:
        default:                            return FontVisibility::Visible;
      }
    }
  }

  RefPtr<Font> CSSFontFace::GetFont(const FontDescription &fontDescription, bool syntheticBold,
                                    bool syntheticItalic, ExternalResourceDownloadPolicy policy,
                                    const FontPaletteValues &fontPaletteValues,
                                    const RefPtr<FontFeatureValues> &fontFeatureValues) noexcept
  {
    if (ComputeFailureState())
    {
      return nullptr;
    }

    Ref<CSSFontFace> protectedThis = ShareRef(*this);

    // Our status is derived from the first non-failed source. However, this source may
    // return null from font(), which means we need to continue looping through the remainder
    // of the sources to try to find a font to use. These subsequent tries should not affect
    // our own state, though.
    size_t startIndex = Pump(policy);

    if (ComputeFailureState())
    {
      return nullptr;
    }

    for (size_t i = startIndex; i < _sources.size(); ++i)
    {
      auto &source = _sources[i];
      if (source->GetStatus() == CSSFontFaceSource::Status::Pending
          && (policy == ExternalResourceDownloadPolicy::Allow || !source->RequiresExternalResource()))
      {
        source->Load();
      }

      switch (source->GetStatus())
      {
        case CSSFontFaceSource::Status::Pending:
        case CSSFontFaceSource::Status::Loading:
        {
          FontVisibility visibility = GetVisibility(GetStatus(), GetFontLoadTiming());
          return Font::Create(FontCache::Singleton().LastResortFallbackFont(fontDescription)->Instance(),
                              {.IsInterstitial = true, .Visibility = visibility});
        }
        case CSSFontFaceSource::Status::Success:
        {
          FontCreationContext fontCreationContext {_featureSettings, _fontSelectionCapabilities,
                                                   fontPaletteValues, fontFeatureValues, _sizeAdjust};
          if (auto result =
                source->GetFont(fontDescription, syntheticBold, syntheticItalic, fontCreationContext))
          {
            return result;
          }
          break;
        }
        case CSSFontFaceSource::Status::Failure: break;
      }
    }

    return nullptr;
  }

  bool CSSFontFace::Purgeable() const noexcept
  {
    return CssConnection() && _mayBePurged;
  }

  void CSSFontFace::UpdateStyleIfNeeded() noexcept
  {
    IterateClients([&](CSSFontFaceClient &client) { client.UpdateStyleIfNeeded(*this); });
  }

  void CSSFontFace::SetErrorState() noexcept
  {
    switch (_status)
    {
      case Status::Pending: SetStatus(Status::Loading); break;
      case Status::Success: krys_debug_assert(false); break;
      case Status::Failure: return;
      default:              break;
    }

    SetStatus(Status::Failure);
  }
}
