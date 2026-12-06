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

#include "Krystal.Web/Css/Modules/Values/Computed/Calc/TreeConversion.hpp"
#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Calc/Tree.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Modules/Values/NumericCategory.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Executor.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/RandomCachingKey.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Tree.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/TreeEvaluation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/TreeMappings.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/TreeSimplification.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/UnevaluatedCalc.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

namespace krys::web::css::computed::calc
{
  struct ToCSSConversionOptions
  {
    css::specified::calc::Dimension CanonicalDimension;
    css::specified::calc::SimplificationOptions Simplification;
    const RenderStyle &Style;
  };

  struct ToStyleConversionOptions
  {
    css::specified::calc::EvaluationOptions Evaluation;
  };

  static auto ToCSS(const Random::Fixed &, const ToCSSConversionOptions &) noexcept
    -> css::specified::calc::Random::SharingType;

  static auto ToCSS(const css::keywords::None &, const ToCSSConversionOptions &) noexcept
    -> css::keywords::None;

  static auto ToCSS(const ChildOrNone &, const ToCSSConversionOptions &) noexcept
    -> css::specified::calc::ChildOrNone;

  static auto ToCSS(const Children &, const ToCSSConversionOptions &) noexcept
    -> css::specified::calc::Children;

  static auto ToCSS(const Maybe<Child> &, const ToCSSConversionOptions &) noexcept
    -> Maybe<css::specified::calc::Child>;

  static auto ToCSS(const Child &, const ToCSSConversionOptions &) noexcept -> css::specified::calc::Child;

  static auto ToCSS(const Number &, const ToCSSConversionOptions &) noexcept -> css::specified::calc::Child;

  static auto ToCSS(const Percentage &, const ToCSSConversionOptions &) noexcept
    -> css::specified::calc::Child;

  static auto ToCSS(const Dimension &, const ToCSSConversionOptions &) noexcept
    -> css::specified::calc::Child;

  static auto ToCSS(const IndirectNode<Blend> &, const ToCSSConversionOptions &) noexcept
    -> css::specified::calc::Child;

  template <typename CalculationOp>
  static auto ToCSS(const IndirectNode<CalculationOp> &, const ToCSSConversionOptions &) noexcept
    -> css::specified::calc::Child;

  static auto ToStyle(const css::specified::calc::Random::SharingType &,
                      const ToStyleConversionOptions &) noexcept -> Random::Fixed;

  static auto ToStyle(const Maybe<css::specified::calc::Child> &, const ToStyleConversionOptions &) noexcept
    -> Maybe<Child>;

  static auto ToStyle(const css::keywords::None &, const ToStyleConversionOptions &) noexcept
    -> css::keywords::None;

  static auto ToStyle(const css::specified::calc::ChildOrNone &, const ToStyleConversionOptions &) noexcept
    -> ChildOrNone;

  static auto ToStyle(const css::specified::calc::Children &, const ToStyleConversionOptions &) noexcept
    -> Children;

  static auto ToStyle(const css::specified::calc::Child &, const ToStyleConversionOptions &) noexcept
    -> Child;

  static auto ToStyle(const css::specified::calc::Number &, const ToStyleConversionOptions &) noexcept
    -> Child;

  static auto ToStyle(const css::specified::calc::Percentage &, const ToStyleConversionOptions &) noexcept
    -> Child;

  static auto ToStyle(const css::specified::calc::CanonicalDimension &,
                      const ToStyleConversionOptions &) noexcept -> Child;

  static auto ToStyle(const css::specified::calc::NonCanonicalDimension &,
                      const ToStyleConversionOptions &) noexcept -> Child;

  static auto ToStyle(const css::specified::calc::Symbol &, const ToStyleConversionOptions &) noexcept
    -> Child;

  static auto ToStyle(const css::specified::calc::SiblingCount &, const ToStyleConversionOptions &) noexcept
    -> Child;

  static auto ToStyle(const css::specified::calc::SiblingIndex &, const ToStyleConversionOptions &) noexcept
    -> Child;

  static auto ToStyle(const css::specified::calc::IndirectNode<css::specified::calc::Anchor> &,
                      const ToStyleConversionOptions &) noexcept -> Child;

  static auto ToStyle(const css::specified::calc::IndirectNode<css::specified::calc::AnchorSize> &,
                      const ToStyleConversionOptions &) noexcept -> Child;

  template <typename Op>
  static auto ToStyle(const css::specified::calc::IndirectNode<Op> &,
                      const ToStyleConversionOptions &) noexcept -> Child;

  static css::specified::calc::Dimension DetermineCanonicalDimension(css::Category category) noexcept
  {
    switch (category)
    {
      case css::Category::LengthPercentage: return css::specified::calc::Dimension::Length;
      case css::Category::AnglePercentage:  return css::specified::calc::Dimension::Angle;

      case css::Category::Integer:
      case css::Category::Number:
      case css::Category::Percentage:
      case css::Category::Length:
      case css::Category::Angle:
      case css::Category::Time:
      case css::Category::Frequency:
      case css::Category::Resolution:
      case css::Category::Flex:
      {
        break;
      }
    }

    krys_debug_assert_msg(
      false, "Only <length-percentage> and <angle-percentage> have a css::computed::calc::Tree.");
    return css::specified::calc::Dimension::Length;
  }

  // MARK: - From

  css::specified::calc::Random::SharingType ToCSS(const Random::Fixed &randomFixed,
                                                  const ToCSSConversionOptions &) noexcept
  {
    return css::specified::calc::Random::SharingFixed {
      css::specified::Number<css::ClosedUnitRange> {randomFixed.BaseValue}};
  }

  css::keywords::None ToCSS(const css::keywords::None &none, const ToCSSConversionOptions &) noexcept
  {
    return none;
  }

  css::specified::calc::ChildOrNone ToCSS(const ChildOrNone &root,
                                          const ToCSSConversionOptions &options) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root)
                          { return css::specified::calc::ChildOrNone {ToCSS(root, options)}; });
  }

  css::specified::calc::Children ToCSS(const Children &children,
                                       const ToCSSConversionOptions &options) noexcept
  {
    List<css::specified::calc::Child> result;
    result.reserve(children.size());
    for (const auto &child : children)
    {
      result.push_back(ToCSS(child, options));
    }
    return result;
  }

  Maybe<css::specified::calc::Child> ToCSS(const Maybe<Child> &root,
                                           const ToCSSConversionOptions &options) noexcept
  {
    if (root)
    {
      return ToCSS(*root, options);
    }
    return null;
  }

  css::specified::calc::Child ToCSS(const Child &root, const ToCSSConversionOptions &options) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root) { return ToCSS(root, options); });
  }

  css::specified::calc::Child ToCSS(const Number &number, const ToCSSConversionOptions &) noexcept
  {
    return css::specified::calc::CreateChild(css::specified::calc::Number {.Value = number.Value});
  }

  css::specified::calc::Child ToCSS(const Percentage &percentage,
                                    const ToCSSConversionOptions &options) noexcept
  {
    return css::specified::calc::CreateChild(css::specified::calc::Percentage {
      .Value = percentage.Value,
      .Hint = css::specified::calc::Type::DeterminePercentHint(options.Simplification.Category)});
  }

  css::specified::calc::Child ToCSS(const Dimension &root, const ToCSSConversionOptions &options) noexcept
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

  css::specified::calc::Child ToCSS(const IndirectNode<Blend> &root,
                                    const ToCSSConversionOptions &options) noexcept
  {
    // FIXME: (http://webkit.org/b/122036) Create a css::specified::calc::Tree equivalent of Blend.

    auto createBlendHalf = [](const auto &child, const auto &options,
                              auto progress) -> css::specified::calc::Child
    {
      auto product = css::specified::calc::Multiply(
        ToCSS(child, options),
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
  css::specified::calc::Child ToCSS(const IndirectNode<CalculationOp> &root,
                                    const ToCSSConversionOptions &options) noexcept
  {
    using CalcOp = css::specified::calc::ToCalcTreeOp<CalculationOp>;

    auto op = krys::apply([&](const auto &...x) { return CalcOp {ToCSS(x, options)...}; }, *root);

    if (auto replacement = css::specified::calc::Simplify(op, options.Simplification))
    {
      return krys::move(*replacement);
    }

    auto type = css::specified::calc::ToType(op);
    return css::specified::calc::CreateChild(krys::move(op), *type);
  }

  // MARK: - To.

  Random::Fixed ToStyle(const css::specified::calc::Random::SharingType &randomSharing,
                        const ToStyleConversionOptions &options) noexcept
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
          [&](const css::specified::Number<css::ClosedUnitRange>::Raw &raw) -> Random::Fixed
          { return Random::Fixed {raw.Value}; },
          [&](const css::specified::Number<css::ClosedUnitRange>::Calc &calc) -> Random::Fixed
          {
            return Random::Fixed {
              calc.Evaluate(css::Category::Number, *options.Evaluation.ConversionData->StyleBuilderState())};
          });
      });
  }

  Maybe<Child> ToStyle(const Maybe<css::specified::calc::Child> &optionalChild,
                       const ToStyleConversionOptions &options) noexcept
  {
    if (optionalChild)
    {
      return ToStyle(*optionalChild, options);
    }
    return null;
  }

  css::keywords::None ToStyle(const css::keywords::None &none, const ToStyleConversionOptions &) noexcept
  {
    return none;
  }

  ChildOrNone ToStyle(const css::specified::calc::ChildOrNone &root,
                      const ToStyleConversionOptions &options) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root) { return ChildOrNone {ToStyle(root, options)}; });
  }

  Children ToStyle(const css::specified::calc::Children &children,
                   const ToStyleConversionOptions &options) noexcept
  {
    List<Child> result;
    result.reserve(children.size());
    for (const auto &child : children)
    {
      result.push_back(ToStyle(child, options));
    }
    return result;
  }

  Child ToStyle(const css::specified::calc::Child &root, const ToStyleConversionOptions &options) noexcept
  {
    return krys::SwitchOn(root, [&](const auto &root) { return ToStyle(root, options); });
  }

  Child ToStyle(const css::specified::calc::Number &root, const ToStyleConversionOptions &) noexcept
  {
    return CreateNumber(root.Value);
  }

  Child ToStyle(const css::specified::calc::Percentage &root, const ToStyleConversionOptions &) noexcept
  {
    return CreatePercentage(root.Value);
  }

  Child ToStyle(const css::specified::calc::CanonicalDimension &root,
                const ToStyleConversionOptions &options) noexcept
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

  Child ToStyle(const css::specified::calc::NonCanonicalDimension &,
                const ToStyleConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Non-canonical numeric values are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToStyle(const css::specified::calc::Symbol &, const ToStyleConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated symbols are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToStyle(const css::specified::calc::SiblingCount &, const ToStyleConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated sibling-count() functions are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToStyle(const css::specified::calc::SiblingIndex &, const ToStyleConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated sibling-index() functions are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToStyle(const css::specified::calc::IndirectNode<css::specified::calc::Anchor> &,
                const ToStyleConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated anchor() functions are not supported in the Tree");
    return CreateNumber(0);
  }

  Child ToStyle(const css::specified::calc::IndirectNode<css::specified::calc::AnchorSize> &,
                const ToStyleConversionOptions &) noexcept
  {
    krys_debug_assert_msg(false, "Unevaluated anchor-size() functions are not supported in the Tree");
    return CreateNumber(0);
  }

  template <typename Op>
  Child ToStyle(const css::specified::calc::IndirectNode<Op> &root,
                const ToStyleConversionOptions &options) noexcept
  {
    using CalculationOp = css::specified::calc::ToCalculationTreeOp<Op>;

    return CreateChild(
      krys::apply([&](const auto &...x) { return CalculationOp {ToStyle(x, options)...}; }, *root));
  }

  // MARK: - Exposed functions

  css::specified::calc::Tree ToCSS(const Tree &tree, const ToCSSOptions &toCSSOptions) noexcept
  {
    auto conversionOptions = ToCSSConversionOptions {
      .CanonicalDimension = DetermineCanonicalDimension(toCSSOptions.Category),
      .Simplification =
        css::specified::calc::SimplificationOptions {
          .Category = toCSSOptions.Category,
          .Range = toCSSOptions.Range,
          .ConversionData = null,
          .SymbolTable = {},
          .AllowZeroValueLengthRemovalFromSum = true,
        },
      .Style = toCSSOptions.Style,
    };

    auto root = ToCSS(tree.Root, conversionOptions);
    auto type = css::specified::calc::GetType(root);

    return css::specified::calc::Tree {
      .Root = krys::move(root),
      .Type = type,
      .Stage = css::specified::calc::Stage::Computed,
    };
  }

  Tree ToStyle(const css::specified::calc::Tree &tree, const ToStyleOptions &toStyleOptions) noexcept
  {
    krys_debug_assert(toStyleOptions.Category == css::Category::LengthPercentage
                      || toStyleOptions.Category == css::Category::AnglePercentage);

    auto simplificationOptions = css::specified::calc::SimplificationOptions {
      .Category = toStyleOptions.Category,
      .Range = toStyleOptions.Range,
      .ConversionData = toStyleOptions.ConversionData,
      .SymbolTable = toStyleOptions.SymbolTable,
      .AllowZeroValueLengthRemovalFromSum = true,
    };
    auto simplifiedTree = css::specified::calc::CopyAndSimplify(tree, simplificationOptions);

    auto conversionOptions = ToStyleConversionOptions {.Evaluation = css::specified::calc::EvaluationOptions {
                                                         .Category = toStyleOptions.Category,
                                                         .Range = toStyleOptions.Range,
                                                         .ConversionData = toStyleOptions.ConversionData,
                                                         .SymbolTable = toStyleOptions.SymbolTable,
                                                       }};
    return Tree {ToStyle(simplifiedTree.Root, conversionOptions)};
  }
}
