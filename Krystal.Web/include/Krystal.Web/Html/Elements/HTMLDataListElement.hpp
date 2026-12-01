#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"

namespace krys::web
{
  class HTMLCollection;
  class HTMLOptionElement;

  /// @see https://html.spec.whatwg.org/multipage/form-elements.html#the-datalist-element
  class HTMLDataListElement : public HTMLElement
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(HTMLDataListElement);

  private:
    // A [SameObject] collection, held weakly as it holds the datalist.
    WeakPtr<HTMLCollection> _options;

  public:
    HTMLDataListElement(Document &document) noexcept;

#pragma region HTMLDataListElement - https://html.spec.whatwg.org/multipage/form-elements.html#htmldatalistelement

    /// @brief The option elements that are descendants of the datalist.
    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-datalist-options
    KRYS_NODISCARD Ref<HTMLCollection> Options() noexcept;

#pragma endregion

    /// @brief The options that are suggestions: those that aren't disabled and have a value, in tree order.
    /// @see https://html.spec.whatwg.org/multipage/input.html#concept-input-list
    KRYS_NODISCARD List<Ref<HTMLOptionElement>> Suggestions() const noexcept;

    /// @brief Tells the inputs whose `list` names the datalist that its options changed.
    void OptionElementChildrenChanged() noexcept;

  private:
    void OnChildrenChanged() noexcept override;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::HTMLDataListElement)

  KRYS_NODISCARD static bool IsType(const krys::web::Node &target) noexcept
  {
    return target.IsHTMLElement() && Downcast<krys::web::HTMLElement>(target).IsHTMLDataListElement();
  }

  KRYS_NODISCARD static bool IsType(const krys::web::HTMLElement &target) noexcept
  {
    return target.IsHTMLDataListElement();
  }

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
