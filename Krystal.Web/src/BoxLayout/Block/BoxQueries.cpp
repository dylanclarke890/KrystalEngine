#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/BoxLayout/Columns/ColumnFlow.hpp"
#include "Krystal.Web/BoxLayout/FormControls/SliderLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFieldSetElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormControlElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOutputElement.hpp"

namespace krys::web::layout
{
  bool HasEdgesFromLineRight(const Box &box) noexcept
  {
    if (box.IsInlineBox())
    {
      return !box.Style().GetWritingMode().IsBidiLTR();
    }
    return box.IsAtomicInlineBox() && !box.IsListMarkerBox()
           && !box.Parent().Style().GetWritingMode().IsBidiLTR();
  }

  LayoutUnit SynthesizedItemBaseline(const ElementBox &container, LayoutUnit size) noexcept
  {
    auto writingMode = container.Style().GetWritingMode();
    if (writingMode.PrefersCentralBaseline())
    {
      return size / 2;
    }
    return writingMode.IsLineInverted() ? 0_lu : size;
  }

  bool HasMarginsFromBottom(const Box &box) noexcept
  {
    return box.IsAtomicInlineBox() && !box.IsListMarkerBox()
           && box.Parent().Style().GetWritingMode().IsLineInverted();
  }

  void SetInlineContentEdgeOrder(BoxGeometry &geometry, const Box &box) noexcept
  {
    if (HasEdgesFromLineRight(box))
    {
      geometry.SetHorizontalMargin({geometry.MarginEnd(), geometry.MarginStart()});
      geometry.SetHorizontalBorder({geometry.BorderEnd(), geometry.BorderStart()});
      geometry.SetHorizontalPadding({geometry.PaddingEnd(), geometry.PaddingStart()});
    }
    if (HasMarginsFromBottom(box))
    {
      geometry.SetVerticalMargin({geometry.MarginAfter(), geometry.MarginBefore()});
    }
  }

  bool HasInlineContent(const ElementBox &box) noexcept
  {
    for (auto *child = box.FirstChild(); child; child = child->NextSibling())
    {
      if (!child->IsBlockLevelBox())
      {
        return true;
      }
    }
    return false;
  }

  bool HoldsLines(const ElementBox &box) noexcept
  {
    for (auto *child = box.FirstChild(); child; child = child->NextSibling())
    {
      if (child->IsBlockLevelBox() && child->IsInFlow())
      {
        return false;
      }
    }
    return true;
  }

  bool IsBlockFormattingContextRoot(const ElementBox &box) noexcept
  {
    // A flex container is one too from outside: it contains what's in it, its margins don't collapse with
    // its items', and it avoids floats.
    return box.EstablishesBlockFormattingContext() || box.IsFlexBox() || box.IsGridFormattingContext();
  }

  bool AvoidsFloats(const ElementBox &box) noexcept
  {
    return IsBlockFormattingContextRoot(box) || box.IsReplacedBox()
           || box.Style().Display() == css::computed::Display::Table;
  }

  const ElementBox &BlockFormattingContextRootOf(const ElementBox &box) noexcept
  {
    // A flex container holds no floats: its items are roots of their own.
    const auto *root = &box;
    while (!root->EstablishesBlockFormattingContext())
    {
      root = &root->Parent();
    }
    return *root;
  }

  const ElementBox &NamedParentOf(const Box &box) noexcept
  {
    const auto *parent = &box.Parent();
    while (parent->IsAnonymous() && !Is<InitialContainingBlock>(*parent))
    {
      parent = &parent->Parent();
    }
    return *parent;
  }

  const Box &BoxInTree(const Box &box) noexcept
  {
    const auto *text = DynamicDowncast<InlineTextBox>(box);
    return text ? text->TextInTree() : box;
  }

  bool IsBlockLayoutTable(const Box &box) noexcept
  {
    return box.Style().Display() == css::computed::Display::Table;
  }

  bool IsMonolithic(const ElementBox &box, const Element *element) noexcept
  {
    if (box.IsReplacedBox() || box.IsAtomicInlineBox() || box.IsMathBox())
    {
      return true;
    }
    const auto &style = box.Style();
    if (element)
    {
      const auto *htmlElement = DynamicDowncast<HTMLElement>(*element);
      if (css::used::ShouldApplySizeContainment(style, *element)
          || (htmlElement && Is<HTMLFormControlElement>(*htmlElement)
              && !Is<HTMLFieldSetElement>(*htmlElement) && !Is<HTMLOutputElement>(*htmlElement))
          || ThemedProgressBarOf(element, style))
      {
        return true;
      }
    }
    if (style.GetWritingMode().ComputedWritingMode()
        != box.Parent().Style().GetWritingMode().ComputedWritingMode())
    {
      return true;
    }
    // Rows and row groups have no overflow of their own.
    if (box.IsInternalTableBox() && !box.IsTableCell())
    {
      return false;
    }
    switch (BlockLayoutBlockOverflow(style))
    {
      case css::computed::Overflow::Auto:
      case css::computed::Overflow::Scroll: return true;
      case css::computed::Overflow::Hidden:
        return !style.LogicalHeight().IsAuto() && style.LogicalMaxHeight().IsNone();
      default: return false;
    }
  }
}
