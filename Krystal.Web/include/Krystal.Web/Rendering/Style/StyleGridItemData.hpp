/*
 * Copyright (C) 2012 Google Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 * copyright notice, this list of conditions and the following disclaimer
 * in the documentation and/or other materials provided with the
 * distribution.
 *     * Neither the name of Google Inc. nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Css/Modules/Grid/Computed/GridPosition.hpp"

namespace krys::web
{
  class StyleGridItemData : public RefCounted<StyleGridItemData>
  {
  public:
    KRYS_NODISCARD static Ref<StyleGridItemData> Create() noexcept
    {
      return AdoptRef(*new StyleGridItemData);
    }

    KRYS_NODISCARD Ref<StyleGridItemData> Copy() const noexcept;

    bool operator==(const StyleGridItemData &o) const noexcept
    {
      return GridItemColumnStart == o.GridItemColumnStart && GridItemColumnEnd == o.GridItemColumnEnd
             && GridItemRowStart == o.GridItemRowStart && GridItemRowEnd == o.GridItemRowEnd;
    }

    css::computed::GridPosition GridItemColumnStart;
    css::computed::GridPosition GridItemColumnEnd;
    css::computed::GridPosition GridItemRowStart;
    css::computed::GridPosition GridItemRowEnd;

  private:
    StyleGridItemData() noexcept;

    StyleGridItemData(const StyleGridItemData &) noexcept;
  };
}
