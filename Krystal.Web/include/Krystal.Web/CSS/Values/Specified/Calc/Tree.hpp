/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/Types/AnchorSize.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Properties/PropertyId.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/CalcType.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/Operator.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitType.hpp"
#include <tuple>

namespace krys::web::css
{
  struct ComputedStyleDependencies;
}

namespace krys::web::css::computed::calc
{
  struct Abs;
  struct Acos;
  struct Asin;
  struct Atan;
  struct Atan2;
  struct Clamp;
  struct Cos;
  struct Exp;
  struct Hypot;
  struct Invert;
  struct Log;
  struct Max;
  struct Min;
  struct Mod;
  struct Negate;
  struct Pow;
  struct Product;
  struct Progress;
  struct Random;
  struct Rem;
  struct RoundDown;
  struct RoundNearest;
  struct RoundToZero;
  struct RoundUp;
  struct Sign;
  struct Sin;
  struct Sqrt;
  struct Sum;
  struct Tan;
}

namespace krys::web::css
{
  enum class UnitType : uint8;
}

namespace krys::web::css::specified::calc
{
  // Math Operators.
  struct Invert;
  struct Negate;
  struct Product;
  struct Sum;

  // Math Functions.
  struct Abs;
  struct Acos;
  struct Asin;
  struct Atan;
  struct Atan2;
  struct Clamp;
  struct Cos;
  struct Exp;
  struct Hypot;
  struct Log;
  struct Max;
  struct Min;
  struct Mod;
  struct Pow;
  struct Progress;
  struct Random;
  struct Rem;
  struct RoundDown;
  struct RoundNearest;
  struct RoundToZero;
  struct RoundUp;
  struct Sign;
  struct Sin;
  struct Sqrt;
  struct Tan;

  // CSS Anchor Positioning functions.
  struct Anchor;
  struct AnchorSize;

  template <typename Operation>
  concept Leaf = requires(Operation) { Operation::IsLeaf == true; };

  template <typename Operation>
  concept Numeric = requires(Operation) { Operation::IsNumeric == true; };

  // Leaf Values
  struct Number
  {
    constexpr static bool IsLeaf = true;
    constexpr static bool IsNumeric = true;

    double Value;

    bool operator==(const Number &) const noexcept = default;
  };

  struct Percentage
  {
    constexpr static bool IsLeaf = true;
    constexpr static bool IsNumeric = true;

    double Value;
    Type::PercentHintValue Hint;

    bool operator==(const Percentage &) const noexcept = default;
  };

  enum class Dimension : uint8
  {
    Length,
    Angle,
    Time,
    Frequency,
    Resolution,
    Flex,
  };

  struct CanonicalDimension
  {
    constexpr static bool IsLeaf = true;
    constexpr static bool IsNumeric = true;

    double Value;
    calc::Dimension Dimension;

    bool operator==(const CanonicalDimension &) const noexcept = default;
  };

  struct NonCanonicalDimension
  {
    constexpr static bool IsLeaf = true;
    constexpr static bool IsNumeric = true;

    double Value;
    UnitType Unit;

    bool operator==(const NonCanonicalDimension &) const noexcept = default;
  };

  struct Symbol
  {
    constexpr static bool IsLeaf = true;

    KeywordId Id;
    UnitType Unit;

    bool operator==(const Symbol &) const noexcept = default;
  };

  // Tree Counting Functions
  // @see https://drafts.csswg.org/css-values-5/#tree-counting
  // NOTE: As these functions don't have any parameters, they are leaf nodes.

  struct SiblingCount
  {
    constexpr static bool IsLeaf = true;
    constexpr static auto Id = KeywordId::SiblingCount;

    /// @grammar <sibling-count()> = sibling-count()
    // - INPUT: none
    // - OUTPUT: integer

    bool operator==(const SiblingCount &) const noexcept = default;
  };

  struct SiblingIndex
  {
    constexpr static bool IsLeaf = true;
    constexpr static auto Id = KeywordId::SiblingIndex;

    /// @grammar <sibling-index()> = sibling-index()
    // - INPUT: none
    // - OUTPUT: integer

    bool operator==(const SiblingIndex &) const noexcept = default;
  };

  template <typename Operation>
  struct IndirectNode
  {
    calc::Type Type;
    UniquePtr<Operation> Op;

    IndirectNode(calc::Type type, UniquePtr<Operation> op) noexcept : Type {type}, Op {krys::move(op)}
    {
    }

    // Copies are deep: a tree owns its nodes.
    IndirectNode(const IndirectNode &other) noexcept
        : Type {other.Type}, Op {CreateUnique<Operation>(*other.Op)}
    {
    }

    IndirectNode(IndirectNode &&) noexcept = default;

    IndirectNode &operator=(const IndirectNode &other) noexcept
    {
      auto op = CreateUnique<Operation>(*other.Op);
      Type = other.Type;
      Op = krys::move(op);
      return *this;
    }

    IndirectNode &operator=(IndirectNode &&) noexcept = default;

    KRYS_NODISCARD const Operation &operator*() const noexcept
    {
      return *Op;
    }

    KRYS_NODISCARD Operation &operator*() noexcept
    {
      return *Op;
    }

    KRYS_NODISCARD const Operation *operator->() const noexcept
    {
      return Op.get();
    }

    KRYS_NODISCARD Operation *operator->() noexcept
    {
      return Op.get();
    }

    KRYS_NODISCARD operator const Operation &() const noexcept
    {
      return *Op;
    }

    KRYS_NODISCARD operator Operation &() noexcept
    {
      return *Op;
    }

    KRYS_NODISCARD bool operator==(const IndirectNode<Operation> &other) const noexcept
    {
      return Type == other.Type && (Op == other.Op || (Op && other.Op && *Op == *other.Op));
    }
  };

  using Node =
    Variant<Number, Percentage, CanonicalDimension, NonCanonicalDimension, Symbol, SiblingCount, SiblingIndex,
            IndirectNode<Sum>, IndirectNode<Product>, IndirectNode<Negate>, IndirectNode<Invert>,
            IndirectNode<Min>, IndirectNode<Max>, IndirectNode<Clamp>, IndirectNode<RoundNearest>,
            IndirectNode<RoundUp>, IndirectNode<RoundDown>, IndirectNode<RoundToZero>, IndirectNode<Mod>,
            IndirectNode<Rem>, IndirectNode<Sin>, IndirectNode<Cos>, IndirectNode<Tan>, IndirectNode<Asin>,
            IndirectNode<Acos>, IndirectNode<Atan>, IndirectNode<Atan2>, IndirectNode<Pow>,
            IndirectNode<Sqrt>, IndirectNode<Hypot>, IndirectNode<Log>, IndirectNode<Exp>, IndirectNode<Abs>,
            IndirectNode<Sign>, IndirectNode<Random>, IndirectNode<Progress>, IndirectNode<Anchor>,
            IndirectNode<AnchorSize>>;

  struct Child
  {
    Node Value;

    template <typename T>
    requires std::constructible_from<Node, T>
    Child(T &&) noexcept;

    KRYS_FORWARD_VARIANT_FUNCTIONS(Child, Value)

    bool operator==(const Child &) const noexcept = default;
  };

  struct ChildOrNone
  {
    Variant<Child, keywords::None> Value;

    ChildOrNone(Child &&) noexcept;

    ChildOrNone(keywords::None) noexcept;

    KRYS_FORWARD_VARIANT_FUNCTIONS(ChildOrNone, Value)

    bool operator==(const ChildOrNone &) const noexcept = default;
  };

  /// @brief The children of a node that takes any number of them, such as `min()`.
  using Children = List<Child>;

  enum class Stage : bool
  {
    Specified,
    Computed,
  };

  struct Tree
  {
    Child Root;
    calc::Type Type;
    calc::Stage Stage;

    // Whether evaluating the tree needs conversion data, so it can't be evaluated eagerly while parsing.
    bool RequiresConversionData = false;

    bool operator==(const Tree &) const noexcept = default;
  };

  struct Sum
  {
    constexpr static auto Op = Operator::Sum;
    using Computed = computed::calc::Sum;

    calc::Children Children;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Children);
    }

    bool operator==(const Sum &) const noexcept = default;
  };

  struct Product
  {
    constexpr static auto Op = Operator::Product;
    using Computed = computed::calc::Product;

    calc::Children Children;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Children);
    }

    bool operator==(const Product &) const noexcept = default;
  };

  struct Negate
  {
    constexpr static auto Op = Operator::Negate;
    using Computed = computed::calc::Negate;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    bool operator==(const Negate &) const noexcept = default;
  };

  struct Invert
  {
    constexpr static auto Op = Operator::Invert;
    using Computed = computed::calc::Invert;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    bool operator==(const Invert &) const noexcept = default;
  };

  // Math Functions

  // Comparison Functions
  // @see https://drafts.csswg.org/css-values-4/#comp-func
  struct Min
  {
    constexpr static auto Op = Operator::Min;
    using Computed = computed::calc::Min;

    constexpr static auto Id = KeywordId::Min;

    /// @grammar <min()> = min( <calc-sum># )
    // - INPUT: "consistent" <number>, <dimension>, or <percentage>
    // - OUTPUT: consistent type
    constexpr static auto Input = AllowedTypes::Any;
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::None;

    calc::Children Children;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Children);
    }

    bool operator==(const Min &) const noexcept = default;
  };

  struct Max
  {
    constexpr static auto Op = Operator::Max;
    using Computed = computed::calc::Max;

    constexpr static auto Id = KeywordId::Max;

    /// @grammar <max()> = max( <calc-sum># )
    // - INPUT: "consistent" <number>, <dimension>, or <percentage>
    // - OUTPUT: consistent type
    constexpr static auto Input = AllowedTypes::Any;
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::None;

    calc::Children Children;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Children);
    }

    bool operator==(const Max &) const noexcept = default;
  };

  struct Clamp
  {
    constexpr static auto Op = Operator::Clamp;
    using Computed = computed::calc::Clamp;

    constexpr static auto Id = KeywordId::Clamp;

    /// @grammar <clamp()> = clamp( [ <calc-sum> | none ], <calc-sum>, [ <calc-sum> | none ] )
    // - INPUT: "consistent" <number>, <dimension>, or <percentage>
    // - OUTPUT: consistent type
    constexpr static auto Input = AllowedTypes::Any;
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::None;

    ChildOrNone Min;
    Child Val;
    ChildOrNone Max;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Min, Val, Max);
    }

    bool operator==(const Clamp &) const noexcept = default;
  };

  // Stepped Value Functions
  // @see https://drafts.csswg.org/css-values-4/#round-func
  struct RoundNearest
  {
    constexpr static auto Op = Operator::RoundNearest;
    using Computed = computed::calc::RoundNearest;

    constexpr static auto Id = KeywordId::Nearest;

    /// @grammar <round()> = round( <rounding-strategy>?, <calc-sum>, <calc-sum> )
    // - INPUT: "consistent" <number>, <dimension>, or <percentage>
    // - OUTPUT: consistent type
    constexpr static auto Input = AllowedTypes::Any;
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::None;

    // -- and --

    /// @grammar <round()> = round( <rounding-strategy>?, <calc-sum> )
    // - INPUT: "consistent" <number>
    // - OUTPUT: consistent type

    // NOTE: This is special cased in the code.

    Child A;
    Maybe<Child> B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    bool operator==(const RoundNearest &) const noexcept = default;
  };

  struct RoundUp
  {
    constexpr static auto Op = Operator::RoundUp;
    using Computed = computed::calc::RoundUp;

    constexpr static auto Id = KeywordId::Up;

    /// @grammar <round()> = round( <rounding-strategy>?, <calc-sum>, <calc-sum> )
    // - INPUT: "consistent" <number>, <dimension>, or <percentage>
    // - OUTPUT: consistent type
    constexpr static auto Input = AllowedTypes::Any;
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::None;

    // -- and --

    /// @grammar <round()> = round( <rounding-strategy>?, <calc-sum> )
    // - INPUT: "consistent" <number>
    // - OUTPUT: consistent type

    // NOTE: This is special cased in the code.

    Child A;
    Maybe<Child> B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    bool operator==(const RoundUp &) const noexcept = default;
  };

  struct RoundDown
  {
    constexpr static auto Op = Operator::RoundDown;
    using Computed = computed::calc::RoundDown;

    constexpr static auto Id = KeywordId::Down;

    /// @grammar <round()> = round( <rounding-strategy>?, <calc-sum>, <calc-sum> )
    // - INPUT: "consistent" <number>, <dimension>, or <percentage>
    // - OUTPUT: consistent type
    constexpr static auto Input = AllowedTypes::Any;
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::None;

    // -- and --

    /// @grammar <round()> = round( <rounding-strategy>?, <calc-sum> )
    // - INPUT: "consistent" <number>
    // - OUTPUT: consistent type

    // NOTE: This is special cased in the code.

    Child A;
    Maybe<Child> B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    bool operator==(const RoundDown &) const noexcept = default;
  };

  struct RoundToZero
  {
    constexpr static auto Op = Operator::RoundToZero;
    using Computed = computed::calc::RoundToZero;

    constexpr static auto Id = KeywordId::ToZero;

    /// @grammar <round()> = round( <rounding-strategy>?, <calc-sum>, <calc-sum> )
    // - INPUT: "consistent" <number>, <dimension>, or <percentage>
    // - OUTPUT: consistent type
    constexpr static auto Input = AllowedTypes::Any;
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::None;

    // -- and --

    /// @grammar <round()> = round( <rounding-strategy>?, <calc-sum> )
    // - INPUT: "consistent" <number>
    // - OUTPUT: consistent type

    // NOTE: This is special cased in the code.

    Child A;
    Maybe<Child> B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    bool operator==(const RoundToZero &) const noexcept = default;
  };

  struct Mod
  {
    constexpr static auto Op = Operator::Mod;
    using Computed = computed::calc::Mod;

    constexpr static auto Id = KeywordId::Mod;

    /// @grammar <mod()> = mod( <calc-sum>, <calc-sum> )
    // - INPUT: "same" <number>, <dimension>, or <percentage>
    // - OUTPUT: same type
    constexpr static auto Input = AllowedTypes::Any;
    // FIXME: Spec says this should enforce same type, but tests indicate it should be consistent type.
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::None;

    Child A;
    Child B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    bool operator==(const Mod &) const noexcept = default;
  };

  struct Rem
  {
    constexpr static auto Op = Operator::Rem;
    using Computed = computed::calc::Rem;

    constexpr static auto Id = KeywordId::Rem;

    /// @grammar <rem()> = rem( <calc-sum>, <calc-sum> )
    // - INPUT: "same" <number>, <dimension>, or <percentage>
    // - OUTPUT: same type
    constexpr static auto Input = AllowedTypes::Any;
    // FIXME: Spec says this should enforce same type, but tests indicate it should be consistent type.
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::None;

    Child A;
    Child B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    bool operator==(const Rem &) const noexcept = default;
  };

  // Trigonometric Functions
  // @see https://drafts.csswg.org/css-values-4/#trig-funcs
  struct Sin
  {
    constexpr static auto Op = Operator::Sin;
    using Computed = computed::calc::Sin;

    constexpr static auto Id = KeywordId::Sin;

    /// @grammar <sin()> = sin( <calc-sum> )
    // - INPUT: <number> or <angle>
    // - OUTPUT: <number> "made consistent"
    constexpr static auto Input = AllowedTypes::NumberOrAngle;
    constexpr static auto Output = OutputTransform::NumberMadeConsistent;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    bool operator==(const Sin &) const noexcept = default;
  };

  struct Cos
  {
    constexpr static auto Op = Operator::Cos;
    using Computed = computed::calc::Cos;

    constexpr static auto Id = KeywordId::Cos;

    /// @grammar <cos()> = cos( <calc-sum> )
    // - INPUT: <number> or <angle>
    // - OUTPUT: <number> "made consistent"
    constexpr static auto Input = AllowedTypes::NumberOrAngle;
    constexpr static auto Output = OutputTransform::NumberMadeConsistent;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    bool operator==(const Cos &) const noexcept = default;
  };

  struct Tan
  {
    constexpr static auto Op = Operator::Tan;
    using Computed = computed::calc::Tan;

    constexpr static auto Id = KeywordId::Tan;

    /// @grammar <tan()> = tan( <calc-sum> )
    // - INPUT: <number> or <angle>
    // - OUTPUT: <number> "made consistent"
    constexpr static auto Input = AllowedTypes::NumberOrAngle;
    constexpr static auto Output = OutputTransform::NumberMadeConsistent;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    bool operator==(const Tan &) const noexcept = default;
  };

  struct Asin
  {
    constexpr static auto Op = Operator::Asin;
    using Computed = computed::calc::Asin;

    constexpr static auto Id = KeywordId::Asin;

    /// @grammar <asin()> = asin( <calc-sum> )
    // - INPUT: <number>
    // - OUTPUT: <angle> "made consistent"
    constexpr static auto Input = AllowedTypes::Number;
    constexpr static auto Output = OutputTransform::AngleMadeConsistent;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    bool operator==(const Asin &) const noexcept = default;
  };

  struct Acos
  {
    constexpr static auto Op = Operator::Acos;
    using Computed = computed::calc::Acos;

    constexpr static auto Id = KeywordId::Acos;

    /// @grammar <acos()> = acos( <calc-sum> )
    // - INPUT: <number>
    // - OUTPUT: <angle> "made consistent"
    constexpr static auto Input = AllowedTypes::Number;
    constexpr static auto Output = OutputTransform::AngleMadeConsistent;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    bool operator==(const Acos &) const noexcept = default;
  };

  struct Atan
  {
    constexpr static auto Op = Operator::Atan;
    using Computed = computed::calc::Atan;

    constexpr static auto Id = KeywordId::Atan;

    /// @grammar <atan()> = atan( <calc-sum> )
    // - INPUT: <number>
    // - OUTPUT: <angle> "made consistent"
    constexpr static auto Input = AllowedTypes::Number;
    constexpr static auto Output = OutputTransform::AngleMadeConsistent;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    bool operator==(const Atan &) const noexcept = default;
  };

  struct Atan2
  {
    constexpr static auto Op = Operator::Atan2;
    using Computed = computed::calc::Atan2;

    constexpr static auto Id = KeywordId::Atan2;

    /// @grammar <atan2()> = atan2( <calc-sum>, <calc-sum> )
    // - INPUT: "consistent" <number>, <dimension>, or <percentage>
    // - OUTPUT: <angle> "made consistent"
    constexpr static auto Input = AllowedTypes::Any;
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::AngleMadeConsistent;

    Child A;
    Child B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    bool operator==(const Atan2 &) const noexcept = default;
  };

  // Exponential Functions
  // @see https://drafts.csswg.org/css-values-4/#exponent-funcs
  struct Pow
  {
    constexpr static auto Op = Operator::Pow;
    using Computed = computed::calc::Pow;

    constexpr static auto Id = KeywordId::Pow;

    /// @grammar <pow()> = pow( <calc-sum>, <calc-sum> )
    // - INPUT: "consistent" <number>
    // - OUTPUT: consistent type
    constexpr static auto Input = AllowedTypes::Number;
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::None;

    Child A;
    Child B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    bool operator==(const Pow &) const noexcept = default;
  };

  struct Sqrt
  {
    constexpr static auto Op = Operator::Sqrt;
    using Computed = computed::calc::Sqrt;

    constexpr static auto Id = KeywordId::Sqrt;

    /// @grammar <sqrt()> = sqrt( <calc-sum> )
    // - INPUT: <number>
    // - OUTPUT: <number> "made consistent"
    constexpr static auto Input = AllowedTypes::Number;
    constexpr static auto Output = OutputTransform::NumberMadeConsistent;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    bool operator==(const Sqrt &) const noexcept = default;
  };

  struct Hypot
  {
    constexpr static auto Op = Operator::Hypot;
    using Computed = computed::calc::Hypot;

    constexpr static auto Id = KeywordId::Hypot;

    /// @grammar <hypot()> = hypot( <calc-sum># )
    // - INPUT: "consistent" <number>, <dimension>, or <percentage>
    // - OUTPUT: consistent type
    constexpr static auto Input = AllowedTypes::Any;
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::None;

    calc::Children Children;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Children);
    }

    bool operator==(const Hypot &) const noexcept = default;
  };

  struct Log
  {
    constexpr static auto Op = Operator::Log;
    using Computed = computed::calc::Log;

    constexpr static auto Id = KeywordId::Log;

    /// @grammar <log()> = log( <calc-sum>, <calc-sum>? )
    // - INPUT: <number>
    // - OUTPUT: <number> "made consistent"
    constexpr static auto Input = AllowedTypes::Number;
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::NumberMadeConsistent;

    Child A;
    Maybe<Child> B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    bool operator==(const Log &) const noexcept = default;
  };

  struct Exp
  {
    constexpr static auto Op = Operator::Exp;
    using Computed = computed::calc::Exp;

    constexpr static auto Id = KeywordId::Exp;

    /// @grammar <exp()> = exp( <calc-sum> )
    // - INPUT: <number>
    // - OUTPUT: <number> "made consistent"
    constexpr static auto Input = AllowedTypes::Number;
    constexpr static auto Output = OutputTransform::NumberMadeConsistent;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    bool operator==(const Exp &) const noexcept = default;
  };

  // Sign-Related Functions
  // @see https://drafts.csswg.org/css-values-4/#sign-funcs
  struct Abs
  {
    constexpr static auto Op = Operator::Abs;
    using Computed = computed::calc::Abs;

    constexpr static auto Id = KeywordId::Abs;

    /// @grammar <abs()> = abs( <calc-sum> )
    // - INPUT: any
    // - OUTPUT: input type
    constexpr static auto Input = AllowedTypes::Any;
    constexpr static auto Output = OutputTransform::None;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    bool operator==(const Abs &) const noexcept = default;
  };

  struct Sign
  {
    constexpr static auto Op = Operator::Sign;
    using Computed = computed::calc::Sign;

    constexpr static auto Id = KeywordId::Sign;

    /// @grammar <sign()> = sign( <calc-sum> )
    // - INPUT: any
    // - OUTPUT: <number> "made consistent"
    constexpr static auto Input = AllowedTypes::Any;
    constexpr static auto Output = OutputTransform::NumberMadeConsistent;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    bool operator==(const Sign &) const noexcept = default;
  };

  // Random Function
  // @see https://drafts.csswg.org/css-values-5/#random
  struct Random
  {
    constexpr static auto Op = Operator::Random;
    using Computed = computed::calc::Random;

    constexpr static auto Id = KeywordId::Random;

    /// @grammar <random-value-sharing> = [ [ auto | <dashed-ident> ] || element-shared ] | fixed <number [0,1]>
    struct SharingOptions
    {
      struct Auto
      {
        PropertyId Property;
        uint32 Index;

        bool operator==(const Auto &) const noexcept = default;
      };

      Variant<Auto, CSSOMStringAtom> Identifier;
      Maybe<keywords::ElementShared> ElementShared;

      bool operator==(const SharingOptions &) const noexcept = default;
    };

    struct SharingFixed
    {
      specified::Number<ClosedUnitRange> Value;

      bool operator==(const SharingFixed &) const noexcept = default;
    };

    using SharingType = Variant<SharingOptions, SharingFixed>;

    /// @grammar <random()> = random( <random-value-sharing>? , <calc-sum>, <calc-sum>, <calc-sum>? )
    // - INPUT: "same" <number>, <dimension>, or <percentage>
    // - OUTPUT: same type
    constexpr static auto Input = AllowedTypes::Any;
    constexpr static auto Merge = MergePolicy::Same;
    constexpr static auto Output = OutputTransform::None;

    SharingType Sharing;
    Child Min;
    Child Max;
    Maybe<Child> Step;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Sharing, Min, Max, Step);
    }

    bool operator==(const Random &) const noexcept = default;
  };

  // Progress-Related Functions
  // @see https://drafts.csswg.org/css-values-5/#progress
  struct Progress
  {
    constexpr static auto Op = Operator::Progress;
    using Computed = computed::calc::Progress;

    constexpr static auto Id = KeywordId::Progress;

    /// @grammar <progress()> = progress( <calc-sum>, <calc-sum>, <calc-sum> )
    // - INPUT: "consistent" <number>, <dimension>, or <percentage>
    // - OUTPUT: <number> "made consistent"
    constexpr static auto Input = AllowedTypes::Any;
    constexpr static auto Merge = MergePolicy::Consistent;
    constexpr static auto Output = OutputTransform::NumberMadeConsistent;

    Child Value;
    Child Start;
    Child End;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Value, Start, End);
    }

    bool operator==(const Progress &) const noexcept = default;
  };

  // Anchor Positioning Related Functions
  // @see https://drafts.csswg.org/css-anchor-position-1/

  struct AnchorSide
  {
    /// @grammar <anchor-side> = inside | outside | top | left | right | bottom | start | end | self-start | self-end | <percentage> | center
    Variant<KeywordId, Child> Value;

    AnchorSide(KeywordId) noexcept;

    AnchorSide(Child &&) noexcept;

    KRYS_FORWARD_VARIANT_FUNCTIONS(AnchorSide, Value)

    bool operator==(const AnchorSide &) const noexcept = default;
  };

  struct Anchor
  {
    constexpr static auto Id = KeywordId::Anchor;

    /// @grammar anchor() = anchor( <anchor-name>? && <anchor-side>, <length-percentage>? )

    // Can't use computed::ScopedName here, since the scope ordinal is not available at
    // parsing time.
    CSSOMStringAtom ElementName;
    AnchorSide Side;
    Maybe<Child> Fallback;

    // FIXME (webkit.org/b/280798): Give anchor() and anchor-size() their children here.
    /// @brief The node's children, in order, for `krys::apply`: none yet.
    KRYS_NODISCARD Tuple<> Tie() const noexcept
    {
      return {};
    }

    bool operator==(const Anchor &) const noexcept = default;
  };

  struct AnchorSize
  {
    constexpr static auto Id = KeywordId::AnchorSize;

    /// @grammar anchor-size() = anchor-size( [ <anchor-name> || <anchor-size> ]? , <length-percentage>? )
    /// @grammar <anchor-name> = <dashed-ident>
    /// @grammar <anchor-size> = width | height | block | inline | self-block | self-inline

    // Can't use computed::ScopedName here, since the scope ordinal is not available at
    // parsing time.
    CSSOMStringAtom ElementName;            // <anchor-name>
    Maybe<specified::AnchorSize> Dimension; // <anchor-size>
    Maybe<Child> Fallback;

    // FIXME (webkit.org/b/280798): Give anchor() and anchor-size() their children here.
    /// @brief The node's children, in order, for `krys::apply`: none yet.
    KRYS_NODISCARD Tuple<> Tie() const noexcept
    {
      return {};
    }

    bool operator==(const AnchorSize &) const noexcept = default;
  };

  // MARK: Construction

  // Default implementation of ChildConstruction used for all indirect nodes.
  template <typename Operation>
  struct ChildConstruction
  {
    KRYS_NODISCARD static Child Create(Operation &&op, Type type) noexcept
    {
      return Child {IndirectNode<Operation> {type, CreateUnique<Operation>(krys::move(op))}};
    }
  };

  // Specialized implementation of ChildConstruction for leaf nodes, needed to avoid `CreateUnique`.
  template <Leaf T>
  struct ChildConstruction<T>
  {
    KRYS_NODISCARD static Child Create(T &&op, Type) noexcept
    {
      return Child {krys::move(op)};
    }

    KRYS_NODISCARD static Child Create(T &&op) noexcept
    {
      return Child {krys::move(op)};
    }
  };

  template <typename Operation>
  KRYS_NODISCARD Child CreateChild(Operation op) noexcept
  {
    return ChildConstruction<Operation>::Create(krys::move(op));
  }

  template <typename Operation>
  KRYS_NODISCARD Child CreateChild(Operation op, Type type) noexcept
  {
    return ChildConstruction<Operation>::Create(krys::move(op), type);
  }

  // MARK: Type Evaluation

  // Gets the type stored in the IndirectNode.
  template <typename T>
  KRYS_NODISCARD inline Type GetType(const IndirectNode<T> &root) noexcept
  {
    return root.Type;
  }

  // Gets the Type representing a Dimension.
  KRYS_NODISCARD Type GetType(Dimension) noexcept;

  // Gets the type of the leaf node.
  KRYS_NODISCARD Type GetType(const Number &) noexcept;

  KRYS_NODISCARD Type GetType(const Percentage &) noexcept;

  KRYS_NODISCARD Type GetType(const NonCanonicalDimension &) noexcept;

  KRYS_NODISCARD Type GetType(const CanonicalDimension &) noexcept;

  KRYS_NODISCARD Type GetType(const Symbol &) noexcept;

  KRYS_NODISCARD Type GetType(const SiblingCount &) noexcept;

  KRYS_NODISCARD Type GetType(const SiblingIndex &) noexcept;

  // Gets the type of the child node.
  KRYS_NODISCARD Type GetType(const Child &) noexcept;

  // Constructs the nodes's type from it the types of its arguments. Returns `null` on failure.
  KRYS_NODISCARD Maybe<Type> ToType(const Sum &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Product &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Negate &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Invert &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Min &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Max &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Clamp &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const RoundNearest &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const RoundUp &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const RoundDown &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const RoundToZero &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Mod &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Rem &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Sin &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Cos &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Tan &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Asin &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Acos &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Atan &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Atan2 &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Pow &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Sqrt &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Hypot &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Log &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Exp &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Abs &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Sign &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Random &) noexcept;

  KRYS_NODISCARD Maybe<Type> ToType(const Progress &) noexcept;

  // MARK: UnitType Evaluation

  // Maps Dimension to its UnitType counterpart.
  KRYS_NODISCARD constexpr UnitType ToUnit(const Dimension &dimension) noexcept
  {
    switch (dimension)
    {
      case Dimension::Length:     return UnitType::px;
      case Dimension::Angle:      return UnitType::deg;
      case Dimension::Time:       return UnitType::s;
      case Dimension::Frequency:  return UnitType::hz;
      case Dimension::Resolution: return UnitType::dppx;
      case Dimension::Flex:       return UnitType::fr;
    }

    krys_unreachable();
  }

  // Maps Numeric type to its UnitType counterpart.
  KRYS_NODISCARD constexpr UnitType ToUnit(const Number &) noexcept
  {
    return UnitType::Number;
  }

  KRYS_NODISCARD constexpr UnitType ToUnit(const Percentage &) noexcept
  {
    return UnitType::Percentage;
  }

  KRYS_NODISCARD constexpr UnitType ToUnit(const CanonicalDimension &dimension) noexcept
  {
    return ToUnit(dimension.Dimension);
  }

  KRYS_NODISCARD constexpr UnitType ToUnit(const NonCanonicalDimension &dimension) noexcept
  {
    return dimension.Unit;
  }

  // MARK: Predicates

  KRYS_NODISCARD inline bool IsNumeric(const Child &root) noexcept
  {
    return krys::SwitchOn(
      root, []<Numeric T>(const T &) { return true; }, [](const auto &) { return false; });
  }

  // Convenience constructors

  // Creates the appropriate child type (number, percentage, canonical-dimensions, non-canonical-dimension)
  // based on the UnitType.
  KRYS_NODISCARD Child CreateNumeric(double, UnitType) noexcept;

  KRYS_NODISCARD inline Sum Add(Child &&a, Child &&b) noexcept
  {
    List<Child> sumChildren;
    sumChildren.push_back(krys::move(a));
    sumChildren.push_back(krys::move(b));

    return Sum {.Children = krys::move(sumChildren)};
  }

  KRYS_NODISCARD inline Product Multiply(Child &&a, Child &&b) noexcept
  {
    List<Child> productChildren;
    productChildren.push_back(krys::move(a));
    productChildren.push_back(krys::move(b));

    return Product {.Children = krys::move(productChildren)};
  }

  KRYS_NODISCARD inline Sum Subtract(Child &&a, Child &&b) noexcept
  {
    return Add(krys::move(a), CreateChild(Negate {.A = krys::move(b)}, GetType(b)));
  }

  KRYS_NODISCARD inline Child CreateChildWithValueBasedOn(double value, const Number &) noexcept
  {
    return CreateChild(Number {.Value = value});
  }

  KRYS_NODISCARD inline Child CreateChildWithValueBasedOn(double value, const Percentage &a) noexcept
  {
    return CreateChild(Percentage {.Value = value, .Hint = a.Hint});
  }

  KRYS_NODISCARD inline Child CreateChildWithValueBasedOn(double value, const CanonicalDimension &a) noexcept
  {
    return CreateChild(CanonicalDimension {.Value = value, .Dimension = a.Dimension});
  }

  KRYS_NODISCARD inline Child CreateChildWithValueBasedOn(double value,
                                                          const NonCanonicalDimension &a) noexcept
  {
    return CreateChild(NonCanonicalDimension {.Value = value, .Unit = a.Unit});
  }

  // MARK: Dependencies

  /// @brief Adds what evaluating @p tree depends on, such as font-relative units or anchors, to @p
  /// dependencies.
  void CollectDependencies(const Tree &tree, ComputedStyleDependencies &dependencies) noexcept;

  // MARK: Child Definition

  template <typename T>
  requires std::constructible_from<Node, T>
  Child::Child(T &&value) noexcept : Value(std::forward<T>(value))
  {
  }

  // MARK: ChildOrNone Definition

  inline ChildOrNone::ChildOrNone(Child &&child) noexcept : Value(krys::move(child))
  {
  }

  inline ChildOrNone::ChildOrNone(keywords::None none) noexcept : Value(none)
  {
  }

  // AnchorSize

  inline AnchorSide::AnchorSide(KeywordId keywordId) noexcept : Value(keywordId)
  {
  }

  inline AnchorSide::AnchorSide(Child &&child) noexcept : Value(krys::move(child))
  {
  }

  // MARK: Size assertions

  static_assert(sizeof(Child) <= 24, "Child should stay small");
}
