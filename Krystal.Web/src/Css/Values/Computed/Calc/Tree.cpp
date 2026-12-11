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

#include "Krystal.Web/Css/Values/Computed/Calc/Tree.hpp"
#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/Executor.hpp"
#include "Krystal.Web/Css/Viewport/ZoomPrimitives.hpp"
#include <algorithm>

namespace krys::web::css::computed::calc
{
  KRYS_NODISCARD static size_t ComputeDepth(const Child &root) noexcept
  {
    size_t maximumChildDepth = 0;
    auto visitChild = krys::CreateVisitor(
      [&](const Children &children)
      {
        for (const auto &child : children)
        {
          maximumChildDepth = std::max(ComputeDepth(child), maximumChildDepth);
        }
      },
      [&](const Maybe<Child> &child)
      {
        if (child)
        {
          maximumChildDepth = std::max(ComputeDepth(*child), maximumChildDepth);
        }
      },
      [&](const Child &child) { maximumChildDepth = std::max(ComputeDepth(child), maximumChildDepth); },
      [&](const ChildOrNone &childOrNone)
      {
        if (krys::HoldsAlternative<Child>(childOrNone))
        {
          maximumChildDepth = std::max(ComputeDepth(get<Child>(childOrNone)), maximumChildDepth);
        }
      },
      // A number, such as `random()`'s fixed value.
      [&](const auto &) { maximumChildDepth = std::max<size_t>(1, maximumChildDepth); });
    krys::SwitchOn(root,
                   [&]<typename T>(const T &node)
                   {
                     if constexpr (!Leaf<T>)
                     {
                       krys::apply([&](const auto &...children) { (..., visitChild(children)); },
                                   node->Tie());
                     }
                   });
    return maximumChildDepth + 1;
  }

  size_t ComputeDepth(const Tree &tree) noexcept
  {
    return ComputeDepth(tree.Root);
  }

  static auto Evaluate(const keywords::None &, double percentResolutionLength, const ZoomFactor &) noexcept
    -> keywords::None;

  static auto Evaluate(const ChildOrNone &, double percentResolutionLength, const ZoomFactor &) noexcept
    -> Variant<double, keywords::None>;

  static auto Evaluate(const Maybe<Child> &, double percentResolutionLength, const ZoomFactor &) noexcept
    -> Maybe<double>;

  static auto Evaluate(const Child &, double percentResolutionLength, const ZoomFactor &) noexcept -> double;

  static auto Evaluate(const Number &, double percentResolutionLength, const ZoomFactor &) noexcept -> double;

  static auto Evaluate(const Percentage &, double percentResolutionLength, const ZoomFactor &) noexcept
    -> double;

  static auto Evaluate(const Dimension &, double percentResolutionLength, const ZoomFactor &) noexcept
    -> double;

  static auto Evaluate(const IndirectNode<Sum> &, double percentResolutionLength, const ZoomFactor &) noexcept
    -> double;

  static auto Evaluate(const IndirectNode<Product> &, double percentResolutionLength,
                       const ZoomFactor &) noexcept -> double;

  static auto Evaluate(const IndirectNode<Min> &, double percentResolutionLength, const ZoomFactor &) noexcept
    -> double;

  static auto Evaluate(const IndirectNode<Max> &, double percentResolutionLength, const ZoomFactor &) noexcept
    -> double;

  static auto Evaluate(const IndirectNode<Hypot> &, double percentResolutionLength,
                       const ZoomFactor &) noexcept -> double;

  static auto Evaluate(const IndirectNode<Random> &, double percentResolutionLength,
                       const ZoomFactor &) noexcept -> double;

  static auto Evaluate(const IndirectNode<Blend> &, double percentResolutionLength,
                       const ZoomFactor &) noexcept -> double;

  template <typename Op>
  static auto Evaluate(const IndirectNode<Op> &, double percentResolutionLength, const ZoomFactor &) noexcept
    -> double;

  template <typename Op, typename... Args>
  static double ExecuteMathOperation(Args &&...args) noexcept
  {
    return specified::calc::ExecuteOperation<Op::Op>(std::forward<Args>(args)...);
  }

  keywords::None Evaluate(const keywords::None &root, double, const ZoomFactor &) noexcept
  {
    return root;
  }

  Variant<double, keywords::None> Evaluate(const ChildOrNone &root, double percentResolutionLength,
                                           const ZoomFactor &usedZoom) noexcept
  {
    return krys::SwitchOn(
      root, [&](const auto &root)
      { return Variant<double, keywords::None> {Evaluate(root, percentResolutionLength, usedZoom)}; });
  }

  double Evaluate(const Child &root, double percentResolutionLength, const ZoomFactor &usedZoom) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root)
                          { return Evaluate(root, percentResolutionLength, usedZoom); });
  }

  Maybe<double> Evaluate(const Maybe<Child> &root, double percentResolutionLength,
                         const ZoomFactor &usedZoom) noexcept
  {
    if (root)
    {
      return Evaluate(*root, percentResolutionLength, usedZoom);
    }
    return null;
  }

  double Evaluate(const Number &number, double, const ZoomFactor &) noexcept
  {
    return number.Value;
  }

  double Evaluate(const Percentage &percentage, double percentResolutionLength, const ZoomFactor &) noexcept
  {
    return percentResolutionLength * percentage.Value / 100.0;
  }

  double Evaluate(const Dimension &root, double, const ZoomFactor &usedZoom) noexcept
  {
    return root.Value * usedZoom.Value;
  }

  double Evaluate(const IndirectNode<Sum> &root, double percentResolutionLength,
                  const ZoomFactor &usedZoom) noexcept
  {
    return ExecuteMathOperation<Sum>(root->Children, [&](const auto &child) -> double
                                     { return Evaluate(child, percentResolutionLength, usedZoom); });
  }

  double Evaluate(const IndirectNode<Product> &root, double percentResolutionLength,
                  const ZoomFactor &usedZoom) noexcept
  {
    return ExecuteMathOperation<Product>(root->Children, [&](const auto &child) -> double
                                         { return Evaluate(child, percentResolutionLength, usedZoom); });
  }

  double Evaluate(const IndirectNode<Min> &root, double percentResolutionLength,
                  const ZoomFactor &usedZoom) noexcept
  {
    return ExecuteMathOperation<Min>(root->Children, [&](const auto &child) -> double
                                     { return Evaluate(child, percentResolutionLength, usedZoom); });
  }

  double Evaluate(const IndirectNode<Max> &root, double percentResolutionLength,
                  const ZoomFactor &usedZoom) noexcept
  {
    return ExecuteMathOperation<Max>(root->Children, [&](const auto &child) -> double
                                     { return Evaluate(child, percentResolutionLength, usedZoom); });
  }

  double Evaluate(const IndirectNode<Hypot> &root, double percentResolutionLength,
                  const ZoomFactor &usedZoom) noexcept
  {
    return ExecuteMathOperation<Hypot>(root->Children, [&](const auto &child) -> double
                                       { return Evaluate(child, percentResolutionLength, usedZoom); });
  }

  double Evaluate(const IndirectNode<Random> &root, double percentResolutionLength,
                  const ZoomFactor &usedZoom) noexcept
  {
    auto min = Evaluate(root->Min, percentResolutionLength, usedZoom);
    auto max = Evaluate(root->Max, percentResolutionLength, usedZoom);
    auto step = Evaluate(root->Step, percentResolutionLength, usedZoom);

    return ExecuteMathOperation<Random>(root->FixedValue.BaseValue, min, max, step);
  }

  double Evaluate(const IndirectNode<Blend> &root, double percentResolutionLength,
                  const ZoomFactor &usedZoom) noexcept
  {
    return (1.0 - root->Progress) * Evaluate(root->From, percentResolutionLength, usedZoom)
           + root->Progress * Evaluate(root->To, percentResolutionLength, usedZoom);
  }

  template <typename Op>
  double Evaluate(const IndirectNode<Op> &root, double percentResolutionLength,
                  const ZoomFactor &usedZoom) noexcept
  {
    return krys::apply(
      [&](const auto &...x)
      { return ExecuteMathOperation<Op>(Evaluate(x, percentResolutionLength, usedZoom)...); }, root->Tie());
  }

  double Evaluate(const Tree &tree, double percentResolutionLength, const ZoomFactor &zoomFactor) noexcept
  {
    return Evaluate(tree.Root, percentResolutionLength, zoomFactor);
  }

  double Evaluate(const Tree &tree, double percentResolutionLength) noexcept
  {
    return Evaluate(tree.Root, percentResolutionLength, ZoomFactor {1.0f, 1.0f});
  }
}
