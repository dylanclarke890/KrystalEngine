/*
 * Copyright (C) 2022-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Graphics/Context/GraphicsContextSwitcher.hpp"

namespace krys::web
{
  class FilterResults;
  class ImageBuffer;

  /// @brief Draws the source into an image buffer, then draws the buffer into the destination context, with
  /// the filter applied to it when there is one.
  class ImageBufferContextSwitcher final : public GraphicsContextSwitcher
  {
  private:
    RefPtr<ImageBuffer> _sourceImage;
    RectF _sourceImageRect;
    FilterResults *_results {nullptr};

  public:
    ImageBufferContextSwitcher(GraphicsContext &destinationContext, const RectF &sourceImageRect,
                               RefPtr<Filter> &&filter = nullptr, FilterResults *results = nullptr) noexcept;

    ~ImageBufferContextSwitcher() noexcept override;

  private:
    KRYS_NODISCARD GraphicsContext *
      DrawingContext(GraphicsContext &destinationContext) const noexcept override;

    KRYS_NODISCARD bool HasSourceImage() const noexcept override
    {
      return static_cast<bool>(_sourceImage);
    }

    void BeginClipAndDrawSourceImage(GraphicsContext &destinationContext, const RectF &repaintRect,
                                     const RectF &clipRect) noexcept override;

    void EndClipAndDrawSourceImage(GraphicsContext &destinationContext) noexcept override;

    void BeginDrawSourceImage(GraphicsContext &, float = 1.f) noexcept override
    {
    }

    void EndDrawSourceImage(GraphicsContext &destinationContext) noexcept override;
  };
}
