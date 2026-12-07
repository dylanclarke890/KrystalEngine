/*
 * Copyright (C) 2011 Andreas Kling (kling@webkit.org)
 * Copyright (C) 2013 Adobe Systems Incorporated. All rights reserved.
 * Copyright (C) 2021-2023 Apple Inc. All rights reserved.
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
 *
 */

#include "Krystal.Web/Css/Values/Value.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Values/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/CustomPropertyValue.hpp"
#include "Krystal.Web/Css/Values/PendingSubstitutionValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include "Krystal.Web/Css/Values/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/VariableReferenceValue.hpp"
#include "Krystal.Web/Dom/Events/EventTarget.hpp"

namespace krys::web::css
{
  // The reference count, the packed header and the static flag, with nothing else.
  static_assert(sizeof(Value) == 8uz);

  template <typename Visitor>
  constexpr decltype(auto) Value::VisitDerived(Visitor &&visitor) noexcept
  {
    switch (_header.Type)
    {
      case ValueType::CustomProperty:
      {
        return std::invoke(std::forward<Visitor>(visitor), Downcast<CustomPropertyValue>(*this));
      }
      case ValueType::PendingSubstitution:
      {
        return std::invoke(std::forward<Visitor>(visitor), Downcast<PendingSubstitutionValue>(*this));
      }
      case ValueType::Primitive:
      {
        return std::invoke(std::forward<Visitor>(visitor), Downcast<PrimitiveValue>(*this));
      }
      case ValueType::Typed:
      {
        return std::invoke(std::forward<Visitor>(visitor), Downcast<TypedValueBase>(*this));
      }
      case ValueType::VariableReference:
      {
        return std::invoke(std::forward<Visitor>(visitor), Downcast<VariableReferenceValue>(*this));
      }
    }

    krys_unreachable();
  }

  template <typename Visitor>
  constexpr decltype(auto) Value::VisitDerived(Visitor &&visitor) const noexcept
  {
    return const_cast<Value &>(*this).VisitDerived(
      [&](auto &value) { return std::invoke(std::forward<Visitor>(visitor), std::as_const(value)); });
  }

  IterationStatus Value::VisitChildren(const Func<IterationStatus(Value &)> &func) const noexcept
  {
    return VisitDerived(
      [&](auto &value)
      {
        if constexpr (requires { value.CustomVisitChildren(func); })
        {
          return value.CustomVisitChildren(func);
        }
        else
        {
          return IterationStatus::Continue;
        }
      });
  }

  bool Value::MayDependOnBaseUrl() const noexcept
  {
    return VisitDerived(
      [&](auto &value)
      {
        if constexpr (requires { value.CustomMayDependOnBaseUrl(); })
        {
          return value.CustomMayDependOnBaseUrl();
        }
        else
        {
          return false;
        }
      });
  }

  bool Value::TraverseSubresources(const Func<bool(const CachedResource &)> &handler) const noexcept
  {
    return VisitDerived(
      [&](auto &value)
      {
        if constexpr (requires { value.CustomTraverseSubresources(handler); })
        {
          return value.CustomTraverseSubresources(handler);
        }
        else
        {
          return false;
        }
      });
  }

  css::ComputedStyleDependencies Value::ComputedStyleDependencies() const noexcept
  {
    css::ComputedStyleDependencies dependencies;
    CollectComputedStyleDependencies(dependencies);
    return dependencies;
  }

  void Value::CollectComputedStyleDependencies(css::ComputedStyleDependencies &dependencies) const noexcept
  {
    if (auto *asPrimitiveValue = DynamicDowncast<PrimitiveValue>(*this))
    {
      asPrimitiveValue->CollectComputedStyleDependencies(dependencies);
      return;
    }

    if (auto *asTypedValue = DynamicDowncast<TypedValueBase>(*this))
    {
      asTypedValue->CollectComputedStyleDependencies(dependencies);
    }
  }

  bool Value::CanResolveDependenciesWith(const ToLengthConversionData &conversionData) const noexcept
  {
    return ComputedStyleDependencies().CanResolveDependenciesWithConversionData(conversionData);
  }

  bool Value::Equals(const Value &other) const noexcept
  {
    if (_header.Type == other._header.Type)
    {
      return VisitDerived(
        [&]<typename TValue>(TValue &typedThis)
        {
          static_assert(!SameType<decltype(&TValue::Equals), decltype(&Value::Equals)>);
          return typedThis.Equals(Downcast<TValue>(other));
        });
    }

    return false;
  }

  bool Value::AddHash(size_t &seed) const noexcept
  {
    seed = CombineFastHashes(seed, _header.Type);

    // A class hashes its contents with an `AddDerivedHash`; without one, its values aren't hashed.
    return VisitDerived(
      [&](auto &value)
      {
        if constexpr (requires { value.AddDerivedHash(seed); })
        {
          return value.AddDerivedHash(seed);
        }
        else
        {
          return false;
        }
      });
  }

  namespace detail
  {
    RefPtr<PrimitiveValue> CreateTypedNumber(double value, UnitType unit) noexcept
    {
      return PrimitiveValue::Create(value, unit);
    }

    RefPtr<PrimitiveValue> CreateTypedNumber(specified::calc::Value &calc) noexcept
    {
      return PrimitiveValue::Create(ShareRef(calc));
    }
  }

  RefPtr<PrimitiveValue> Value::AsPrimitive() const noexcept
  {
    if (auto *primitiveValue = DynamicDowncast<PrimitiveValue>(*this))
    {
      return ShareRefPtr(const_cast<PrimitiveValue *>(primitiveValue));
    }
    auto *typedValue = DynamicDowncast<TypedValueBase>(*this);
    return typedValue ? typedValue->Number() : nullptr;
  }

  Ref<Value> TypedValueBase::CreateList(Span<const Ref<Value>> items) noexcept
  {
    krys_debug_assert(!items.empty());
    return Downcast<TypedValueBase>(*items[0])._operations->CreateList(items);
  }

  ValueListBuilder ListItems(const Value &value) noexcept
  {
    ValueListBuilder items;
    const auto *typed = DynamicDowncast<TypedValueBase>(value);
    if (typed && typed->IsList())
    {
      for (auto i = 0uz; i < typed->ItemCount(); ++i)
      {
        items.push_back(typed->Item(i));
      }
      return items;
    }
    items.push_back(ShareRef(const_cast<Value &>(value)));
    return items;
  }

  css::ValueId Value::TypedValueKeyword() const noexcept
  {
    return Downcast<TypedValueBase>(*this).Keyword();
  }

  CSSOMString Value::CssText(const SerialisationContext &context) const noexcept
  {
    return VisitDerived([&](auto &value) { return value.CustomCSSText(context); });
  }

  void Value::operator delete(Value *value, std::destroying_delete_t) noexcept
  {
    value->VisitDerived(
      []<typename TValue>(TValue &value)
      {
        // A typed value is destroyed as the `TypedValue` it is.
        if constexpr (requires { value.Destroy(); })
        {
          value.Destroy();
        }
        else
        {
          std::destroy_at(&value);
          ::operator delete(&value);
        }
      });
  }
}
