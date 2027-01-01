#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"

#include <algorithm>
#include <ranges>

namespace krys::web::layout
{
  MathLayoutType BoxLayout::MathTypeOf(const ElementBox &box) const noexcept
  {
    return box.IsMathBox() ? MathLayoutTypeOf(_tree.GeneratingElement(box), box.Style().Display())
                           : MathLayoutType::None;
  }

  bool BoxLayout::LaysOutMathContent(MathLayoutType type) noexcept
  {
    return type != MathLayoutType::None && type != MathLayoutType::Token && type != MathLayoutType::Operator;
  }

  bool BoxLayout::IsMathItem(const ElementBox &box) const noexcept
  {
    return !box.IsInitialContainingBlock() && box.IsInFlow() && LaysOutMathContent(MathTypeOf(box.Parent()));
  }

  bool BoxLayout::IsMathTable(const ElementBox &table) const noexcept
  {
    const auto *element = DynamicDowncast<MathMLElement>(_tree.GeneratingElement(table));
    return element && element->HasTagName(TagName::mtable);
  }

  bool BoxLayout::ShrinksToFitAsMath(const ElementBox &box) const noexcept
  {
    auto type = MathTypeOf(box);
    auto isInMath = IsMathItem(box);
    return isInMath
           || (type != MathLayoutType::None && type != MathLayoutType::Token
               && !(type == MathLayoutType::Math && box.IsBlockLevelBox())
               && !(type == MathLayoutType::Operator && !MathOperatorOf(box).Glyphs));
  }

  MathOperatorLayout BoxLayout::MathOperatorOf(const ElementBox &box) const noexcept
  {
    auto stretch = _mathStretches.find(&box);
    return LayOutMathOperator(MathOperatorElementOf(_tree, box), box.Style(),
                              stretch == _mathStretches.end() ? nullptr : &stretch->second);
  }

  void BoxLayout::StretchMathOperator(const ElementBox &core, const MathStretch &stretch) noexcept
  {
    const auto [known, isFirst] = _mathStretches.try_emplace(&core, stretch);
    auto &last = known->second;
    if (isFirst || last.Above != stretch.Above || last.Below != stretch.Below || last.Width != stretch.Width)
    {
      // It, and what it's in, may be of another width.
      _measuredContentWidths.clear();
    }
    last = stretch;
  }

  namespace
  {
    /// @brief Whether anything in @p box goes by how wide or high what it's in is, or is positioned.
    KRYS_NODISCARD bool HoldsRelativeSizes(const ElementBox &box) noexcept
    {
      for (const auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        const auto *element = DynamicDowncast<ElementBox>(*child);
        if (!element)
        {
          continue;
        }
        const auto &style = element->Style();
        const auto isRelative = [](const auto &...lengths)
        {
          return (lengths.IsPercentOrCalculated() || ...);
        };
        if (!element->IsInFlow() || element->IsPositioned()
            || isRelative(style.Width(), style.MinWidth(), style.MaxWidth(), style.Height(),
                          style.MinHeight(), style.MaxHeight(), style.MarginTop(), style.MarginRight(),
                          style.MarginBottom(), style.MarginLeft(), style.PaddingTop(), style.PaddingRight(),
                          style.PaddingBottom(), style.PaddingLeft())
            || HoldsRelativeSizes(*element))
        {
          return true;
        }
      }
      return false;
    }
  }

  bool BoxLayout::CachesFormula(const ElementBox &container) const noexcept
  {
    const auto writingMode = container.Style().GetWritingMode();
    if (MathTypeOf(container) != MathLayoutType::Math || _columns || _measuredMulticol || _lineClamp
        || _textBoxTrim || !writingMode.IsHorizontal() || writingMode.IsBlockFlipped()
        || !CachesContentWidths(container))
    {
      return false;
    }
    auto &isOfAnySize = container.EnsureCachedLayout().IsFormulaOfAnySize;
    if (!isOfAnySize)
    {
      isOfAnySize = !HoldsRelativeSizes(container);
    }
    return *isOfAnySize;
  }

  IntrinsicWidths BoxLayout::MathIntrinsicWidths(const ElementBox &box) noexcept
  {
    auto width = 0_lu;
    if (MathTypeOf(box) == MathLayoutType::Operator)
    {
      auto mathOperator = MathOperatorOf(box);
      width = mathOperator.Glyphs ? mathOperator.Glyphs->MaxPreferredWidth()
                                  : BlockContentIntrinsicWidths(box).Maximum;
      width += mathOperator.LeadingSpace + mathOperator.TrailingSpace;
    }
    else
    {
      auto items = List<MathItem> {};
      for (const auto *child : MathChildren(box))
      {
        auto margin = ResolveBlockLayoutBoxEdges(*child, 0_lu).Margin;
        auto item = MathItem {};
        item.Box = child;
        item.Width = BorderBoxIntrinsicWidths(*child).Maximum;
        item.MarginLeft = margin.Left;
        item.MarginRight = margin.Right;
        items.push_back(item);
      }
      width = LayOutMathContent(_tree, box, items, nullptr, true).Width;
    }
    return {width, width};
  }

  BoxLayout::MathChildrenLayout BoxLayout::LayoutMathChildren(
    const ElementBox &container, LayoutUnit width, bool fitsContent, Maybe<LayoutUnit> minWidth,
    Maybe<LayoutUnit> maxWidth, Maybe<LayoutUnit> percentageBasis, Maybe<LayoutUnit> definiteHeight,
    LayoutPoint contentOrigin, PlacedFloats &placedFloats, BoxFragment &fragment) noexcept
  {
    const auto &style = container.Style();
    auto leftToRight = style.GetWritingMode().IsBidiLTR();
    auto type = MathTypeOf(container);
    // A `<math>` displayed as a block is centred in its width, or grows to hold what's wider.
    const auto isBlock = type == MathLayoutType::Math && container.IsBlockLevelBox();
    const auto usedWidthFor = [&](LayoutUnit contentWidth)
    {
      return fitsContent ? BlockLayoutClamp(contentWidth, minWidth, maxWidth)
             : isBlock   ? std::max(width, contentWidth)
                         : width;
    };
    const auto originIn = [&](LayoutUnit usedWidth, LayoutUnit contentWidth, bool isCentred)
    {
      const auto shift = isCentred || isBlock ? (usedWidth - contentWidth) / 2
                         : leftToRight        ? 0_lu
                                              : usedWidth - contentWidth;
      return contentOrigin + LayoutSize(shift, 0_lu);
    };
    const auto isKept = CachesFormula(container) && ContentIntrinsicWidths(container).Maximum <= width;
    if (const auto *formula = isKept ? container.EnsureCachedLayout().LaidOutFormula.get() : nullptr)
    {
      const auto usedWidth = usedWidthFor(formula->Width);
      const auto offset = originIn(usedWidth, formula->Width, false) - formula->Origin;
      for (const auto &child : formula->Children)
      {
        fragment.Children.emplace_back(child).BorderBoxRect.Move(offset);
      }
      return {usedWidth, formula->Height,
              formula->Baseline ? Maybe<LayoutUnit>(contentOrigin.Y() + *formula->Baseline) : null};
    }
    auto children = MathChildren(container);
    auto isValid = HasValidMathChildren(_tree, container, children);

    auto laidOutChildren = List<LaidOutBlockBox> {};
    laidOutChildren.resize(children.size());
    auto items = List<MathItem> {};
    items.resize(children.size());
    auto layOut = [&](size_t index)
    {
      auto &laidOut = laidOutChildren[index];
      laidOut = LayoutBlockBox(*children[index],
                               {.ContainingBlockWidth = width,
                                .ContainingBlockHeight = percentageBasis,
                                .Left = contentOrigin.X(),
                                .Top = contentOrigin.Y()},
                               placedFloats);
      const auto &size = laidOut.Fragment.BorderBoxRect.Size();
      // One with no baseline sits on its bottom edge.
      items[index] =
        MathItem {children[index],       size.Width(),
                  size.Height(),         laidOut.FirstBaseline.value_or(LayoutUnit(size.Height().ToInt())),
                  laidOut.Margin.Top,    laidOut.Margin.Right,
                  laidOut.Margin.Bottom, laidOut.Margin.Left};
    };
    // The operators at the core of the children that stretch along the row, or across the limits.
    auto stretches = List<const ElementBox *> {};
    stretches.resize(children.size());
    auto findStretches = [&](bool vertical)
    {
      for (size_t index = 0; index < children.size(); ++index)
      {
        const auto *core = CoreMathOperator(_tree, *children[index]);
        auto isLocked = core && _mathStretches.contains(core) && _mathStretches.at(core).IsLocked;
        if (core && !isLocked && IsStretchyMathOperator(MathOperatorElementOf(_tree, *core), vertical))
        {
          stretches[index] = core;
        }
      }
    };
    auto isRow = !isValid || type == MathLayoutType::Row || type == MathLayoutType::Math
                 || type == MathLayoutType::Padded || type == MathLayoutType::SquareRoot
                 || type == MathLayoutType::Menclose;
    if (isRow)
    {
      // The operators cover the rest of the row, or an em if there isn't any.
      // @see https://w3c.github.io/mathml-core/#stretch-operators-along-the-block-axis
      findStretches(true);
      auto stretch = MathStretch {};
      for (size_t index = 0; index < children.size(); ++index)
      {
        if (!stretches[index])
        {
          layOut(index);
          stretch.Above = std::max(stretch.Above, items[index].Ascent());
          stretch.Below = std::max(stretch.Below, items[index].Descent());
        }
      }
      if (stretch.Above + stretch.Below <= 0)
      {
        stretch.Above = LayoutUnit(style.ComputedFontSize());
        stretch.Below = 0_lu;
      }
      for (size_t index = 0; index < children.size(); ++index)
      {
        if (stretches[index])
        {
          StretchMathOperator(*stretches[index], stretch);
          layOut(index);
        }
      }
    }
    else if (type == MathLayoutType::UnderOver && !MovesMathLimits(_tree, container))
    {
      // The operators are as wide as the widest of the others, or if they all stretch, of them
      // unstretched.
      // @see https://w3c.github.io/mathml-core/#stretch-operators-along-the-inline-axis
      findStretches(false);
      auto stretch = MathStretch {};
      auto allStretch = std::ranges::none_of(stretches, [](const auto *core) { return !core; });
      for (size_t index = 0; index < children.size(); ++index)
      {
        if (allStretch)
        {
          StretchMathOperator(*stretches[index], MathStretch {.IsLocked = true});
        }
        if (allStretch || !stretches[index])
        {
          layOut(index);
          stretch.Width = std::max(stretch.Width, items[index].OuterWidth());
        }
      }
      for (size_t index = 0; index < children.size(); ++index)
      {
        if (stretches[index])
        {
          stretch.IsLocked = true;
          StretchMathOperator(*stretches[index], stretch);
          layOut(index);
          _mathStretches.at(stretches[index]).IsLocked = false;
        }
      }
    }
    else
    {
      for (size_t index = 0; index < children.size(); ++index)
      {
        layOut(index);
      }
    }

    const auto *core = children.empty() ? nullptr : CoreMathOperator(_tree, *children.front());
    auto coreStretch = core ? _mathStretches.find(core) : _mathStretches.end();
    auto content = LayOutMathContent(
      _tree, container, items, coreStretch == _mathStretches.end() ? nullptr : &coreStretch->second, false);

    auto usedWidth = usedWidthFor(content.Width);
    auto origin = originIn(usedWidth, content.Width, content.IsCentred);

    auto next = size_t {0};
    for (auto *child = container.FirstChild(); child; child = child->NextSibling())
    {
      if (!child->IsInFlow())
      {
        // An absolutely positioned box's static position is the content's start.
        BoxFragment placeholder;
        placeholder.GeneratingBox = ShareCheckedPtr<const Box>(child);
        placeholder.BorderBoxRect = LayoutRect(contentOrigin.X(), contentOrigin.Y(), usedWidth, 0_lu);
        fragment.Children.push_back(krys::move(placeholder));
        continue;
      }
      auto &laidOut = laidOutChildren[next];
      auto position = origin + items[next].Position;
      ++next;
      position.Move(RelativePositionOffset(Downcast<ElementBox>(*child), usedWidth, definiteHeight));
      laidOut.Fragment.BorderBoxRect = LayoutRect(position, laidOut.Fragment.BorderBoxRect.Size());
      fragment.Children.push_back(krys::move(laidOut.Fragment));
    }

    if (content.Drawing.Operator || content.Drawing.Rule || content.Drawing.EnclosedRect)
    {
      auto drawing = content.Drawing;
      drawing.OperatorOffset += ToLayoutSize(origin);
      if (drawing.Rule)
      {
        drawing.Rule->Start += ToLayoutSize(origin);
        if (type == MathLayoutType::Fraction)
        {
          // A fraction's bar is as wide as its content box.
          drawing.Rule->Start.SetX(contentOrigin.X());
          drawing.Rule->Length = usedWidth;
        }
      }
      if (drawing.EnclosedRect)
      {
        drawing.EnclosedRect->MoveBy(origin);
      }
      fragment.EnsureRareData().Math = CreateRefPtr<const MathFragment>(krys::move(drawing));
    }
    if (isKept && !fragment.RareData().Math && !content.IsCentred)
    {
      // What's in it has no geometry to record them from in the next layout.
      for (auto &child : fragment.Children)
      {
        RecordMargins(child);
      }
      container.EnsureCachedLayout().LaidOutFormula = CreateUnique<CachedLayout::Formula>(
        CachedLayout::Formula {content.Width, content.Height, origin, content.Baseline, fragment.Children});
    }
    return {usedWidth, content.Height,
            content.Baseline ? Maybe<LayoutUnit>(contentOrigin.Y() + *content.Baseline) : null};
  }
}
