#include "Krystal.Web/HTML/Elements/HTMLAudioElement.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"

namespace krys::web
{
  HTMLAudioElement::HTMLAudioElement(Document &document) noexcept
      : HTMLMediaElement(document, html::HTMLElementInterface::Audio)
  {
  }
}
