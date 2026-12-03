/*
 * Copyright (C) 2004-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2007-2008 Torch Mobile, Inc.
 * Copyright (C) 2012 Company 100 Inc.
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

#include "Krystal.Colour/AlphaPremultiplication.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/CanMakeWeakPtr.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Graphics/RenderingResourceIdentifier.hpp"

namespace krys
{
  class Colour;
}

namespace krys::img
{
  class Bitmap;
}

namespace krys::web
{
  class ExternalImage;
  class RenderingResourceObserver;

  /// @brief An image the graphics context draws: decoded pixels in memory, which the host's renderer uploads
  /// when it draws them, or an image the host holds itself; identified for the renderer that caches what it
  /// makes from it.
  // FIXME: Colour spaces other than sRGB and HDR headroom, once there are any.
  class NativeImage final : public RefCounted<NativeImage>, public CanMakeWeakPtr<NativeImage>
  {
    KRYS_NON_COPY_MOVABLE(NativeImage);

  private:
    RefPtr<const img::Bitmap> _bitmap;
    RefPtr<ExternalImage> _external;
    SizeI _size;
    AlphaPremultiplication _alpha;
    RenderingResourceIdentifier _renderingResourceIdentifier {RenderingResourceIdentifier::Generate()};
    List<WeakPtr<RenderingResourceObserver>> _observers;

  public:
    /// @brief An image of @p bitmap's pixels; null without one.
    KRYS_NODISCARD static RefPtr<NativeImage> Create(RefPtr<const img::Bitmap> bitmap) noexcept;

    /// @brief An image the host holds, of @p size.
    /// @param alpha Whether its colours are already multiplied by their alpha.
    KRYS_NODISCARD static Ref<NativeImage> Create(Ref<ExternalImage> external, const SizeI &size,
                                                  AlphaPremultiplication alpha) noexcept;

    ~NativeImage() noexcept;

    /// @brief The pixels; null for an image the host holds.
    KRYS_NODISCARD const img::Bitmap *Bitmap() const noexcept
    {
      return _bitmap.get();
    }

    /// @brief The host's image; null for one of pixels in memory.
    KRYS_NODISCARD ExternalImage *External() const noexcept
    {
      return _external.get();
    }

    KRYS_NODISCARD const SizeI &Size() const noexcept
    {
      return _size;
    }

    /// @brief Whether the image's colours are multiplied by their alpha.
    KRYS_NODISCARD AlphaPremultiplication Alpha() const noexcept
    {
      return _alpha;
    }

    KRYS_NODISCARD bool HasAlpha() const noexcept
    {
      // Images keep an alpha channel.
      return true;
    }

    /// @brief The colour of a 1x1 image of pixels in memory, which can be drawn as a fill.
    KRYS_NODISCARD Maybe<Colour> SinglePixelSolidColor() const noexcept;

    KRYS_NODISCARD RenderingResourceIdentifier GetRenderingResourceIdentifier() const noexcept
    {
      return _renderingResourceIdentifier;
    }

    /// @brief Tells @p observer when the image is destroyed; adding it again changes nothing.
    void AddObserver(RenderingResourceObserver &observer) noexcept;

  private:
    NativeImage(RefPtr<const img::Bitmap> bitmap, RefPtr<ExternalImage> external, const SizeI &size,
                AlphaPremultiplication alpha) noexcept;
  };
}
