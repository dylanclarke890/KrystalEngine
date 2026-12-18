#include "Krystal.Web/CSS/UI/Used/Inertness.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDialogElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"

namespace krys::web::css::used
{
  namespace
  {
    /// @brief Whether @p element is the button that a select element shows its value with.
    /// @see https://html.spec.whatwg.org/multipage/form-elements.html#the-button-element
    KRYS_NODISCARD bool IsSelectButton(const Element &element) noexcept
    {
      const auto *parent = element.ParentNode();
      return Is<HTMLButtonElement>(element) && Is<HTMLSelectElement>(parent)
             && dom::TreeTraversal::FirstElementChild(*parent) == &element;
    }
  }

  // `Element::AddToTopLayer` and `Element::RemoveFromTopLayer` restyle for the changes a modal dialog makes.
  // FIXME: Fullscreen elements, once there are any.
  bool IsInert(const ComputedStyle &style, const Element *element) noexcept
  {
    if (!element)
    {
      return style.EffectiveInert();
    }

    if ((Is<HTMLElement>(*element) && element->HasAttribute(u8"inert")) || IsSelectButton(*element))
    {
      return true;
    }

    // A modal dialog makes the rest of the document inert.
    const auto &document = element->NodeDocument();
    if (auto dialog = document.ActiveModalDialog())
    {
      if (element == dialog)
      {
        return false;
      }
      if (element == document.DocumentElement().get())
      {
        return true;
      }
    }
    return style.EffectiveInert();
  }
}
