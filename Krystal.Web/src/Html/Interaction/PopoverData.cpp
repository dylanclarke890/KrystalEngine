/*
 * Copyright (C) 2024 Keith Cirkel <webkit@keithcirkel.co.uk>. All rights reserved.
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Html/Interaction/PopoverData.hpp"
#include "Krystal.Web/Html/Events/ToggleEventTask.hpp"
#include "Krystal.Web/Html/Interaction/CloseWatcher/CloseWatcher.hpp"

namespace krys::web::html
{
  PopoverData::~PopoverData() noexcept = default;

  void PopoverData::SetCloseWatcher(RefPtr<html::CloseWatcher> &&closeWatcher) noexcept
  {
    _closeWatcher = krys::move(closeWatcher);
  }

  Ref<html::ToggleEventTask> PopoverData::EnsureToggleEventTask(Element &element) noexcept
  {
    if (!_toggleEventTask)
    {
      _toggleEventTask = html::ToggleEventTask::Create(element);
    }
    return ShareRef(*_toggleEventTask);
  }

  HTMLElement *PopoverData::Invoker() const noexcept
  {
    return _invoker.get();
  }

  void PopoverData::SetInvoker(HTMLElement *element) noexcept
  {
    _invoker = CreateWeakPtr(element);
  }

  Element *PopoverData::PreviouslyFocusedElement() const noexcept
  {
    return _previouslyFocusedElement.get();
  }

  void PopoverData::SetPreviouslyFocusedElement(Element *element) noexcept
  {
    _previouslyFocusedElement = CreateWeakPtr(element);
  }
}
