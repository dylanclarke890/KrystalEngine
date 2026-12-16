/**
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/NonInheritedData.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/BackgroundData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/BoxData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/MiscNonInheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/RareNonInheritedData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/SurroundData.hpp"

namespace krys::web::css::computed
{
  NonInheritedData::NonInheritedData() noexcept
      : BoxData(computed::BoxData::Create()), BackgroundData(computed::BackgroundData::Create()),
        SurroundData(computed::SurroundData::Create()), MiscData(MiscNonInheritedData::Create()),
        RareData(RareNonInheritedData::Create())
  {
  }

  NonInheritedData::NonInheritedData(const NonInheritedData &other) noexcept
      : BoxData(other.BoxData), BackgroundData(other.BackgroundData), SurroundData(other.SurroundData),
        MiscData(other.MiscData), RareData(other.RareData)
  {
    krys_debug_assert_msg(other == *this, "NonInheritedData should be properly copied.");
  }

  Ref<NonInheritedData> NonInheritedData::Create() noexcept
  {
    return AdoptRef(*new NonInheritedData);
  }

  Ref<NonInheritedData> NonInheritedData::Copy() const noexcept
  {
    return AdoptRef(*new NonInheritedData(*this));
  }

  bool NonInheritedData::operator==(const NonInheritedData &other) const noexcept
  {
    return BoxData == other.BoxData && BackgroundData == other.BackgroundData
           && SurroundData == other.SurroundData && MiscData == other.MiscData && RareData == other.RareData;
  }
}
