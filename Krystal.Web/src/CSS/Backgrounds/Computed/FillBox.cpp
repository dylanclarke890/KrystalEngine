/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/CSS/Backgrounds/Computed/FillBox.hpp"
#include "Krystal.Web/CSS/Backgrounds/Specified/Types/BorderAreaOrText.hpp"

namespace krys::web::css::traits
{
  computed::FillBox
    ToComputed<computed::FillBox>::operator()(const specified::BorderAreaOrText &value) noexcept
  {
    if (!value.Get<keywords::Text>())
    {
      return computed::FillBox::BorderArea;
    }
    return value.Get<keywords::BorderArea>() ? computed::FillBox::BorderAreaText : computed::FillBox::Text;
  }

  void Serialise<computed::FillBox>::operator()(StringBuilder &builder, computed::FillBox value) noexcept
  {
    if (value != computed::FillBox::BorderAreaText)
    {
      builder.Append(ToLower(ToKeywordId(value)));
      return;
    }
    builder.Append(ToLower(KeywordId::BorderArea));
    builder.Append(u8' ');
    builder.Append(ToLower(KeywordId::Text));
  }
}
