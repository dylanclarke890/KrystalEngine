#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/FileInputLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/SliderLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/TextControlLayout.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"

#include <algorithm>
#include <utility>

namespace krys::web::layout
{
  bool BoxLayout::ShrinksToFitAsControl(const ElementBox &box) const noexcept
  {
    const auto *element = _tree.GeneratingElement(box);
    const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    return htmlElement && box.Style().LogicalWidth().IsAuto()
           && (Is<HTMLInputElement>(*htmlElement) || Is<HTMLSelectElement>(*htmlElement)
               || Is<HTMLButtonElement>(*htmlElement) || Is<HTMLTextAreaElement>(*htmlElement)
               || Is<HTMLLegendElement>(*htmlElement));
  }

  const ElementBox *BoxLayout::RenderedLegendOf(const ElementBox &box) noexcept
  {
    for (auto *child = box.IsFieldset() ? box.FirstChild() : nullptr; child; child = child->NextSibling())
    {
      if (child->IsRenderedLegend())
      {
        return &Downcast<ElementBox>(*child);
      }
    }
    return nullptr;
  }

  BoxLayout::RenderedLegendLayout
    BoxLayout::LayoutRenderedLegend(const ElementBox &fieldset, const ElementBox &legend,
                                    const BlockLayoutBoxEdges &edges, LayoutUnit contentWidth,
                                    Maybe<LayoutUnit> contentHeight, PlacedFloats &placedFloats) noexcept
  {
    auto contentLeft = edges.Border.Left + edges.Scrollbar.Left + edges.Padding.Left;
    // It isn't in the flow of a fieldset with columns.
    auto *columns = std::exchange(_columns, nullptr);
    auto laidOut = LayoutBlockBox(
      legend,
      {.ContainingBlockWidth = contentWidth, .ContainingBlockHeight = contentHeight, .Left = contentLeft},
      placedFloats);
    _columns = columns;

    auto size = laidOut.Fragment.BorderBoxRect.Size();
    auto left = contentLeft + laidOut.Margin.Left;
    auto fieldsetWidth = contentWidth + edges.HorizontalBorderAndPadding();
    auto leftToRight = fieldset.Style().GetWritingMode().IsBidiLTR();
    switch (legend.Style().TextAlign())
    {
      case css::computed::TextAlign::Center:
      {
        // An odd pixel goes to the end side.
        auto room = fieldsetWidth - size.Width();
        left = leftToRight ? room / 2 : room - room / 2;
        break;
      }
      case css::computed::TextAlign::Left:
        if (!leftToRight)
        {
          left = edges.Border.Left + edges.Padding.Left;
        }
        break;
      case css::computed::TextAlign::Right:
        if (leftToRight)
        {
          left = fieldsetWidth - edges.Border.Right - edges.Padding.Right - size.Width();
        }
        break;
      default: break;
    }
    auto top = std::max(0_lu, (edges.Border.Top - size.Height()) / 2);
    auto space = std::max(0_lu, top + size.Height() + laidOut.Margin.Bottom - edges.Border.Top);
    return {krys::move(laidOut), {left, top}, contentWidth, edges.Border.Top, space};
  }

  void BoxLayout::PlaceRenderedLegend(RenderedLegendLayout legend, Maybe<LayoutUnit> contentHeight,
                                      BoxFragment &fragment) noexcept
  {
    auto &legendFragment = legend.LaidOut.Fragment;
    const auto &legendBox = Downcast<ElementBox>(*legendFragment.GeneratingBox);
    auto size = legendFragment.BorderBoxRect.Size();
    auto borderTop = legend.Space > 0 ? std::max(0_lu, (size.Height() - legend.Border) / 2) : 0_lu;
    if (borderTop > 0)
    {
      const auto &fieldset = fragment.BorderBoxRect;
      fragment.EnsureRareData().DecorationRect =
        LayoutRect(0_lu, borderTop, fieldset.Width(), fieldset.Height() - borderTop);
    }
    fragment.EnsureRareData().LegendGap =
      LayoutRect(legend.Position.X(), borderTop, size.Width(), legend.Border);
    fragment.EnsureRareData().LegendSpace.SetTop(legend.Space);

    auto position = legend.Position;
    position.Move(RelativePositionOffset(legendBox, legend.ContainingBlockWidth, contentHeight));
    legendFragment.BorderBoxRect = LayoutRect(position, size);
    fragment.Children.insert(fragment.Children.begin() + static_cast<ptrdiff_t>(legend.Index),
                             krys::move(legendFragment));
  }

  Maybe<BoxLayout::DescendantFragment> BoxLayout::FragmentUnder(BoxFragment &fragment,
                                                                const ElementBox &box) noexcept
  {
    for (auto &child : fragment.Children)
    {
      if (child.GeneratingBox.get() == &box)
      {
        return DescendantFragment {&child, child.BorderBoxRect.Location()};
      }
      if (auto found = FragmentUnder(child, box))
      {
        found->Offset.MoveBy(child.BorderBoxRect.Location());
        return found;
      }
    }
    return null;
  }

  const ElementBox *BoxLayout::BoxOfPart(const ElementBox &box, const Element *element) const noexcept
  {
    for (auto *child = element ? box.FirstChild() : nullptr; child; child = child->NextSibling())
    {
      const auto *childBox = DynamicDowncast<ElementBox>(*child);
      if (!childBox)
      {
        continue;
      }
      if (_tree.GeneratingElement(*childBox) == element)
      {
        return childBox;
      }
      if (const auto *found = BoxOfPart(*childBox, element))
      {
        return found;
      }
    }
    return nullptr;
  }

  const HTMLInputElement *BoxLayout::SliderOfContainer(const ElementBox &box) const noexcept
  {
    const auto *element = _tree.GeneratingElement(box);
    return element ? SliderOf(dom::TreeTraversal::ShadowHost(*element)) : nullptr;
  }

  Maybe<LayoutUnit> BoxLayout::SliderContainerTicksHeight(const ElementBox &box) const noexcept
  {
    const auto *slider = SliderOfContainer(box);
    const auto *style = slider ? slider->ExistingComputedStyle() : nullptr;
    return style ? SliderTicksHeight(*slider, *style) : null;
  }

  void BoxLayout::MoveSliderThumb(const ElementBox &box, BoxFragment &fragment) const noexcept
  {
    const auto *slider = SliderOfContainer(box);
    const auto *trackBox = slider ? BoxOfPart(box, slider->SliderTrackElement()) : nullptr;
    const auto *thumbBox = trackBox ? BoxOfPart(*trackBox, slider->SliderThumbElement()) : nullptr;
    auto track = thumbBox ? FragmentUnder(fragment, *trackBox) : null;
    auto thumb = track ? FragmentUnder(*track->Fragment, *thumbBox) : null;
    if (!thumb)
    {
      return;
    }
    auto &thumbRect = thumb->Fragment->BorderBoxRect;
    LayoutUnit offset {SliderThumbFraction(*slider)
                       * (track->Fragment->ContentBoxRect.Width() - thumbRect.Width())};
    thumbRect.Move(box.Style().IsLeftToRightDirection() ? offset : -offset, 0_lu);
  }

  bool BoxLayout::IsTextControlInnerText(const ElementBox &box) const noexcept
  {
    const auto *element = _tree.GeneratingElement(box);
    const auto *control = element ? TextControlOf(dom::TreeTraversal::ShadowHost(*element)) : nullptr;
    return control && control->InnerTextElement().get() == element;
  }

  bool BoxLayout::IsThemedCheckable(const ElementBox &box) const noexcept
  {
    const auto *element = _tree.GeneratingElement(box);
    const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    auto appearance = box.Style().UsedAppearance();
    return !box.IsReplacedBox() && htmlElement && Is<HTMLInputElement>(*htmlElement)
           && (appearance == css::computed::Appearance::Checkbox
               || appearance == css::computed::Appearance::Radio);
  }

  bool BoxLayout::IsInputButton(const ElementBox &box) const noexcept
  {
    const auto *element = box.IsImplicitFlexBox() ? _tree.GeneratingElement(box) : nullptr;
    return element && Is<HTMLInputElement>(Downcast<HTMLElement>(*element));
  }

  bool BoxLayout::HasLineIfEmpty(const ElementBox &box) const noexcept
  {
    const auto *element = _tree.GeneratingElement(box);
    return element
           && (element->IsRootEditableElement() || (box.IsTableCell() && element->HasEditableStyle())
               || IsTextControlInnerText(box) || IsInputButton(box) || FileInputOf(element));
  }

  LayoutUnit BoxLayout::EmptyLineBaseline(const ElementBox &box, LayoutUnit contentTop) noexcept
  {
    const auto &metrics = box.Style().MetricsOfPrimaryFont();
    auto ascent = InlineFormattingUtils::SnapToInt(metrics.Ascent, box);
    auto descent = InlineFormattingUtils::SnapToInt(metrics.Descent, box);
    auto over = box.GetWritingMode().IsLineInverted() ? descent : ascent;
    auto baseline = over + (box.FirstLineStyle().ComputedLineHeight() - (ascent + descent)) / 2;
    return LayoutUnit(InlineFormattingUtils::SnapToInt(contentTop.ToFloat() + baseline, box,
                                                       InlineFormattingUtils::SnapDirection::Floor));
  }

  LayoutUnit BoxLayout::FirstLineHeight(const BoxFragment &fragment) noexcept
  {
    if (fragment.Lines.empty())
    {
      return fragment.BorderBoxRect.Height();
    }
    const auto &line = fragment.Lines.front();
    return std::max(line.LineBoxRect.Height(), line.ContentBottom - line.ContentTop);
  }

  void BoxLayout::PlaceTextFieldContent(const ElementBox &box, const HTMLInputElement &input,
                                        const LayoutRect &contentBox, LayoutUnit borderBoxHeight,
                                        Maybe<LayoutUnit> percentageBasis, PlacedFloats &placedFloats,
                                        BoxFragment &fragment, Maybe<LayoutUnit> &baseline,
                                        Maybe<LayoutUnit> &firstBaseline,
                                        Maybe<LayoutUnit> &lastBaseline) noexcept
  {
    const auto *innerText = BoxOfPart(box, input.InnerTextElement().get());
    const auto *container = BoxOfPart(box, input.ContainerElement());
    const auto *content = container ? container : innerText;
    auto contentFragment = content ? FragmentUnder(fragment, *content) : null;
    if (!contentFragment)
    {
      baseline = null;
      return;
    }
    auto &laidOutContent = *contentFragment->Fragment;
    auto location = laidOutContent.BorderBoxRect.Location();
    auto layOutContainer = [&]
    {
      auto laidOut = LayoutBlockBox(*container,
                                    {.ContainingBlockWidth = contentBox.Width(),
                                     .ContainingBlockHeight = percentageBasis,
                                     .Left = contentBox.X(),
                                     .Top = location.Y()},
                                    placedFloats);
      firstBaseline = laidOut.FirstBaseline ? Maybe<LayoutUnit>(location.Y() + *laidOut.FirstBaseline) : null;
      lastBaseline = laidOut.LastBaseline ? Maybe<LayoutUnit>(location.Y() + *laidOut.LastBaseline) : null;
      laidOutContent = krys::move(laidOut.Fragment);
    };
    auto contentHeight = laidOutContent.BorderBoxRect.Height();
    if (container)
    {
      auto text = innerText ? FragmentUnder(laidOutContent, *innerText) : null;
      if (text && text->Fragment->BorderBoxRect.Height() > borderBoxHeight)
      {
        _textControlPartHeights.insert_or_assign(innerText, contentBox.Height());
        if (const auto *innerBlock = BoxOfPart(box, input.InnerBlockElement()))
        {
          _textControlPartHeights.insert_or_assign(innerBlock, contentBox.Height());
        }
        layOutContainer();
        contentHeight = laidOutContent.BorderBoxRect.Height();
      }
      auto usedHeight =
        contentHeight > borderBoxHeight ? borderBoxHeight : std::max(contentHeight, contentBox.Height());
      if (usedHeight != contentHeight)
      {
        _textControlPartHeights.insert_or_assign(container, usedHeight);
        layOutContainer();
        contentHeight = usedHeight;
      }
      _textControlPartHeights.clear();
    }
    else
    {
      contentHeight = FirstLineHeight(laidOutContent);
    }
    if (contentHeight != contentBox.Height())
    {
      auto offset = contentBox.Height() / 2 - contentHeight / 2;
      laidOutContent.BorderBoxRect.Move(0_lu, offset);
      if (firstBaseline)
      {
        *firstBaseline += offset;
      }
      if (lastBaseline)
      {
        *lastBaseline += offset;
      }
    }

    // Its text's baseline, rounded down in each box it's in, as the render tree rounds it.
    baseline = null;
    if (!innerText)
    {
      return;
    }
    auto textBaseline = _innerTextBaselines.at(innerText).value_or(0_lu);
    if (auto text = FragmentUnder(fragment, *innerText))
    {
      textBaseline = std::min(textBaseline, text->Fragment->BorderBoxRect.Height());
    }
    for (const auto *current = innerText; current != &box; current = &current->Parent())
    {
      auto currentFragment = FragmentUnder(fragment, *current);
      textBaseline = LayoutUnit(InlineFormattingUtils::SnapToInt(
        (currentFragment->Fragment->BorderBoxRect.Y() + textBaseline).ToFloat(), box,
        InlineFormattingUtils::SnapDirection::Floor));
    }
    baseline = textBaseline;
  }

  void BoxLayout::PlacePlaceholder(const ElementBox &box, const HTMLTextFormControlElement &control,
                                   const LayoutRect &contentBox, LaidOutBlockBox &placeholder,
                                   BoxFragment &fragment) noexcept
  {
    auto &rect = placeholder.Fragment.BorderBoxRect;
    rect.SetLocation(contentBox.Location());
    const auto *innerText = BoxOfPart(box, control.InnerTextElement().get());
    auto text = innerText ? FragmentUnder(fragment, *innerText) : null;
    if (!text || !IsSingleLineTextControl(control))
    {
      return;
    }
    rect.SetLocation(text->Offset);
    rect.Move(0_lu, text->Fragment->BorderBoxRect.Height() / 2 - FirstLineHeight(placeholder.Fragment) / 2);
  }
}
