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

#include "Krystal.Web/Css/Modules/TypedOM/Transform/CSSPerspective.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSStyleValueFactory.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSUnitValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"
#include "Krystal.Web/Geometry/DOMMatrix.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"

namespace krys::web
{
  namespace
  {
    /// @brief @p length if it's a length or `none`, with a string as a keyword value.
    KRYS_NODISCARD ExceptionOr<CSSPerspectiveValue>
      CheckPerspectiveLength(CSSPerspectiveValue length) noexcept
    {
      // https://drafts.css-houdini.org/css-typed-om/#dom-cssperspective-cssperspective
      auto checkKeyword = [](Ref<CSSKeywordValue> keyword) -> ExceptionOr<CSSPerspectiveValue>
      {
        // Otherwise (that is, if length is not a CSSNumericValue), rectify a keywordish value from length,
        // then if the result's value is an ASCII case-insensitive match for the keyword none, set length to
        // the result. Otherwise, throw a TypeError.
        if (!infra::StringAlgorithms::ASCIICaseInsensitiveMatch(keyword->Value(), u8"none"))
        {
          return Exception {ExceptionCode::TypeError};
        }
        return CSSPerspectiveValue {RefPtr<CSSKeywordValue>(krys::move(keyword))};
      };
      return krys::SwitchOn(
        krys::move(length),
        [](RefPtr<CSSNumericValue> &&value) -> ExceptionOr<CSSPerspectiveValue>
        {
          // If length is a CSSNumericValue: if length does not match <length>, throw a TypeError.
          if (!value || !value->Type().Matches<CSSNumericBaseType::Length>())
          {
            return Exception {ExceptionCode::TypeError};
          }
          return CSSPerspectiveValue {krys::move(value)};
        },
        [&](CSSOMString &&value)
        { return checkKeyword(CSSKeywordValue::RectifyKeywordish(krys::move(value))); },
        [&](RefPtr<CSSKeywordValue> &&value) -> ExceptionOr<CSSPerspectiveValue>
        {
          if (!value)
          {
            return Exception {ExceptionCode::TypeError};
          }
          return checkKeyword(Ref<CSSKeywordValue>(krys::move(value)));
        });
    }
  }

  ExceptionOr<Ref<CSSPerspective>> CSSPerspective::Create(CSSPerspectiveValue length) noexcept
  {
    // https://drafts.css-houdini.org/css-typed-om/#dom-cssperspective-cssperspective
    auto checkedLength = CheckPerspectiveLength(krys::move(length));
    if (checkedLength.HasException())
    {
      return checkedLength.ReleaseException();
    }
    // Return a new CSSPerspective object with its length internal slot set to length, and its is2D internal
    // slot set to false.
    return AdoptRef(*new CSSPerspective(checkedLength.ReleaseValue()));
  }

  ExceptionOr<Ref<CSSPerspective>> CSSPerspective::Create(const css::specified::TransformFunction &function,
                                                          Document &document) noexcept
  {
    const auto *perspective = std::get_if<css::specified::PerspectiveFunction>(&function);
    if (!perspective)
    {
      return Exception {ExceptionCode::TypeError};
    }
    if (krys::HoldsAlternative<css::keywords::None>(perspective->Parameters))
    {
      return Create(CSSOMString(u8"none"));
    }
    auto arguments = ReifyArguments(function, document);
    if (arguments.HasException())
    {
      return arguments.ReleaseException();
    }
    return Create(RefPtr<CSSNumericValue> {arguments.ReleaseValue()[0]});
  }

  CSSPerspective::CSSPerspective(CSSPerspectiveValue length) noexcept
      : CSSTransformComponent(false), _length(krys::move(length))
  {
  }

  CSSPerspective::~CSSPerspective() noexcept = default;

  ExceptionOr<void> CSSPerspective::SetLength(CSSPerspectiveValue length) noexcept
  {
    auto checkedLength = CheckPerspectiveLength(krys::move(length));
    if (checkedLength.HasException())
    {
      return checkedLength.ReleaseException();
    }
    _length = checkedLength.ReleaseValue();
    return {};
  }

  void CSSPerspective::Serialise(StringBuilder &builder) const noexcept
  {
    // https://drafts.css-houdini.org/css-typed-om/#serialize-a-cssperspective
    builder.Append(u8"perspective(");
    krys::SwitchOn(
      _length,
      [&](const RefPtr<CSSNumericValue> &value)
      {
        // A negative length is serialised in a calc(), as perspective() doesn't accept one.
        const auto *unitValue = DynamicDowncast<CSSUnitValue>(value.get());
        if (unitValue && unitValue->Value() < 0.0)
        {
          builder.Append(u8"calc(");
          value->Serialise(builder);
          builder.Append(u8')');
          return;
        }
        value->Serialise(builder);
      },
      [&](const CSSOMString &value) { builder.Append(value); },
      [&](const RefPtr<CSSKeywordValue> &value) { builder.Append(value->ToString()); });
    builder.Append(u8')');
  }

  ExceptionOr<Ref<DOMMatrix>> CSSPerspective::ToMatrix() const noexcept
  {
    // https://drafts.css-houdini.org/css-typed-om/#dom-csstransformcomponent-tomatrix
    // `perspective(none)` is the identity.
    const auto *numeric = std::get_if<RefPtr<CSSNumericValue>>(&_length);
    if (!numeric)
    {
      return DOMMatrix::Create(TransformationMatrix(), DOMMatrixReadOnly::Is2D::Yes);
    }
    const auto *unitValue = DynamicDowncast<CSSUnitValue>(numeric->get());
    if (!unitValue)
    {
      return Exception {ExceptionCode::TypeError};
    }
    auto length = unitValue->ConvertTo(css::UnitType::px);
    if (!length)
    {
      return Exception {ExceptionCode::TypeError};
    }

    TransformationMatrix matrix;
    matrix.ApplyPerspective(length->Value());
    return DOMMatrix::Create(matrix, DOMMatrixReadOnly::Is2D::No);
  }

  Maybe<css::specified::TransformFunction> CSSPerspective::ToSpecified() const noexcept
  {
    using Result = Maybe<css::specified::TransformFunction>;
    return krys::SwitchOn(
      _length,
      [](const RefPtr<CSSNumericValue> &value) -> Result
      {
        auto length = SpecifiedArgument<css::specified::Length<css::NonNegative>>(*value);
        return length ? Result {css::specified::PerspectiveFunction {{krys::move(*length)}}} : null;
      },
      [](const CSSOMString &) -> Result { return null; },
      // Only `none` is let in.
      [](const RefPtr<CSSKeywordValue> &) -> Result
      { return css::specified::PerspectiveFunction {{css::keywords::None {}}}; });
  }
}
