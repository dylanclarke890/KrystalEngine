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
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/Operator.hpp"
#include <tuple>

namespace krys::web::css
{
  struct ZoomFactor;
}

namespace krys::web::css::specified::calc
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

namespace krys::web::css::computed::calc
{
  // `css::computed::calc::Tree` is a reduced representation of `css::specified::calc::Tree` used in cases
  // where everything else (e.g all non-canonical dimensions) has been resolved except percentages, which
  // can't be resolved until they are used as they need some value to resolve against. Currently, these are
  // only used by the `Length` type to represent <length-percentage> values, but are implemented generically
  // so can be used for any
  // <*-percentage> type if the need ever arises.

  // Container.
  struct Tree;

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

  // Non-standard
  struct Blend;

  template <typename TOperation>
  concept Leaf = requires(TOperation) { TOperation::IsLeaf == true; };

  template <typename TOperation>
  concept Numeric = requires(TOperation) { TOperation::IsNumeric == true; };

  // Leaf Values
  struct Number
  {
    constexpr static bool IsLeaf = true;
    constexpr static bool IsNumeric = true;

    double Value;

    KRYS_NODISCARD bool operator==(const Number &) const noexcept = default;
  };

  struct Percentage
  {
    constexpr static bool IsLeaf = true;
    constexpr static bool IsNumeric = true;

    double Value;

    KRYS_NODISCARD bool operator==(const Percentage &) const noexcept = default;
  };

  struct Dimension
  {
    constexpr static bool IsLeaf = true;
    constexpr static bool IsNumeric = true;

    double Value;

    KRYS_NODISCARD bool operator==(const Dimension &) const noexcept = default;
  };

  template <typename TOperation>
  struct IndirectNode
  {
    UniquePtr<TOperation> Op;

    explicit IndirectNode(UniquePtr<TOperation> op) noexcept : Op {krys::move(op)}
    {
    }

    // Copies are deep: a tree owns its nodes.
    IndirectNode(const IndirectNode &other) noexcept : Op {CreateUnique<TOperation>(*other.Op)}
    {
    }

    IndirectNode(IndirectNode &&) noexcept = default;

    IndirectNode &operator=(const IndirectNode &other) noexcept
    {
      auto op = CreateUnique<TOperation>(*other.Op);
      Op = krys::move(op);
      return *this;
    }

    IndirectNode &operator=(IndirectNode &&) noexcept = default;

    // Forward * and -> to the operation for convenience.
    KRYS_NODISCARD const TOperation &operator*() const noexcept
    {
      return *Op;
    }

    KRYS_NODISCARD TOperation &operator*() noexcept
    {
      return *Op;
    }

    KRYS_NODISCARD const TOperation *operator->() const noexcept
    {
      return Op.get();
    }

    KRYS_NODISCARD TOperation *operator->() noexcept
    {
      return Op.get();
    }

    operator const TOperation &() const noexcept
    {
      return *Op;
    }

    operator TOperation &() noexcept
    {
      return *Op;
    }

    KRYS_NODISCARD bool operator==(const IndirectNode<TOperation> &other) const noexcept
    {
      return Op == other.Op || (Op && other.Op && *Op == *other.Op);
    }
  };

  using Node =
    Variant<Number, Percentage, Dimension, IndirectNode<Sum>, IndirectNode<Product>, IndirectNode<Negate>,
            IndirectNode<Invert>, IndirectNode<Min>, IndirectNode<Max>, IndirectNode<Clamp>,
            IndirectNode<RoundNearest>, IndirectNode<RoundUp>, IndirectNode<RoundDown>,
            IndirectNode<RoundToZero>, IndirectNode<Mod>, IndirectNode<Rem>, IndirectNode<Sin>,
            IndirectNode<Cos>, IndirectNode<Tan>, IndirectNode<Asin>, IndirectNode<Acos>, IndirectNode<Atan>,
            IndirectNode<Atan2>, IndirectNode<Pow>, IndirectNode<Sqrt>, IndirectNode<Hypot>,
            IndirectNode<Log>, IndirectNode<Exp>, IndirectNode<Abs>, IndirectNode<Sign>,
            IndirectNode<Progress>, IndirectNode<Random>, IndirectNode<Blend>>;

  struct Child
  {
    Node Value;

    template <typename T>
    requires std::constructible_from<Node, T>
    Child(T &&) noexcept;

    KRYS_FORWARD_VARIANT_FUNCTIONS(Child, Value)

    KRYS_NODISCARD bool operator==(const Child &) const noexcept = default;
  };

  struct ChildOrNone
  {
    Variant<Child, keywords::None> Value;

    ChildOrNone(Child &&) noexcept;

    ChildOrNone(keywords::None) noexcept;

    KRYS_FORWARD_VARIANT_FUNCTIONS(ChildOrNone, Value)

    KRYS_NODISCARD bool operator==(const ChildOrNone &) const noexcept = default;
  };

  /// @brief The children of a node that takes any number of them, such as `min()`.
  using Children = List<Child>;

  struct Tree
  {
    Child Root;

    KRYS_NODISCARD bool operator==(const Tree &) const noexcept = default;
  };

  KRYS_NODISCARD size_t ComputeDepth(const Tree &) noexcept;

  /// @brief The result of @p tree, its percentages of @p percentResolutionLength and its lengths used at
  /// @p usedZoom.
  KRYS_NODISCARD double Evaluate(const Tree &tree, double percentResolutionLength,
                                 const ZoomFactor &usedZoom) noexcept;

  /// @brief The result of a tree without lengths, such as an angle's.
  KRYS_NODISCARD double Evaluate(const Tree &tree, double percentResolutionLength) noexcept;

  // Math Operators.

  struct Sum
  {
    constexpr static auto Op = specified::calc::Operator::Sum;
    using Specified = specified::calc::Sum;

    calc::Children Children;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Children);
    }

    KRYS_NODISCARD bool operator==(const Sum &) const noexcept = default;
  };

  struct Product
  {
    constexpr static auto Op = specified::calc::Operator::Product;
    using Specified = specified::calc::Product;

    calc::Children Children;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Children);
    }

    KRYS_NODISCARD bool operator==(const Product &) const noexcept = default;
  };

  struct Negate
  {
    constexpr static auto Op = specified::calc::Operator::Negate;
    using Specified = specified::calc::Negate;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    KRYS_NODISCARD bool operator==(const Negate &) const noexcept = default;
  };

  struct Invert
  {
    constexpr static auto Op = specified::calc::Operator::Invert;
    using Specified = specified::calc::Invert;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    KRYS_NODISCARD bool operator==(const Invert &) const noexcept = default;
  };

  // Math Functions

  // Comparison Functions
  // @see https://drafts.csswg.org/css-values-4/#comp-func
  struct Min
  {
    constexpr static auto Op = specified::calc::Operator::Min;
    using Specified = specified::calc::Min;

    calc::Children Children;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Children);
    }

    KRYS_NODISCARD bool operator==(const Min &) const noexcept = default;
  };

  struct Max
  {
    constexpr static auto Op = specified::calc::Operator::Max;
    using Specified = specified::calc::Max;

    calc::Children Children;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Children);
    }

    KRYS_NODISCARD bool operator==(const Max &) const noexcept = default;
  };

  struct Clamp
  {
    constexpr static auto Op = specified::calc::Operator::Clamp;
    using Specified = specified::calc::Clamp;

    ChildOrNone Min;
    Child Val;
    ChildOrNone Max;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Min, Val, Max);
    }

    KRYS_NODISCARD bool operator==(const Clamp &) const noexcept = default;
  };

  // Stepped Value Functions
  // @see https://drafts.csswg.org/css-values-4/#round-func
  struct RoundNearest
  {
    constexpr static auto Op = specified::calc::Operator::RoundNearest;
    using Specified = specified::calc::RoundNearest;

    Child A;
    Maybe<Child> B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    KRYS_NODISCARD bool operator==(const RoundNearest &) const noexcept = default;
  };

  struct RoundUp
  {
    constexpr static auto Op = specified::calc::Operator::RoundUp;
    using Specified = specified::calc::RoundUp;

    Child A;
    Maybe<Child> B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    KRYS_NODISCARD bool operator==(const RoundUp &) const noexcept = default;
  };

  struct RoundDown
  {
    constexpr static auto Op = specified::calc::Operator::RoundDown;
    using Specified = specified::calc::RoundDown;

    Child A;
    Maybe<Child> B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    KRYS_NODISCARD bool operator==(const RoundDown &) const noexcept = default;
  };

  struct RoundToZero
  {
    constexpr static auto Op = specified::calc::Operator::RoundToZero;
    using Specified = specified::calc::RoundToZero;

    Child A;
    Maybe<Child> B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    KRYS_NODISCARD bool operator==(const RoundToZero &) const noexcept = default;
  };

  struct Mod
  {
    constexpr static auto Op = specified::calc::Operator::Mod;
    using Specified = specified::calc::Mod;

    Child A;
    Child B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    KRYS_NODISCARD bool operator==(const Mod &) const noexcept = default;
  };

  struct Rem
  {
    constexpr static auto Op = specified::calc::Operator::Rem;
    using Specified = specified::calc::Rem;

    Child A;
    Child B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    KRYS_NODISCARD bool operator==(const Rem &) const noexcept = default;
  };

  // Trigonometric Functions
  // @see https://drafts.csswg.org/css-values-4/#trig-funcs
  struct Sin
  {
    constexpr static auto Op = specified::calc::Operator::Sin;
    using Specified = specified::calc::Sin;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    KRYS_NODISCARD bool operator==(const Sin &) const noexcept = default;
  };

  struct Cos
  {
    constexpr static auto Op = specified::calc::Operator::Cos;
    using Specified = specified::calc::Cos;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    KRYS_NODISCARD bool operator==(const Cos &) const noexcept = default;
  };

  struct Tan
  {
    constexpr static auto Op = specified::calc::Operator::Tan;
    using Specified = specified::calc::Tan;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    KRYS_NODISCARD bool operator==(const Tan &) const noexcept = default;
  };

  struct Asin
  {
    constexpr static auto Op = specified::calc::Operator::Asin;
    using Specified = specified::calc::Asin;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    KRYS_NODISCARD bool operator==(const Asin &) const noexcept = default;
  };

  struct Acos
  {
    constexpr static auto Op = specified::calc::Operator::Acos;
    using Specified = specified::calc::Acos;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    KRYS_NODISCARD bool operator==(const Acos &) const noexcept = default;
  };

  struct Atan
  {
    constexpr static auto Op = specified::calc::Operator::Atan;
    using Specified = specified::calc::Atan;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    KRYS_NODISCARD bool operator==(const Atan &) const noexcept = default;
  };

  struct Atan2
  {
    constexpr static auto Op = specified::calc::Operator::Atan2;
    using Specified = specified::calc::Atan2;

    Child A;
    Child B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    KRYS_NODISCARD bool operator==(const Atan2 &) const noexcept = default;
  };

  // Exponential Functions
  // @see https://drafts.csswg.org/css-values-4/#exponent-funcs
  struct Pow
  {
    constexpr static auto Op = specified::calc::Operator::Pow;
    using Specified = specified::calc::Pow;

    Child A;
    Child B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    KRYS_NODISCARD bool operator==(const Pow &) const noexcept = default;
  };

  struct Sqrt
  {
    constexpr static auto Op = specified::calc::Operator::Sqrt;
    using Specified = specified::calc::Sqrt;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    KRYS_NODISCARD bool operator==(const Sqrt &) const noexcept = default;
  };

  struct Hypot
  {
    constexpr static auto Op = specified::calc::Operator::Hypot;
    using Specified = specified::calc::Hypot;

    calc::Children Children;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Children);
    }

    KRYS_NODISCARD bool operator==(const Hypot &) const noexcept = default;
  };

  struct Log
  {
    constexpr static auto Op = specified::calc::Operator::Log;
    using Specified = specified::calc::Log;

    Child A;
    Maybe<Child> B;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A, B);
    }

    KRYS_NODISCARD bool operator==(const Log &) const noexcept = default;
  };

  struct Exp
  {
    constexpr static auto Op = specified::calc::Operator::Exp;
    using Specified = specified::calc::Exp;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    KRYS_NODISCARD bool operator==(const Exp &) const noexcept = default;
  };

  // Sign-Related Functions
  // @see https://drafts.csswg.org/css-values-4/#sign-funcs
  struct Abs
  {
    constexpr static auto Op = specified::calc::Operator::Abs;
    using Specified = specified::calc::Abs;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    KRYS_NODISCARD bool operator==(const Abs &) const noexcept = default;
  };

  struct Sign
  {
    constexpr static auto Op = specified::calc::Operator::Sign;
    using Specified = specified::calc::Sign;

    Child A;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(A);
    }

    KRYS_NODISCARD bool operator==(const Sign &) const noexcept = default;
  };

  // Progress-Related Functions
  // @see https://drafts.csswg.org/css-values-5/#progress
  struct Progress
  {
    constexpr static auto Op = specified::calc::Operator::Progress;
    using Specified = specified::calc::Progress;

    Child CurrentProgress;
    Child From;
    Child To;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(CurrentProgress, From, To);
    }

    KRYS_NODISCARD bool operator==(const Progress &) const noexcept = default;
  };

  // Random Function
  // @see https://drafts.csswg.org/css-values-5/#random
  struct Random
  {
    constexpr static auto Op = specified::calc::Operator::Random;
    using Specified = specified::calc::Random;

    struct Fixed
    {
      double BaseValue;

      KRYS_NODISCARD bool operator==(const Fixed &) const noexcept = default;
    };

    Fixed FixedValue;
    Child Min;
    Child Max;
    Maybe<Child> Step;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(FixedValue, Min, Max, Step);
    }

    KRYS_NODISCARD bool operator==(const Random &) const noexcept = default;
  };

  // Non-standard
  struct Blend
  {
    constexpr static auto Op = specified::calc::Operator::Blend;

    double Progress;
    Child From;
    Child To;

    /// @brief The node's children, in order, for `krys::apply`.
    KRYS_NODISCARD auto Tie() const noexcept
    {
      return std::tie(Progress, From, To);
    }

    KRYS_NODISCARD bool operator==(const Blend &) const noexcept = default;
  };

  static_assert(sizeof(Child) <= 16, "Child should stay small");

  // MARK: Construction

  // Default implementation of ChildConstruction used for all indirect nodes.
  template <typename TOperation>
  struct ChildConstruction
  {
    KRYS_NODISCARD static Child Create(TOperation &&Op) noexcept
    {
      return Child {IndirectNode<TOperation> {CreateUnique<TOperation>(krys::move(Op))}};
    }
  };

  // Specialized implementation of ChildConstruction for Number, needed to avoid `CreateUnique`.
  template <>
  struct ChildConstruction<Number>
  {
    KRYS_NODISCARD static Child Create(Number &&Op) noexcept
    {
      return Child {krys::move(Op)};
    }
  };

  // Specialized implementation of ChildConstruction for Percentage, needed to avoid `CreateUnique`.
  template <>
  struct ChildConstruction<Percentage>
  {
    KRYS_NODISCARD static Child Create(Percentage &&Op) noexcept
    {
      return Child {krys::move(Op)};
    }
  };

  // Specialized implementation of ChildConstruction for Dimension, needed to avoid `CreateUnique`.
  template <>
  struct ChildConstruction<Dimension>
  {
    KRYS_NODISCARD static Child Create(Dimension &&Op) noexcept
    {
      return Child {krys::move(Op)};
    }
  };

  template <typename TOperation>
  KRYS_NODISCARD Child CreateChild(TOperation op) noexcept
  {
    return ChildConstruction<TOperation>::Create(krys::move(op));
  }

  // Convenience constructors

  KRYS_NODISCARD inline Child CreateNumber(double value) noexcept
  {
    return CreateChild(Number {.Value = value});
  }

  KRYS_NODISCARD inline Child CreatePercentage(double value) noexcept
  {
    return CreateChild(Percentage {.Value = value});
  }

  KRYS_NODISCARD inline Child CreateDimension(double value) noexcept
  {
    return CreateChild(Dimension {.Value = value});
  }

  KRYS_NODISCARD inline Child Add(Child &&a, Child &&b) noexcept
  {
    List<Child> sumChildren;
    sumChildren.push_back(krys::move(a));
    sumChildren.push_back(krys::move(b));
    return CreateChild(Sum {.Children = krys::move(sumChildren)});
  }

  KRYS_NODISCARD inline Child Multiply(Child &&a, Child &&b) noexcept
  {
    List<Child> productChildren;
    productChildren.push_back(krys::move(a));
    productChildren.push_back(krys::move(b));
    return CreateChild(Product {.Children = krys::move(productChildren)});
  }

  KRYS_NODISCARD inline Child Subtract(Child &&a, Child &&b) noexcept
  {
    return Add(krys::move(a), CreateChild(Negate {.A = krys::move(b)}));
  }

  KRYS_NODISCARD inline Child BlendChildren(Child &&from, Child &&to, double progress) noexcept
  {
    return CreateChild(Blend {.Progress = progress, .From = krys::move(from), .To = krys::move(to)});
  }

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
}
