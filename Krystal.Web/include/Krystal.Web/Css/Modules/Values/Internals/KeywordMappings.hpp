/*
 * Copyright (C) 2007 Alexey Proskuryakov <ap@nypop.com>.
 * Copyright (C) 2008-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 * Copyright (C) 2009 Jeff Schiller <codedread@gmail.com>
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include <utility>

namespace krys::web::style
{
  template <typename>
  struct ValueRepresentation;
}

/// @file
/// @brief Maps a keyword enum to and from its CSS keywords. A computed type's header defines its own mapping:
/// define `KRYS_MAPPING_TYPE` (the enum) and `KRYS_MAPPING_FOR_EACH(CASE)` (a `CASE(Enumerator)` per keyword,
/// named as the keyword's `ValueId`), use `KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS` in `krys::web`, then
/// undefine both.

namespace krys::web
{
  template <typename TargetType>
  KRYS_NODISCARD constexpr TargetType FromValueId(css::ValueId) noexcept;
}

#define KRYS_EMIT_TO_VALUE_ID_SWITCH_CASE(VALUE)                                                             \
  case KRYS_MAPPING_TYPE::VALUE: return css::ValueId::VALUE;
#define KRYS_EMIT_FROM_VALUE_ID_SWITCH_CASE(VALUE)                                                           \
  case css::ValueId::VALUE: return KRYS_MAPPING_TYPE::VALUE;
#define KRYS_EMIT_VALUE_REPRESENTATION_SWITCH_CASE(VALUE)                                                    \
  case KRYS_MAPPING_TYPE::VALUE: return visitor(css::keywords::VALUE {});

#define KRYS_DEFINE_TO_VALUE_ID_FUNCTION                                                                     \
  KRYS_NODISCARD constexpr css::ValueId ToValueId(KRYS_MAPPING_TYPE value) noexcept                          \
  {                                                                                                          \
    switch (value)                                                                                           \
    {                                                                                                        \
      KRYS_MAPPING_FOR_EACH(KRYS_EMIT_TO_VALUE_ID_SWITCH_CASE)                                               \
    }                                                                                                        \
    krys_debug_assert_msg(false, "Unexpected value");                                                        \
    return css::ValueId::Invalid;                                                                            \
  }

#define KRYS_DEFINE_FROM_VALUE_ID_FUNCTION                                                                   \
  template <>                                                                                                \
  KRYS_NODISCARD constexpr KRYS_MAPPING_TYPE FromValueId(css::ValueId value) noexcept                        \
  {                                                                                                          \
    switch (value)                                                                                           \
    {                                                                                                        \
      KRYS_MAPPING_FOR_EACH(KRYS_EMIT_FROM_VALUE_ID_SWITCH_CASE)                                             \
      default: break;                                                                                        \
    }                                                                                                        \
    krys_debug_assert_msg(false, "Unexpected value");                                                        \
    return {};                                                                                               \
  }

#define KRYS_DEFINE_VALUE_REPRESENTATION_FUNCTION                                                            \
  template <>                                                                                                \
  struct style::ValueRepresentation<KRYS_MAPPING_TYPE>                                                       \
  {                                                                                                          \
    template <typename... F>                                                                                 \
    constexpr decltype(auto) operator()(KRYS_MAPPING_TYPE value, F &&...f) noexcept                          \
    {                                                                                                        \
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);                                             \
      switch (value)                                                                                         \
      {                                                                                                      \
        KRYS_MAPPING_FOR_EACH(KRYS_EMIT_VALUE_REPRESENTATION_SWITCH_CASE)                                    \
      }                                                                                                      \
      krys_unreachable();                                                                                    \
    }                                                                                                        \
  };

#define KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS                                                               \
  KRYS_DEFINE_TO_VALUE_ID_FUNCTION                                                                           \
  KRYS_DEFINE_FROM_VALUE_ID_FUNCTION                                                                         \
  KRYS_DEFINE_VALUE_REPRESENTATION_FUNCTION
