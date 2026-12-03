/*
 * Copyright (C) 2023-2024 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Variant.hpp"

namespace krys
{
  class TextStream;
}

namespace krys::web
{
  class GraphicsContext;
}

namespace krys::web::display_list
{
  class ApplyDeviceScaleFactor;
  class BeginPage;
  class BeginTransparencyLayer;
  class BeginTransparencyLayerWithCompositeMode;
  class ClearRect;
  class Clip;
  class ClipOut;
  class ClipOutRoundedRect;
  class ClipOutToPath;
  class ClipPath;
  class ClipRoundedRect;
  class ClipToImageBuffer;
  class ConcatenateCTM;
  class DrawControlPart;
  class DrawDisplayList;
  class DrawDotsForDocumentMarker;
  class DrawEllipse;
  class DrawFilteredImageBuffer;
  class DrawFocusRingPath;
  class DrawFocusRingRects;
  class DrawGlyphs;
  class DrawImageBuffer;
  class DrawLine;
  class DrawLinesForText;
  class DrawNativeImage;
  class DrawPath;
  class DrawPatternImageBuffer;
  class DrawPatternNativeImage;
  class DrawPlaceholder;
  class DrawRect;
  class EndPage;
  class EndTransparencyLayer;
  class FillCompositedRect;
  class FillEllipse;
  class FillPath;
  class FillRect;
  class FillRectWithColor;
  class FillRectWithGradient;
  class FillRectWithGradientAndSpaceTransform;
  class FillRectWithRoundedHole;
  class FillRoundedRect;
  class ResetClip;
  class Restore;
  class Rotate;
  class Save;
  class Scale;
  class SetCTM;
  class SetInlineFillColor;
  class SetInlineStroke;
  class SetState;
  class SetUrlForRect;
  class StrokeEllipse;
  class StrokePath;
  class StrokeRect;
  class Translate;

  // FIXME: The system image item (DrawSystemImage).
  using Item =
    Variant<ApplyDeviceScaleFactor, BeginTransparencyLayer, BeginTransparencyLayerWithCompositeMode,
            ClearRect, Clip, ClipRoundedRect, ClipOut, ClipOutRoundedRect, ClipOutToPath, ClipPath,
            ClipToImageBuffer, ConcatenateCTM, DrawControlPart, DrawDotsForDocumentMarker, DrawEllipse,
            DrawFilteredImageBuffer, DrawFocusRingPath, DrawFocusRingRects, DrawGlyphs, DrawDisplayList,
            DrawImageBuffer, DrawNativeImage, DrawPatternNativeImage, DrawPatternImageBuffer, DrawPlaceholder,
            DrawLine, DrawLinesForText, DrawPath, DrawRect, EndTransparencyLayer, FillCompositedRect,
            FillEllipse, FillPath, FillRect, FillRectWithColor, FillRectWithGradient,
            FillRectWithGradientAndSpaceTransform, FillRectWithRoundedHole, FillRoundedRect, ResetClip,
            Restore, Rotate, Save, Scale, SetCTM, SetInlineFillColor, SetInlineStroke, SetState,
            StrokeEllipse, StrokePath, StrokeRect, Translate, BeginPage, EndPage, SetUrlForRect>;

  enum class AsTextFlag : uint8
  {
    IncludePlatformOperations,
    IncludeResourceIdentifiers,
  };

  consteval AsTextFlag MaxEnumValue(AsTextFlag) noexcept
  {
    return AsTextFlag::IncludeResourceIdentifiers;
  }

  void ApplyItem(GraphicsContext &, const Item &) noexcept;

  /// @brief Draws @p items into @p context, in order.
  void ApplyItems(GraphicsContext &context, Span<const Item> items) noexcept;

  KRYS_NODISCARD bool ShouldDumpItem(const Item &, EnumSet<AsTextFlag>) noexcept;

  void DumpItem(TextStream &, const Item &, EnumSet<AsTextFlag>) noexcept;

  /// @brief @p items as text, as a display list dumps them; @p identifier is dumped as the list's, when given
  /// and asked for.
  KRYS_NODISCARD utf8_string AsText(Span<const Item> items, EnumSet<AsTextFlag> flags,
                                    const void *identifier = nullptr) noexcept;

  TextStream &operator<<(TextStream &, const Item &) noexcept;
}
