#include "Krystal.Web/Html/Collections/HTMLFormControlsCollection.hpp"
#include "Krystal.Web/Html/Collections/RadioNodeList.hpp"
#include "Krystal.Web/Html/Elements/HTMLFormElement.hpp"
#include "Krystal.Web/Html/Forms/FormListedElement.hpp"
#include <algorithm>

namespace krys::web
{
  HTMLFormControlsCollection::HTMLFormControlsCollection(HTMLFormElement &ownerNode) noexcept
      : LiveHTMLCollection(
          ownerNode, [](const Element &) { return true; }, dom::LiveCollectionInvalidation::FormControls,
          // Its controls can be anywhere in the form's tree.
          dom::LiveCollectionTraversal::OwnerTree),
        _ownerNode(ShareRef(ownerNode))
  {
  }

#pragma region HTMLFormControlsCollection

  RefPtr<Element> HTMLFormControlsCollection::NamedItem(DOMStringView name) noexcept
  {
    auto namedItems = NamedItems(name);
    return namedItems.empty() ? nullptr : RefPtr<Element>(namedItems.front());
  }

  Maybe<Variant<RefPtr<RadioNodeList>, RefPtr<Element>>>
    HTMLFormControlsCollection::NamedItemOrItems(DOMStringView name) const noexcept
  {
    // 1. If name is the empty string, return null and stop the algorithm. (NamedItems.)
    auto namedItems = NamedItems(name);

    // 3. Otherwise, if there are no nodes in the collection that have either an id attribute or a name
    //    attribute equal to name, then return null and stop the algorithm.
    if (namedItems.empty())
    {
      return std::nullopt;
    }

    // 2. If, at the time the method is called, there is exactly one node in the collection that has either an
    //    id attribute or a name attribute equal to name, then return that node and stop the algorithm.
    if (namedItems.size() == 1)
    {
      return Variant<RefPtr<RadioNodeList>, RefPtr<Element>> {RefPtr<Element>(namedItems[0])};
    }

    // 4. Otherwise, create a new RadioNodeList object representing a live view of the
    //    HTMLFormControlsCollection object, further filtered so that the only nodes in the RadioNodeList
    //    object are those that have either an id attribute or a name attribute equal to name. The nodes in
    //    the RadioNodeList object must be sorted in tree order.
    // 5. Return that RadioNodeList object.
    // (The form keeps one per name, so the same one is returned while it lives.)
    return Variant<RefPtr<RadioNodeList>, RefPtr<Element>> {
      RefPtr<RadioNodeList>(_ownerNode->RadioNodeListForName(name))};
  }

#pragma endregion

  void HTMLFormControlsCollection::InvalidateCache() noexcept
  {
    _cachedElement = nullptr;
    _hasNamedItemMaps = false;
    _itemsById.clear();
    _itemsByName.clear();
    LiveHTMLCollection::InvalidateCache();
  }

  List<Ref<Element>> HTMLFormControlsCollection::NamedItems(DOMStringView name) const noexcept
  {
    List<Ref<Element>> result;
    if (name.empty())
    {
      return result;
    }

    // (A form's images are among its named items, but not those of its elements.)
    if (!_hasNamedItemMaps)
    {
      for (size_t i = 0, length = Length(); i < length; ++i)
      {
        auto element = Item(i);
        auto id = element->GetAttribute(u8"id");
        if (id && !id->empty())
        {
          _itemsById[*id].push_back(const_cast<Element *>(element.get()));
        }
        auto elementName = element->GetAttribute(u8"name");
        if (elementName && !elementName->empty() && id != elementName)
        {
          _itemsByName[*elementName].push_back(const_cast<Element *>(element.get()));
        }
      }
      _hasNamedItemMaps = true;
    }

    auto key = DOMString(name);
    for (auto *items : {&_itemsById, &_itemsByName})
    {
      if (auto it = items->find(key); it != items->end())
      {
        for (auto *element : it->second)
        {
          result.push_back(ShareRef(*element));
        }
      }
    }
    return result;
  }

  HTMLElement *HTMLFormControlsCollection::EnumeratableFrom(size_t offset) const noexcept
  {
    auto &elements = _ownerNode->ListedElements();
    for (size_t i = offset; i < elements.size(); ++i)
    {
      auto *element = elements[i].get();
      if (element && element->AsFormListedElement()->IsEnumeratable())
      {
        _cachedElement = element;
        _cachedElementOffset = i;
        return element;
      }
    }
    return nullptr;
  }

  Element *HTMLFormControlsCollection::CollectionBegin() const noexcept
  {
    return EnumeratableFrom(0);
  }

  Element *HTMLFormControlsCollection::CollectionNext(Element &element) const noexcept
  {
    if (_cachedElement == &element)
    {
      return EnumeratableFrom(_cachedElementOffset + 1);
    }

    auto &elements = _ownerNode->ListedElements();
    auto position = std::ranges::find_if(elements, [&](auto &listed) { return listed.get() == &element; });
    krys_debug_assert(position != elements.end());
    return EnumeratableFrom(static_cast<size_t>(position - elements.begin()) + 1);
  }
}
