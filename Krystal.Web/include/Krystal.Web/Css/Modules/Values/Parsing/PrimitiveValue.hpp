#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaResolver.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/UnevaluatedCalc.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"

namespace krys::web::css
{
  // MARK: Resolver for users that want to get a PrimitiveValue result.

  /// Non-template base type for code sharing.
  struct PrimitiveValueResolverBase
  {
    KRYS_NODISCARD static RefPtr<PrimitiveValue> Resolve(NumericRaw auto value,
                                                         PropertyParserOptions = {}) noexcept
    {
      return PrimitiveValue::Create(value.Value, ToUnitType(value.Unit));
    }

    template <Range R, typename T>
    KRYS_NODISCARD static RefPtr<PrimitiveValue> Resolve(IntegerRaw<R, T> value,
                                                         PropertyParserOptions) noexcept
    {
      return PrimitiveValue::CreateInteger(value.Value);
    }

    KRYS_NODISCARD static RefPtr<PrimitiveValue> Resolve(const css::specified::Calc auto &value,
                                                         PropertyParserOptions = {}) noexcept
    {
      return PrimitiveValue::Create(ShareRef(value.Calc()));
    }

    KRYS_NODISCARD static RefPtr<PrimitiveValue> Resolve(css::specified::Numeric auto value,
                                                         PropertyParserOptions options = {}) noexcept
    {
      return SwitchOn(krys::move(value), [&](auto &&value) { return Resolve(krys::move(value), options); });
    }

    template <Range nR, Range pR, typename T>
    KRYS_NODISCARD static RefPtr<PrimitiveValue>
      Resolve(const css::specified::NumberOrPercentageResolvedToNumber<nR, pR, T> &value,
              PropertyParserOptions options = {}) noexcept
    {
      return SwitchOn(
        value, [&](const css::specified::Number<nR, T> &value) -> RefPtr<PrimitiveValue>
        { return Resolve(value, options); },
        [&](const css::specified::Percentage<pR, T> &value) -> RefPtr<PrimitiveValue>
        {
          return SwitchOn(
            value, [&](const css::specified::Percentage<pR, T>::Raw &raw) -> RefPtr<PrimitiveValue>
            { return PrimitiveValue::Create(raw.Value / 100.0, UnitType::Number); },
            [&](const css::specified::Percentage<pR, T>::Calc &calc) -> RefPtr<PrimitiveValue>
            { return Resolve(calc, options); });
        });
    }
  };

  template <typename... Ts>
  struct PrimitiveValueResolver : MetaResolver<RefPtr<PrimitiveValue>, PrimitiveValueResolverBase, Ts...>
  {
    using MetaResolver<RefPtr<PrimitiveValue>, PrimitiveValueResolverBase, Ts...>::Resolve;
    using MetaResolver<RefPtr<PrimitiveValue>, PrimitiveValueResolverBase, Ts...>::ConsumeAndResolve;
  };
}
