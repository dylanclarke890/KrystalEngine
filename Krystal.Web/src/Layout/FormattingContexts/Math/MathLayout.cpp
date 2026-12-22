#include "Krystal.Web/Layout/FormattingContexts/Math/MathLayout.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/Fonts/OpenTypeMathData.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/MathML/Elements/MathMLFractionElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLMathElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLMencloseElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLOperatorElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLPaddedElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLRootElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLScriptsElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLSpaceElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLUnderOverElement.hpp"
#include "Krystal.Web/Rendering/MathML/RenderMathMLBlock.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace krys::web::layout
{
  using MathConstant = OpenTypeMathData::MathConstant;
  using ScriptType = MathMLScriptsElement::ScriptType;
  using OperatorDictionary = MathMLOperatorDictionary;

  namespace
  {
    constexpr char32 MathRadicalCharacter = 0x221A;
    constexpr char32 MathMinusSign = 0x2212;

    /// @brief @p element as @p TElement, whose getters parse its attributes when they're first asked for.
    template <typename TElement>
    KRYS_NODISCARD TElement &MathElementAs(const Element &element) noexcept
    {
      return const_cast<TElement &>(Downcast<TElement>(element));
    }

    KRYS_NODISCARD const Element &MathElementOf(const BoxTree &tree, const ElementBox &box) noexcept
    {
      return *tree.GeneratingElement(box);
    }

    KRYS_NODISCARD MathLayoutType MathTypeOfBox(const BoxTree &tree, const ElementBox &box) noexcept
    {
      return MathLayoutTypeOf(tree.GeneratingElement(box), box.Style().Display());
    }

    /// @brief The rule thickness of fonts with no MATH table.
    /// @see https://w3c.github.io/mathml-core/#dfn-default-rule-thickness
    KRYS_NODISCARD LayoutUnit MathRuleThicknessFallback(const css::ComputedStyle &style) noexcept
    {
      return LayoutUnit(style.MetricsOfPrimaryFont().UnderlineThickness.value_or(0.0f));
    }

    KRYS_NODISCARD float MathXHeight(const css::ComputedStyle &style) noexcept
    {
      return style.MetricsOfPrimaryFont().XHeight.value_or(0);
    }

    KRYS_NODISCARD bool IsMathDisplayStyle(const css::ComputedStyle &style) noexcept
    {
      return style.MathStyle() == css::computed::MathStyle::Normal;
    }

    /// @brief Reads the MATH table of @p style's font, or gives nothing if it has none.
    class MathConstants
    {
      Ref<const Font> _font;
      const OpenTypeMathData *_data;

    public:
      explicit MathConstants(const css::ComputedStyle &style) noexcept
          : _font(style.GetFontCascade().PrimaryFont()), _data(_font->MathData())
      {
      }

      KRYS_NODISCARD explicit operator bool() const noexcept
      {
        return _data != nullptr;
      }

      KRYS_NODISCARD LayoutUnit operator()(MathConstant name) const noexcept
      {
        return LayoutUnit(Ratio(name));
      }

      KRYS_NODISCARD float Ratio(MathConstant name) const noexcept
      {
        return _data->GetMathConstant(*_font, name);
      }
    };

    KRYS_NODISCARD LayoutUnit RoundedMathBaseline(LayoutUnit baseline) noexcept
    {
      return LayoutUnit(std::round(baseline.ToFloat()));
    }

    KRYS_NODISCARD bool IsPrescriptDelimiter(const BoxTree &tree, const ElementBox &box) noexcept
    {
      const auto *element = DynamicDowncast<MathMLElement>(tree.GeneratingElement(box));
      return element && element->HasTagName(TagName::mprescripts);
    }

    KRYS_NODISCARD bool HasMathOperatorFlag(const MathMLOperatorElement &element,
                                            OperatorDictionary::Flag flag) noexcept
    {
      return const_cast<MathMLOperatorElement &>(element).HasProperty(flag);
    }

#pragma region Rows

    /// @brief Places @p items side by side from @p left, on one baseline, in the container's direction.
    KRYS_NODISCARD MathContent LayOutMathRow(List<MathItem> &items, bool leftToRight) noexcept
    {
      auto content = MathContent {};
      auto ascent = 0_lu;
      auto descent = 0_lu;
      for (const auto &item : items)
      {
        content.Width += item.OuterWidth();
        ascent = std::max(ascent, item.Ascent());
        descent = std::max(descent, item.Descent());
      }
      auto offset = 0_lu;
      for (auto &item : items)
      {
        auto left = leftToRight ? offset : content.Width - offset - item.OuterWidth();
        item.Position = LayoutPoint(left + item.MarginLeft, ascent - item.Baseline);
        offset += item.OuterWidth();
      }
      content.Height = ascent + descent;
      if (!items.empty())
      {
        content.Baseline = ascent;
      }
      return content;
    }

    void MoveMathItems(List<MathItem> &items, LayoutUnit x, LayoutUnit y) noexcept
    {
      for (auto &item : items)
      {
        item.Position.Move(x, y);
      }
    }

    /// @see https://w3c.github.io/mathml-core/#adjust-space-around-content-mpadded
    KRYS_NODISCARD MathContent LayOutMathPadded(MathMLPaddedElement &element, const css::ComputedStyle &style,
                                                List<MathItem> &items, bool leftToRight) noexcept
    {
      auto row = LayOutMathRow(items, leftToRight);
      auto rowAscent = row.Baseline.value_or(0_lu);
      auto size = [&](const MathMLElement::Length &length, LayoutUnit natural)
      {
        return std::max(0_lu, ToUserUnits(length, style, natural));
      };
      auto width = size(element.Width(), row.Width);
      auto ascent = size(element.Height(), rowAscent);
      auto descent = size(element.Depth(), row.Height - rowAscent);
      // FIXME: Negative lspace values.
      auto leadingSpace = size(element.Lspace(), 0_lu);
      auto raise = ToUserUnits(element.Voffset(), style, 0_lu);
      MoveMathItems(items, leftToRight ? leadingSpace : width - row.Width - leadingSpace,
                    ascent - rowAscent - raise);
      return {width, ascent + descent, ascent};
    }

#pragma endregion

#pragma region Fractions

    /// @see https://w3c.github.io/mathml-core/#fractions-mfrac
    KRYS_NODISCARD MathContent LayOutMathFraction(MathMLFractionElement &element,
                                                  const css::ComputedStyle &style,
                                                  List<MathItem> &items) noexcept
    {
      auto &numerator = items[0];
      auto &denominator = items[1];
      auto constant = MathConstants(style);
      auto fallback = MathRuleThicknessFallback(style);
      auto display = IsMathDisplayStyle(style);
      auto axis = MathAxisHeight(style);
      auto thickness =
        std::max(0_lu, ToUserUnits(element.LineThickness(), style,
                                   constant ? constant(MathConstant::FractionRuleThickness) : fallback));
      // How far above and below the baseline the numerator's and denominator's baselines are.
      auto shiftUp = 0_lu;
      auto shiftDown = 0_lu;
      if (thickness)
      {
        // The MATH table's specification suggests the gaps, but no shifts.
        auto numeratorGap = display ? 3 * fallback : fallback;
        auto denominatorGap = numeratorGap;
        if (constant)
        {
          numeratorGap = constant(display ? MathConstant::FractionNumDisplayStyleGapMin
                                          : MathConstant::FractionNumeratorGapMin);
          denominatorGap = constant(display ? MathConstant::FractionDenomDisplayStyleGapMin
                                            : MathConstant::FractionDenominatorGapMin);
          shiftUp = constant(display ? MathConstant::FractionNumeratorDisplayStyleShiftUp
                                     : MathConstant::FractionNumeratorShiftUp);
          shiftDown = constant(display ? MathConstant::FractionDenominatorDisplayStyleShiftDown
                                       : MathConstant::FractionDenominatorShiftDown);
        }
        shiftUp = std::max(shiftUp, axis + thickness / 2 + numeratorGap + numerator.Descent());
        shiftDown = std::max(shiftDown, thickness / 2 + denominatorGap + denominator.Ascent() - axis);
      }
      else
      {
        auto gapMinimum = (display ? 7 : 3) * fallback;
        if (constant)
        {
          gapMinimum = constant(display ? MathConstant::StackDisplayStyleGapMin : MathConstant::StackGapMin);
          shiftUp =
            constant(display ? MathConstant::StackTopDisplayStyleShiftUp : MathConstant::StackTopShiftUp);
          shiftDown = constant(display ? MathConstant::StackBottomDisplayStyleShiftDown
                                       : MathConstant::StackBottomShiftDown);
        }
        auto gap = shiftUp - numerator.Descent() + shiftDown - denominator.Ascent();
        if (gap < gapMinimum)
        {
          auto delta = (gapMinimum - gap) / 2;
          shiftUp += delta;
          shiftDown += delta;
        }
      }

      auto content = MathContent {};
      content.IsCentred = true;
      content.Width = std::max(numerator.OuterWidth(), denominator.OuterWidth());
      auto ascent = numerator.Ascent() + shiftUp;
      if (thickness)
      {
        ascent = std::max(ascent, axis + thickness / 2);
        content.Drawing.Rule = MathRule {LayoutPoint(0_lu, ascent - axis), content.Width, thickness, true};
      }
      content.Baseline = RoundedMathBaseline(ascent);
      numerator.Position =
        LayoutPoint((content.Width - numerator.OuterWidth()) / 2 + numerator.MarginLeft, numerator.MarginTop);
      denominator.Position =
        LayoutPoint((content.Width - denominator.OuterWidth()) / 2 + denominator.MarginLeft,
                    ascent + shiftDown - denominator.Baseline);
      content.Height = denominator.Position.Y() + denominator.Height + denominator.MarginBottom;
      return content;
    }

#pragma endregion

#pragma region Radicals

    /// @see https://w3c.github.io/mathml-core/#radicals-msqrt-mroot
    KRYS_NODISCARD MathContent LayOutMathRoot(const css::ComputedStyle &style, List<MathItem> &items,
                                              bool hasIndex, bool leftToRight, bool measuresWidth) noexcept
    {
      auto constant = MathConstants(style);
      auto fallback = MathRuleThicknessFallback(style);
      auto display = IsMathDisplayStyle(style);
      auto fontSize = style.GetFontCascade().Size();

      auto baseWidth = 0_lu;
      auto baseAscent = 0_lu;
      auto baseDescent = 0_lu;
      if (hasIndex)
      {
        baseWidth = items[0].OuterWidth();
        baseAscent = items[0].Ascent();
        baseDescent = items[0].Descent();
      }
      else
      {
        auto base = LayOutMathRow(items, leftToRight);
        baseWidth = base.Width;
        baseAscent = base.Baseline.value_or(0_lu);
        baseDescent = base.Height - baseAscent;
      }

      auto thickness = constant ? constant(MathConstant::RadicalRuleThickness) : fallback;
      auto gap = constant  ? constant(display ? MathConstant::RadicalDisplayStyleVerticalGap
                                              : MathConstant::RadicalVerticalGap)
                 : display ? thickness + LayoutUnit(MathXHeight(style) / 4)
                           : 5 * thickness / 4;
      auto extraAscender = constant ? constant(MathConstant::RadicalExtraAscender) : thickness;

      auto radical = MathOperator {};
      radical.SetOperator(style, MathRadicalCharacter, MathOperator::Type::VerticalOperator);
      auto radicalWidth = radical.MaxPreferredWidth();
      if (!measuresWidth)
      {
        radical.StretchTo(style, baseAscent + baseDescent + gap + thickness);
        radicalWidth = radical.Width();
      }
      auto radicalHeight = radical.Ascent() + radical.Descent();
      auto radicalAscent = baseAscent + gap + thickness + extraAscender;
      auto descent = std::max(baseDescent, radicalHeight + extraAscender - radicalAscent);
      auto ascent = radicalAscent;

      auto radicalLeft = 0_lu;
      auto kernBefore = 0_lu;
      auto indexTop = 0_lu;
      if (hasIndex)
      {
        const auto &index = items[1];
        kernBefore =
          constant ? constant(MathConstant::RadicalKernBeforeDegree) : LayoutUnit(5 * fontSize / 18);
        auto kernAfter =
          constant ? constant(MathConstant::RadicalKernAfterDegree) : LayoutUnit(-10 * fontSize / 18);
        kernBefore = std::max(0_lu, kernBefore);
        kernAfter = std::max(-index.OuterWidth(), kernAfter);
        radicalLeft = kernBefore + index.OuterWidth() + kernAfter;
        auto raise = LayoutUnit(
          (constant ? constant.Ratio(MathConstant::RadicalDegreeBottomRaisePercent) : 0.6f) * radicalHeight);
        auto indexHeight = index.Ascent() + index.Descent();
        ascent = std::max(radicalAscent, raise + indexHeight - descent);
        indexTop = ascent + descent - raise - indexHeight + index.MarginTop;
      }

      auto content = MathContent {};
      content.Width = radicalLeft + radicalWidth + baseWidth;
      content.Height = ascent + descent;
      auto baseLeft = radicalLeft + radicalWidth;
      auto mirrored = [&](LayoutUnit left, LayoutUnit width)
      {
        return leftToRight ? left : content.Width - left - width;
      };
      if (hasIndex)
      {
        auto &base = items[0];
        auto &index = items[1];
        base.Position = LayoutPoint(mirrored(baseLeft, baseWidth) + base.MarginLeft, ascent - base.Baseline);
        index.Position = LayoutPoint(mirrored(kernBefore, index.OuterWidth()) + index.MarginLeft, indexTop);
      }
      else
      {
        MoveMathItems(items, mirrored(baseLeft, baseWidth), ascent - baseAscent);
      }
      if (!items.empty())
      {
        content.Baseline = RoundedMathBaseline(ascent);
      }
      auto radicalTop = ascent - radicalAscent + extraAscender;
      content.Drawing.Operator = radical;
      content.Drawing.OperatorOffset = LayoutPoint(mirrored(radicalLeft, radicalWidth), radicalTop);
      if (thickness)
      {
        content.Drawing.Rule = MathRule {
          LayoutPoint(mirrored(baseLeft, baseWidth), radicalTop + thickness / 2), baseWidth, thickness};
      }
      return content;
    }

#pragma endregion

#pragma region Scripts

    /// @brief The scripts of a base in pairs, a subscript and a superscript each, of which one may be
    /// missing.
    struct MathScripts
    {
      struct Pair
      {
        MathItem *Subscript {nullptr};
        MathItem *Superscript {nullptr};
      };

      List<Pair> After;
      List<Pair> Before;
    };

    KRYS_NODISCARD MathScripts CollectMathScripts(const BoxTree &tree, ScriptType type,
                                                  List<MathItem> &items) noexcept
    {
      auto scripts = MathScripts {};
      switch (type)
      {
        case ScriptType::Sub:
        case ScriptType::Under: scripts.After.push_back({&items[1], nullptr}); break;
        case ScriptType::Super:
        case ScriptType::Over:  scripts.After.push_back({nullptr, &items[1]}); break;
        case ScriptType::SubSup:
        case ScriptType::UnderOver:
        case ScriptType::Multiscripts:
        {
          auto *pairs = &scripts.After;
          for (size_t index = 1; index < items.size(); index += 2)
          {
            if (IsPrescriptDelimiter(tree, *items[index].Box))
            {
              pairs = &scripts.Before;
              if (++index == items.size())
              {
                break;
              }
            }
            pairs->push_back({&items[index], &items[index + 1]});
          }
          break;
        }
      }
      return scripts;
    }

    /// @see https://w3c.github.io/mathml-core/#subscripts-and-superscripts-msub-msup-msubsup
    /// @see https://w3c.github.io/mathml-core/#prescripts-and-tensor-indices-mmultiscripts
    KRYS_NODISCARD MathContent LayOutMathScripts(const BoxTree &tree, ScriptType type,
                                                 const css::ComputedStyle &style, List<MathItem> &items,
                                                 LayoutUnit italicCorrection, bool leftToRight) noexcept
    {
      auto constant = MathConstants(style);
      auto fontSize = style.GetFontCascade().Size();
      auto xHeight = MathXHeight(style);
      auto constantOr = [&](MathConstant name, float fallback)
      {
        return constant ? constant(name) : LayoutUnit(fallback);
      };
      auto space = constantOr(MathConstant::SpaceAfterScript, fontSize / 5);
      auto subscriptShiftDown = constantOr(MathConstant::SubscriptShiftDown, xHeight / 3);
      auto superscriptShiftUp = constantOr(style.MathShift() == css::computed::MathShift::Compact
                                             ? MathConstant::SuperscriptShiftUpCramped
                                             : MathConstant::SuperscriptShiftUp,
                                           xHeight);
      auto subscriptDrop = constantOr(MathConstant::SubscriptBaselineDropMin, xHeight / 2);
      auto superscriptDrop = constantOr(MathConstant::SuperscriptBaselineDropMax, xHeight / 2);
      auto pairGap = constantOr(MathConstant::SubSuperscriptGapMin, fontSize / 5);
      auto superscriptBottom = constantOr(MathConstant::SuperscriptBottomMin, xHeight / 4);
      auto subscriptTop = constantOr(MathConstant::SubscriptTopMax, 4 * xHeight / 5);
      auto superscriptBottomWithSubscript =
        constantOr(MathConstant::SuperscriptBottomMaxWithSubscript, 4 * xHeight / 5);

      auto &base = items[0];
      auto scripts = CollectMathScripts(tree, type, items);
      italicCorrection = std::min(base.OuterWidth(), italicCorrection);

      // Every subscript's baseline is as far below the base's, and every superscript's as far above: as far
      // as the one that needs the most.
      auto shiftDown = 0_lu;
      auto shiftUp = 0_lu;
      auto scriptAscent = 0_lu;
      auto scriptDescent = 0_lu;
      auto fitPair = [&](const MathScripts::Pair &pair)
      {
        auto down = 0_lu;
        auto up = 0_lu;
        if (const auto *subscript = pair.Subscript)
        {
          down = std::max(
            {subscriptShiftDown, base.Descent() + subscriptDrop, subscript->Ascent() - subscriptTop});
          scriptDescent = std::max(scriptDescent, subscript->Descent());
        }
        if (const auto *superscript = pair.Superscript)
        {
          up = std::max({superscriptShiftUp, base.Ascent() - superscriptDrop,
                         superscriptBottom + superscript->Descent()});
          scriptAscent = std::max(scriptAscent, superscript->Ascent());
        }
        if (pair.Subscript && pair.Superscript)
        {
          auto superscriptLowest = up - pair.Superscript->Descent();
          auto missingGap = pairGap - ((down - pair.Subscript->Ascent()) + superscriptLowest);
          if (missingGap > 0)
          {
            // The superscript moves up first, as far as it may, and then the subscript down.
            auto raise = std::clamp(superscriptBottomWithSubscript - superscriptLowest, 0_lu, missingGap);
            up += raise;
            down += missingGap - raise;
          }
        }
        shiftDown = std::max(shiftDown, down);
        shiftUp = std::max(shiftUp, up);
      };
      std::ranges::for_each(scripts.After, fitPair);
      std::ranges::for_each(scripts.Before, fitPair);

      // The scripts before the base end where they meet it, and those after start there, the subscripts
      // tucked under a slanted base.
      auto outerWidth = [](const MathItem *item)
      {
        return item ? item->OuterWidth() : 0_lu;
      };
      auto content = MathContent {};
      content.Width = base.OuterWidth();
      for (const auto &pair : scripts.Before)
      {
        content.Width += std::max(outerWidth(pair.Subscript), outerWidth(pair.Superscript)) + space;
      }
      // Each pair after the base takes its whole width, though its subscript starts under a slanted base.
      auto advance = [&](const MathScripts::Pair &pair)
      {
        return std::max(outerWidth(pair.Subscript), outerWidth(pair.Superscript)) + space;
      };
      auto end = content.Width;
      for (const auto &pair : scripts.After)
      {
        auto scriptsWidth = outerWidth(pair.Subscript) - italicCorrection;
        if (pair.Superscript)
        {
          scriptsWidth = std::max(scriptsWidth, pair.Superscript->OuterWidth());
        }
        content.Width = std::max(content.Width, end + scriptsWidth + space);
        end += advance(pair);
      }
      auto ascent = std::max(base.Ascent(), scriptAscent + shiftUp);
      auto descent = std::max(base.Descent(), scriptDescent + shiftDown);
      content.Height = ascent + descent;
      content.Baseline = RoundedMathBaseline(ascent);
      auto place = [&](MathItem *item, LayoutUnit left, LayoutUnit baseline)
      {
        if (item)
        {
          auto marginLeft = leftToRight ? left : content.Width - left - item->OuterWidth();
          item->Position = LayoutPoint(marginLeft + item->MarginLeft, baseline - item->Baseline);
        }
      };
      auto offset = 0_lu;
      for (const auto &pair : scripts.Before)
      {
        offset += space + std::max(outerWidth(pair.Subscript), outerWidth(pair.Superscript));
        place(pair.Subscript, offset - outerWidth(pair.Subscript), ascent + shiftDown);
        place(pair.Superscript, offset - outerWidth(pair.Superscript), ascent - shiftUp);
      }
      place(&base, offset, ascent);
      offset += base.OuterWidth();
      for (const auto &pair : scripts.After)
      {
        place(pair.Subscript, offset - italicCorrection, ascent + shiftDown);
        place(pair.Superscript, offset, ascent - shiftUp);
        offset += advance(pair);
      }
      return content;
    }

#pragma endregion

#pragma region Limits

    KRYS_NODISCARD bool IsMathAccent(const BoxTree &tree, MathMLElement::BooleanValue attribute,
                                     const MathItem &script) noexcept
    {
      if (attribute != MathMLElement::BooleanValue::Default)
      {
        return attribute == MathMLElement::BooleanValue::True;
      }
      const auto *core = CoreMathOperator(tree, *script.Box);
      return core && HasMathOperatorFlag(MathOperatorElementOf(tree, *core), OperatorDictionary::Accent);
    }

    /// @see https://w3c.github.io/mathml-core/#underscripts-and-overscripts-munder-mover-munderover
    KRYS_NODISCARD MathContent LayOutMathUnderOver(const BoxTree &tree, MathMLUnderOverElement &element,
                                                   const css::ComputedStyle &style,
                                                   List<MathItem> &items) noexcept
    {
      auto type = element.GetScriptType();
      auto &base = items[0];
      auto *under = type == ScriptType::Over ? nullptr : &items[1];
      auto *over = type == ScriptType::Under ? nullptr : &items.back();

      auto constant = MathConstants(style);
      auto fallback = MathRuleThicknessFallback(style);
      auto underGap = constant ? constant(MathConstant::UnderbarVerticalGap) : 3 * fallback;
      auto overGap = constant ? constant(MathConstant::OverbarVerticalGap) : 3 * fallback;
      auto extraDescender = constant ? constant(MathConstant::UnderbarExtraDescender) : fallback;
      auto extraAscender = constant ? constant(MathConstant::OverbarExtraAscender) : fallback;
      auto accentBaseHeight =
        constant ? constant(MathConstant::AccentBaseHeight) : LayoutUnit(MathXHeight(style));
      auto underShift = 0_lu;
      auto overShift = 0_lu;
      auto isBar = true;
      if (const auto *core = constant ? CoreMathOperator(tree, *base.Box) : nullptr)
      {
        const auto &baseOperator = MathOperatorElementOf(tree, *core);
        auto isLarge = HasMathOperatorFlag(baseOperator, OperatorDictionary::LargeOp);
        if (isLarge || IsStretchyMathOperator(baseOperator, false))
        {
          isBar = false;
          extraDescender = extraAscender = 0_lu;
          underGap =
            constant(isLarge ? MathConstant::LowerLimitGapMin : MathConstant::StretchStackGapBelowMin);
          overGap =
            constant(isLarge ? MathConstant::UpperLimitGapMin : MathConstant::StretchStackGapAboveMin);
          underShift = constant(isLarge ? MathConstant::LowerLimitBaselineDropMin
                                        : MathConstant::StretchStackBottomShiftDown);
          overShift = constant(isLarge ? MathConstant::UpperLimitBaselineRiseMin
                                       : MathConstant::StretchStackTopShiftUp);
        }
      }

      auto content = MathContent {};
      content.IsCentred = true;
      for (const auto &item : items)
      {
        content.Width = std::max(content.Width, item.OuterWidth());
      }
      auto place = [&](MathItem &item, LayoutUnit top)
      {
        item.Position = LayoutPoint((content.Width - item.OuterWidth()) / 2 + item.MarginLeft, top);
      };
      auto offset = 0_lu;
      if (over)
      {
        offset += extraAscender + over->MarginTop;
        place(*over, offset);
        if (!isBar)
        {
          offset += std::max(over->Height + over->MarginBottom + overGap, over->Baseline + overShift);
        }
        else
        {
          offset += over->Height + over->MarginBottom;
          offset += IsMathAccent(tree, element.Accent(), *over)
                      ? std::max(0_lu, accentBaseHeight - base.Ascent())
                      : overGap;
        }
      }
      offset += base.MarginTop;
      place(base, offset);
      content.Baseline = RoundedMathBaseline(offset + base.Baseline);
      offset += base.Height + base.MarginBottom;
      if (under)
      {
        if (!isBar)
        {
          offset += std::max(underGap, underShift - under->Ascent());
        }
        else if (!IsMathAccent(tree, element.AccentUnder(), *under))
        {
          offset += underGap;
        }
        offset += under->MarginTop;
        place(*under, offset);
        offset += under->Height + under->MarginBottom + extraDescender;
      }
      content.Height = offset;
      return content;
    }

#pragma endregion

#pragma region Enclosures

    /// @brief The room each of @p element's notations takes around its content, laid out as a row.
    /// @see https://www.w3.org/TR/MathML3/chapter3.html#presm.menclose
    KRYS_NODISCARD MathContent LayOutMathMenclose(MathMLMencloseElement &element,
                                                  const css::ComputedStyle &style, List<MathItem> &items,
                                                  bool leftToRight) noexcept
    {
      using Notation = MathMLMencloseElement::MencloseNotationFlag;
      auto content = LayOutMathRow(items, leftToRight);
      auto thickness = MencloseRuleThickness(style);
      auto left = 0_lu;
      auto right = 0_lu;
      auto top = 0_lu;
      auto bottom = 0_lu;
      auto reserve =
        [&](bool applies, LayoutUnit inlineStart, LayoutUnit inlineEnd, LayoutUnit above, LayoutUnit below)
      {
        if (applies)
        {
          left = std::max(left, inlineStart);
          right = std::max(right, inlineEnd);
          top = std::max(top, above);
          bottom = std::max(bottom, below);
        }
      };
      auto has = [&](Notation notation)
      {
        return element.HasNotation(notation);
      };
      // A side's line is three thicknesses away from the content and has one of margin, and reaches four past
      // it along its own axis.
      auto side = 5 * thickness;
      auto reach = 4 * thickness;
      reserve(has(Notation::Left), side, 0_lu, reach, reach);
      reserve(has(Notation::Right), 0_lu, side, reach, reach);
      reserve(has(Notation::Top), reach, reach, side, 0_lu);
      reserve(has(Notation::Bottom), reach, reach, 0_lu, side);
      reserve(has(Notation::LongDiv), MathLongDivisionSpace * thickness, reach, side, side);
      reserve(has(Notation::RoundedBox), side, side, side, side);
      auto strike = thickness / 2;
      reserve(has(Notation::UpDiagonalStrike) || has(Notation::DownDiagonalStrike), strike, strike, strike,
              strike);
      // The ellipse's axes are the content's, times the square root of two.
      auto pastEllipse = [&](LayoutUnit size)
      {
        return LayoutUnit((size * (std::numbers::sqrt2_v<float> - 1) + 3 * thickness) / 2);
      };
      auto besideCircle = pastEllipse(content.Width);
      auto aboveCircle = pastEllipse(content.Height);
      reserve(has(Notation::Circle), besideCircle, besideCircle, aboveCircle, aboveCircle);

      MoveMathItems(items, left, top);
      content.Drawing.EnclosedRect = LayoutRect(left, top, content.Width, content.Height);
      content.Width += left + right;
      content.Height += top + bottom;
      if (content.Baseline)
      {
        content.Baseline = RoundedMathBaseline(*content.Baseline + top);
      }
      return content;
    }

#pragma endregion
  }

  MathLayoutType MathLayoutTypeOf(const Element *element, css::computed::Display display) noexcept
  {
    const auto *math = DynamicDowncast<MathMLElement>(element);
    if (!math
        || (display != css::computed::Display::Block && display != css::computed::Display::Inline
            && display != css::computed::Display::InlineBlock && display != css::computed::Display::FlowRoot))
    {
      return MathLayoutType::None;
    }
    if (Is<MathMLMathElement>(*math))
    {
      return MathLayoutType::Math;
    }
    if (Is<MathMLOperatorElement>(*math))
    {
      return MathLayoutType::Operator;
    }
    if (math->IsMathMLToken())
    {
      return MathLayoutType::Token;
    }
    if (Is<MathMLSpaceElement>(*math))
    {
      return MathLayoutType::Space;
    }
    if (Is<MathMLPaddedElement>(*math))
    {
      return MathLayoutType::Padded;
    }
    if (Is<MathMLFractionElement>(*math))
    {
      return MathLayoutType::Fraction;
    }
    if (const auto *root = DynamicDowncast<MathMLRootElement>(*math))
    {
      return root->GetRootType() == mathml::RootType::SquareRoot ? MathLayoutType::SquareRoot
                                                                 : MathLayoutType::RootWithIndex;
    }
    if (Is<MathMLUnderOverElement>(*math))
    {
      return MathLayoutType::UnderOver;
    }
    if (Is<MathMLScriptsElement>(*math))
    {
      return MathLayoutType::Scripts;
    }
    if (Is<MathMLMencloseElement>(*math))
    {
      return MathLayoutType::Menclose;
    }
    return Is<MathMLRowElement>(*math) ? MathLayoutType::Row : MathLayoutType::None;
  }

  bool IsMathContainer(const Element *element, css::computed::Display display) noexcept
  {
    switch (MathLayoutTypeOf(element, display))
    {
      case MathLayoutType::None:
      case MathLayoutType::Token:
      case MathLayoutType::Operator:
      case MathLayoutType::Space:    return false;
      default:                       return true;
    }
  }

  LayoutUnit MathAxisHeight(const css::ComputedStyle &style) noexcept
  {
    // Without a MATH table, half the x-height is about the middle of an operator.
    auto constant = MathConstants(style);
    return constant ? constant(MathConstant::AxisHeight) : LayoutUnit(MathXHeight(style) / 2);
  }

  LayoutUnit MencloseRuleThickness(const css::ComputedStyle &style) noexcept
  {
    // FIXME: Take the MATH table's overbar and underbar parameters.
    return LayoutUnit(0.05f * style.GetFontCascade().Size());
  }

  const MathMLOperatorElement &MathOperatorElementOf(const BoxTree &tree, const ElementBox &box) noexcept
  {
    return Downcast<MathMLOperatorElement>(MathElementOf(tree, box));
  }

  bool IsStretchyMathOperator(const MathMLOperatorElement &element, bool vertical) noexcept
  {
    return HasMathOperatorFlag(element, OperatorDictionary::Stretchy)
           && const_cast<MathMLOperatorElement &>(element).GetOperatorChar().IsVertical == vertical;
  }

  MathOperatorLayout LayOutMathOperator(const MathMLOperatorElement &constElement,
                                        const css::ComputedStyle &style, const MathStretch *stretch) noexcept
  {
    auto &element = const_cast<MathMLOperatorElement &>(constElement);
    auto character = element.GetOperatorChar().Character;
    auto isVertical = element.GetOperatorChar().IsVertical;
    auto result = MathOperatorLayout {};
    // FIXME: Negative spaces, and spaces around the whole of an embellished operator.
    result.LeadingSpace =
      std::max(0_lu, ToUserUnits(element.LeadingSpace(), style,
                                 ToUserUnits(element.DefaultLeadingSpace(), style, 0_lu)));
    result.TrailingSpace =
      std::max(0_lu, ToUserUnits(element.TrailingSpace(), style,
                                 ToUserUnits(element.DefaultTrailingSpace(), style, 0_lu)));

    auto isStretchy = element.HasProperty(OperatorDictionary::Stretchy);
    auto isLarge = character && !isStretchy && element.HasProperty(OperatorDictionary::LargeOp)
                   && IsMathDisplayStyle(style);
    if (!isStretchy && !isLarge && character != MathMinusSign)
    {
      // U+2061 FUNCTION APPLICATION, U+2062 INVISIBLE TIMES, U+2063 INVISIBLE SEPARATOR and U+2064 INVISIBLE
      // PLUS, which some fonts give a width.
      result.IsInvisible = character >= 0x2061 && character <= 0x2064;
      if (result.IsInvisible)
      {
        auto glyph = style.GetFontCascade().GlyphDataForCharacter(character, false);
        result.InvisibleWidth = LayoutUnit(glyph.Font ? glyph.Font->WidthForGlyph(glyph.Glyph) : 0);
      }
      return result;
    }

    auto glyphs = MathOperator {};
    glyphs.SetOperator(style, character,
                       isStretchy ? (isVertical ? MathOperator::Type::VerticalOperator
                                                : MathOperator::Type::HorizontalOperator)
                       : isLarge  ? MathOperator::Type::DisplayOperator
                                  : MathOperator::Type::NormalOperator);
    auto shift = 0_lu;
    if (isStretchy && stretch && isVertical)
    {
      // @see https://w3c.github.io/mathml-core/#layout-of-operators
      auto above = stretch->Above;
      auto below = stretch->Below;
      if (element.HasProperty(OperatorDictionary::Symmetric))
      {
        auto axis = layout::MathAxisHeight(style);
        auto half = std::max(above - axis, below + axis);
        above = half + axis;
        below = half - axis;
      }
      // `minsize` and `maxsize` scale it around the baseline, `minsize` winning.
      if (auto size = above + below; size > 0)
      {
        auto minimum =
          std::max(0_lu, ToUserUnits(element.MinSize(), style, LayoutUnit(style.GetFontCascade().Size())));
        auto maximum = std::max(0_lu, ToUserUnits(element.MaxSize(), style, LayoutUnit(IntMaxForLayoutUnit)));
        auto target = size < minimum ? minimum : std::min(size, maximum);
        if (target != size)
        {
          auto scale = target.ToFloat() / size.ToFloat();
          above *= scale;
          below *= scale;
        }
      }
      glyphs.StretchTo(style, above + below);
      if (above + below)
      {
        // Its glyphs are centred on what they cover.
        shift = (below - above - glyphs.Descent() + glyphs.Ascent()) / 2;
      }
    }
    else if (isStretchy && stretch && stretch->Width)
    {
      glyphs.StretchTo(style, stretch->Width);
    }
    result.Baseline = RoundedMathBaseline(glyphs.Ascent() - shift);
    result.Glyphs = glyphs;
    return result;
  }

  List<const ElementBox *> MathChildren(const ElementBox &container) noexcept
  {
    auto children = List<const ElementBox *> {};
    for (auto *child = container.FirstChild(); child; child = child->NextSibling())
    {
      if (child->IsInFlow())
      {
        children.push_back(&Downcast<ElementBox>(*child));
      }
    }
    return children;
  }

  bool HasValidMathChildren(const BoxTree &tree, const ElementBox &container,
                            const List<const ElementBox *> &children) noexcept
  {
    switch (MathTypeOfBox(tree, container))
    {
      case MathLayoutType::Fraction:
      case MathLayoutType::RootWithIndex: return children.size() == 2;
      case MathLayoutType::Scripts:
      case MathLayoutType::UnderOver:     break;
      default:                            return true;
    }
    auto isDelimiter = [&](const ElementBox *child)
    {
      return IsPrescriptDelimiter(tree, *child);
    };
    switch (Downcast<MathMLScriptsElement>(MathElementOf(tree, container)).GetScriptType())
    {
      case ScriptType::Under:
      case ScriptType::Over:      return children.size() == 2;
      case ScriptType::UnderOver: return children.size() == 3;
      case ScriptType::Sub:
      case ScriptType::Super:     return children.size() == 2 && !isDelimiter(children[1]);
      case ScriptType::SubSup:
        return children.size() == 3 && !isDelimiter(children[1]) && !isDelimiter(children[2]);
      case ScriptType::Multiscripts:
      {
        // A base, pairs of scripts, and at most one `<mprescripts>` between pairs.
        if (children.empty() || isDelimiter(children[0]))
        {
          return false;
        }
        auto hasDelimiter = false;
        auto pairIsOpen = false;
        for (size_t index = 1; index < children.size(); ++index)
        {
          if (!isDelimiter(children[index]))
          {
            pairIsOpen = !pairIsOpen;
            continue;
          }
          if (pairIsOpen || hasDelimiter)
          {
            return false;
          }
          hasDelimiter = true;
        }
        return !pairIsOpen;
      }
    }
    return true;
  }

  const ElementBox *CoreMathOperator(const BoxTree &tree, const ElementBox &box) noexcept
  {
    auto type = MathTypeOfBox(tree, box);
    if (type == MathLayoutType::Operator)
    {
      return &box;
    }
    if (type != MathLayoutType::Fraction && type != MathLayoutType::Scripts
        && type != MathLayoutType::UnderOver)
    {
      return nullptr;
    }
    auto children = MathChildren(box);
    return HasValidMathChildren(tree, box, children) ? CoreMathOperator(tree, *children.front()) : nullptr;
  }

  bool MovesMathLimits(const BoxTree &tree, const ElementBox &container) noexcept
  {
    if (IsMathDisplayStyle(container.Style()))
    {
      return false;
    }
    const auto *core = CoreMathOperator(tree, container);
    return core && HasMathOperatorFlag(MathOperatorElementOf(tree, *core), OperatorDictionary::MovableLimits);
  }

  MathContent LayOutMathContent(const BoxTree &tree, const ElementBox &container, List<MathItem> &items,
                                const MathStretch *coreStretch, bool measuresWidth) noexcept
  {
    const auto &style = container.Style();
    const auto &element = MathElementOf(tree, container);
    auto leftToRight = style.GetWritingMode().IsBidiLTR();
    auto type = MathTypeOfBox(tree, container);
    if (type == MathLayoutType::Space)
    {
      auto &space = MathElementAs<MathMLSpaceElement>(element);
      // FIXME: Negative widths.
      auto width = std::max(0_lu, ToUserUnits(space.Width(), style, 0_lu));
      auto height = ToUserUnits(space.Height(), style, 0_lu);
      auto depth = ToUserUnits(space.Depth(), style, 0_lu);
      return height + depth < 0 ? MathContent {width, 0_lu, 0_lu}
                                : MathContent {width, height + depth, height};
    }

    auto children = List<const ElementBox *> {};
    for (const auto &item : items)
    {
      children.push_back(item.Box);
    }
    if (HasValidMathChildren(tree, container, children))
    {
      switch (type)
      {
        case MathLayoutType::Padded:
          return LayOutMathPadded(MathElementAs<MathMLPaddedElement>(element), style, items, leftToRight);
        case MathLayoutType::Menclose:
          return LayOutMathMenclose(MathElementAs<MathMLMencloseElement>(element), style, items, leftToRight);
        case MathLayoutType::Fraction:
          return LayOutMathFraction(MathElementAs<MathMLFractionElement>(element), style, items);
        case MathLayoutType::SquareRoot:
        case MathLayoutType::RootWithIndex:
          return LayOutMathRoot(style, items, type == MathLayoutType::RootWithIndex, leftToRight,
                                measuresWidth);
        case MathLayoutType::UnderOver:
          if (!MovesMathLimits(tree, container))
          {
            return LayOutMathUnderOver(tree, MathElementAs<MathMLUnderOverElement>(element), style, items);
          }
          KRYS_FALLTHROUGH;
        case MathLayoutType::Scripts:
        {
          auto italicCorrection = 0_lu;
          if (const auto *core = CoreMathOperator(tree, *items.front().Box))
          {
            auto operatorLayout =
              LayOutMathOperator(MathOperatorElementOf(tree, *core), core->Style(), coreStretch);
            italicCorrection = operatorLayout.Glyphs ? operatorLayout.Glyphs->ItalicCorrection() : 0_lu;
          }
          return LayOutMathScripts(tree, Downcast<MathMLScriptsElement>(element).GetScriptType(), style,
                                   items, italicCorrection, leftToRight);
        }
        default: break;
      }
    }
    auto row = LayOutMathRow(items, leftToRight);
    if (row.Baseline)
    {
      row.Baseline = RoundedMathBaseline(*row.Baseline);
    }
    return row;
  }
}
