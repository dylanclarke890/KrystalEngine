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

#include "Krystal.Web/Css/Values/Computed/Calc/TreeConversion.hpp"
#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/Calc/Tree.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/Executor.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/RandomCachingKey.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/Tree.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/TreeEvaluation.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/TreeMappings.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/TreeSimplification.hpp"
#include "Krystal.Web/Css/Values/Specified/UnevaluatedCalc.hpp"
#include "Krystal.Web/Css/Values/Units/NumericKind.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

namespace krys::web::css::computed::calc
{
  struct ToSpecifiedConversionOptions
  {
    css::specified::calc::Dimension CanonicalDimension;
    css::specified::calc::SimplificationOptions Simplification;
    const RenderStyle &Style;
  };

  struct ToComputedConversionOptions
  {
    css::specified::calc::EvaluationOptions Evaluation;
  };

  static auto ToSpecified(const Random::Fixed &, const ToSpecifiedConversionOptions &) noexcept
    -> css::specified::calc::Random::SharingType;

  static auto ToSpecified(const css::keywords::None &, const ToSpecifiedConversionOptions &) noexcept
    -> css::keywords::None;

  static auto ToSpecified(const ChildOrNone &, const ToSpecifiedConversionOptions &) noexcept
    -> css::specified::calc::ChildOrNone;

  static auto ToSpecified(const Children &, const ToSpecifiedConversionOptions &) noexcept
    -> css::specified::calc::Children;

  static auto ToSpecified(const Maybe<Child> &, const ToSpecifiedConversionOptions &) noexcept
    -> Maybe<css::specified::calc::Child>;

  static auto ToSpecified(const Child &, const ToSpecifiedConversionOptions &) noexcept
    -> css::specified::calc::Child;

  static auto ToSpecified(const Number &, const ToSpecifiedConversionOptions &) noexcept
    -> css::specified::calc::Child;

  static auto ToSpecified(const Percentage &, const ToSpecifiedConversionOptions &) noexcept
    -> css::specified::calc::Child;

  static auto ToSpecified(const Dimension &, const ToSpecifiedConversionOptions &) noexcept
    -> css::specified::calc::Child;

  static auto ToSpecified(const IndirectNode<Blend> &, const ToSpecifiedConversionOptions &) noexcept
    -> css::specified::calc::Child;

  template <typename CalculationOp>
  static auto ToSpecified(const IndirectNode<CalculationOp> &, const ToSpecifiedConversionOptions &) noexcept
    -> css::specified::calc::Child;

  static auto ToComputed(const css::specified::calc::Random::SharingType &,
                         const ToComputedConversionOptions &) noexcept -> Random::Fixed;

  static auto ToComputed(const Maybe<css::specified::calc::Child> &,
                         const ToComputedConversionOptions &) noexcept -> Maybe<Child>;

  static auto ToComputed(const css::keywords::None &, const ToComputedConversionOptions &) noexcept
    -> css::keywords::None;

  static auto ToComputed(const css::specified::calc::ChildOrNone &,
                         const ToComputedConversionOptions &) noexcept -> ChildOrNone;

  static auto ToComputed(const css::specified::calc::Children &, const ToComputedConversionOptions &) noexcept
    -> Children;

  static auto ToComputed(const css::specified::calc::Child &, const ToComputedConversionOptions &) noexcept
    -> Child;

  static auto ToComputed(const css::specified::calc::Number &, const ToComputedConversionOptions &) noexcept
    -> Child;

  static auto ToComputed(const css::specified::calc::Percentage &,
                         const ToComputedConversionOptions &) noexcept -> Child;

  static auto ToComputed(const css::specified::calc::CanonicalDimension &,
                         const ToComputedConversionOptions &) noexcept -> Child;

  static auto ToComputed(const css::specified::calc::NonCanonicalDimension &,
                         const ToComputedConversionOptions &) noexcept -> Child;

  static auto ToComputed(const css::specified::calc::Symbol &, const ToComputedConversionOptions &) noexcept
    -> Child;

  static auto ToComputed(const css::specified::calc::SiblingCount &,
                         const ToComputedConversionOptions &) noexcept -> Child;

  static auto ToComputed(const css::specified::calc::SiblingIndex &,
                         const ToComputedConversionOptions &) noexcept -> Child;

  static auto ToComputed(const css::specified::calc::IndirectNode<css::specified::calc::Anchor> &,
                         const ToComputedConversionOptions &) noexcept -> Child;

  static auto ToComputed(const css::specified::calc::IndirectNode<css::specified::calc::AnchorSize> &,
                         const ToComputedConversionOptions &) noexcept -> Child;

  template <typename Op>
  static auto ToComputed(const css::specified::calc::IndirectNode<Op> &,
                         const ToComputedConversionOptions &) noexcept -> Child;

  static css::specified::calc::Dimension DetermineCanonicalDimension(css::NumericKind kind) noexcept
  {
    switch (kind)
    {
      case css::NumericKind::LengthPercentage: return css::specified::calc::Dimension::Length;
      case css::NumericKind::AnglePercentage:  return css::specified::calc::Dimension::Angle;

      case css::NumericKind::Integer:
      case css::NumericKind::Number:
      case css::NumericKind::Percentage:
      case css::NumericKind::Length:
      case css::NumericKind::Angle:
      case css::NumericKind::Time:
      case css::NumericKind::Frequency:
      case css::NumericKind::Resolution:
      case css::NumericKind::Flex:
      {
        break;
      }
    }

    krys_debug_assert_msg(
      false, "Only <length-percentage> and <angle-percentage> have a css::computed::calc::Tree.");
    return css::specified::calc::Dimension::Length;
  }

  // MARK: - From

  css::specified::calc::Random::SharingType ToSpecified(const Random::Fixed &randomFixed,
                                                        const ToSpecifiedConversionOptions &) noexcept
  {
    return css::specified::calc::Random::SharingFixed {
      css::specified::Number<css::ClosedUnitRange> {randomFixed.BaseValue}};
  }

  css::keywords::None ToSpecified(const css::keywords::None &none,
                                  const ToSpecifiedConversionOptions &) noexcept
  {
    return none;
  }

  css::specified::calc::ChildOrNone ToSpecified(const ChildOrNone &root,
                                                const ToSpecifiedConversionOptions &options) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root)
                          { return css::specified::calc::ChildOrNone {ToSpecified(root, options)}; });
  }

  css::specified::calc::Children ToSpecified(const Children &children,
                                             const ToSpecifiedConversionOptions &options) noexcept
  {
    List<css::specified::calc::Child> result;
    result.reserve(children.size());
    for (const auto &child : children)
    {
      result.push_back(ToSpecified(child, options));
    }
    return result;
  }

  Maybe<css::specified::calc::Child> ToSpecified(const Maybe<Child> &root,
                                                 const ToSpecifiedConversionOptions &options) noexcept
  {
    if (root)
    {
      return ToSpecified(*root, options);
    }
    return null;
  }

  css::specified::calc::Child ToSpecified(const Child &root,
                                          const ToSpecifiedConversionOptions &options) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root) { return ToSpecified(root, options); });
  }

  css::specified::calc::Child ToSpecified(const Number &number, const ToSpecifiedConversionOptions &) noexcept
  {
    return css::specified::calc::CreateChild(css::specified::calc::Number {.Value = number.Value});
  }

  css::specified::calc::Child ToSpecified(const Percentage &percentage,
                                          const ToSpecifiedConversionOptions &options) noexcept
  {
    return css::specified::calc::CreateChild(css::specified::calc::Percentage {
      .Value = percentage.Value,
      .Hint = css::specified::calc::Type::DeterminePercentHint(options.Simplification.Kind)});
  }

  css::specified::calc::Child ToSpecified(const Dimension &root,
                                          const ToSpecifiedConversionOptions &options) noexcept
  {
    switch (options.CanonicalDimension)
    {
      case css::specified::calc::Dimension::Length:
      {
        return css::specified::calc::CreateChild(css::specified::calc::CanonicalDimension {
          .Value = AdjustFloatForAbsoluteZoom(static_cast<float>(root.Value), options.Style),
          .Dimension = options.CanonicalDimension});
      }

      case css::specified::calc::Dimension::Angle:
      case css::specified::calc::Dimension::Time:
      case css::specified::calc::Dimension::Frequency:
      case css::specified::calc::Dimension::Resolution:
      case css::specified::calc::Dimension::Flex:
      {
        break;
      }
    }

    return css::specified::calc::CreateChild(css::specified::calc::CanonicalDimension {
      .Value = root.Value, .Dimension = options.CanonicalDimension});
  }

  css::specified::calc::Child ToSpecified(const IndirectNode<Blend> &root,
                                          const ToSpecifiedConversionOptions &options) noexcept
  {
    // FIXME: (http://webkit.org/b/122036) Create a css::specified::calc::Tree equivalent of Blend.

    auto createBlendHalf = [](const auto &child, const auto &options,
                              auto progress) -> css::specified::calc::Child
    {
      auto product = css::specified::calc::Multiply(
        ToSpecified(child, options),
        css::specified::calc::CreateChild(css::specified::calc::Number {.Value = progress}));

      if (auto replacement = css::specified::calc::Simplify(product, options.Simplification))
      {
        return krys::move(*replacement);
      }

      auto type = css::specified::calc::ToType(product);
      return css::specified::calc::CreateChild(krys::move(product), *type);
    };

    auto sum = css::specified::calc::Add(createBlendHalf(root->From, options, 1 - root->Progress),
                                         createBlendHalf(root->To, options, root->Progress));

    if (auto replacement = css::specified::calc::Simplify(sum, options.Simplification))
    {
      return krys::move(*replacement);
    }

    auto type = css::specified::calc::ToType(sum);
    return css::specified::calc::CreateChild(krys::move(sum), *type);
  }

  template <typename CalculationOp>
  css::specified::calc::Child ToSpecified(const IndirectNode<CalculationOp> &root,
                                          const ToSpecifiedConversionOptions &options) noexcept
  {
    using CalcOp = css::specified::calc::ToCalcTreeOp<CalculationOp>;

    auto op = krys::apply([&](const auto &...x) { return CalcOp {ToSpecified(x, options)...}; }, *root);

    if (auto replacement = css::specified::calc::Simplify(op, options.Simplification))
    {
      return krys::move(*replacement);
    }

    auto type = css::specified::calc::ToType(op);
    return css::specified::calc::CreateChild(krys::move(op), *type);
  }

  // MARK: - To.

  Random::Fixed ToComputed(const css::specified::calc::Random::SharingType &randomSharing,
                           const ToComputedConversionOptions &options) noexcept
  {
    krys_debug_assert(options.Evaluation.ConversionData);
    krys_debug_assert(options.Evaluation.ConversionData->StyleBuilderState());

    return krys::SwitchOn(
      randomSharing,
      [&](const css::specified::calc::Random::SharingOptions &sharingOptions) -> Random::Fixed
      {
        if (!sharingOptions.ElementShared.has_value())
        {
          krys_debug_assert(options.Evaluation.ConversionData->StyleBuilderState()->GetElement());
        }

        auto baseValue = options.Evaluation.ConversionData->StyleBuilderState()->LookupCSSRandomBaseValue(
          css::specified::calc::RandomCachingKey {sharingOptions.Identifier}, sharingOptions.ElementShared);

        return Random::Fixed {baseValue};
      },
      [&](const css::specified::calc::Random::SharingFixed &sharingFixed) -> Random::Fixed
      {
        return sharingFixed.Value.SwitchOn(
          [&](const css::specified::Number<css::ClosedUnitRange>::Literal &literal) -> Random::Fixed
          { return Random::Fixed {literal.Value}; },
          [&](const css::specified::Number<css::ClosedUnitRange>::Calc &calc) -> Random::Fixed
          {
            return Random::Fixed {calc.Evaluate(css::NumericKind::Number,
                                                *options.Evaluation.ConversionData->StyleBuilderState())};
          });
      });
  }

  Maybe<Child> ToComputed(const Maybe<css::specified::calc::Child> &optionalChild,
                          const ToComputedConversionOptions &options) noexcept
  {
    if (optionalChild)
    {
      return ToComputed(*optionalChild, options);
    }
    return null;
  }

  css::keywords::None ToComputed(const css::keywords::None &none,
                                 const ToComputedConversionOptions &) noexcept
  {
    return none;
  }

  ChildOrNone ToComputed(const css::specified::calc::ChildOrNone &root,
                         const ToComputedConversionOptions &options) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root) { return ChildOrNone {ToComputed(root, options)}; });
  }

  Children ToComputed(const css::specified::calc::Children &children,
                      const ToComputedConversionOptions &options) noexcept
  {
    List<Child> result;
    result.reserve(children.size());
    for (const auto &child : children)
    {
      result.push_back(ToComputed(child, options));
    }
    return result;
  }

  Child ToComputed(const css::specified::calc::Child &root,
                   const ToComputedConversionOptions &options) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root) { return ToComputed(root, options); });
  }

  Child ToComputed(const css::specified::calc::Number &root, const ToComputedConversionOptions &) noexcept
  {
    return CreateNumber(root.Value);
  }

  Child ToComputed(const css::specified::calc::Percentage &root, const ToComputedConversionOptions &) noexcept
  {
    return CreatePercentage(root.Value);
  }

  Child ToComputed(const css::specified::calc::CanonicalDimension &root,
                   const ToComputedConversionOptions &options) noexcept
  {
    switch (root.Dimension)
    {
      case css::specified::calc::Dimension::Length:
      {
        // A tree that needs no conversion data has no relative lengths, so default data resolves its px.
        if (!options.Evaluation.ConversionData)
        {
          return CreateDimension(style::ComputeNonCalcLengthDouble(root.Value, css::LengthUnit::Px, {}));
        }
        return CreateDimension(style::ComputeNonCalcLengthDouble(root.Value, css::LengthUnit::Px,
                                                                 *options.Evaluation.ConversionData));
      }

      case css::specified::calc::Dimension::Angle:
      case css::specified::calc::Dimension::Time:
      case css::specified::calc::Dimension::Frequency:
      case css::specified::calc::Dimension::Resolution:
      case css::specified::calc::Dimension::Flex:
      {
        break;
      }
    }

    return CreateDimension(root.Value);
  }

  Child ToComputed(const css::specified::calc::NonCanonicalDimension &,
                   const ToComputedConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Non-canonical numeric values are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToComputed(const css::specified::calc::Symbol &, const ToComputedConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated symbols are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToComputed(const css::specified::calc::SiblingCount &, const ToComputedConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated sibling-count() functions are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToComputed(const css::specified::calc::SiblingIndex &, const ToComputedConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated sibling-index() functions are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToComputed(const css::specified::calc::IndirectNode<css::specified::calc::Anchor> &,
                   const ToComputedConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated anchor() functions are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToComputed(const css::specified::calc::IndirectNode<css::specified::calc::AnchorSize> &,
                   const ToComputedConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated anchor-size() functions are not supported in the Tree");
    return CreateNumber(0);
  }

  template <typename Op>
  Child ToComputed(const css::specified::calc::IndirectNode<Op> &root,
                   const ToComputedConversionOptions &options) noexcept
  {
    using CalculationOp = css::specified::calc::ToCalculationTreeOp<Op>;

    return CreateChild(
      krys::apply([&](const auto &...x) { return CalculationOp {ToComputed(x, options)...}; }, *root));
  }

  // MARK: - Exposed functions

  css::specified::calc::Tree ToSpecified(const Tree &tree,
                                         const ToSpecifiedOptions &toSpecifiedOptions) noexcept
  {
    auto conversionOptions = ToSpecifiedConversionOptions {
      .CanonicalDimension = DetermineCanonicalDimension(toSpecifiedOptions.Kind),
      .Simplification =
        css::specified::calc::SimplificationOptions {
          .Kind = toSpecifiedOptions.Kind,
          .Range = toSpecifiedOptions.Range,
          .ConversionData = null,
          .SymbolTable = {},
          .AllowZeroValueLengthRemovalFromSum = true,
        },
      .Style = toSpecifiedOptions.Style,
    };

    auto root = ToSpecified(tree.Root, conversionOptions);
    auto type = css::specified::calc::GetType(root);

    return css::specified::calc::Tree {
      .Root = krys::move(root),
      .Type = type,
      .Stage = css::specified::calc::Stage::Computed,
    };
  }

  Tree ToComputed(const css::specified::calc::Tree &tree, const ToComputedOptions &toComputedOptions) noexcept
  {
    krys_debug_assert(toComputedOptions.Kind == css::NumericKind::LengthPercentage
                      || toComputedOptions.Kind == css::NumericKind::AnglePercentage);

    auto simplificationOptions = css::specified::calc::SimplificationOptions {
      .Kind = toComputedOptions.Kind,
      .Range = toComputedOptions.Range,
      .ConversionData = toComputedOptions.ConversionData,
      .SymbolTable = toComputedOptions.SymbolTable,
      .AllowZeroValueLengthRemovalFromSum = true,
    };
    auto simplifiedTree = css::specified::calc::CopyAndSimplify(tree, simplificationOptions);

    auto conversionOptions =
      ToComputedConversionOptions {.Evaluation = css::specified::calc::EvaluationOptions {
                                     .Kind = toComputedOptions.Kind,
                                     .Range = toComputedOptions.Range,
                                     .ConversionData = toComputedOptions.ConversionData,
                                     .SymbolTable = toComputedOptions.SymbolTable,
                                   }};
    return Tree {ToComputed(simplifiedTree.Root, conversionOptions)};
  }
}
