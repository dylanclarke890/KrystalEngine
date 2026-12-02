/*
 * Copyright (C) 2017 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Net/Url.hpp"
#include "Krystal.Web/Html/Interaction/DragAndDrop/DragActions.hpp"
#include "Krystal.Web/Platform/Pasteboard/DragImage.hpp"

namespace krys::web
{
  /// @brief What the drag client is handed to run a drag that starts in a page: what's dragged, where, and
  /// the image to show.
  struct DragItem
  {
    DragImage Image;

    // Where the image should be positioned relative to the cursor.
    PointF ImageAnchorPoint;

    Maybe<DragSourceAction> SourceAction;
    PointI EventPositionInContentCoordinates;
    PointI DragLocationInContentCoordinates;
    PointI DragLocationInWindowCoordinates;
    utf8_string Title;
    net::Url Url;
    RectI DragPreviewFrameInRootViewCoordinates;
    bool ContainsSelection {false};
  };
}
