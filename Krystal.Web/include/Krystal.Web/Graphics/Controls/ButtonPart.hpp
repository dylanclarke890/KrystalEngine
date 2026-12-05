/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Graphics/Controls/ControlPart.hpp"

namespace krys::web
{
  /// @brief A push button.
  class ButtonPart final : public ControlPart
  {
  public:
    KRYS_NODISCARD static Ref<ButtonPart> Create(krys::web::css::computed::Appearance type) noexcept
    {
      return AdoptRef(*new ButtonPart(type));
    }

  private:
    explicit ButtonPart(krys::web::css::computed::Appearance type) noexcept : ControlPart(type)
    {
      krys_debug_assert(
        type == krys::web::css::computed::Appearance::PushButton || type == krys::web::css::computed::Appearance::SquareButton
        || type == krys::web::css::computed::Appearance::Button || type == krys::web::css::computed::Appearance::DefaultButton);
    }

    KRYS_NODISCARD UniquePtr<PlatformControl> CreatePlatformControl() noexcept final
    {
      return GetControlFactory().CreatePlatformButton(*this);
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::ButtonPart)
  KRYS_NODISCARD static bool IsType(const krys::web::ControlPart &part) noexcept
  {
    return part.GetType() == krys::web::css::computed::Appearance::PushButton
           || part.GetType() == krys::web::css::computed::Appearance::SquareButton
           || part.GetType() == krys::web::css::computed::Appearance::Button
           || part.GetType() == krys::web::css::computed::Appearance::DefaultButton;
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
