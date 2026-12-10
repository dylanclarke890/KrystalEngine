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

#include "Krystal.Web/Css/Values/Computed/Calc/Tree.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/Tree.hpp"

namespace krys::web::css::specified::calc
{
  template <typename>
  struct ToCalculationMapping;

  template <>
  struct ToCalculationMapping<Sum>
  {
    using type = computed::calc::Sum;
  };

  template <>
  struct ToCalculationMapping<Product>
  {
    using type = computed::calc::Product;
  };

  template <>
  struct ToCalculationMapping<Negate>
  {
    using type = computed::calc::Negate;
  };

  template <>
  struct ToCalculationMapping<Invert>
  {
    using type = computed::calc::Invert;
  };

  template <>
  struct ToCalculationMapping<Min>
  {
    using type = computed::calc::Min;
  };

  template <>
  struct ToCalculationMapping<Max>
  {
    using type = computed::calc::Max;
  };

  template <>
  struct ToCalculationMapping<Clamp>
  {
    using type = computed::calc::Clamp;
  };

  template <>
  struct ToCalculationMapping<RoundNearest>
  {
    using type = computed::calc::RoundNearest;
  };

  template <>
  struct ToCalculationMapping<RoundUp>
  {
    using type = computed::calc::RoundUp;
  };

  template <>
  struct ToCalculationMapping<RoundDown>
  {
    using type = computed::calc::RoundDown;
  };

  template <>
  struct ToCalculationMapping<RoundToZero>
  {
    using type = computed::calc::RoundToZero;
  };

  template <>
  struct ToCalculationMapping<Mod>
  {
    using type = computed::calc::Mod;
  };

  template <>
  struct ToCalculationMapping<Rem>
  {
    using type = computed::calc::Rem;
  };

  template <>
  struct ToCalculationMapping<Sin>
  {
    using type = computed::calc::Sin;
  };

  template <>
  struct ToCalculationMapping<Cos>
  {
    using type = computed::calc::Cos;
  };

  template <>
  struct ToCalculationMapping<Tan>
  {
    using type = computed::calc::Tan;
  };

  template <>
  struct ToCalculationMapping<Asin>
  {
    using type = computed::calc::Asin;
  };

  template <>
  struct ToCalculationMapping<Acos>
  {
    using type = computed::calc::Acos;
  };

  template <>
  struct ToCalculationMapping<Atan>
  {
    using type = computed::calc::Atan;
  };

  template <>
  struct ToCalculationMapping<Atan2>
  {
    using type = computed::calc::Atan2;
  };

  template <>
  struct ToCalculationMapping<Pow>
  {
    using type = computed::calc::Pow;
  };

  template <>
  struct ToCalculationMapping<Sqrt>
  {
    using type = computed::calc::Sqrt;
  };

  template <>
  struct ToCalculationMapping<Hypot>
  {
    using type = computed::calc::Hypot;
  };

  template <>
  struct ToCalculationMapping<Log>
  {
    using type = computed::calc::Log;
  };

  template <>
  struct ToCalculationMapping<Exp>
  {
    using type = computed::calc::Exp;
  };

  template <>
  struct ToCalculationMapping<Abs>
  {
    using type = computed::calc::Abs;
  };

  template <>
  struct ToCalculationMapping<Sign>
  {
    using type = computed::calc::Sign;
  };

  template <>
  struct ToCalculationMapping<Random>
  {
    using type = computed::calc::Random;
  };

  template <>
  struct ToCalculationMapping<Progress>
  {
    using type = computed::calc::Progress;
  };

  template <typename>
  struct ToCalcMapping;

  template <>

  struct ToCalcMapping<computed::calc::Sum>
  {
    using type = Sum;
  };

  template <>
  struct ToCalcMapping<computed::calc::Product>
  {
    using type = Product;
  };

  template <>
  struct ToCalcMapping<computed::calc::Negate>
  {
    using type = Negate;
  };

  template <>
  struct ToCalcMapping<computed::calc::Invert>
  {
    using type = Invert;
  };

  template <>
  struct ToCalcMapping<computed::calc::Min>
  {
    using type = Min;
  };

  template <>
  struct ToCalcMapping<computed::calc::Max>
  {
    using type = Max;
  };

  template <>
  struct ToCalcMapping<computed::calc::Clamp>
  {
    using type = Clamp;
  };

  template <>
  struct ToCalcMapping<computed::calc::RoundNearest>
  {
    using type = RoundNearest;
  };

  template <>
  struct ToCalcMapping<computed::calc::RoundUp>
  {
    using type = RoundUp;
  };

  template <>
  struct ToCalcMapping<computed::calc::RoundDown>
  {
    using type = RoundDown;
  };

  template <>
  struct ToCalcMapping<computed::calc::RoundToZero>
  {
    using type = RoundToZero;
  };

  template <>
  struct ToCalcMapping<computed::calc::Mod>
  {
    using type = Mod;
  };

  template <>
  struct ToCalcMapping<computed::calc::Rem>
  {
    using type = Rem;
  };

  template <>
  struct ToCalcMapping<computed::calc::Sin>
  {
    using type = Sin;
  };

  template <>
  struct ToCalcMapping<computed::calc::Cos>
  {
    using type = Cos;
  };

  template <>
  struct ToCalcMapping<computed::calc::Tan>
  {
    using type = Tan;
  };

  template <>
  struct ToCalcMapping<computed::calc::Asin>
  {
    using type = Asin;
  };

  template <>
  struct ToCalcMapping<computed::calc::Acos>
  {
    using type = Acos;
  };

  template <>
  struct ToCalcMapping<computed::calc::Atan>
  {
    using type = Atan;
  };

  template <>
  struct ToCalcMapping<computed::calc::Atan2>
  {
    using type = Atan2;
  };

  template <>
  struct ToCalcMapping<computed::calc::Pow>
  {
    using type = Pow;
  };

  template <>
  struct ToCalcMapping<computed::calc::Sqrt>
  {
    using type = Sqrt;
  };

  template <>
  struct ToCalcMapping<computed::calc::Hypot>
  {
    using type = Hypot;
  };

  template <>
  struct ToCalcMapping<computed::calc::Log>
  {
    using type = Log;
  };

  template <>
  struct ToCalcMapping<computed::calc::Exp>
  {
    using type = Exp;
  };

  template <>
  struct ToCalcMapping<computed::calc::Abs>
  {
    using type = Abs;
  };

  template <>
  struct ToCalcMapping<computed::calc::Sign>
  {
    using type = Sign;
  };

  template <>
  struct ToCalcMapping<computed::calc::Random>
  {
    using type = Random;
  };

  template <>
  struct ToCalcMapping<computed::calc::Progress>
  {
    using type = Progress;
  };

  template <typename T>
  using ToCalculationTreeOp = typename ToCalculationMapping<T>::type;

  template <typename T>
  using ToCalcTreeOp = typename ToCalcMapping<T>::type;
}
