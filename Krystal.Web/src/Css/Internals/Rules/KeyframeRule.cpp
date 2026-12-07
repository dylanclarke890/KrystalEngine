/*
 * Copyright (C) 2007, 2008, 2012, 2014 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Internals/Rules/KeyframeRule.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Animations/AnimationsParsing.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleProperties.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"
#include <charconv>

namespace krys::web::css
{
  using namespace std::string_view_literals;

  namespace
  {
    KRYS_NODISCARD List<KeyframeRule::Key> ToKeys(Span<const Pair<ValueId, double>> keys) noexcept
    {
      List<KeyframeRule::Key> result;
      result.reserve(keys.size());
      for (const auto &[rangeName, offset] : keys)
      {
        result.push_back({rangeName, offset});
      }
      return result;
    }
  }

  void KeyframeRule::Key::WriteToString(StringBuilder &builder) const noexcept
  {
    switch (RangeName)
    {
      case ValueId::Contain:
      {
        builder.Append(u8"contain "sv);
        break;
      }
      case ValueId::Cover:
      {
        builder.Append(u8"cover "sv);
        break;
      }
      case ValueId::Entry:
      {
        builder.Append(u8"entry "sv);
        break;
      }
      case ValueId::EntryCrossing:
      {
        builder.Append(u8"entry-crossing "sv);
        break;
      }
      case ValueId::Exit:
      {
        builder.Append(u8"exit "sv);
        break;
      }
      case ValueId::ExitCrossing:
      {
        builder.Append(u8"exit-crossing "sv);
        break;
      }
      default:
      {
        break;
      }
    }

    builder.Append(Offset * 100, u8'%');
  }

  KeyframeRule::KeyframeRule(Ref<StyleProperties> &&properties) noexcept
      : Rule(RuleType::Keyframe), _properties(krys::move(properties))
  {
  }

  KeyframeRule::KeyframeRule(List<Key> &&keys, Ref<StyleProperties> &&properties) noexcept
      : Rule(RuleType::Keyframe), _properties(krys::move(properties)), _keys(krys::move(keys))
  {
  }

  KeyframeRule::~KeyframeRule() noexcept = default;

  Ref<KeyframeRule> KeyframeRule::Create(Ref<StyleProperties> &&properties) noexcept
  {
    return AdoptRef(*new KeyframeRule(krys::move(properties)));
  }

  Ref<KeyframeRule> KeyframeRule::Create(Span<const Pair<ValueId, double>> keys,
                                         Ref<StyleProperties> &&properties) noexcept
  {
    return AdoptRef(*new KeyframeRule(ToKeys(keys), krys::move(properties)));
  }

  Ref<KeyframeRule> KeyframeRule::Copy() noexcept
  {
    krys_unreachable();
  }

  MutableStyleProperties &KeyframeRule::MutableProperties() noexcept
  {
    if (!Is<MutableStyleProperties>(*_properties))
    {
      _properties = _properties->MutableCopy();
    }
    return Downcast<MutableStyleProperties>(*_properties);
  }

  CSSOMString KeyframeRule::KeyText() const noexcept
  {
    StringBuilder keyText;
    for (size_t i = 0uz; i < _keys.size(); ++i)
    {
      if (i)
      {
        keyText.Append(u8',');
      }
      _keys[i].WriteToString(keyText);
    }
    return krys::move(keyText).ToString();
  }

  bool KeyframeRule::SetKeyText(const CSSOMString &keyText) noexcept
  {
    auto keys = parse_property::ParseKeyframeKeyList(keyText, StrictParserContext());
    if (keys.empty())
    {
      return false;
    }
    _keys = ToKeys(keys);
    return true;
  }

  CSSOMString KeyframeRule::CssText() const noexcept
  {
    if (auto declarations = _properties->AsText(DefaultSerialisationContext()); !declarations.empty())
    {
      return KeyText() + u8" { " + declarations + u8" }";
    }
    return KeyText() + u8" { }";
  }
}
