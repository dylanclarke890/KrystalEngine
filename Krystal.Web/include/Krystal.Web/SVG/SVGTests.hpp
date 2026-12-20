#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include "Krystal.Web/DOM/Types/QualifiedName.hpp"
#include "Krystal.Web/SVG/SVGStringList.hpp"

namespace krys::web
{
  class SVGElement;

  namespace svg
  {
    template <typename TOwner, typename... TBaseTypes>
    class PropertyOwnerRegistry;
  }
}

namespace krys::web::svg
{
  /// @brief An element's conditional processing attributes, kept in its rare data once one is set or read.
  /// @see https://svgwg.org/svg2-draft/struct.html#ConditionalProcessing
  class ConditionalProcessingAttributes
  {
    KRYS_NON_COPYABLE(ConditionalProcessingAttributes);

  private:
    Ref<SVGStringList> _requiredExtensions;
    Ref<SVGStringList> _systemLanguage;

  public:
    explicit ConditionalProcessingAttributes(SVGElement &contextElement) noexcept;

    KRYS_NODISCARD SVGStringList &RequiredExtensions() noexcept
    {
      return *_requiredExtensions;
    }

    KRYS_NODISCARD SVGStringList &SystemLanguage() noexcept
    {
      return *_systemLanguage;
    }
  };
}

namespace krys::web
{
  /// @brief The `SVGTests` mixin: the conditional processing attributes `requiredExtensions` and
  /// `systemLanguage`, and whether they let the element be processed.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGTests
  class SVGTests
  {
    KRYS_NON_COPYABLE(SVGTests);

  private:
    WeakPtr<SVGElement> _contextElement;

  public:
    /// @brief Whether @p extension, a URL, names a language extension Krystal.Web supports: HTML and MathML
    /// content, as in Chrome and Firefox.
    /// @see https://svgwg.org/svg2-draft/struct.html#ConditionalProcessingRequiredExtensionsAttribute
    KRYS_NODISCARD static bool HasExtension(DOMStringView extension) noexcept;

    /// @brief Whether one of the user's preferred languages, or its primary language, matches @p languageTag:
    /// is it, or is a prefix of it followed by `-`, ignoring ASCII case.
    /// @see https://svgwg.org/svg2-draft/struct.html#ConditionalProcessingSystemLanguageAttribute
    KRYS_NODISCARD static bool MatchesUserLanguage(DOMStringView languageTag) noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGTests>;

    KRYS_NODISCARD svg::ConditionalProcessingAttributes &ConditionalProcessingAttributes() noexcept;

    KRYS_NODISCARD svg::ConditionalProcessingAttributes *
      ConditionalProcessingAttributesIfExists() const noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGTests__requiredExtensions
    KRYS_NODISCARD SVGStringList &RequiredExtensions() noexcept
    {
      return ConditionalProcessingAttributes().RequiredExtensions();
    }

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGTests__systemLanguage
    KRYS_NODISCARD SVGStringList &SystemLanguage() noexcept
    {
      return ConditionalProcessingAttributes().SystemLanguage();
    }

  protected:
    explicit SVGTests(SVGElement *contextElement) noexcept;

    /// @brief Whether the conditional processing attributes all evaluate to true; an absent one does.
    /// @see https://svgwg.org/svg2-draft/struct.html#ConditionalProcessingOverview
    KRYS_NODISCARD bool IsValid() const noexcept;

    void ParseAttribute(const QualifiedName &name, Maybe<DOMStringView> value) noexcept;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept;

  private:
    KRYS_NODISCARD SVGElement &ContextElement() const noexcept;
  };
}
