/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/SymbolTable.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/UnevaluatedCalc.hpp"
#include "Krystal.Web/CSS/Values/Traits/NoConversionDataRequiredTag.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToLengthConversionData.hpp"

namespace krys::web::css::specified
{
  UnevaluatedCalcBase UnevaluatedCalcBase::SimplifyBase(const ToLengthConversionData &conversionData,
                                                        const SymbolTable &symbolTable) const noexcept
  {
    return UnevaluatedCalcBase {_calc->CopySimplified(conversionData, symbolTable)};
  }

  double UnevaluatedCalcBase::Evaluate(NumericKind kind, const ComputationContext &context) const noexcept
  {
    return Evaluate(kind, context.ToLengthConversionData(), {});
  }

  double UnevaluatedCalcBase::Evaluate(NumericKind kind, const ComputationContext &context,
                                       const SymbolTable &symbolTable) const noexcept
  {
    return Evaluate(kind, context.ToLengthConversionData(), symbolTable);
  }

  double UnevaluatedCalcBase::Evaluate(NumericKind kind,
                                       const ToLengthConversionData &conversionData) const noexcept
  {
    return Evaluate(kind, conversionData, {});
  }

  double UnevaluatedCalcBase::Evaluate(KRYS_MAYBE_UNUSED NumericKind kind,
                                       const ToLengthConversionData &conversionData,
                                       const SymbolTable &symbolTable) const noexcept
  {
    krys_debug_assert(_calc->GetKind() == kind);
    return _calc->DoubleValue(conversionData, symbolTable);
  }

  double UnevaluatedCalcBase::Evaluate(NumericKind kind, NoConversionDataRequiredTag tag) const noexcept
  {
    return Evaluate(kind, tag, {});
  }

  double UnevaluatedCalcBase::Evaluate(KRYS_MAYBE_UNUSED NumericKind kind, NoConversionDataRequiredTag tag,
                                       const SymbolTable &symbolTable) const noexcept
  {
    krys_debug_assert(_calc->GetKind() == kind);
    return _calc->DoubleValue(tag, symbolTable);
  }
}
