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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBox.hpp"

namespace krys::web::layout
{
  /// @brief A layout box for a run of text, always anonymous and inline.
  class InlineTextBox : public Box
  {
    KRYS_NON_COPY_MOVABLE(InlineTextBox);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(InlineTextBox);

  public:
    enum class ContentCharacteristic : uint8
    {
      CanUseSimplifiedContentMeasuring,
      CanUseSimpleFontCodepath,
      ShouldUseSimpleGlyphOverflowCodePath,
      HasPositionDependentContentWidth,
      HasStrongDirectionalityContent,
    };

    /// @brief Where a character starts in what a text box shows on a first line, and in its content.
    struct FirstLineOffset
    {
      size_t InFirstLine {0};
      size_t InContent {0};
    };

  private:
    utf8_string _content;
    bool _isCombined {false};
    EnumSet<ContentCharacteristic> _contentCharacteristicSet;

    /// @brief The text box that its block container's first line has in its place, if its `::first-line`
    /// style has it transformed another way.
    UniquePtr<InlineTextBox> _firstLineText;

    /// @brief For such a text box, the one in the tree that it stands for, and where its characters and its
    /// end are, if any isn't as long there.
    const InlineTextBox *_textInTree {nullptr};
    List<FirstLineOffset> _firstLineOffsets;

  public:
    InlineTextBox(utf8_string content, bool isCombined,
                  EnumSet<ContentCharacteristic> contentCharacteristicSet, css::ComputedStyle &&style,
                  UniquePtr<css::ComputedStyle> &&firstLineStyle = nullptr) noexcept;

    ~InlineTextBox() noexcept override = default;

    KRYS_NODISCARD const utf8_string &Content() const noexcept
    {
      return _content;
    }

    /// @brief What it has in its place on a first line, or null if that's itself.
    /// @see https://drafts.csswg.org/css-pseudo-4/#first-line-styling
    KRYS_NODISCARD const InlineTextBox *FirstLineText() const noexcept
    {
      return _firstLineText.get();
    }

    /// @brief Has it show @p text on a first line, whose characters are at @p offsets if any isn't as long.
    void SetFirstLineText(UniquePtr<InlineTextBox> text, List<FirstLineOffset> offsets) noexcept;

    /// @brief The text box in the tree that this is, or stands for on a first line.
    KRYS_NODISCARD const InlineTextBox &TextInTree() const noexcept
    {
      return _textInTree ? *_textInTree : *this;
    }

    /// @brief Where what's at @p offset in its content is in that of the text box in the tree: for part of
    /// what became of one character, after that.
    KRYS_NODISCARD size_t OffsetInTree(size_t offset) const noexcept;

    KRYS_NODISCARD bool IsCombined() const noexcept
    {
      return _isCombined;
    }

    // FIXME: This should not be a box's property.
    KRYS_NODISCARD bool CanUseSimplifiedContentMeasuring() const noexcept
    {
      return _contentCharacteristicSet.contains(ContentCharacteristic::CanUseSimplifiedContentMeasuring);
    }

    KRYS_NODISCARD bool CanUseSimpleFontCodePath() const noexcept
    {
      return _contentCharacteristicSet.contains(ContentCharacteristic::CanUseSimpleFontCodepath);
    }

    KRYS_NODISCARD bool ShouldUseSimpleGlyphOverflowCodePath() const noexcept
    {
      return _contentCharacteristicSet.contains(ContentCharacteristic::ShouldUseSimpleGlyphOverflowCodePath);
    }

    KRYS_NODISCARD bool HasPositionDependentContentWidth() const noexcept
    {
      return _contentCharacteristicSet.contains(ContentCharacteristic::HasPositionDependentContentWidth);
    }

    KRYS_NODISCARD bool HasStrongDirectionalityContent() const noexcept
    {
      return _contentCharacteristicSet.contains(ContentCharacteristic::HasStrongDirectionalityContent);
    }

    void SetContent(utf8_string newContent, EnumSet<ContentCharacteristic> contentCharacteristicSet) noexcept
    {
      _content = krys::move(newContent);
      _contentCharacteristicSet = contentCharacteristicSet;
    }

    void SetContentCharacteristic(EnumSet<ContentCharacteristic> contentCharacteristicSet) noexcept
    {
      _contentCharacteristicSet = contentCharacteristicSet;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::layout::InlineTextBox)
  KRYS_NODISCARD static bool IsType(const krys::web::layout::Box &box) noexcept
  {
    return box.IsInlineTextBox();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
