/*
 * Copyright (C) 2020 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Layout/LayoutTree/LayoutInlineTextBox.hpp"

#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"

#include <algorithm>

namespace krys::web::layout
{
  InlineTextBox::InlineTextBox(utf8_string content, bool isCombined,
                               EnumSet<ContentCharacteristic> contentCharacteristicSet,
                               css::ComputedStyle &&style,
                               UniquePtr<css::ComputedStyle> &&firstLineStyle) noexcept
      : Box({NodeType::Text, AnonymousBox::Yes}, krys::move(style), krys::move(firstLineStyle),
            Box::InlineTextBoxFlag),
        _content(krys::move(content)), _isCombined(isCombined),
        _contentCharacteristicSet(contentCharacteristicSet)
  {
  }

  void InlineTextBox::SetFirstLineText(UniquePtr<InlineTextBox> text, List<FirstLineOffset> offsets) noexcept
  {
    text->_parent = _parent;
    text->_textInTree = this;
    text->_firstLineOffsets = krys::move(offsets);
    _firstLineText = krys::move(text);
  }

  size_t InlineTextBox::OffsetInTree(size_t offset) const noexcept
  {
    auto it = std::ranges::lower_bound(_firstLineOffsets, offset, {}, &FirstLineOffset::InFirstLine);
    return it != _firstLineOffsets.end() ? it->InContent : offset;
  }
}
