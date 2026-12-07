/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Values/Computed/Calc/TreeEvaluation.hpp"
#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Web/Css/Values/Computed/Calc/Tree.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/Executor.hpp"
#include "Krystal.Web/Css/Viewport/ZoomPrimitives.hpp"

namespace krys::web::css::computed::calc
{
  static auto Evaluate(const css::keywords::None &, double percentResolutionLength,
                       const style::ZoomFactor &) noexcept -> css::keywords::None;

  static auto Evaluate(const ChildOrNone &, double percentResolutionLength,
                       const style::ZoomFactor &) noexcept -> Variant<double, css::keywords::None>;

  static auto Evaluate(const Maybe<Child> &, double percentResolutionLength,
                       const style::ZoomFactor &) noexcept -> Maybe<double>;

  static auto Evaluate(const Child &, double percentResolutionLength, const style::ZoomFactor &) noexcept
    -> double;

  static auto Evaluate(const Number &, double percentResolutionLength, const style::ZoomFactor &) noexcept
    -> double;

  static auto Evaluate(const Percentage &, double percentResolutionLength, const style::ZoomFactor &) noexcept
    -> double;

  static auto Evaluate(const Dimension &, double percentResolutionLength, const style::ZoomFactor &) noexcept
    -> double;

  static auto Evaluate(const IndirectNode<Sum> &, double percentResolutionLength,
                       const style::ZoomFactor &) noexcept -> double;

  static auto Evaluate(const IndirectNode<Product> &, double percentResolutionLength,
                       const style::ZoomFactor &) noexcept -> double;

  static auto Evaluate(const IndirectNode<Min> &, double percentResolutionLength,
                       const style::ZoomFactor &) noexcept -> double;

  static auto Evaluate(const IndirectNode<Max> &, double percentResolutionLength,
                       const style::ZoomFactor &) noexcept -> double;

  static auto Evaluate(const IndirectNode<Hypot> &, double percentResolutionLength,
                       const style::ZoomFactor &) noexcept -> double;

  static auto Evaluate(const IndirectNode<Random> &, double percentResolutionLength,
                       const style::ZoomFactor &) noexcept -> double;

  static auto Evaluate(const IndirectNode<Blend> &, double percentResolutionLength,
                       const style::ZoomFactor &) noexcept -> double;

  template <typename Op>
  static auto Evaluate(const IndirectNode<Op> &, double percentResolutionLength,
                       const style::ZoomFactor &) noexcept -> double;

  template <typename Op, typename... Args>
  static double ExecuteMathOperation(Args &&...args) noexcept
  {
    return css::specified::calc::ExecuteOperation<Op::Op>(std::forward<Args>(args)...);
  }

  // MARK: Evaluation.

  css::keywords::None Evaluate(const css::keywords::None &root, double, const style::ZoomFactor &) noexcept
  {
    return root;
  }

  Variant<double, css::keywords::None> Evaluate(const ChildOrNone &root, double percentResolutionLength,
                                                const style::ZoomFactor &usedZoom) noexcept
  {
    return krys::SwitchOn(
      root, [&](const auto &root)
      { return Variant<double, css::keywords::None> {Evaluate(root, percentResolutionLength, usedZoom)}; });
  }

  double Evaluate(const Child &root, double percentResolutionLength,
                  const style::ZoomFactor &usedZoom) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root)
                          { return Evaluate(root, percentResolutionLength, usedZoom); });
  }

  Maybe<double> Evaluate(const Maybe<Child> &root, double percentResolutionLength,
                         const style::ZoomFactor &usedZoom) noexcept
  {
    if (root)
    {
      return Evaluate(*root, percentResolutionLength, usedZoom);
    }
    return null;
  }

  double Evaluate(const Number &number, double, const style::ZoomFactor &usedZoom) noexcept
  {
    return number.Value * usedZoom.Value;
  }

  double Evaluate(const Percentage &percentage, double percentResolutionLength,
                  const style::ZoomFactor &) noexcept
  {
    return percentResolutionLength * percentage.Value / 100.0;
  }

  double Evaluate(const Dimension &root, double, const style::ZoomFactor &usedZoom) noexcept
  {
    return root.Value * usedZoom.Value;
  }

  double Evaluate(const IndirectNode<Sum> &root, double percentResolutionLength,
                  const style::ZoomFactor &usedZoom) noexcept
  {
    return ExecuteMathOperation<Sum>(root->Children.Value, [&](const auto &child) -> double
                                     { return Evaluate(child, percentResolutionLength, usedZoom); });
  }

  double Evaluate(const IndirectNode<Product> &root, double percentResolutionLength,
                  const style::ZoomFactor &usedZoom) noexcept
  {
    return ExecuteMathOperation<Product>(root->Children.Value, [&](const auto &child) -> double
                                         { return Evaluate(child, percentResolutionLength, usedZoom); });
  }

  double Evaluate(const IndirectNode<Min> &root, double percentResolutionLength,
                  const style::ZoomFactor &usedZoom) noexcept
  {
    return ExecuteMathOperation<Min>(root->Children.Value, [&](const auto &child) -> double
                                     { return Evaluate(child, percentResolutionLength, usedZoom); });
  }

  double Evaluate(const IndirectNode<Max> &root, double percentResolutionLength,
                  const style::ZoomFactor &usedZoom) noexcept
  {
    return ExecuteMathOperation<Max>(root->Children.Value, [&](const auto &child) -> double
                                     { return Evaluate(child, percentResolutionLength, usedZoom); });
  }

  double Evaluate(const IndirectNode<Hypot> &root, double percentResolutionLength,
                  const style::ZoomFactor &usedZoom) noexcept
  {
    return ExecuteMathOperation<Hypot>(root->Children.Value, [&](const auto &child) -> double
                                       { return Evaluate(child, percentResolutionLength, usedZoom); });
  }

  double Evaluate(const IndirectNode<Random> &root, double percentResolutionLength,
                  const style::ZoomFactor &usedZoom) noexcept
  {
    auto min = Evaluate(root->Min, percentResolutionLength, usedZoom);
    auto max = Evaluate(root->Max, percentResolutionLength, usedZoom);
    auto step = Evaluate(root->Step, percentResolutionLength, usedZoom);

    return ExecuteMathOperation<Random>(root->FixedValue.BaseValue, min, max, step);
  }

  double Evaluate(const IndirectNode<Blend> &root, double percentResolutionLength,
                  const style::ZoomFactor &usedZoom) noexcept
  {
    return (1.0 - root->Progress) * Evaluate(root->From, percentResolutionLength, usedZoom)
           + root->Progress * Evaluate(root->To, percentResolutionLength, usedZoom);
  }

  template <typename Op>
  double Evaluate(const IndirectNode<Op> &root, double percentResolutionLength,
                  const style::ZoomFactor &usedZoom) noexcept
  {
    return krys::apply(
      [&](const auto &...x)
      { return ExecuteMathOperation<Op>(Evaluate(x, percentResolutionLength, usedZoom)...); }, *root);
  }

  double Evaluate(const Tree &tree, double percentResolutionLength,
                  const style::ZoomFactor &zoomFactor) noexcept
  {
    return Evaluate(tree.Root, percentResolutionLength, zoomFactor);
  }

  double Evaluate(const Tree &tree, double percentResolutionLength, const style::ZoomNeeded &) noexcept
  {
    return Evaluate(tree.Root, percentResolutionLength, style::ZoomFactor {1.0f, 1.0f});
  }
}
