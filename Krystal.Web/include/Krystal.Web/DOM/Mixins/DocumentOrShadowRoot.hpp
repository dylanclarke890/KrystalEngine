/*
 * Copyright (C) 2011 Google Inc. All rights reserved.
 * Copyright (C) 2012-2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestSource.hpp"

namespace krys::web::html
{
  class CustomElementAlgorithms;
  class CustomElementRegistry;
  class RadioButtonGroups;
}

namespace krys::web::css
{
  class TreeScopeStyle;
}

namespace krys::web
{
  class CSSStyleSheet;
  class CSSStyleSheetObservableArray;
  class ContainerNode;
  class Element;
  class HTMLMapElement;
  class LegacyRenderSVGResourceContainer;
  class Node;
  class SVGElement;

  template <typename>
  class ExceptionOr;
}

namespace krys::web::dom
{
  class DocumentAlgorithms;
  class IdTargetObserverRegistry;
  class NodeAlgorithms;
  class TreeScopeOrderedMap;
}

namespace krys::web
{
  struct SVGResourcesMap;

  /// @brief The state and members shared by documents and shadow roots, the roots of node trees.
  /// @see https://dom.spec.whatwg.org/#mixin-documentorshadowroot
  /// @see https://html.spec.whatwg.org/multipage/dom.html#documentorshadowroot
  class DocumentOrShadowRoot
  {
    friend class dom::DocumentAlgorithms;
    friend class dom::NodeAlgorithms;

    friend class html::CustomElementAlgorithms;

    KRYS_NON_COPY_MOVABLE(DocumentOrShadowRoot);

  private:
    ContainerNode &_rootNode;
    /// @see https://dom.spec.whatwg.org/#document-custom-element-registry
    /// @see https://dom.spec.whatwg.org/#shadowroot-custom-element-registry
    RefPtr<html::CustomElementRegistry> _customElementRegistry;
    UniquePtr<CSSStyleSheetObservableArray> _adoptedStyleSheets;
    UniquePtr<dom::IdTargetObserverRegistry> _idTargetObserverRegistry;
    UniquePtr<dom::TreeScopeOrderedMap> _elementsById;
    UniquePtr<dom::TreeScopeOrderedMap> _imageMapsByName;
    UniquePtr<html::RadioButtonGroups> _radioButtonGroups;
    mutable UniquePtr<SVGResourcesMap> _svgResourcesMap;

  protected:
    /// @brief Created by the document or shadow root's constructor.
    UniquePtr<css::TreeScopeStyle> _treeScopeStyle;

    /// @param rootNode The document or shadow root itself.
    /// @param registry Shared by the document or shadow root; null for none.
    explicit DocumentOrShadowRoot(ContainerNode &rootNode,
                                  html::CustomElementRegistry *registry = nullptr) noexcept;

    ~DocumentOrShadowRoot() noexcept;

  public:
#pragma region DocumentOrShadowRoot Mixin - https://dom.spec.whatwg.org/#documentorshadowroot

    /// @brief Returns node's CustomElementRegistry object, if any; otherwise null.
    /// @see https://dom.spec.whatwg.org/#dom-documentorshadowroot-customelementregistry
    KRYS_NODISCARD html::CustomElementRegistry *CustomElementRegistry() const noexcept
    {
      // 1. If this is a document, then return this's custom element registry.
      // 2. Assert: this is a ShadowRoot node.
      // 3. Return this's custom element registry.
      // Documents and shadow roots keep their registry here alike.
      return _customElementRegistry.get();
    }

    /// @see https://dom.spec.whatwg.org/#dom-documentorshadowroot-customelementregistry
    void SetCustomElementRegistry(RefPtr<html::CustomElementRegistry> registry) noexcept;

#pragma endregion

#pragma region DocumentOrShadowRoot Mixin (CSSOM extensions) - https://drafts.csswg.org/cssom/#extensions-to-the-document-or-shadow-root-interface

    /// @brief The constructed style sheets this document or shadow root adopts, after its other style sheets.
    /// @see https://drafts.csswg.org/cssom/#dom-documentorshadowroot-adoptedstylesheets
    KRYS_NODISCARD CSSStyleSheetObservableArray &AdoptedStyleSheets() noexcept;

    /// @brief Replaces the adopted style sheets.
    /// @return A `NotAllowedError` if a sheet wasn't constructed, or was constructed for another document.
    /// @see https://drafts.csswg.org/cssom/#dom-documentorshadowroot-adoptedstylesheets
    ExceptionOr<void> SetAdoptedStyleSheets(List<Ref<CSSStyleSheet>> sheets) noexcept;

#pragma endregion

#pragma region DocumentOrShadowRoot Mixin (HTML extensions) - https://html.spec.whatwg.org/multipage/dom.html#documentorshadowroot

    /// @brief Returns node's active element, if any; otherwise null.
    /// @see https://html.spec.whatwg.org/multipage/interaction.html#dom-documentorshadowroot-activeelement
    KRYS_NODISCARD RefPtr<Element> ActiveElement() const noexcept;

#pragma endregion

#pragma region DocumentOrShadowRoot Mixin (Pointer Lock extensions) - https://w3c.github.io/pointerlock/#extensions-to-the-documentorshadowroot-mixin

    /// @brief The element the pointer is locked to, retargeted against this; null if there's none, it's
    /// still being locked, or it's in another document.
    /// @see https://w3c.github.io/pointerlock/#dom-documentorshadowroot-pointerlockelement
    KRYS_NODISCARD RefPtr<Element> PointerLockElement() const noexcept;

#pragma endregion

#pragma region Document (CSSOM View extensions) - https://drafts.csswg.org/cssom-view/#extensions-to-the-document-interface

    /// @brief The topmost element at the point (in CSS pixels, relative to the viewport), retargeted against
    /// this; null if the point is outside the viewport or hits nothing.
    /// @see https://drafts.csswg.org/cssom-view/#dom-document-elementfrompoint
    KRYS_NODISCARD RefPtr<Element> ElementFromPoint(double clientX, double clientY,
                                                    HitTestSource source = HitTestSource::User) noexcept;

    /// @brief Every element at the point, topmost first, retargeted against this.
    /// @see https://drafts.csswg.org/cssom-view/#dom-document-elementsfrompoint
    KRYS_NODISCARD List<RefPtr<Element>>
      ElementsFromPoint(double clientX, double clientY, HitTestSource source = HitTestSource::User) noexcept;

#pragma endregion

#pragma region SVG Pending Resources

    // An SVG element that refers to an id no element in this tree has yet waits for it as a pending resource;
    // when an element takes the id, the waiting elements are rebuilt (SVGElement::BuildPendingResource).

    void AddSVGResource(const DOMStringAtom &id, LegacyRenderSVGResourceContainer &) noexcept;

    void RemoveSVGResource(const DOMStringAtom &id) noexcept;

    KRYS_NODISCARD LegacyRenderSVGResourceContainer *
      LookupLegacySVGResourceById(const DOMStringAtom &id) const noexcept;

    void AddPendingSVGResource(const DOMStringAtom &id, SVGElement &element) noexcept;

    KRYS_NODISCARD bool IsIdOfPendingSVGResource(const DOMStringAtom &id) const noexcept;

    KRYS_NODISCARD bool IsPendingSVGResource(SVGElement &element, const DOMStringAtom &id) const noexcept;

    void ClearHasPendingSVGResourcesIfPossible(SVGElement &element) noexcept;

    void RemoveElementFromPendingSVGResources(SVGElement &element) noexcept;

    List<WeakPtr<SVGElement>> RemovePendingSVGResource(const DOMStringAtom &id) noexcept;

    void MarkPendingSVGResourcesForRemoval(const DOMStringAtom &id) noexcept;

    KRYS_NODISCARD RefPtr<SVGElement>
      TakeElementFromPendingSVGResourcesForRemovalMap(const DOMStringAtom &id) noexcept;

#pragma endregion

    /// @brief The document or shadow root itself.
    KRYS_NODISCARD ContainerNode &RootNode() const noexcept
    {
      return _rootNode;
    }

    /// @brief The node hit at @p clientPoint (in CSS pixels, relative to the viewport), if it's inside the
    /// viewport.
    /// @param localPoint Set to the point in the coordinates of the hit node's renderer.
    KRYS_NODISCARD RefPtr<Node> NodeFromPoint(const LayoutPoint &clientPoint,
                                              LayoutPoint *localPoint = nullptr,
                                              HitTestSource source = HitTestSource::User) noexcept;

    /// @brief The adopted style sheets, without creating the array.
    KRYS_NODISCARD Span<const Ref<CSSStyleSheet>> GetAdoptedStyleSheets() const noexcept;

    /// @brief The observers of the IDs in this tree.
    KRYS_NODISCARD dom::IdTargetObserverRegistry &IdTargetObserverRegistry() const noexcept
    {
      return *_idTargetObserverRegistry;
    }

    /// @brief Tells the observers of @p id in this tree that @p element gained or lost it; and, when this is
    /// a shadow root whose reference target is @p id, the observers of its host's ID too, as references to
    /// the host now go somewhere else.
    void NotifyIdTargetObservers(Element &element, const DOMStringAtom &id) noexcept;

    /// @brief Notes that @p element, in this tree, has @p id.
    void AddElementById(DOMStringAtom id, Element &element) noexcept;

    /// @brief Notes that @p element no longer has @p id, or has left this tree.
    void RemoveElementById(DOMStringAtom id, Element &element) noexcept;

    /// @brief Notes that the elements with @p id may be in a different order, as one has moved.
    void ElementsWithIdChangedOrder(DOMStringAtom id) noexcept;

    /// @brief How many elements in this tree have @p id.
    KRYS_NODISCARD uint32 ElementCountWithId(DOMStringView id) const noexcept;

    /// @brief The first element in this tree with @p id, or null if there's none.
    KRYS_NODISCARD Element *FirstElementWithId(DOMStringView id) const noexcept;

    /// @brief The elements in this tree with @p id, in tree order; valid until the tree next changes.
    KRYS_NODISCARD Span<Element *const> AllElementsWithId(DOMStringView id) const noexcept;

    /// @brief Notes that @p map, in this tree, goes by @p name, its ID or name.
    void AddImageMap(DOMStringAtom name, HTMLMapElement &map) noexcept;

    /// @brief Notes that @p map no longer goes by @p name, or has left this tree.
    void RemoveImageMap(DOMStringAtom name, HTMLMapElement &map) noexcept;

    /// @brief Notes that the maps going by @p name may be in a different order, as one has moved.
    void ImageMapsChangedOrder(DOMStringAtom name) noexcept;

    /// @brief The first map in this tree with @p name as its ID or name, or null if there's none.
    KRYS_NODISCARD HTMLMapElement *FirstImageMap(DOMStringView name) const noexcept;

    /// @brief The groups of the radio buttons in this tree that have no form owner.
    KRYS_NODISCARD html::RadioButtonGroups &RadioButtonGroups() const noexcept
    {
      return *_radioButtonGroups;
    }

    /// @brief The style sheet bookkeeping of this document or shadow root.
    KRYS_NODISCARD css::TreeScopeStyle &TreeScopeStyle() const noexcept
    {
      return *_treeScopeStyle;
    }

  private:
    KRYS_NODISCARD SVGResourcesMap &GetSVGResourcesMap() const noexcept;

    KRYS_NODISCARD bool IsElementWithPendingSVGResources(SVGElement &element) const noexcept;
  };
}
