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

#include "Krystal.Web/Css/Modules/Values/Specified/Calc/SymbolTable.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/TreeParser.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/TreeSimplification.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Value.hpp"

namespace krys::web::css::specified::calc
{
  RefPtr<Value> Value::Parse(TokenRange &tokens, PropertyParserState &state, css::Category category,
                             css::Range range, AllowedSymbols symbolsAllowed,
                             PropertyParserOptions propertyOptions) noexcept
  {
    auto parserOptions = ParserOptions {
      .Category = category,
      .Range = range,
      .AllowedSymbols = krys::move(symbolsAllowed),
      .PropertyOptions = propertyOptions,
    };
    auto simplificationOptions = SimplificationOptions {
      .Category = category,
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

    return AdoptRefPtr(new Value(category, range, krys::move(*tree)));
  }
}
