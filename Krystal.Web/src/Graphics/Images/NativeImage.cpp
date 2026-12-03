/*
 * Copyright (C) 2020-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Colour/ColourTypes.hpp"
#include "Krystal.Colour/ColourUtilities.hpp"
#include "Krystal.Image/Bitmap.hpp"
#include "Krystal.Web/Graphics/Images/ExternalImage.hpp"
#include "Krystal.Web/Graphics/RenderingResourceObserver.hpp"
#include <algorithm>

namespace krys::web
{
  RefPtr<NativeImage> NativeImage::Create(RefPtr<const img::Bitmap> bitmap) noexcept
  {
    if (!bitmap)
    {
      return nullptr;
    }

    const auto size = bitmap->Size();
    const auto alpha = bitmap->Alpha();
    return AdoptRef(*new NativeImage(krys::move(bitmap), nullptr, size, alpha));
  }

  Ref<NativeImage> NativeImage::Create(Ref<ExternalImage> external, const SizeI &size,
                                       AlphaPremultiplication alpha) noexcept
  {
    return AdoptRef(*new NativeImage(nullptr, krys::move(external), size, alpha));
  }

  NativeImage::NativeImage(RefPtr<const img::Bitmap> bitmap, RefPtr<ExternalImage> external,
                           const SizeI &size, AlphaPremultiplication alpha) noexcept
      : _bitmap(krys::move(bitmap)), _external(krys::move(external)), _size(size), _alpha(alpha)
  {
  }

  NativeImage::~NativeImage() noexcept
  {
    for (auto &observer : _observers)
    {
      if (auto *live = observer.get())
      {
        live->ReleaseRenderingResource(_renderingResourceIdentifier);
      }
    }
  }

  Maybe<Colour> NativeImage::SinglePixelSolidColor() const noexcept
  {
    if (!_bitmap || _size != SizeI(1, 1))
    {
      return null;
    }

    auto pixel = AsSRGBA(packed_colour::ARGB {_bitmap->Pixels()[0]});
    if (_alpha == AlphaPremultiplication::Premultiplied)
    {
      pixel = Unpremultiplied(pixel);
    }
    return Colour(pixel);
  }

  void NativeImage::AddObserver(RenderingResourceObserver &observer) noexcept
  {
    std::erase_if(_observers, [](const auto &existing) { return !existing; });
    if (std::ranges::none_of(_observers, [&](const auto &existing) { return existing.get() == &observer; }))
    {
      _observers.push_back(CreateWeakPtr(&observer));
    }
  }
}
