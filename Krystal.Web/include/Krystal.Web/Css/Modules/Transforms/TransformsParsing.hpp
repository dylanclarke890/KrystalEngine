/*
// Copyright (C) 2016-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Rotate.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Scale.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Translate.hpp"

namespace krys::web::style
{
  struct Transform;
}

namespace krys::web::css
{
  class PropertyShorthand;
  struct PropertyParserResult;
  struct ParserContext;
  struct PropertyParserState;
  class TokenRange;
  class Value;

  namespace parse_property
  {
    // MARK: <transform-function> consuming (Value)
    KRYS_NODISCARD Maybe<css::specified::TransformFunction>
      ConsumeTransformFunction(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: <transform-list> consuming (Value)
    KRYS_NODISCARD Maybe<css::specified::TransformList>
      ConsumeTransformList(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: <'transform'> consuming (Value)
    KRYS_NODISCARD Maybe<css::specified::Transform> ConsumeTransform(TokenRange &tokens,
                                                                     PropertyParserState &state) noexcept;

    // MARK: <'translate'> consuming (Value)
    KRYS_NODISCARD Maybe<css::specified::Translate> ConsumeTranslate(TokenRange &tokens,
                                                                     PropertyParserState &state) noexcept;

    // MARK: <'scale'> consuming (Value)
    KRYS_NODISCARD Maybe<css::specified::Scale> ConsumeScale(TokenRange &tokens,
                                                             PropertyParserState &state) noexcept;

    // MARK: <'rotate'> consuming (Value)
    KRYS_NODISCARD Maybe<css::specified::Rotate> ConsumeRotate(TokenRange &tokens,
                                                               PropertyParserState &state) noexcept;

    // MARK: <'transform'> parsing (raw)
    /// @brief Parses @p string as a whole `transform` value into its style value, or nothing if it doesn't
    /// parse or its lengths need a style to resolve (`em`, viewport units, ...).
    KRYS_NODISCARD Maybe<css::computed::Transform> ParseTransformRaw(const CSSOMString &string,
                                                                     const ParserContext &context) noexcept;

    /// @brief Parses the `transform-origin` shorthand into its longhands.
    // https://drafts.csswg.org/css-transforms-1/#propdef-transform-origin
    KRYS_NODISCARD bool ConsumeTransformOriginShorthand(TokenRange &tokens, PropertyParserState &state,
                                                        const PropertyShorthand &shorthand,
                                                        PropertyParserResult &result) noexcept;

    /// @brief Parses the `perspective-origin` shorthand into its longhands.
    // https://drafts.csswg.org/css-transforms-2/#propdef-perspective-origin
    KRYS_NODISCARD bool ConsumePerspectiveOriginShorthand(TokenRange &tokens, PropertyParserState &state,
                                                          const PropertyShorthand &shorthand,
                                                          PropertyParserResult &result) noexcept;
  }
}
