/*
 * Copyright (C) 2015, 2016 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Html/CustomElements/CustomElementRegistry.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/Dom/Internals/Iterators/SubtreeRanges.hpp"
#include "Krystal.Web/Dom/Internals/NameValidation.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/DocumentFragment.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Dom/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/Html/CustomElements/CustomElementReactionQueue.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"

namespace krys::web::html
{
  namespace
  {
    /// @see https://html.spec.whatwg.org/multipage/custom-elements.html#upgrade-particular-elements-within-a-document
    void EnqueueUpgradeInShadowIncludingTreeOrder(ContainerNode &node,
                                                  CustomElementInterface &elementInterface,
                                                  CustomElementRegistry &registry) noexcept
    {
      // 1. Let upgradeCandidates be all elements that are shadow-including descendants of document, whose
      //    custom element registry is registry, whose namespace is the HTML namespace, and whose local name
      //    is localName, in shadow-including tree order. [...]
      // 2. For each element element of upgradeCandidates: enqueue a custom element upgrade reaction given
      //    element and definition.
      // (Only undefined elements, as the others would return from upgrading.)
      for (auto &descendant : dom::ShadowIncludingDescendantRange(node))
      {
        auto *element = DynamicDowncast<Element>(descendant);
        if (element != nullptr && element->IsCustomElementUpgradeCandidate()
            && element->CustomElementRegistry() == &registry
            && element->TagQualifiedName().LocalName() == elementInterface.Name().LocalName()
            && element->NamespaceURI() == elementInterface.Name().NamespaceURI())
        {
          element->EnqueueToUpgrade(elementInterface);
        }
      }
    }

    /// @brief Tries to upgrade @p element if its registry is @p registry (and it's undefined, which only an
    /// element that can be upgraded is).
    void UpgradeElementIfPossible(CustomElementRegistry &registry, Element &element) noexcept
    {
      if (element.IsCustomElementUpgradeCandidate() && element.CustomElementRegistry() == &registry)
      {
        CustomElementReactionQueue::TryToUpgradeElement(element);
      }
    }
  }

  CustomElementRegistry::CustomElementRegistry(web::Document &document) noexcept
      : _document(CreateWeakPtr(&document))
  {
  }

  CustomElementRegistry::CustomElementRegistry() noexcept : _isScoped(true)
  {
  }

  CustomElementRegistry::~CustomElementRegistry() noexcept = default;

#pragma region CustomElementRegistry

  // https://html.spec.whatwg.org/multipage/custom-elements.html#dom-customelementregistry-define
  ExceptionOr<void> CustomElementRegistry::Define(const DOMStringAtom &name, CustomElementFactory &&factory,
                                                  CustomElementOptions &&options) noexcept
  {
    CEReactionsScope ceReactions;

    // 1. If IsConstructor(constructor) is false, then throw a TypeError. (Skipped: the factory constructs.)

    // 2. If name is not a valid custom element name, then throw a "SyntaxError" DOMException.
    if (!dom::NameValidation::IsValidCustomElementName(name.View()))
    {
      return Exception {ExceptionCode::SyntaxError};
    }

    // 3. If this's custom element definition set contains an item with name name, then throw a
    //    "NotSupportedError" DOMException.
    if (FindInterface(name) != nullptr)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }

    // 4. If this's custom element definition set contains an item with constructor constructor, then throw a
    //    "NotSupportedError" DOMException. (Skipped: factories can't be compared.)
    // 5. Let localName be name.
    // 6. Let extends be options["extends"] if it exists; otherwise null.
    // 7. If extends is not null: [...] (Skipped: there are no customized built-in elements.)

    // 8. If this's element definition is running is true, then throw a "NotSupportedError" DOMException.
    if (_elementDefinitionIsRunning)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }

    // 9. Set this's element definition is running to true.
    // 14. Run the following steps while catching any exceptions: [...] Then, regardless of whether the above
    //     steps threw an exception or not: set this's element definition is running to false.
    SetForScope change(_elementDefinitionIsRunning, true);

    // 10. Let formAssociated be false.
    // 11. Let disableInternals be false.
    // 12. Let disableShadow be false.
    // 13. Let observedAttributes be an empty sequence<DOMString>.
    // 14. [...] (The options give what the constructor's properties would, and the lifecycle callbacks are
    //     the behaviour's virtual methods.)
    // 15. Let definition be a new custom element definition with name name, local name localName, constructor
    //     constructor, observed attributes observedAttributes, lifecycle callbacks lifecycleCallbacks,
    //     form-associated formAssociated, disable internals disableInternals, and disable shadow
    //     disableShadow.
    AddElementDefinition(CustomElementInterface::Create(name, krys::move(factory), krys::move(options)));
    return {};
  }

  // https://html.spec.whatwg.org/multipage/custom-elements.html#dom-customelementregistry-get
  CustomElementInterface *CustomElementRegistry::Get(DOMStringAtom name) const noexcept
  {
    // 1. If this's custom element definition set contains an item with name name, then return that item's
    //    constructor.
    // 2. Return undefined.
    return FindInterface(krys::move(name));
  }

  // https://html.spec.whatwg.org/multipage/custom-elements.html#dom-customelementregistry-getname
  // (Given the definition rather than its constructor.)
  DOMStringAtom CustomElementRegistry::GetName(const CustomElementInterface &elementInterface) const noexcept
  {
    // 1. If this's custom element definition set contains an item with constructor constructor, then return
    //    that item's name.
    // 2. Return null.
    auto *found = FindInterface(elementInterface.Name().LocalName());
    return found == &elementInterface ? elementInterface.Name().LocalName() : null;
  }

  // https://html.spec.whatwg.org/multipage/custom-elements.html#dom-customelementregistry-whendefined
  // (The promise is a callback, called in a microtask once the name is defined.)
  ExceptionOr<void> CustomElementRegistry::WhenDefined(const DOMStringAtom &name,
                                                       WhenDefinedCallback &&callback) noexcept
  {
    // 1. If name is not a valid custom element name, then return a promise rejected with a "SyntaxError"
    //    DOMException.
    if (!dom::NameValidation::IsValidCustomElementName(name.View()))
    {
      return Exception {ExceptionCode::SyntaxError};
    }

    // 2. If this's custom element definition set contains an item with name name, then return a promise
    //    resolved with that item's constructor.
    if (auto *elementInterface = FindInterface(name))
    {
      EventLoop::Current().QueueMicrotask(
        [callback = krys::move(callback), elementInterface = ShareRef(*elementInterface)]() mutable
        { callback(*elementInterface); });
      return {};
    }

    // 3. If this's when-defined promise map[name] does not exist, then set this's when-defined promise
    //    map[name] to a new promise.
    // 4. Return this's when-defined promise map[name].
    _whenDefinedMap[name].push_back(krys::move(callback));
    return {};
  }

  // https://html.spec.whatwg.org/multipage/custom-elements.html#dom-customelementregistry-upgrade
  void CustomElementRegistry::Upgrade(Node &root) noexcept
  {
    CEReactionsScope ceReactions;

    auto *containerNode = DynamicDowncast<ContainerNode>(root);
    if (containerNode == nullptr)
    {
      return;
    }

    // 1. For each shadow-including inclusive descendant candidate of root, in shadow-including tree order:
    // 1a. If candidate is not an Element node, then continue.
    // 1b. If candidate's custom element registry is not this, then continue.
    // 1c. Try to upgrade candidate.
    if (auto *element = DynamicDowncast<Element>(*containerNode))
    {
      UpgradeElementIfPossible(*this, *element);
    }

    for (auto &descendant : dom::ShadowIncludingDescendantRange(*containerNode))
    {
      if (auto *element = DynamicDowncast<Element>(descendant))
      {
        UpgradeElementIfPossible(*this, *element);
      }
    }
  }

  // https://html.spec.whatwg.org/multipage/custom-elements.html#dom-customelementregistry-initialize
  ExceptionOr<void> CustomElementRegistry::Initialize(Node &root) noexcept
  {
    CEReactionsScope ceReactions;

    // 1. If this's is scoped is false and either root is a Document node or root's node document's custom
    //    element registry is not this, then throw a "NotSupportedError" DOMException.
    if (!IsScoped() && (Is<web::Document>(root) || this != root.NodeDocument().CustomElementRegistry()))
    {
      return Exception {ExceptionCode::NotSupportedError};
    }

    // 2. If root is a Document node whose custom element registry is null, then set root's custom element
    //    registry to this.
    // 3. Otherwise, if root is a ShadowRoot node whose custom element registry is null, then set root's
    //    custom element registry to this.
    if (auto *document = DynamicDowncast<web::Document>(root); document != nullptr)
    {
      if (document->CustomElementRegistry() == nullptr)
      {
        document->SetCustomElementRegistry(ShareRef(*this));
      }
    }
    else if (auto *shadowRoot = DynamicDowncast<ShadowRoot>(root); shadowRoot != nullptr)
    {
      if (shadowRoot->CustomElementRegistry() == nullptr)
      {
        shadowRoot->SetCustomElementRegistry(ShareRef(*this));
      }
    }

    // 4. For each inclusive descendant inclusiveDescendant of root, in tree order:
    // 4a. If inclusiveDescendant is not an Element node, then continue.
    // 4b. If inclusiveDescendant's custom element registry is null:
    // 4b.i. Set inclusiveDescendant's custom element registry to this.
    // 4b.ii. Set inclusiveDescendant's keep custom element registry null to false.
    // 4b.iii. If this's is scoped is true, then append inclusiveDescendant's node document to this's scoped
    //         document set.
    // 4c. If inclusiveDescendant's custom element registry is not this, then continue.
    // 4d. Try to upgrade inclusiveDescendant.
    auto updateRegistryIfNeeded = [&](Element &element)
    {
      if (element.CustomElementRegistry() == nullptr)
      {
        element.SetCustomElementRegistry(ShareRef(*this));
        element.SetKeepCustomElementRegistryNull(false);
        if (IsScoped())
        {
          AppendToScopedDocumentSet(element.NodeDocument());
        }
      }
    };

    if (auto *element = DynamicDowncast<Element>(root))
    {
      updateRegistryIfNeeded(*element);
      UpgradeElementIfPossible(*this, *element);
    }

    if (auto *containerRoot = DynamicDowncast<ContainerNode>(root))
    {
      for (auto &descendant : dom::DescendantRange(*containerRoot))
      {
        if (auto *element = DynamicDowncast<Element>(descendant))
        {
          updateRegistryIfNeeded(*element);
          UpgradeElementIfPossible(*this, *element);
        }
      }
    }

    return {};
  }

#pragma endregion

  web::Document *CustomElementRegistry::Document() const noexcept
  {
    return _document.get();
  }

  void CustomElementRegistry::AppendToScopedDocumentSet(web::Document &document) noexcept
  {
    krys_debug_assert(IsScoped());
    for (auto &member : _scopedDocumentSet)
    {
      if (member.get() == &document)
      {
        return;
      }
    }
    std::erase_if(_scopedDocumentSet, [](const WeakPtr<web::Document> &member) { return !member; });
    _scopedDocumentSet.push_back(CreateWeakPtr(&document));
  }

  CustomElementInterface *CustomElementRegistry::FindInterface(const DOMStringAtom &name) const noexcept
  {
    auto it = _nameMap.find(name);
    return it != _nameMap.end() ? it->second.get() : nullptr;
  }

  void
    CustomElementRegistry::AddElementDefinition(const Ref<CustomElementInterface> &elementInterface) noexcept
  {
    // 16. Append definition to this's custom element definition set.
    auto localName = elementInterface->Name().LocalName();
    krys_debug_assert(!_nameMap.contains(localName));
    _nameMap.emplace(localName, elementInterface);

    // 18. Otherwise, upgrade particular elements within a document given this, this's relevant global
    //     object's associated Document, definition, localName, and name.
    if (auto *document = Document()) // Global custom element registry
    {
      EnqueueUpgradeInShadowIncludingTreeOrder(*document, *elementInterface, *this);
    }

    // 17. If this's is scoped is true, then for each document of this's scoped document set: upgrade
    //     particular elements within a document given this, document, definition, and localName.
    for (auto &document : _scopedDocumentSet)
    {
      if (document)
      {
        EnqueueUpgradeInShadowIncludingTreeOrder(*document, *elementInterface, *this);
      }
    }

    // 19. If this's when-defined promise map[name] exists:
    // 19a. Resolve this's when-defined promise map[name] with constructor.
    // 19b. Remove this's when-defined promise map[name].
    // (Its callbacks are called in a microtask, as a resolved promise's reactions would be.)
    if (auto it = _whenDefinedMap.find(localName); it != _whenDefinedMap.end())
    {
      auto callbacks = krys::move(it->second);
      _whenDefinedMap.erase(it);
      EventLoop::Current().QueueMicrotask(
        [callbacks = krys::move(callbacks), elementInterface = elementInterface]() mutable
        {
          for (auto &callback : callbacks)
          {
            callback(*elementInterface);
          }
        });
    }
  }

  CustomElementInterface *CustomElementRegistry::FindInterface(const QualifiedName &name) const noexcept
  {
    if (name.NamespaceURI() != infra::namespaces::HTML)
    {
      return nullptr;
    }
    return FindInterface(name.LocalName());
  }
}
