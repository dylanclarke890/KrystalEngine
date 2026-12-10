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
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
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
    specified::calc::Dimension CanonicalDimension;
    specified::calc::SimplificationOptions Simplification;
    const RenderStyle &Style;
  };

  struct ToComputedConversionOptions
  {
    specified::calc::EvaluationOptions Evaluation;
  };

  static auto ToSpecified(const Random::Fixed &, const ToSpecifiedConversionOptions &) noexcept
    -> specified::calc::Random::SharingType;

  static auto ToSpecified(const keywords::None &, const ToSpecifiedConversionOptions &) noexcept
    -> keywords::None;

  static auto ToSpecified(const ChildOrNone &, const ToSpecifiedConversionOptions &) noexcept
    -> specified::calc::ChildOrNone;

  static auto ToSpecified(const Children &, const ToSpecifiedConversionOptions &) noexcept
    -> specified::calc::Children;

  static auto ToSpecified(const Maybe<Child> &, const ToSpecifiedConversionOptions &) noexcept
    -> Maybe<specified::calc::Child>;

  static auto ToSpecified(const Child &, const ToSpecifiedConversionOptions &) noexcept
    -> specified::calc::Child;

  static auto ToSpecified(const Number &, const ToSpecifiedConversionOptions &) noexcept
    -> specified::calc::Child;

  static auto ToSpecified(const Percentage &, const ToSpecifiedConversionOptions &) noexcept
    -> specified::calc::Child;

  static auto ToSpecified(const Dimension &, const ToSpecifiedConversionOptions &) noexcept
    -> specified::calc::Child;

  static auto ToSpecified(const IndirectNode<Blend> &, const ToSpecifiedConversionOptions &) noexcept
    -> specified::calc::Child;

  template <typename CalculationOp>
  static auto ToSpecified(const IndirectNode<CalculationOp> &, const ToSpecifiedConversionOptions &) noexcept
    -> specified::calc::Child;

  static auto ToComputed(const specified::calc::Random::SharingType &,
                         const ToComputedConversionOptions &) noexcept -> Random::Fixed;

  static auto ToComputed(const Maybe<specified::calc::Child> &, const ToComputedConversionOptions &) noexcept
    -> Maybe<Child>;

  static auto ToComputed(const keywords::None &, const ToComputedConversionOptions &) noexcept
    -> keywords::None;

  static auto ToComputed(const specified::calc::ChildOrNone &, const ToComputedConversionOptions &) noexcept
    -> ChildOrNone;

  static auto ToComputed(const specified::calc::Children &, const ToComputedConversionOptions &) noexcept
    -> Children;

  static auto ToComputed(const specified::calc::Child &, const ToComputedConversionOptions &) noexcept
    -> Child;

  static auto ToComputed(const specified::calc::Number &, const ToComputedConversionOptions &) noexcept
    -> Child;

  static auto ToComputed(const specified::calc::Percentage &, const ToComputedConversionOptions &) noexcept
    -> Child;

  static auto ToComputed(const specified::calc::CanonicalDimension &,
                         const ToComputedConversionOptions &) noexcept -> Child;

  static auto ToComputed(const specified::calc::NonCanonicalDimension &,
                         const ToComputedConversionOptions &) noexcept -> Child;

  static auto ToComputed(const specified::calc::Symbol &, const ToComputedConversionOptions &) noexcept
    -> Child;

  static auto ToComputed(const specified::calc::SiblingCount &, const ToComputedConversionOptions &) noexcept
    -> Child;

  static auto ToComputed(const specified::calc::SiblingIndex &, const ToComputedConversionOptions &) noexcept
    -> Child;

  static auto ToComputed(const specified::calc::IndirectNode<specified::calc::Anchor> &,
                         const ToComputedConversionOptions &) noexcept -> Child;

  static auto ToComputed(const specified::calc::IndirectNode<specified::calc::AnchorSize> &,
                         const ToComputedConversionOptions &) noexcept -> Child;

  template <typename Op>
  static auto ToComputed(const specified::calc::IndirectNode<Op> &,
                         const ToComputedConversionOptions &) noexcept -> Child;

  static specified::calc::Dimension DetermineCanonicalDimension(NumericKind kind) noexcept
  {
    switch (kind)
    {
      case NumericKind::LengthPercentage: return specified::calc::Dimension::Length;
      case NumericKind::AnglePercentage:  return specified::calc::Dimension::Angle;

      case NumericKind::Integer:
      case NumericKind::Number:
      case NumericKind::Percentage:
      case NumericKind::Length:
      case NumericKind::Angle:
      case NumericKind::Time:
      case NumericKind::Frequency:
      case NumericKind::Resolution:
      case NumericKind::Flex:
      {
        break;
      }
    }

    krys_debug_assert_msg(
      false, "Only <length-percentage> and <angle-percentage> have a css::computed::calc::Tree.");
    return specified::calc::Dimension::Length;
  }

  // MARK: - From

  specified::calc::Random::SharingType ToSpecified(const Random::Fixed &randomFixed,
                                                   const ToSpecifiedConversionOptions &) noexcept
  {
    return specified::calc::Random::SharingFixed {specified::Number<ClosedUnitRange> {randomFixed.BaseValue}};
  }

  keywords::None ToSpecified(const keywords::None &none, const ToSpecifiedConversionOptions &) noexcept
  {
    return none;
  }

  specified::calc::ChildOrNone ToSpecified(const ChildOrNone &root,
                                           const ToSpecifiedConversionOptions &options) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root)
                          { return specified::calc::ChildOrNone {ToSpecified(root, options)}; });
  }

  specified::calc::Children ToSpecified(const Children &children,
                                        const ToSpecifiedConversionOptions &options) noexcept
  {
    List<specified::calc::Child> result;
    result.reserve(children.size());
    for (const auto &child : children)
    {
      result.push_back(ToSpecified(child, options));
    }
    return result;
  }

  Maybe<specified::calc::Child> ToSpecified(const Maybe<Child> &root,
                                            const ToSpecifiedConversionOptions &options) noexcept
  {
    if (root)
    {
      return ToSpecified(*root, options);
    }
    return null;
  }

  specified::calc::Child ToSpecified(const Child &root, const ToSpecifiedConversionOptions &options) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root) { return ToSpecified(root, options); });
  }

  specified::calc::Child ToSpecified(const Number &number, const ToSpecifiedConversionOptions &) noexcept
  {
    return specified::calc::CreateChild(specified::calc::Number {.Value = number.Value});
  }

  specified::calc::Child ToSpecified(const Percentage &percentage,
                                     const ToSpecifiedConversionOptions &options) noexcept
  {
    return specified::calc::CreateChild(specified::calc::Percentage {
      .Value = percentage.Value,
      .Hint = specified::calc::Type::DeterminePercentHint(options.Simplification.Kind)});
  }

  specified::calc::Child ToSpecified(const Dimension &root,
                                     const ToSpecifiedConversionOptions &options) noexcept
  {
    switch (options.CanonicalDimension)
    {
      case specified::calc::Dimension::Length:
      {
        return specified::calc::CreateChild(specified::calc::CanonicalDimension {
          .Value = AdjustFloatForAbsoluteZoom(static_cast<float>(root.Value), options.Style),
          .Dimension = options.CanonicalDimension});
      }

      case specified::calc::Dimension::Angle:
      case specified::calc::Dimension::Time:
      case specified::calc::Dimension::Frequency:
      case specified::calc::Dimension::Resolution:
      case specified::calc::Dimension::Flex:
      {
        break;
      }
    }

    return specified::calc::CreateChild(
      specified::calc::CanonicalDimension {.Value = root.Value, .Dimension = options.CanonicalDimension});
  }

  specified::calc::Child ToSpecified(const IndirectNode<Blend> &root,
                                     const ToSpecifiedConversionOptions &options) noexcept
  {
    // FIXME: (http://webkit.org/b/122036) Create a css::specified::calc::Tree equivalent of Blend.

    auto createBlendHalf = [](const auto &child, const auto &options, auto progress) -> specified::calc::Child
    {
      auto product =
        specified::calc::Multiply(ToSpecified(child, options),
                                  specified::calc::CreateChild(specified::calc::Number {.Value = progress}));

      if (auto replacement = specified::calc::Simplify(product, options.Simplification))
      {
        return krys::move(*replacement);
      }

      auto type = specified::calc::ToType(product);
      return specified::calc::CreateChild(krys::move(product), *type);
    };

    auto sum = specified::calc::Add(createBlendHalf(root->From, options, 1 - root->Progress),
                                    createBlendHalf(root->To, options, root->Progress));

    if (auto replacement = specified::calc::Simplify(sum, options.Simplification))
    {
      return krys::move(*replacement);
    }

    auto type = specified::calc::ToType(sum);
    return specified::calc::CreateChild(krys::move(sum), *type);
  }

  template <typename CalculationOp>
  specified::calc::Child ToSpecified(const IndirectNode<CalculationOp> &root,
                                     const ToSpecifiedConversionOptions &options) noexcept
  {
    using CalcOp = specified::calc::ToCalcTreeOp<CalculationOp>;

    auto op = krys::apply([&](const auto &...x) { return CalcOp {ToSpecified(x, options)...}; }, *root);

    if (auto replacement = specified::calc::Simplify(op, options.Simplification))
    {
      return krys::move(*replacement);
    }

    auto type = specified::calc::ToType(op);
    return specified::calc::CreateChild(krys::move(op), *type);
  }

  // MARK: - To.

  Random::Fixed ToComputed(const specified::calc::Random::SharingType &randomSharing,
                           const ToComputedConversionOptions &options) noexcept
  {
    krys_debug_assert(options.Evaluation.ConversionData);
    krys_debug_assert(options.Evaluation.ConversionData->StyleBuilderState());

    return krys::SwitchOn(
      randomSharing,
      [&](const specified::calc::Random::SharingOptions &sharingOptions) -> Random::Fixed
      {
        if (!sharingOptions.ElementShared.has_value())
        {
          krys_debug_assert(options.Evaluation.ConversionData->StyleBuilderState()->GetElement());
        }

        auto baseValue = options.Evaluation.ConversionData->StyleBuilderState()->LookupCSSRandomBaseValue(
          specified::calc::RandomCachingKey {sharingOptions.Identifier}, sharingOptions.ElementShared);

        return Random::Fixed {baseValue};
      },
      [&](const specified::calc::Random::SharingFixed &sharingFixed) -> Random::Fixed
      {
        return sharingFixed.Value.SwitchOn(
          [&](const specified::Number<ClosedUnitRange>::Literal &literal) -> Random::Fixed
          { return Random::Fixed {literal.Value}; },
          [&](const specified::Number<ClosedUnitRange>::Calc &calc) -> Random::Fixed
          {
            return Random::Fixed {
              calc.Evaluate(NumericKind::Number, *options.Evaluation.ConversionData->StyleBuilderState())};
          });
      });
  }

  Maybe<Child> ToComputed(const Maybe<specified::calc::Child> &optionalChild,
                          const ToComputedConversionOptions &options) noexcept
  {
    if (optionalChild)
    {
      return ToComputed(*optionalChild, options);
    }
    return null;
  }

  keywords::None ToComputed(const keywords::None &none, const ToComputedConversionOptions &) noexcept
  {
    return none;
  }

  ChildOrNone ToComputed(const specified::calc::ChildOrNone &root,
                         const ToComputedConversionOptions &options) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root) { return ChildOrNone {ToComputed(root, options)}; });
  }

  Children ToComputed(const specified::calc::Children &children,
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

  Child ToComputed(const specified::calc::Child &root, const ToComputedConversionOptions &options) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root) { return ToComputed(root, options); });
  }

  Child ToComputed(const specified::calc::Number &root, const ToComputedConversionOptions &) noexcept
  {
    return CreateNumber(root.Value);
  }

  Child ToComputed(const specified::calc::Percentage &root, const ToComputedConversionOptions &) noexcept
  {
    return CreatePercentage(root.Value);
  }

  Child ToComputed(const specified::calc::CanonicalDimension &root,
                   const ToComputedConversionOptions &options) noexcept
  {
    switch (root.Dimension)
    {
      case specified::calc::Dimension::Length:
      {
        // A tree that needs no conversion data has no relative lengths, so default data resolves its px.
        if (!options.Evaluation.ConversionData)
        {
          return CreateDimension(css::ComputeNonCalcLengthDouble(root.Value, LengthUnit::Px, {}));
        }
        return CreateDimension(
          css::ComputeNonCalcLengthDouble(root.Value, LengthUnit::Px, *options.Evaluation.ConversionData));
      }

      case specified::calc::Dimension::Angle:
      case specified::calc::Dimension::Time:
      case specified::calc::Dimension::Frequency:
      case specified::calc::Dimension::Resolution:
      case specified::calc::Dimension::Flex:
      {
        break;
      }
    }

    return CreateDimension(root.Value);
  }

  Child ToComputed(const specified::calc::NonCanonicalDimension &,
                   const ToComputedConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Non-canonical numeric values are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToComputed(const specified::calc::Symbol &, const ToComputedConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated symbols are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToComputed(const specified::calc::SiblingCount &, const ToComputedConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated sibling-count() functions are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToComputed(const specified::calc::SiblingIndex &, const ToComputedConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated sibling-index() functions are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToComputed(const specified::calc::IndirectNode<specified::calc::Anchor> &,
                   const ToComputedConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated anchor() functions are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToComputed(const specified::calc::IndirectNode<specified::calc::AnchorSize> &,
                   const ToComputedConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated anchor-size() functions are not supported in the Tree");
    return CreateNumber(0);
  }

  template <typename Op>
  Child ToComputed(const specified::calc::IndirectNode<Op> &root,
                   const ToComputedConversionOptions &options) noexcept
  {
    using CalculationOp = specified::calc::ToCalculationTreeOp<Op>;

    return CreateChild(
      krys::apply([&](const auto &...x) { return CalculationOp {ToComputed(x, options)...}; }, *root));
  }

  // MARK: - Exposed functions

  specified::calc::Tree ToSpecified(const Tree &tree, const ToSpecifiedOptions &toSpecifiedOptions) noexcept
  {
    auto conversionOptions = ToSpecifiedConversionOptions {
      .CanonicalDimension = DetermineCanonicalDimension(toSpecifiedOptions.Kind),
      .Simplification =
        specified::calc::SimplificationOptions {
          .Kind = toSpecifiedOptions.Kind,
          .Range = toSpecifiedOptions.Range,
          .ConversionData = null,
          .SymbolTable = {},
          .AllowZeroValueLengthRemovalFromSum = true,
        },
      .Style = toSpecifiedOptions.Style,
    };

    auto root = ToSpecified(tree.Root, conversionOptions);
    auto type = specified::calc::GetType(root);

    return specified::calc::Tree {
      .Root = krys::move(root),
      .Type = type,
      .Stage = specified::calc::Stage::Computed,
    };
  }

  Tree ToComputed(const specified::calc::Tree &tree, const ToComputedOptions &toComputedOptions) noexcept
  {
    krys_debug_assert(toComputedOptions.Kind == NumericKind::LengthPercentage
                      || toComputedOptions.Kind == NumericKind::AnglePercentage);

    auto simplificationOptions = specified::calc::SimplificationOptions {
      .Kind = toComputedOptions.Kind,
      .Range = toComputedOptions.Range,
      .ConversionData = toComputedOptions.ConversionData,
      .SymbolTable = toComputedOptions.SymbolTable,
      .AllowZeroValueLengthRemovalFromSum = true,
    };
    auto simplifiedTree = specified::calc::CopyAndSimplify(tree, simplificationOptions);

    auto conversionOptions =
      ToComputedConversionOptions {.Evaluation = specified::calc::EvaluationOptions {
                                     .Kind = toComputedOptions.Kind,
                                     .Range = toComputedOptions.Range,
                                     .ConversionData = toComputedOptions.ConversionData,
                                     .SymbolTable = toComputedOptions.SymbolTable,
                                   }};
    return Tree {ToComputed(simplifiedTree.Root, conversionOptions)};
  }
}
