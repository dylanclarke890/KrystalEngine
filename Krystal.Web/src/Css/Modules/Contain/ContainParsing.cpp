// Copyright 2015 The Chromium Authors. All rights reserved.
// Copyright (C) 2016-2022 Apple Inc. All rights reserved.
// Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/Contain/ContainParsing.hpp"
#include "Krystal.Web/Css/Modules/Contain/Specified/Contain.hpp"
#include "Krystal.Web/Css/Modules/Contain/Specified/ContainerNames.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/Value.hpp"

namespace krys::web::css::parse_property
{
  bool ConsumeContainerShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                 PropertyParserResult &result) noexcept
  {
    RefPtr name = PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::ContainerName, state);
    if (!name)
    {
      return false;
    }

    bool sawSlash = false;
    auto ConsumeSlashType = [&]() -> RefPtr<Value>
    {
      if (tokens.IsAtEnd())
      {
        return nullptr;
      }

      if (!ConsumeSlash(tokens))
      {
        return nullptr;
      }

      sawSlash = true;
      return PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::ContainerType, state);
    };

    auto type = ConsumeSlashType();
    if (!tokens.IsAtEnd() || (sawSlash && !type))
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::ContainerName, krys::move(name));
    result.AddPropertyForCurrentShorthand(state, PropertyId::ContainerType, krys::move(type));

    return true;
  }

  RefPtr<Value> ConsumeContain(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::Contain;
    if (auto keyword =
          MetaConsumer<keywords::None, keywords::Strict, keywords::Content>::Consume(tokens, state))
    {
      return krys::SwitchOn(*keyword, [](auto keyword) -> RefPtr<Value>
                            { return TypedValue<Contain>::Create(Contain {keyword}); });
    }

    css::specified::ContainKeywords combination;
    if (!ConsumeAnyOrder(tokens, state, combination.Size, combination.Layout, combination.Style,
                         combination.Paint))
    {
      return nullptr;
    }
    return TypedValue<Contain>::Create(Contain {krys::move(combination)});
  }
}

namespace krys::web::css::parse_property
{
  Maybe<CustomIdentifier> ConsumeSingleContainerName(TokenRange &tokens) noexcept
  {
    if (IdentMatches<ValueId::None, ValueId::And, ValueId::Or, ValueId::Not>(tokens.Peek().ValueId()))
    {
      return null;
    }
    auto name = ConsumeCustomIdentRaw(tokens);
    return name ? Maybe<CustomIdentifier> {CustomIdentifier {CSSOMStringAtom {*name}}} : null;
  }

  RefPtr<Value> ConsumeContainerName(TokenRange &tokens, PropertyParserState &) noexcept
  {
    using css::specified::ContainerNames;
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<ContainerNames>::Create(ContainerNames {keywords::None {}});
    }

    SpaceSeparatedList<CustomIdentifier> names;
    while (auto name = ConsumeSingleContainerName(tokens))
    {
      names.Value.push_back(krys::move(*name));
    }
    if (names.Value.empty())
    {
      return nullptr;
    }
    return TypedValue<ContainerNames>::Create(ContainerNames {krys::move(names)});
  }
}
