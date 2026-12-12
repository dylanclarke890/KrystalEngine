/*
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

#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementIdentifier.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"

namespace krys::web::css
{
  /// @brief The pseudo-element whose rules are being collected.
  class PseudoElementRequest
  {
  private:
    PseudoElementIdentifier _identifier;

  public:
    explicit PseudoElementRequest(css::PseudoElementType type) noexcept : _identifier({type})
    {
    }

    PseudoElementRequest(css::PseudoElementType type, const CSSOMStringAtom &nameArgument) noexcept
        : _identifier({type, nameArgument})
    {
      krys_debug_assert(type == css::PseudoElementType::Highlight);
    }

    explicit PseudoElementRequest(PseudoElementIdentifier pseudoElementIdentifier) noexcept
        : _identifier(krys::move(pseudoElementIdentifier))
    {
    }

    KRYS_NODISCARD const PseudoElementIdentifier &Identifier() const noexcept
    {
      return _identifier;
    }

    KRYS_NODISCARD css::PseudoElementType GetType() const noexcept
    {
      return _identifier.Type;
    }

    KRYS_NODISCARD const CSSOMStringAtom &NameArgument() const noexcept
    {
      return _identifier.NameArgument;
    }
  };
}
