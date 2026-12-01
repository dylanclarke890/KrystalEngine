/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/ListHashSet.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"

namespace krys::web
{
  class Element;
}

namespace krys::web::html
{
  /// @brief The custom states of a custom element, which `:state()` matches; set through its internals.
  /// @see https://html.spec.whatwg.org/multipage/custom-elements.html#custom-state-pseudo-class
  class CustomStateSet : public RefCounted<CustomStateSet>
  {
  private:
    ListHashSet<DOMStringAtom> _states;
    WeakPtr<Element> _element;

  public:
    explicit CustomStateSet(Element &element) noexcept;

    ~CustomStateSet() noexcept;

    KRYS_NODISCARD static Ref<CustomStateSet> Create(Element &element) noexcept;

#pragma region CustomStateSet - https://html.spec.whatwg.org/multipage/custom-elements.html#customstateset

    /// @return Whether @p state wasn't in the set.
    bool Add(const DOMStringAtom &state) noexcept;

    /// @return Whether @p state was in the set.
    bool Delete(const DOMStringAtom &state) noexcept;

    void Clear() noexcept;

    KRYS_NODISCARD bool Has(const DOMStringAtom &state) const noexcept;

    KRYS_NODISCARD size_t Size() const noexcept;

#pragma endregion

    /// @brief The states, in the order they were added.
    KRYS_NODISCARD const ListHashSet<DOMStringAtom> &States() const noexcept
    {
      return _states;
    }
  };
}
