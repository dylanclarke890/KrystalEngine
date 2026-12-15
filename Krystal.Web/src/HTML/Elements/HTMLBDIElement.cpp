#include "Krystal.Web/HTML/Elements/HTMLBDIElement.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"

namespace krys::web
{
  HTMLBDIElement::HTMLBDIElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::BDI)
  {
    SetSelfOrPrecedingNodesAffectDirAuto(true);
    document.SetIsDirAttributeDirty();
  }
}
