// Copyright 2015 The Chromium Authors. All rights reserved.
// Copyright (C) 2016-2021 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableData.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Values/Value.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::style
{
  class Builder;
}

namespace krys::web::css
{
  /// @brief A value containing `var()` or `env()` references, kept as tokens until it's resolved against a
  /// style.
  class VariableReferenceValue final : public Value
  {
  private:
    /// @brief A value that is only `var(--name)` or `env(name)`, without a fallback.
    struct SimpleReference
    {
      CSSOMStringAtom Name;
      css::ValueId FunctionId;
    };

    enum class FallbackResult : uint8
    {
      None,
      Valid,
      Invalid,
    };

    const Ref<VariableData> _data;
    mutable CSSOMString _stringValue;

    // For quickly resolving simple var(--foo) values.
    Maybe<SimpleReference> _simpleReference;

    mutable RefPtr<VariableData> _cacheDependencyData;
    mutable RefPtr<Value> _cachedValue;
#if KRYS_DEBUG
    mutable css::PropertyId _cachePropertyId {css::PropertyId::Invalid};
#endif

    explicit VariableReferenceValue(Ref<VariableData> &&data) noexcept;

  public:
    /// @brief The maximum number of tokens that may be produced by a var() reference or var() fallback value.
    /// @note https://drafts.csswg.org/css-variables/#long-variables
    constexpr static size_t MaxSubstitutionTokens = 65'536uz;

    KRYS_NODISCARD static Ref<VariableReferenceValue> Create(const css::TokenRange &range,
                                                             const ParserContext &context) noexcept;

    KRYS_NODISCARD static Ref<VariableReferenceValue> Create(Ref<VariableData> &&data) noexcept;

    KRYS_NODISCARD bool Equals(const VariableReferenceValue &other) const noexcept;

    KRYS_NODISCARD CSSOMString CustomCSSText(const SerialisationContext &context) const noexcept;

    KRYS_NODISCARD RefPtr<VariableData> ResolveVariableReferences(style::Builder &builder) const noexcept;

    KRYS_NODISCARD const ParserContext &Context() const noexcept;

    KRYS_NODISCARD RefPtr<Value> ResolveSingleValue(style::Builder &builder,
                                                    css::PropertyId propertyId) const noexcept;

    KRYS_NODISCARD const VariableData &Data() const noexcept
    {
      return *_data;
    }

    template <typename TCacheFunction>
    KRYS_NODISCARD bool
      ResolveAndCacheValue(style::Builder &builder,
                           KRYS_NOESCAPE const TCacheFunction &cacheFunction) const noexcept;

  private:
    KRYS_NODISCARD Maybe<List<Token>> ResolveTokenRange(css::TokenRange range,
                                                        style::Builder &builder) const noexcept;

    KRYS_NODISCARD bool ResolveVariableReference(css::TokenRange range, css::ValueId functionId,
                                                 List<Token> &tokens, style::Builder &builder) const noexcept;

    KRYS_NODISCARD Pair<FallbackResult, List<Token>>
      ResolveVariableFallback(const CSSOMStringAtom &variableName, css::TokenRange range,
                              css::ValueId functionId, style::Builder &builder) const noexcept;

    void CacheSimpleReference() noexcept;

    KRYS_NODISCARD RefPtr<VariableData> TryResolveSimpleReference(style::Builder &builder) const noexcept;
  };

  template <typename TCacheFunction>
  bool VariableReferenceValue::ResolveAndCacheValue(
    style::Builder &builder, KRYS_NOESCAPE const TCacheFunction &cacheFunction) const noexcept
  {
    if (auto data = TryResolveSimpleReference(builder))
    {
      bool equalData =
        _cacheDependencyData.get() == data.get() || (_cacheDependencyData && *_cacheDependencyData == *data);
      if (!equalData)
      {
        cacheFunction(data);
      }
      _cacheDependencyData = krys::move(data);
      return true;
    }

    auto resolvedTokens = ResolveTokenRange(_data->TokenRange(), builder);
    if (!resolvedTokens)
    {
      return false;
    }

    if (!_cacheDependencyData || _cacheDependencyData->Tokens() != *resolvedTokens)
    {
      _cacheDependencyData = VariableData::Create(css::TokenRange(*resolvedTokens), Context());
      cacheFunction(_cacheDependencyData);
    }
    return true;
  }
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::css::VariableReferenceValue)
  KRYS_NODISCARD static bool IsType(const krys::web::css::Value &value) noexcept
  {
    return value.Type() == krys::web::css::ValueType::VariableReference;
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
