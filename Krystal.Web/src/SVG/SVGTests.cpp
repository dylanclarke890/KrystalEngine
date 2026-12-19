#include "Krystal.Web/SVG/SVGTests.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.I18n/Language.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/SVGPropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include "Krystal.Web/SVG/SVGStringList.hpp"

namespace krys::web::svg
{
  ConditionalProcessingAttributes::ConditionalProcessingAttributes(SVGElement &contextElement) noexcept
      : _requiredExtensions(SVGStringList::Create(&contextElement)),
        _systemLanguage(SVGStringList::Create(&contextElement, SVGStringList::Separator::Comma))
  {
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      SVGTests::PropertyRegistry::RegisterConditionalProcessingAttributeProperty<
        &ConditionalProcessingAttributes::_requiredExtensions>(SVGNames::RequiredExtensionsAttr());
      SVGTests::PropertyRegistry::RegisterConditionalProcessingAttributeProperty<
        &ConditionalProcessingAttributes::_systemLanguage>(SVGNames::SystemLanguageAttr());
    }
  }
}

namespace krys::web
{
  SVGTests::SVGTests(SVGElement *contextElement) noexcept : _contextElement(CreateWeakPtr(contextElement))
  {
  }

  bool SVGTests::HasExtension(DOMStringView extension) noexcept
  {
    return extension == infra::namespaces::HTML || extension == infra::namespaces::MathML;
  }

  bool SVGTests::MatchesUserLanguage(DOMStringView languageTag) noexcept
  {
    auto matches = [&](DOMStringView preference)
    {
      return !preference.empty() && preference.size() <= languageTag.size()
             && text::IsASCIICaselessEqual(preference, languageTag.substr(0, preference.size()))
             && (preference.size() == languageTag.size() || languageTag[preference.size()] == u8'-');
    };

    for (const auto &preferred : i18n::UserPreferredLanguages())
    {
      DOMStringView preference = preferred;
      // A preference's primary language counts too, as the spec suggests a user interface add it.
      if (matches(preference) || matches(preference.substr(0, preference.find(u8'-'))))
      {
        return true;
      }
    }
    return false;
  }

  bool SVGTests::IsValid() const noexcept
  {
    auto *attributes = ConditionalProcessingAttributesIfExists();
    if (!attributes)
    {
      return true;
    }

    // An attribute that's present holds at least one item (an empty string if it's empty, which no extension
    // or language matches); one that's absent holds none.
    for (const auto &extension : attributes->RequiredExtensions().Items())
    {
      if (!HasExtension(extension))
      {
        return false;
      }
    }

    const auto &languages = attributes->SystemLanguage().Items();
    if (!languages.empty())
    {
      bool matched = false;
      for (const auto &language : languages)
      {
        if (MatchesUserLanguage(language))
        {
          matched = true;
          break;
        }
      }
      if (!matched)
      {
        return false;
      }
    }
    return true;
  }

  void SVGTests::ParseAttribute(const QualifiedName &name, Maybe<DOMStringView> value) noexcept
  {
    auto reset = [&](SVGStringList &list)
    {
      if (value)
      {
        list.Reset(*value);
      }
      else
      {
        list.ClearItems();
      }
    };

    if (name == SVGNames::RequiredExtensionsAttr())
    {
      reset(RequiredExtensions());
    }
    else if (name == SVGNames::SystemLanguageAttr())
    {
      reset(SystemLanguage());
    }
  }

  void SVGTests::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (!PropertyRegistry::IsKnownAttribute(attributeName))
    {
      return;
    }

    auto &contextElement = ContextElement();
    if (contextElement.IsConnected())
    {
      contextElement.InvalidateStyleAndRenderersForSubtree();
    }
  }

  SVGElement &SVGTests::ContextElement() const noexcept
  {
    krys_assert(_contextElement);
    return *_contextElement;
  }

  svg::ConditionalProcessingAttributes &SVGTests::ConditionalProcessingAttributes() noexcept
  {
    return ContextElement().ConditionalProcessingAttributes();
  }

  svg::ConditionalProcessingAttributes *SVGTests::ConditionalProcessingAttributesIfExists() const noexcept
  {
    return ContextElement().ConditionalProcessingAttributesIfExists();
  }
}
