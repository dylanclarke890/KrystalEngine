/*
 * Copyright (C) 2011, 2012 Google Inc. All rights reserved.
 * Copyright (C) 2014-2021 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 * copyright notice, this list of conditions and the following disclaimer
 * in the documentation and/or other materials provided with the
 * distribution.
 *     * Neither the name of Google Inc. nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Values/Computed/Calc/TreeConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/LengthResolution.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/SymbolTable.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/Tree.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/TreeEvaluation.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/TreeParser.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/TreeSerialisation.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/TreeSimplification.hpp"
#include "Krystal.Web/Css/Values/Traits/NoConversionDataRequiredTag.hpp"
#include "Krystal.Web/Css/Values/Traits/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Values/Units/NumericKind.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::css::specified::calc
{
  Ref<Value> Value::Create(NumericKind kind, NumericRange range, calc::Tree &&tree) noexcept
  {
    return AdoptRef(*new Value(kind, range, krys::move(tree)));
  }

  Value::Value(NumericKind kind, NumericRange range, calc::Tree &&tree) noexcept
      : _kind {kind}, _range {range}, _tree {krys::move(tree)}
  {
  }

  Value::~Value() noexcept = default;

  bool Value::IsPercentageWithLength() const noexcept
  {
    return _kind == NumericKind::LengthPercentage && _tree.Type.PercentHint
           && !krys::HoldsAlternative<Percentage>(_tree.Root);
  }

  UnitType Value::PrimitiveType() const noexcept
  {
    switch (_kind)
    {
      case NumericKind::Integer:
      {
        return UnitType::Integer;
      }
      case NumericKind::Number:
      {
        return UnitType::Number;
      }
      case NumericKind::Percentage:
      {
        return UnitType::Percentage;
      }
      case NumericKind::Length:
      {
        return UnitType::px;
      }
      case NumericKind::Angle:
      {
        return UnitType::deg;
      }
      case NumericKind::Time:
      {
        return UnitType::s;
      }
      case NumericKind::Frequency:
      {
        return UnitType::hz;
      }
      case NumericKind::Resolution:
      {
        return UnitType::dppx;
      }
      case NumericKind::Flex:
      {
        return UnitType::fr;
      }
      case NumericKind::LengthPercentage:
      {
        if (!_tree.Type.PercentHint)
        {
          return UnitType::px;
        }

        if (krys::HoldsAlternative<Percentage>(_tree.Root))
        {
          return UnitType::Percentage;
        }

        return UnitType::Unknown;
      }
      case NumericKind::AnglePercentage:
      {
        if (!_tree.Type.PercentHint)
        {
          return UnitType::deg;
        }

        if (krys::HoldsAlternative<Percentage>(_tree.Root))
        {
          return UnitType::Percentage;
        }

        return UnitType::Unknown;
      }
    }

    krys_unreachable();
  }

  void Value::CollectDependencies(ComputedStyleDependencies &dependencies) const noexcept
  {
    calc::CollectDependencies(_tree, dependencies);
  }

  CSSOMString Value::CssText() const noexcept
  {
    const auto options = SerialisationOptions {
      .Range = _range,
    };
    return SerialisationForCss(_tree, options);
  }

  bool Value::Equals(const Value &other) const noexcept
  {
    return _tree.Root == other._tree.Root;
  }

  double Value::ClampToPermittedRange(double value) const noexcept
  {
    // If a top-level calculation would produce a value whose numeric part is NaN,
    // it instead act as though the numeric part is 0.
    value = std::isnan(value) ? 0 : value;

    // If an <angle> must be converted due to exceeding the implementation-defined range of supported values,
    // it must be clamped to the nearest supported multiple of 360deg.
    if (_kind == NumericKind::Angle && std::isinf(value))
    {
      return 0;
    }

    if (_kind == NumericKind::Integer)
    {
      value = std::floor(value + 0.5);
    }

    return std::clamp(value, _range.Min, _range.Max);
  }

  RefPtr<Value> Value::Parse(TokenRange &tokens, PropertyParserState &state, NumericKind kind,
                             NumericRange range, AllowedSymbols symbolsAllowed,
                             NumberParsingOptions numberOptions) noexcept
  {
    auto parserOptions = ParserOptions {
      .Kind = kind,
      .Range = range,
      .AllowedSymbols = krys::move(symbolsAllowed),
      .NumberOptions = numberOptions,
    };
    auto simplificationOptions = SimplificationOptions {
      .Kind = kind,
      .Range = range,
      .ConversionData = null,
      .SymbolTable = {},
      .AllowZeroValueLengthRemovalFromSum = false,
    };

    auto tree = ParseAndSimplify(tokens, state, parserOptions, simplificationOptions);
    if (!tree)
    {
      return nullptr;
    }

    return AdoptRefPtr(new Value(kind, range, krys::move(*tree)));
  }

  Ref<Value> Value::Create(const computed::calc::Value &value) noexcept
  {
    auto kind = value.GetKind();
    auto range = value.GetRange();

    auto toSpecifiedOptions = computed::calc::ToSpecifiedOptions {
      .Kind = kind,
      .Range = range,
    };
    return Value::Create(kind, range, computed::calc::ToSpecified(value.GetTree(), toSpecifiedOptions));
  }

  Ref<Value> Value::CopySimplified(const ToLengthConversionData &conversionData) const noexcept
  {
    return CopySimplified(conversionData, {});
  }

  Ref<Value> Value::CopySimplified(const ToLengthConversionData &conversionData,
                                   const SymbolTable &symbolTable) const noexcept
  {
    auto simplificationOptions = SimplificationOptions {
      .Kind = _kind,
      .Range = _range,
      .ConversionData = conversionData,
      .SymbolTable = symbolTable,
      .AllowZeroValueLengthRemovalFromSum = true,
    };

    if (!CanSimplify(_tree, simplificationOptions))
    {
      return ShareRef(const_cast<Value &>(*this));
    }

    return Create(_kind, _range, CopyAndSimplify(_tree, simplificationOptions));
  }

  Ref<Value> Value::CopySimplified(NoConversionDataRequiredTag tag) const noexcept
  {
    return CopySimplified(tag, {});
  }

  Ref<Value> Value::CopySimplified(NoConversionDataRequiredTag, const SymbolTable &symbolTable) const noexcept
  {
    auto simplificationOptions = SimplificationOptions {
      .Kind = _kind,
      .Range = _range,
      .ConversionData = null,
      .SymbolTable = symbolTable,
      .AllowZeroValueLengthRemovalFromSum = true,
    };

    if (!CanSimplify(_tree, simplificationOptions))
    {
      return ShareRef(const_cast<Value &>(*this));
    }

    return Create(_kind, _range, CopyAndSimplify(_tree, simplificationOptions));
  }

  double Value::DoubleValue(const ToLengthConversionData &conversionData) const noexcept
  {
    return DoubleValue(conversionData, {});
  }

  double Value::DoubleValue(const ToLengthConversionData &conversionData,
                            const SymbolTable &symbolTable) const noexcept
  {
    auto options = EvaluationOptions {
      .Kind = _kind,
      .Range = _range,
      .ConversionData = conversionData,
      .SymbolTable = symbolTable,
    };
    return ClampToPermittedRange(EvaluateDouble(_tree, options).value_or(0));
  }

  double Value::DoubleValue(NoConversionDataRequiredTag tag) const noexcept
  {
    return DoubleValue(tag, {});
  }

  double Value::DoubleValue(NoConversionDataRequiredTag, const SymbolTable &symbolTable) const noexcept
  {
    auto options = EvaluationOptions {
      .Kind = _kind,
      .Range = _range,
      .ConversionData = null,
      .SymbolTable = symbolTable,
    };
    return ClampToPermittedRange(EvaluateDouble(_tree, options).value_or(0));
  }

  double Value::ComputeLengthPx(const ToLengthConversionData &conversionData) const noexcept
  {
    return ComputeLengthPx(conversionData, {});
  }

  double Value::ComputeLengthPx(const ToLengthConversionData &conversionData,
                                const SymbolTable &symbolTable) const noexcept
  {
    auto options = EvaluationOptions {
      .Kind = _kind,
      .Range = _range,
      .ConversionData = conversionData,
      .SymbolTable = symbolTable,
    };
    return ClampToPermittedRange(css::ComputeNonCalcLengthDouble(EvaluateDouble(_tree, options).value_or(0),
                                                                 LengthUnit::Px, conversionData));
  }

  Ref<computed::calc::Value>
    Value::CreateCalculationValue(const ToLengthConversionData &conversionData) const noexcept
  {
    return CreateCalculationValue(conversionData, {});
  }

  Ref<computed::calc::Value> Value::CreateCalculationValue(const ToLengthConversionData &conversionData,
                                                           const SymbolTable &symbolTable) const noexcept
  {
    auto toComputedOptions = computed::calc::ToComputedOptions {
      .Kind = _kind,
      .Range = _range,
      .ConversionData = conversionData,
      .SymbolTable = symbolTable,
    };
    return computed::calc::Value::Create(_kind, _range, computed::calc::ToComputed(_tree, toComputedOptions));
  }

  Ref<computed::calc::Value> Value::CreateCalculationValue(NoConversionDataRequiredTag tag) const noexcept
  {
    return CreateCalculationValue(tag, {});
  }

  Ref<computed::calc::Value> Value::CreateCalculationValue(NoConversionDataRequiredTag,
                                                           const SymbolTable &symbolTable) const noexcept
  {
    krys_debug_assert(!_tree.RequiresConversionData);

    auto toComputedOptions = computed::calc::ToComputedOptions {
      .Kind = _kind,
      .Range = _range,
      .ConversionData = null,
      .SymbolTable = symbolTable,
    };
    return computed::calc::Value::Create(_kind, _range, computed::calc::ToComputed(_tree, toComputedOptions));
  }
}
