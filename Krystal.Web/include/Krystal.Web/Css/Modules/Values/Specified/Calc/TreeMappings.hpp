/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/Values/Computed/Calc/Tree.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Tree.hpp"

namespace krys::web::css::specified::calc
{
  template <typename>
  struct ToCalculationMapping;

  template <>
  struct ToCalculationMapping<Sum>
  {
    using type = css::computed::calc::Sum;
  };

  template <>
  struct ToCalculationMapping<Product>
  {
    using type = css::computed::calc::Product;
  };

  template <>
  struct ToCalculationMapping<Negate>
  {
    using type = css::computed::calc::Negate;
  };

  template <>
  struct ToCalculationMapping<Invert>
  {
    using type = css::computed::calc::Invert;
  };

  template <>
  struct ToCalculationMapping<Min>
  {
    using type = css::computed::calc::Min;
  };

  template <>
  struct ToCalculationMapping<Max>
  {
    using type = css::computed::calc::Max;
  };

  template <>
  struct ToCalculationMapping<Clamp>
  {
    using type = css::computed::calc::Clamp;
  };

  template <>
  struct ToCalculationMapping<RoundNearest>
  {
    using type = css::computed::calc::RoundNearest;
  };

  template <>
  struct ToCalculationMapping<RoundUp>
  {
    using type = css::computed::calc::RoundUp;
  };

  template <>
  struct ToCalculationMapping<RoundDown>
  {
    using type = css::computed::calc::RoundDown;
  };

  template <>
  struct ToCalculationMapping<RoundToZero>
  {
    using type = css::computed::calc::RoundToZero;
  };

  template <>
  struct ToCalculationMapping<Mod>
  {
    using type = css::computed::calc::Mod;
  };

  template <>
  struct ToCalculationMapping<Rem>
  {
    using type = css::computed::calc::Rem;
  };

  template <>
  struct ToCalculationMapping<Sin>
  {
    using type = css::computed::calc::Sin;
  };

  template <>
  struct ToCalculationMapping<Cos>
  {
    using type = css::computed::calc::Cos;
  };

  template <>
  struct ToCalculationMapping<Tan>
  {
    using type = css::computed::calc::Tan;
  };

  template <>
  struct ToCalculationMapping<Asin>
  {
    using type = css::computed::calc::Asin;
  };

  template <>
  struct ToCalculationMapping<Acos>
  {
    using type = css::computed::calc::Acos;
  };

  template <>
  struct ToCalculationMapping<Atan>
  {
    using type = css::computed::calc::Atan;
  };

  template <>
  struct ToCalculationMapping<Atan2>
  {
    using type = css::computed::calc::Atan2;
  };

  template <>
  struct ToCalculationMapping<Pow>
  {
    using type = css::computed::calc::Pow;
  };

  template <>
  struct ToCalculationMapping<Sqrt>
  {
    using type = css::computed::calc::Sqrt;
  };

  template <>
  struct ToCalculationMapping<Hypot>
  {
    using type = css::computed::calc::Hypot;
  };

  template <>
  struct ToCalculationMapping<Log>
  {
    using type = css::computed::calc::Log;
  };

  template <>
  struct ToCalculationMapping<Exp>
  {
    using type = css::computed::calc::Exp;
  };

  template <>
  struct ToCalculationMapping<Abs>
  {
    using type = css::computed::calc::Abs;
  };

  template <>
  struct ToCalculationMapping<Sign>
  {
    using type = css::computed::calc::Sign;
  };

  template <>
  struct ToCalculationMapping<Random>
  {
    using type = css::computed::calc::Random;
  };

  template <>
  struct ToCalculationMapping<Progress>
  {
    using type = css::computed::calc::Progress;
  };

  template <typename>
  struct ToCalcMapping;

  template <>

  struct ToCalcMapping<css::computed::calc::Sum>
  {
    using type = Sum;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Product>
  {
    using type = Product;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Negate>
  {
    using type = Negate;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Invert>
  {
    using type = Invert;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Min>
  {
    using type = Min;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Max>
  {
    using type = Max;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Clamp>
  {
    using type = Clamp;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::RoundNearest>
  {
    using type = RoundNearest;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::RoundUp>
  {
    using type = RoundUp;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::RoundDown>
  {
    using type = RoundDown;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::RoundToZero>
  {
    using type = RoundToZero;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Mod>
  {
    using type = Mod;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Rem>
  {
    using type = Rem;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Sin>
  {
    using type = Sin;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Cos>
  {
    using type = Cos;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Tan>
  {
    using type = Tan;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Asin>
  {
    using type = Asin;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Acos>
  {
    using type = Acos;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Atan>
  {
    using type = Atan;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Atan2>
  {
    using type = Atan2;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Pow>
  {
    using type = Pow;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Sqrt>
  {
    using type = Sqrt;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Hypot>
  {
    using type = Hypot;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Log>
  {
    using type = Log;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Exp>
  {
    using type = Exp;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Abs>
  {
    using type = Abs;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Sign>
  {
    using type = Sign;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Random>
  {
    using type = Random;
  };

  template <>
  struct ToCalcMapping<css::computed::calc::Progress>
  {
    using type = Progress;
  };

  template <typename T>
  using ToCalculationTreeOp = typename ToCalculationMapping<T>::type;

  template <typename T>
  using ToCalcTreeOp = typename ToCalcMapping<T>::type;
}
