/*
 * Copyright (C) 2019 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Enum.hpp"

namespace krys::web::html
{
  /// @brief Where a task comes from. Tasks from the same source run in the order they were queued.
  /// @see https://html.spec.whatwg.org/multipage/webappapis.html#generic-task-sources
  enum class TaskSource : uint8
  {
    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#dom-manipulation-task-source
    DOMManipulation,
    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#user-interaction-task-source
    UserInteraction,
    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#networking-task-source
    Networking,
    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#navigation-and-traversal-task-source
    NavigationAndTraversal,
    /// @see https://html.spec.whatwg.org/multipage/webappapis.html#rendering-task-source
    Rendering,
    /// @see https://html.spec.whatwg.org/multipage/timers-and-user-prompts.html#timer-task-source
    Timer,
    /// @see https://w3c.github.io/clipboard-apis/#clipboard-task-source
    Clipboard,
    /// @see https://w3c.github.io/permissions/#permission-task-source
    Permission,
    /// @see https://w3c.github.io/FileAPI/#fileReadingTaskSource
    FileReading,
    /// @brief The user agent's own asynchronous work.
    InternalAsyncTask,
  };

  consteval TaskSource MaxEnumValue(TaskSource) noexcept
  {
    return TaskSource::InternalAsyncTask;
  }
}
