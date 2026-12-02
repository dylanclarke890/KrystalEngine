/*
 * Copyright (C) 2006-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alp Toker <alp@atoker.com>
 * Copyright (C) 2008 Torch Mobile, Inc.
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

#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Maths/Geometry/GeometryForward.hpp"
#include "Krystal.Paint/Gradient.hpp"

namespace krys
{
  class Colour;
  class TextStream;
}

namespace krys::web
{
  /// @brief A gradient shared by what draws with it: Krystal.Paint's description, which a canvas gradient
  /// adds stops to after it's handed out, and a hash for caches drawn from it.
  class Gradient final : public ThreadSafeRefCounted<Gradient>
  {
  private:
    krys::Gradient _gradient;
    mutable uint32 _cachedHash {0};

  public:
    KRYS_NODISCARD static Ref<Gradient> Create(krys::Gradient gradient) noexcept;

    ~Gradient() noexcept;

    /// @brief The gradient as Krystal.Paint describes it, its stops in the order they were added.
    KRYS_NODISCARD const krys::Gradient &Get() const noexcept KRYS_LIFETIME_BOUND
    {
      return _gradient;
    }

    void AddColorStop(GradientStop stop) noexcept;

    KRYS_NODISCARD bool IsZeroSize() const noexcept
    {
      return _gradient.IsZeroSize();
    }

    void AdjustParametersForTiledDrawing(SizeF &, RectF &, const SizeF &spacing) noexcept;

    /// @brief A hash of the shape, interpolation, spread and stops, for caches drawn from the gradient.
    KRYS_NODISCARD uint32 Hash() const noexcept;

  private:
    explicit Gradient(krys::Gradient gradient) noexcept;
  };

  /// @brief A stop of @p colour at @p offset, the colour in extended sRGB, which keeps colours outside sRGB.
  KRYS_NODISCARD GradientStop ToGradientStop(float offset, const Colour &colour) noexcept;

  TextStream &operator<<(TextStream &ts, const Gradient &gradient) noexcept;
}
