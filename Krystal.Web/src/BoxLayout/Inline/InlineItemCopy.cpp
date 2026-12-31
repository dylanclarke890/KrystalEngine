#include "Krystal.Web/BoxLayout/Inline/InlineItemCopy.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineContentCache.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"

namespace krys::web::layout
{
  namespace
  {
    using BoxPairs = SmallHashMap<const Box *, const Box *>;

    /// @brief Pairs what's in @p oldParent with what's in @p parent.
    /// @return Whether they're the same text, line breaks and inline boxes.
    KRYS_NODISCARD bool PairSameContent(const ElementBox &oldParent, const ElementBox &parent,
                                        BoxPairs &pairs) noexcept
    {
      const auto *old = oldParent.FirstChild();
      const auto *child = parent.FirstChild();
      for (; old && child; old = old->NextSibling(), child = child->NextSibling())
      {
        if (!old->IsInFlow() || !child->IsInFlow() || old->Style() != child->Style()
            || &old->FirstLineStyle() != &old->Style() || &child->FirstLineStyle() != &child->Style())
        {
          return false;
        }
        pairs.insert_or_assign(old, child);
        const auto *oldText = DynamicDowncast<InlineTextBox>(*old);
        const auto *text = DynamicDowncast<InlineTextBox>(*child);
        if (oldText || text)
        {
          if (!oldText || !text || oldText->IsCombined() || text->IsCombined() || oldText->FirstLineText()
              || text->FirstLineText() || oldText->Content() != text->Content())
          {
            return false;
          }
          continue;
        }
        if (old->IsLineBreakBox() && child->IsLineBreakBox()
            && old->IsWordBreakOpportunity() == child->IsWordBreakOpportunity())
        {
          continue;
        }
        if (!old->IsInlineBox() || !child->IsInlineBox()
            || !PairSameContent(Downcast<ElementBox>(*old), Downcast<ElementBox>(*child), pairs))
        {
          return false;
        }
      }
      return !old && !child;
    }
  }

  void CopyInlineItems(const ElementBox &oldBox, const ElementBox &box, InlineContentCache &cache) noexcept
  {
    const auto *known = oldBox.ExistingInlineContent();
    const auto &oldStyle = oldBox.Style();
    const auto &style = box.Style();
    if (!known || known->GetInlineItems().IsEmpty() || !cache.GetInlineItems().IsEmpty()
        || known->FirstLineText() || !known->GetTextChunkStarts().empty()
        || !cache.GetTextChunkStarts().empty() || known->GetInlineItems().HasTextAutospace()
        || !style.TextAutospace().IsNoAutospace() || &oldBox.FirstLineStyle() != &oldStyle
        || &box.FirstLineStyle() != &style || !oldStyle.InheritedEqual(style)
        || oldStyle.UnicodeBidi() != style.UnicodeBidi())
    {
      return;
    }
    auto pairs = BoxPairs {};
    if (!PairSameContent(oldBox, box, pairs))
    {
      return;
    }
    cache.GetInlineItems().Copy(known->GetInlineItems(),
                                [&](const Box &old) -> const Box & { return *pairs.find(&old)->second; });
  }
}
