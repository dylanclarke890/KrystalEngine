/*
 * (C) 1999 Lars Knoll (knoll@kde.org)
 * (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2004-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2015 Google Inc. All rights reserved.
 * Copyright (C) 2006 Andrew Wellington (proton@wiretapped.net)
 * Copyright (C) 2006 Graham Dennis (graham.dennis@gmail.com)
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web
{
  /// @brief Capitalizes the first letter of each word of @p string, which follows @p previousCharacter.
  KRYS_NODISCARD utf8_string Capitalize(utf8_stringview string,
                                        utf8_stringview previousCharacter = u8" ") noexcept;

  /// @brief Turns each tab and segment break of @p text into a space, if @p style asks for that
  /// (`preserve-spaces`).
  /// @see https://drafts.csswg.org/css-text-4/#white-space-phase-1
  KRYS_NODISCARD utf8_string TransformWhiteSpace(const css::ComputedStyle &style, utf8_string text) noexcept;

  /// @brief Applies @p style's text transform to @p text, which follows @p previousCharacter.
  KRYS_NODISCARD utf8_string ApplyTextTransform(const css::ComputedStyle &style, utf8_string text,
                                                utf8_stringview previousCharacter = u8" ") noexcept;
}
