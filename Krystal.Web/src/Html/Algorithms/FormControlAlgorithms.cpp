#include "Krystal.Web/Html/Algorithms/FormControlAlgorithms.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/Dom/Internals/Iterators/SubtreeRanges.hpp"
#include "Krystal.Web/Dom/Nodes/Algorithms/NodeAlgorithms.hpp"
#include "Krystal.Web/Dom/Nodes/DocumentFragment.hpp"
#include "Krystal.Web/Dom/Trees/MutationAlgorithms.hpp"
#include "Krystal.Web/Html/Elements/HTMLEmbedElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLIFrameElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLObjectElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLScriptElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLSelectedContentElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Svg/Elements/SVGScriptElement.hpp"

namespace krys::web::html
{
#pragma region HTMLSelectedContentElement

  void FormControlAlgorithms::UpdateDescendantSelectedContents(HTMLSelectElement &select) noexcept
  {
    // 1. Set select's pending selectedcontent update to false.
    select.SetPendingSelectedContentUpdate(false);

    // Each of the algorithms that update these also clones the selected option into the select button.
    select.CloneSelectedOptionIntoSelectButton();

    // 2. If select has the multiple attribute, then return.
    if (select.HasAttribute(u8"multiple"))
    {
      return;
    }

    // 3. Let descendantSelectedcontents be a list of select's descendants, in tree order, that are
    //    selectedcontent elements whose disabled is false.
    List<Ref<HTMLSelectedContentElement>> descendantSelectedcontents;
    for (auto &descendant : dom::DescendantRange(select))
    {
      if (auto *selectedcontent = DynamicDowncast<HTMLSelectedContentElement>(descendant);
          selectedcontent && !selectedcontent->Disabled())
      {
        descendantSelectedcontents.push_back(ShareRef(*selectedcontent));
      }
    }

    // 4. For each selectedcontent of descendantSelectedcontents: update a selectedcontent given select and
    //    selectedcontent.
    for (auto &selectedcontent : descendantSelectedcontents)
    {
      UpdateSelectedContent(select, *selectedcontent);
    }
  }

  void FormControlAlgorithms::UpdateSelectedContent(HTMLSelectElement &select,
                                                    HTMLSelectedContentElement &selectedcontent) noexcept
  {
    // 1. If selectedcontent's disabled is true, then return.
    if (selectedcontent.Disabled())
    {
      return;
    }

    // 2. Let option be the first option in select's list of options whose selectedness is true, if any such
    //    option exists; otherwise null.
    int32 selectedIndex = select.SelectedIndex();
    RefPtr<HTMLOptionElement> option =
      ShareRefPtr(selectedIndex >= 0 ? select.Item(static_cast<uint32>(selectedIndex)) : nullptr);

    // 3. If option is null, then clear a selectedcontent given selectedcontent.
    if (!option)
    {
      ClearSelectedContent(selectedcontent);
      return;
    }

    // 4. Otherwise, clone an option into a selectedcontent given option and selectedcontent.
    CloneOptionIntoSelectedContent(*option, selectedcontent);
  }

  void FormControlAlgorithms::CloneOptionIntoSelectedContent(
    HTMLOptionElement &option, HTMLSelectedContentElement &selectedcontent) noexcept
  {
    // 1. Let documentFragment be the result of creating a document fragment given option's node document.
    auto documentFragment = CreateRef<DocumentFragment>(option.NodeDocument());

    // 2. For each child of option's children:
    for (auto &child : dom::ChildNodeRange(option))
    {
      // 2a. Let childClone be the result of running clone given child with subtree set to true.
      auto childClone = dom::NodeAlgorithms::CloneNode(child, nullptr, true);

      // 2b. Append childClone to documentFragment.
      (void)documentFragment->AppendChild(*childClone.Value());
    }

    // 3. Let removedElements be all elements that are shadow-including descendants of documentFragment and
    //    are script, SVG script, frame, iframe, embed, or object elements, in shadow-including tree order.
    List<Ref<Element>> removedElements;
    for (auto &descendant : dom::ShadowIncludingDescendantRange(*documentFragment))
    {
      auto *htmlElement = DynamicDowncast<HTMLElement>(descendant);
      if (Is<SVGScriptElement>(descendant)
          || (htmlElement
              && (Is<HTMLScriptElement>(*htmlElement) || htmlElement->LocalName() == u8"frame"
                  || Is<HTMLIFrameElement>(*htmlElement) || Is<HTMLEmbedElement>(*htmlElement)
                  || Is<HTMLObjectElement>(*htmlElement))))
      {
        removedElements.push_back(ShareRef(Downcast<Element>(descendant)));
      }
    }

    // 4. For each element element of removedElements: remove element.
    for (auto &element : removedElements)
    {
      (void)dom::MutationAlgorithms::Remove(*element);
    }

    // 5. Replace all with documentFragment within selectedcontent.
    (void)dom::MutationAlgorithms::ReplaceAll(documentFragment.get(), selectedcontent);
  }

  void FormControlAlgorithms::ClearSelectedContent(HTMLSelectedContentElement &selectedcontent) noexcept
  {
    // 1. Replace all with null within selectedcontent.
    (void)dom::MutationAlgorithms::ReplaceAll(nullptr, selectedcontent);
  }

  void FormControlAlgorithms::QueueUpdateDescendantSelectedContents(HTMLSelectElement &select) noexcept
  {
    // 1. If select's pending selectedcontent update is true or select has no descendant selectedcontent
    //    elements, then return.
    auto descendants = dom::DescendantRange(select);
    if (select.PendingSelectedContentUpdate()
        || dom::FirstOfType<HTMLSelectedContentElement>(descendants) == descendants.end())
    {
      return;
    }

    // 2. Set select's pending selectedcontent update to true.
    select.SetPendingSelectedContentUpdate(true);

    // 3. Queue a microtask to run these steps:
    EventLoop::Current().QueueMicrotask(
      [select = ShareRef(select)]
      {
        // 3a. If select's pending selectedcontent update is false, then return.
        if (!select->PendingSelectedContentUpdate())
        {
          return;
        }

        // 3b. Update a select's descendant selectedcontent elements given select.
        UpdateDescendantSelectedContents(*select);
      });
  }

#pragma endregion
}
