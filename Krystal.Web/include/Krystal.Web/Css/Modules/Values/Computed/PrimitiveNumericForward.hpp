/*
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

#include "Krystal.Web/Css/Modules/Values/Specified/Range.hpp"

namespace krys::web::css::computed
{
  // MARK: Integer Primitive

  template <css::Range = css::All, typename = int>
  struct Integer;

  // MARK: Number Primitive

  template <css::Range = css::All, typename = double>
  struct Number;

  // MARK: Percentage Primitive

  template <css::Range = css::All, typename = double>
  struct Percentage;

  // MARK: Dimension Primitives

  template <css::Range = css::All, typename = double>
  struct Angle;

  template <css::Range = css::All, typename = float>
  struct Length;

  template <css::Range = css::All, typename = double>
  struct Time;

  template <css::Range = css::All, typename = double>
  struct Frequency;

  template <css::Range = css::NonNegative, typename = double>
  struct Resolution;

  template <css::Range = css::All, typename = double>
  struct Flex;

  // MARK: Dimension + Percentage Primitives

  template <css::Range = css::All, typename = float>
  struct AnglePercentage;

  template <css::Range = css::All, typename = float>
  struct LengthPercentage;
}
