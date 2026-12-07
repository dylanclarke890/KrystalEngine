// Copyright 2015 The Chromium Authors. All rights reserved.
// Copyright (C) 2016-2025 Apple Inc. All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//    * Redistributions of source code must retain the above copyright
// notice, this list of conditions and the following disclaimer.
//    * Redistributions in binary form must reproduce the above
// copyright notice, this list of conditions and the following disclaimer
// in the documentation and/or other materials provided with the
// distribution.
//    * Neither the name of Google Inc. nor the names of its
// contributors may be used to endorse or promote products derived from
// this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableReference.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"

namespace krys::web::style
{
  class Builder;
}

namespace krys::web::css
{
  /// @brief The value set on each longhand of a shorthand whose value contains `var()` or `env()` references.
  /// The shorthand is parsed again, and the longhand's value picked out, once the references are resolved.
  class PendingSubstitution final : public RefCounted<PendingSubstitution>
  {
  private:
    const PropertyId _shorthandPropertyId;
    const Ref<VariableReference> _shorthandValue;

    mutable List<Property> _cachedProperties;

    PendingSubstitution(PropertyId shorthandPropertyId, Ref<VariableReference> &&shorthandValue) noexcept
        : _shorthandPropertyId(shorthandPropertyId), _shorthandValue(krys::move(shorthandValue))
    {
    }

  public:
    KRYS_NODISCARD static Ref<PendingSubstitution> Create(PropertyId shorthandPropertyId,
                                                          Ref<VariableReference> &&shorthandValue) noexcept
    {
      return AdoptRef(*new PendingSubstitution(shorthandPropertyId, krys::move(shorthandValue)));
    }

    KRYS_NODISCARD const VariableReference &ShorthandValue() const noexcept
    {
      return *_shorthandValue;
    }

    KRYS_NODISCARD PropertyId ShorthandPropertyId() const noexcept
    {
      return _shorthandPropertyId;
    }

    KRYS_NODISCARD bool operator==(const PendingSubstitution &other) const noexcept
    {
      return _shorthandValue.get() == other._shorthandValue.get();
    }

    /// @brief The declaration of longhand @p propertyId that substituting the shorthand's references gives,
    /// or null if it's invalid. It's valid until the references are next resolved.
    KRYS_NODISCARD const Property *ResolveProperty(style::Builder &builder,
                                                   PropertyId propertyId) const noexcept;
  };
}
