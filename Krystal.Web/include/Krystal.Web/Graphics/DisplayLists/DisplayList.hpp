/*
 * Copyright (C) 2016-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListItems.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListReach.hpp"

namespace krys::web
{
  /// @brief Recorded drawing: the items a recorder appended, replayed into any graphics context.
  /// FIXME: The rendering resource observers (`addObserver`) come with the backend's resource caches.
  /// @note Not usable from multiple threads: the items' fonts aren't thread-safe.
  class DisplayList final : public ThreadSafeRefCounted<DisplayList>
  {
    KRYS_NON_COPYABLE(DisplayList);

  private:
    List<display_list::Item> _items;
    /// @brief Null until it's drawn in parts.
    mutable Maybe<List<display_list::Reach>> _reaches;

  public:
    KRYS_NODISCARD static Ref<const DisplayList> Create(List<display_list::Item> &&items) noexcept
    {
      return AdoptRef(*new DisplayList(krys::move(items)));
    }

    ~DisplayList() noexcept;

    KRYS_NODISCARD Span<const display_list::Item> Items() const noexcept KRYS_LIFETIME_BOUND
    {
      return _items;
    }

    /// @brief Finds how far what's in it reaches, if that isn't known, so that drawing it where only some of
    /// it shows leaves out the rest.
    void FindReaches() const noexcept;

    /// @brief How far what's in it reaches, or nothing if that hasn't been found.
    KRYS_NODISCARD Span<const display_list::Reach> Reaches() const noexcept KRYS_LIFETIME_BOUND
    {
      return _reaches ? Span<const display_list::Reach>(*_reaches) : Span<const display_list::Reach> {};
    }

    KRYS_NODISCARD utf8_string AsText(EnumSet<display_list::AsTextFlag> flags) const noexcept;

    void Dump(TextStream &) const noexcept;

  private:
    explicit DisplayList(List<display_list::Item> &&items) noexcept;
  };

  TextStream &operator<<(TextStream &, const DisplayList &) noexcept;
}
