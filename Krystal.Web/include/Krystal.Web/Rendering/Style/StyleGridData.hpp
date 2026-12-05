/*
 * Copyright (C) 2011 Google Inc. All rights reserved.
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
 *  THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 *  EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 *  WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 *  DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 *  DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 *  (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 *  LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 *  ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 *  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 *  SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

#pragma once

#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Css/Modules/Grid/Computed/GridAutoFlow.hpp"
#include "Krystal.Web/Css/Modules/Grid/Computed/GridTemplateAreas.hpp"
#include "Krystal.Web/Css/Modules/Grid/Computed/GridTemplateList.hpp"
#include "Krystal.Web/Css/Modules/Grid/Computed/GridTrackSizes.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"

namespace krys::web
{
  class RenderStyle;

  class StyleGridData : public RefCounted<StyleGridData>
  {
  public:
    KRYS_NODISCARD static Ref<StyleGridData> Create() noexcept
    {
      return AdoptRef(*new StyleGridData);
    }

    KRYS_NODISCARD Ref<StyleGridData> Copy() const noexcept;

    bool operator==(const StyleGridData &) const noexcept;

    css::computed::GridAutoFlow GridAutoFlow;
    css::computed::GridTrackSizes GridAutoColumns;
    css::computed::GridTrackSizes GridAutoRows;
    css::computed::GridTemplateAreas GridTemplateAreas;
    css::computed::GridTemplateList GridTemplateColumns;
    css::computed::GridTemplateList GridTemplateRows;

  private:
    StyleGridData() noexcept;

    StyleGridData(const StyleGridData &) noexcept;
  };
}
