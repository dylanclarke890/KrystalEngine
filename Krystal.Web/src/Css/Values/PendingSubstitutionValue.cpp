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

#include "Krystal.Web/Css/Values/PendingSubstitutionValue.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/Builder.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/ParsedPropertyList.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParser.hpp"
#include "Krystal.Web/Css/Rules/RuleType.hpp"

namespace krys::web::css
{
  RefPtr<Value> PendingSubstitutionValue::ResolveValue(style::Builder &builder,
                                                       PropertyId propertyId) const noexcept
  {
    if (!_shorthandValue->ResolveAndCacheValue(
          builder,
          [this](const auto &data)
          {
            ParsedPropertyList parsedProperties;
            if (!PropertyParser::ParseValue(_shorthandPropertyId, IsImportant::No, data->TokenRange(),
                                            data->Context(), parsedProperties, RuleType::Style))
            {
              _cachedPropertyValues = {};
              return;
            }

            _cachedPropertyValues.assign(parsedProperties.begin(), parsedProperties.end());
          }))
    {
      return nullptr;
    }

    for (auto &property : _cachedPropertyValues)
    {
      if (property.Id() == propertyId)
      {
        return ShareRefPtr(&property.Value());
      }
    }

    return nullptr;
  }
}
