/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/CSS/Align/Computed/AlignNonInheritedData.hpp"
#include "Krystal.Web/CSS/Animations/Computed/Animations.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Transitions/Computed/Transitions.hpp"
#include <memory>

namespace krys::web::css::computed
{
  class MiscNonInheritedData : public RefCounted<MiscNonInheritedData>
  {
  public:
    KRYS_NODISCARD static Ref<MiscNonInheritedData> Create() noexcept
    {
      return AdoptRef(*new MiscNonInheritedData);
    }

    KRYS_NODISCARD Ref<MiscNonInheritedData> Copy() const noexcept;

    ~MiscNonInheritedData() noexcept;

    bool operator==(const MiscNonInheritedData &) const noexcept;

    css::computed::Animations Animations;
    css::computed::Transitions Transitions;

    AlignNonInheritedData Align;

    unsigned HasAttrContent : 1 {false};
    unsigned HasDisplayAffectedByAnimations : 1 {false};
    unsigned HasExplicitlySetColorScheme : 1 {false};
    unsigned HasExplicitlySetDirection : 1 {false};
    unsigned HasExplicitlySetWritingMode : 1 {false};

  private:
    MiscNonInheritedData() noexcept;

    MiscNonInheritedData(const MiscNonInheritedData &) noexcept;
  };
}
