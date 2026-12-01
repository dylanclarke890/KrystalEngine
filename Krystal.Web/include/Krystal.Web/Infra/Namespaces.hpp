#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"

namespace krys::web::infra
{
  /// @see https://infra.spec.whatwg.org/#namespaces
  namespace namespaces
  {
    /// @see https://infra.spec.whatwg.org/#xml-namespace
    constexpr const char8 *XML = u8"http://www.w3.org/XML/1998/namespace";
    /// @see https://infra.spec.whatwg.org/#xmlns-namespace
    constexpr const char8 *XMLNS = u8"http://www.w3.org/2000/xmlns/";
    /// @see https://infra.spec.whatwg.org/#html-namespace
    constexpr const char8 *HTML = u8"http://www.w3.org/1999/xhtml";
    /// @see https://infra.spec.whatwg.org/#svg-namespace
    constexpr const char8 *SVG = u8"http://www.w3.org/2000/svg";
    /// @see https://infra.spec.whatwg.org/#mathml-namespace
    constexpr const char8 *MathML = u8"http://www.w3.org/1998/Math/MathML";
    /// @see https://infra.spec.whatwg.org/#xlink-namespace
    constexpr const char8 *XLink = u8"http://www.w3.org/1999/xlink";
  }

  namespace namespace_prefixes
  {
    constexpr const char8 *XML = u8"xml";
    constexpr const char8 *XMLNS = u8"xmlns";
    constexpr const char8 *HTML = u8"html";
    constexpr const char8 *SVG = u8"svg";
    constexpr const char8 *MathML = u8"mathml";
    constexpr const char8 *XLink = u8"xlink";
  }
}

namespace krys::web
{
  /// @brief The namespaces the engine knows elements and attributes in.
  enum class Namespace : uint8
  {
    Unknown,
    None,
    HTML,
    SVG,
    MathML,
    XLink,
    XML,
    XMLNS,
  };

  consteval Namespace MaxEnumValue(Namespace) noexcept
  {
    return Namespace::XMLNS;
  }

  KRYS_NODISCARD constexpr Namespace ParseNamespace(DOMStringView name) noexcept
  {
    if (name == DOMStringAtom::Empty())
    {
      return Namespace::None;
    }

    if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(name, infra::namespaces::HTML))
    {
      return Namespace::HTML;
    }

    if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(name, infra::namespaces::SVG))
    {
      return Namespace::SVG;
    }

    if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(name, infra::namespaces::MathML))
    {
      return Namespace::MathML;
    }

    if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(name, infra::namespaces::XML))
    {
      return Namespace::XML;
    }

    if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(name, infra::namespaces::XMLNS))
    {
      return Namespace::XMLNS;
    }

    if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(name, infra::namespaces::XLink))
    {
      return Namespace::XLink;
    }

    return Namespace::Unknown;
  }
}
