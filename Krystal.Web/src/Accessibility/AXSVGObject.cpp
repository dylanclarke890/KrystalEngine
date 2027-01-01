/*
 * Copyright (C) 2016 Igalia, S.L.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Accessibility/AXSVGObject.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGForeignObjectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGImageElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTextContentElement.hpp"
#include "Krystal.Web/SVG/UrlReferences.hpp"

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD bool IsSVGElementNamed(const Node *node, DOMStringView localName) noexcept
    {
      auto *element = DynamicDowncast<Element>(node);
      return element && Is<SVGElement>(*element) && element->LocalName() == localName;
    }

    /// @brief Whether @p element is a `TElement`, a kind of SVG element.
    template <typename TElement>
    KRYS_NODISCARD bool IsSVGElementOf(const Element *element) noexcept
    {
      auto *svgElement = DynamicDowncast<SVGElement>(element);
      return svgElement && Is<TElement>(*svgElement);
    }
  }

  bool AXSVGObject::IsDrawn() const noexcept
  {
    if (!IsRendered())
    {
      return false;
    }
    auto *node = GetNode();
    for (auto *element = Is<web::Text>(node) ? node->ParentElementInComposedTree() : GetElement();
         element && Is<SVGElement>(*element); element = element->ParentElementInComposedTree())
    {
      const auto *style = element->ExistingComputedStyle();
      if (!style || style->Display() == css::computed::Display::None)
      {
        return false;
      }
      // What's in these is only drawn where something else asks for it.
      for (auto name : {u8"defs", u8"symbol", u8"clipPath", u8"mask", u8"marker", u8"pattern",
                        u8"linearGradient", u8"radialGradient", u8"filter"})
      {
        if (element->LocalName() == DOMStringView(name))
        {
          return false;
        }
      }
    }
    return true;
  }

  AXSVGObject::AXSVGObject(AXId id, Node &node, AXObjectCache &cache, bool isSVGRoot) noexcept
      : AXNodeObject(id, &node, cache), _isSVGRoot(isSVGRoot)
  {
  }

  AXSVGObject::~AXSVGObject() noexcept = default;

  Ref<AXSVGObject> AXSVGObject::Create(AXId id, Node &node, AXObjectCache &cache) noexcept
  {
    auto *element = DynamicDowncast<SVGElement>(node);
    auto *svg = element ? DynamicDowncast<SVGSvgElement>(*element) : nullptr;
    return AdoptRef(*new AXSVGObject(id, node, cache, svg && svg->IsOutermostSVGSVGElement()));
  }

  AXObject *AXSVGObject::ImageShowing(const AXObject &object) noexcept
  {
    auto *document = object.GetDocument();
    auto documentElement = document ? document->DocumentElement() : nullptr;
    auto *root = DynamicDowncast<SVGElement>(documentElement.get());
    if (!root || !Is<SVGSvgElement>(*root))
    {
      return nullptr;
    }
    for (const auto *ancestor = &object; ancestor; ancestor = ancestor->ParentObject())
    {
      auto *svgObject = DynamicDowncast<AXSVGObject>(*ancestor);
      if (auto *image = svgObject ? svgObject->RemoteParent() : nullptr)
      {
        return image;
      }
    }
    return nullptr;
  }

  RectF AXSVGObject::RenderedBounds() const noexcept
  {
    auto *element = DynamicDowncast<SVGElement>(GetNode());
    // Without the box layout, an SVG element's box still has to be made its bounding box, as for
    // getBoundingClientRect (an SVG text renderer's quads leave out where its text is).
    if (element && element->Renderer() && !painting::PlacementOf(*element)
        && element->HasAssociatedSVGLayoutBox())
    {
      if (auto box = element->GetBoundingBox())
      {
        return element->Renderer()->LocalToAbsoluteQuad(*box).BoundingBox();
      }
    }
    return AXNodeObject::RenderedBounds();
  }

  namespace
  {
    /// @brief @p element's `title` or `desc` child (@p localName) whose language best matches the
    /// element's; if none matches, the first with no language.
    /// @see https://w3c.github.io/svg-aam/#mapping_additional_nd
    KRYS_NODISCARD const Element *SVGChildWithMatchingLanguage(const Element &element,
                                                               DOMStringView localName) noexcept
    {
      auto language = css::EffectiveLang(element);
      if (language.empty())
      {
        language = DOMString(i18n::DefaultLanguage());
      }
      auto primary = [](DOMStringView tag)
      {
        return tag.substr(0, tag.find(u8'-'));
      };
      const Element *fallback = nullptr;
      const Element *primaryMatch = nullptr;
      for (auto *child = element.FirstElementChild().get(); child; child = child->NextElementSibling().get())
      {
        if (!Is<SVGElement>(*child) || child->LocalName() != localName)
        {
          continue;
        }
        auto lang = child->GetAttribute(u8"lang").value_or(DOMString {});
        if (lang.empty())
        {
          // The first equally good match is used.
          fallback = fallback ? fallback : child;
        }
        else if (EqualsIgnoringCase(lang, language))
        {
          return child;
        }
        else if (!primaryMatch && EqualsIgnoringCase(primary(lang), primary(language)))
        {
          primaryMatch = child;
        }
      }
      return primaryMatch ? primaryMatch : fallback;
    }

    /// @brief The element a `use` element refers to.
    KRYS_NODISCARD const Element *SVGUseTarget(const Element &element) noexcept
    {
      auto *use = DynamicDowncast<SVGElement>(element);
      if (!use || use->LocalName() != u8"use")
      {
        return nullptr;
      }
      auto href = element.GetAttributeNS(infra::namespaces::XLink, u8"href");
      if (!href || href->empty())
      {
        href = element.GetAttribute(u8"href");
      }
      if (!href)
      {
        return nullptr;
      }
      return svg::TargetElement(*href, element.TreeScopeForSVGReferences()).Element.get();
    }
  }

  DOMString AXSVGObject::TextAlternativeOf(const Element &element) noexcept
  {
    if (auto *title = SVGChildWithMatchingLanguage(element, u8"title"))
    {
      return title->TextContent().value_or(DOMString {});
    }
    if (element.LocalName() == u8"a")
    {
      if (auto title = element.GetAttributeNS(infra::namespaces::XLink, u8"title"); title && !title->empty())
      {
        return *title;
      }
    }
    if (auto *target = SVGUseTarget(element))
    {
      return TextAlternativeOf(*target);
    }
    return {};
  }

  DOMString AXSVGObject::DescriptionOf(const Element &element) noexcept
  {
    if (auto *desc = SVGChildWithMatchingLanguage(element, u8"desc"))
    {
      return desc->TextContent().value_or(DOMString {});
    }
    if (auto *target = SVGUseTarget(element))
    {
      return DescriptionOf(*target);
    }
    // The title is the name unless aria-labelledby or aria-label gave one.
    if (auto *title = SVGChildWithMatchingLanguage(element, u8"title");
        title && (element.HasAttribute(u8"aria-labelledby") || element.HasAttribute(u8"aria-label")))
    {
      return title->TextContent().value_or(DOMString {});
    }
    return {};
  }

  AXObject *AXSVGObject::ParentObject() const noexcept
  {
    // An SVG image's root is a child of the image showing it, in another document.
    if (auto *parent = _remoteParent.get())
    {
      return parent;
    }
    return AXNodeObject::ParentObject();
  }

  bool AXSVGObject::IsRootWithAccessibleContent() const noexcept
  {
    auto *root = _isSVGRoot ? GetElement() : nullptr;
    if (!root)
    {
      return false;
    }
    auto hasValue = [](const Element &element, DOMStringAtom name)
    {
      auto value = element.GetAttribute(krys::move(name));
      return value && !value->empty();
    };
    auto isAccessible = [&](const Node &node)
    {
      auto *element = DynamicDowncast<Element>(node);
      if (!element || !Is<SVGElement>(*element))
      {
        return false;
      }
      return IsSVGElementNamed(element, u8"title") || IsSVGElementNamed(element, u8"desc")
             || Is<SVGTextContentElement>(Downcast<SVGElement>(*element)) || hasValue(*element, u8"role")
             || hasValue(*element, u8"aria-label");
    };
    for (const Node *node = root; node; node = dom::TreeQueries::Next(*node, root))
    {
      if (isAccessible(*node))
      {
        return true;
      }
    }
    return false;
  }

  bool AXSVGObject::HasTitleOrDescriptionChild() const noexcept
  {
    auto *element = GetElement();
    if (!element)
    {
      return false;
    }
    for (auto *child = element->FirstElementChild().get(); child; child = child->NextElementSibling().get())
    {
      if (IsSVGElementNamed(child, u8"title") || IsSVGElementNamed(child, u8"desc"))
      {
        return true;
      }
    }
    return false;
  }

  bool AXSVGObject::ComputeIsIgnored() const noexcept
  {
    // SVG-AAM leaves out an element if (https://w3c.github.io/svg-aam/#exclude_elements):
    // * Core-AAM would leave it out;
    // * it's neither perceivable nor interactive;
    // * its first mappable role is presentational, unless it has a global ARIA attribute (Core-AAM's rule)
    //   or a title or desc child;
    // * an ancestor has presentational children (Core-AAM's rule).
    if (DefaultObjectInclusion() == AXObjectInclusion::IgnoreObject)
    {
      return true;
    }
    auto *element = GetElement();
    if (!IsDrawn())
    {
      return true;
    }

    // "Elements with at least one title or desc child element MUST be included".
    if (HasTitleOrDescriptionChild())
    {
      return false;
    }
    if (_ariaRole == AXRole::Presentational)
    {
      return true;
    }
    if (_ariaRole != AXRole::Unknown)
    {
      return false;
    }

    // Text elements are included if they have content.
    if (IsSVGElementNamed(element, u8"text") || IsSVGElementNamed(element, u8"textPath"))
    {
      for (auto *child = element->FirstChild(); child; child = child->NextSibling())
      {
        if (auto *text = DynamicDowncast<web::Text>(*child);
            text && !infra::StringAlgorithms::StripLeadingAndTrailingWhitespace(text->Data()).empty())
        {
          return false;
        }
      }
    }

    // Shapes are left out unless there's a reason to include them: they're focusable or have event
    // listeners, or they're in a named group.
    if (IsSVGElementOf<SVGGeometryElement>(element))
    {
      if (CanSetFocusAttribute() || (element && !element->EventListeners().empty()))
      {
        return false;
      }
      for (const AXObject *object = this; object; object = object->ParentObject())
      {
        auto *nodeObject = DynamicDowncast<AXNodeObject>(*object);
        if (nodeObject && nodeObject->HasAttributesRequiredForInclusion())
        {
          return false;
        }
        if (object->IsAccessibilitySVGRoot())
        {
          return true;
        }
      }
      return true;
    }
    return AXNodeObject::ComputeIsIgnored();
  }

  AXRole AXSVGObject::DetermineAriaRoleAttribute() const noexcept
  {
    auto role = AXNodeObject::DetermineAriaRoleAttribute();
    if (role != AXRole::Presentational)
    {
      return role;
    }
    // A title or desc child trumps a presentational role
    // (https://lists.w3.org/Archives/Public/public-svg-a11y/2016Apr/0016.html).
    return HasTitleOrDescriptionChild() ? AXRole::Unknown : role;
  }

  AXRole AXSVGObject::DetermineAccessibilityRole() noexcept
  {
    if (_ariaRole != AXRole::Unknown)
    {
      return _ariaRole;
    }
    if (!IsRendered())
    {
      return AXRole::Unknown;
    }
    if (_isSVGRoot)
    {
      return AXRole::Generic;
    }

    auto *element = GetElement();
    if (IsSVGElementOf<SVGGeometryElement>(element) || IsSVGElementOf<SVGImageElement>(element)
        || IsSVGElementNamed(element, u8"use"))
    {
      return AXRole::Image;
    }
    if (IsSVGElementOf<SVGForeignObjectElement>(element))
    {
      return AXRole::Generic;
    }
    if (IsSVGElementNamed(element, u8"g"))
    {
      // A g is generic (like a div) unless it has a name or is focusable
      // (https://w3c.github.io/svg-aam/#include_elements).
      return HasAccNameAttribute() || HasTitleOrDescriptionChild() || CanSetFocusAttribute()
               ? AXRole::Group
               : AXRole::Generic;
    }
    if (Is<web::Text>(GetNode()))
    {
      return AXRole::StaticText;
    }
    if (IsSVGElementNamed(element, u8"text"))
    {
      return AXRole::SVGText;
    }
    if (IsSVGElementNamed(element, u8"textPath"))
    {
      return AXRole::SVGTextPath;
    }
    if (IsSVGElementNamed(element, u8"tspan"))
    {
      return AXRole::SVGTSpan;
    }
    if (IsSVGElementNamed(element, u8"a"))
    {
      return AXRole::Link;
    }
    return AXNodeObject::DetermineAccessibilityRole();
  }
}
