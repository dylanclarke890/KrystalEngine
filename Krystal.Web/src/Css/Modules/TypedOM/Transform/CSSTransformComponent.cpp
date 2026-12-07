/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials
 *    provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER “AS IS” AND ANY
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

#include "Krystal.Web/Css/Modules/TypedOM/Transform/CSSTransformComponent.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSStyleValueFactory.hpp"

namespace krys::web
{
  CSSTransformComponent::~CSSTransformComponent() noexcept = default;

  CSSOMString CSSTransformComponent::ToString() const noexcept
  {
    StringBuilder builder;
    Serialise(builder);
    return krys::move(builder).ToString();
  }

  ExceptionOr<List<Ref<CSSNumericValue>>>
    CSSTransformComponent::ReifyArguments(const css::specified::TransformFunction &function,
                                          Document &document) noexcept
  {
    List<Ref<CSSNumericValue>> arguments;
    bool areNumeric = true;
    auto reify = [&](const auto &argument)
    {
      auto number = css::detail::TypedNumber(argument);
      auto value = number ? CSSStyleValueFactory::ReifyValue(document, *number, {})
                          : ExceptionOr<Ref<CSSStyleValue>> {Exception {ExceptionCode::TypeError}};
      auto styleValue = value.HasException() ? nullptr : RefPtr<CSSStyleValue> {value.ReleaseValue()};
      auto *numericValue = DynamicDowncast<CSSNumericValue>(styleValue.get());
      if (!numericValue)
      {
        areNumeric = false;
        return;
      }
      arguments.push_back(ShareRef(*numericValue));
    };
    auto reifyOptional = krys::CreateVisitor(
      [&]<typename T>(const Maybe<T> &argument)
      {
        if (argument)
        {
          reify(*argument);
        }
      },
      [&](const auto &argument) { reify(argument); });
    krys::SwitchOn(function,
                   [&](const auto &alternative)
                   {
                     const auto &parameters = alternative.Parameters;
                     if constexpr (css::TupleLike<remove_cvref_t<decltype(parameters)>>)
                     {
                       krys::apply([&](const auto &...argument) { (reifyOptional(argument), ...); },
                                   parameters);
                     }
                     else
                     {
                       reify(parameters);
                     }
                   });
    if (!areNumeric)
    {
      return Exception {ExceptionCode::TypeError};
    }
    return arguments;
  }
}
