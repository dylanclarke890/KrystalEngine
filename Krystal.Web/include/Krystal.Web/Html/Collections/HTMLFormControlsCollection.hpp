#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Dom/Collections/LiveHTMLCollection.hpp"

namespace krys::web
{
  class HTMLElement;
  class HTMLFormElement;
  class RadioNodeList;

  /// @brief A form's `elements`: its listed elements, wherever they are in the tree.
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#the-htmlformcontrolscollection-interface
  class HTMLFormControlsCollection final : public LiveHTMLCollection
  {
  private:
    Ref<HTMLFormElement> _ownerNode;
    /// @brief The last item found, to go on from without searching the form's listed elements for it.
    mutable HTMLElement *_cachedElement {nullptr};
    mutable size_t _cachedElementOffset {0};
    /// @brief The items with each ID and name, once a name has been looked up.
    mutable HashMap<DOMString, List<Element *>> _itemsById;
    mutable HashMap<DOMString, List<Element *>> _itemsByName;
    mutable bool _hasNamedItemMaps {false};

  public:
    explicit HTMLFormControlsCollection(HTMLFormElement &ownerNode) noexcept;

#pragma region HTMLFormControlsCollection - https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#htmlformcontrolscollection

    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#dom-htmlformcontrolscollection-nameditem
    using LiveHTMLCollection::NamedItem;

    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#dom-htmlformcontrolscollection-nameditem
    KRYS_NODISCARD RefPtr<Element> NamedItem(DOMStringView name) noexcept override;

    /// @brief The element whose ID or name is @p name, or a RadioNodeList of them if there are several.
    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#dom-htmlformcontrolscollection-nameditem
    KRYS_NODISCARD Maybe<Variant<RefPtr<RadioNodeList>, RefPtr<Element>>>
      NamedItemOrItems(DOMStringView name) const noexcept;

#pragma endregion

    void InvalidateCache() noexcept override;

    /// @brief The elements whose ID or name is @p name: those by ID first, then those by name.
    KRYS_NODISCARD List<Ref<Element>> NamedItems(DOMStringView name) const noexcept;

    KRYS_NODISCARD HTMLFormElement &OwnerNode() const noexcept
    {
      return *_ownerNode;
    }

  protected:
    KRYS_NODISCARD Element *CollectionBegin() const noexcept override;

    KRYS_NODISCARD Element *CollectionNext(Element &element) const noexcept override;

  private:
    /// @brief The first enumeratable listed element from @p offset on, if any.
    KRYS_NODISCARD HTMLElement *EnumeratableFrom(size_t offset) const noexcept;
  };
}
