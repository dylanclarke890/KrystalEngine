/*
 * Copyright (C) 2011 Google Inc. All rights reserved.
 * Copyright (C) 2015-2024 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *     * Neither the name of Google Inc. nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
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

#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/Animation/WebAnimation.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetList.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/DOM/Events/Event.hpp"
#include "Krystal.Web/DOM/Internals/Iterators/SubtreeRanges.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/DocumentFragment.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/MutationAlgorithms.hpp"
#include "Krystal.Web/DOM/Trees/SlotAlgorithms.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Markup/Markup.hpp"
#include "Krystal.Web/HTML/CustomElements/CustomElementReactionQueue.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/HTML/Parser/GetHTMLOptions.hpp"
#include "Krystal.Web/HTML/Sanitizer/HTMLInsertionAlgorithms.hpp"
#include "Krystal.Web/HTML/Sanitizer/SetHTMLOptions.hpp"

namespace krys::web
{
  ShadowRoot::ShadowRoot(Document &document, html::CustomElementRegistry *registry,
                         dom::NodeFlags flags) noexcept
      : DocumentFragment(document, flags | dom::NodeFlag::IsShadowRoot), DocumentOrShadowRoot(*this, registry)
  {
    _nodeFlags.Add(dom::NodeFlag::IsInShadowTree);
    _containingShadowRoot = this;
    _treeScopeStyle = CreateUnique<css::TreeScopeStyle>(*this);
  }

  ShadowRoot::~ShadowRoot() noexcept
  {
    if (_styleSheetList)
    {
      _styleSheetList->Detach();
    }

    // Children are detached without the removing steps, and something else may hold one.
    for (auto &node : dom::DescendantRange(*this))
    {
      node._containingShadowRoot = nullptr;
    }
  }

#pragma region ShadowRoot

  Element *ShadowRoot::Host() const noexcept
  {
    if (auto host = _host.lock())
    {
      return host.get();
    }

    return nullptr;
  }

#pragma endregion

#pragma region ShadowRoot (HTML extensions)

  ExceptionOr<void> ShadowRoot::SetHTML(DOMStringView html, const html::SetHTMLOptions &options) noexcept
  {
    html::CEReactionsScope ceReactions;
    // Filter and set HTML given this, html, options, and Safe.
    return html::HTMLInsertionAlgorithms::FilterAndSetHTML(*this, html, &options.Sanitizer,
                                                           html::FragmentParserMode::Safe);
  }

  ExceptionOr<void> ShadowRoot::SetHTML(DOMStringView html) noexcept
  {
    return SetHTML(html, {});
  }

  ExceptionOr<void> ShadowRoot::AppendHTML(DOMStringView html, const html::SetHTMLOptions &options) noexcept
  {
    html::CEReactionsScope ceReactions;
    // Filter and pre-insert HTML given this, null, html, options, and Safe.
    return html::HTMLInsertionAlgorithms::FilterAndPreInsertHTML(*this, nullptr, html, &options.Sanitizer,
                                                                 html::FragmentParserMode::Safe);
  }

  ExceptionOr<void> ShadowRoot::AppendHTML(DOMStringView html) noexcept
  {
    return AppendHTML(html, {});
  }

  ExceptionOr<void> ShadowRoot::PrependHTML(DOMStringView html, const html::SetHTMLOptions &options) noexcept
  {
    html::CEReactionsScope ceReactions;
    // Filter and pre-insert HTML given this, this's first child, html, options, and Safe.
    return html::HTMLInsertionAlgorithms::FilterAndPreInsertHTML(
      *this, FirstChild(), html, &options.Sanitizer, html::FragmentParserMode::Safe);
  }

  ExceptionOr<void> ShadowRoot::PrependHTML(DOMStringView html) noexcept
  {
    return PrependHTML(html, {});
  }

  ExceptionOr<void> ShadowRoot::SetHTMLUnsafe(DOMStringView html,
                                              const html::SetHTMLUnsafeOptions &options) noexcept
  {
    html::CEReactionsScope ceReactions;
    // 1. Let (compliantHTML, compliantOptions) be the result of invoking the get trusted type compliant input
    //    algorithm with this's relevant global object, html, options, and "ShadowRoot setHTMLUnsafe".
    // (There are no Trusted Types.)
    // 2. Filter and set HTML given this, html, options, and Unsafe.
    return html::HTMLInsertionAlgorithms::FilterAndSetHTML(
      *this, html, options.Sanitizer ? &*options.Sanitizer : nullptr, html::FragmentParserMode::Unsafe);
  }

  ExceptionOr<void> ShadowRoot::SetHTMLUnsafe(DOMStringView html) noexcept
  {
    return SetHTMLUnsafe(html, {});
  }

  ExceptionOr<void> ShadowRoot::AppendHTMLUnsafe(DOMStringView html,
                                                 const html::SetHTMLUnsafeOptions &options) noexcept
  {
    html::CEReactionsScope ceReactions;
    // 1. Let (compliantHTML, compliantOptions) be the result of invoking the get trusted type compliant input
    //    algorithm with this's relevant global object, html, options, and "ShadowRoot appendHTMLUnsafe".
    // (There are no Trusted Types.)
    // 2. Filter and pre-insert HTML given this, null, html, options, and Unsafe.
    return html::HTMLInsertionAlgorithms::FilterAndPreInsertHTML(
      *this, nullptr, html, options.Sanitizer ? &*options.Sanitizer : nullptr,
      html::FragmentParserMode::Unsafe);
  }

  ExceptionOr<void> ShadowRoot::AppendHTMLUnsafe(DOMStringView html) noexcept
  {
    return AppendHTMLUnsafe(html, {});
  }

  ExceptionOr<void> ShadowRoot::PrependHTMLUnsafe(DOMStringView html,
                                                  const html::SetHTMLUnsafeOptions &options) noexcept
  {
    html::CEReactionsScope ceReactions;
    // 1. Let (compliantHTML, compliantOptions) be the result of invoking the get trusted type compliant input
    //    algorithm with this's relevant global object, html, options, and "ShadowRoot prependHTMLUnsafe".
    // (There are no Trusted Types.)
    // 2. Filter and pre-insert HTML given this, this's first child, html, options, and Unsafe.
    return html::HTMLInsertionAlgorithms::FilterAndPreInsertHTML(
      *this, FirstChild(), html, options.Sanitizer ? &*options.Sanitizer : nullptr,
      html::FragmentParserMode::Unsafe);
  }

  ExceptionOr<void> ShadowRoot::PrependHTMLUnsafe(DOMStringView html) noexcept
  {
    return PrependHTMLUnsafe(html, {});
  }

  DOMString ShadowRoot::GetHTML(html::GetHTMLOptions options) const noexcept
  {
    return SerializeFragment(*this, SerializedNodes::SubtreesOfChildren, nullptr,
                             ResolveUrls::NoExcludingUrlsForPrivacy, SerializationSyntax::HTML,
                             options.SerializableShadowRoots ? SerializeShadowRoots::Serializable
                                                             : SerializeShadowRoots::Explicit,
                             krys::move(options.ShadowRoots));
  }

  DOMString ShadowRoot::GetHTML() const noexcept
  {
    return GetHTML(html::GetHTMLOptions {});
  }

  ExceptionOr<DOMString> ShadowRoot::InnerHTML() const noexcept
  {
    // The innerHTML getter steps are to return the result of running fragment serializing algorithm steps
    // with this and true.
    return SerializeFragmentRequiringWellFormed(*this, SerializedNodes::SubtreesOfChildren);
  }

  ExceptionOr<void> ShadowRoot::InnerHTML(DOMStringView markup) noexcept
  {
    html::CEReactionsScope ceReactions;
    return ReplaceChildrenWithMarkup(markup);
  }

#pragma endregion

#pragma region DocumentOrShadowRoot Mixin (CSSOM extensions)

  StyleSheetList &ShadowRoot::StyleSheets() noexcept
  {
    if (!_styleSheetList)
    {
      _styleSheetList = StyleSheetList::Create(*this);
    }
    return *_styleSheetList;
  }

#pragma endregion

#pragma region DocumentOrShadowRoot Mixin (Web Animations extensions)

  List<RefPtr<WebAnimation>> ShadowRoot::GetAnimations() noexcept
  {
    return NodeDocument().MatchingAnimations(
      [&](Element &target) -> bool { return dom::TreeTraversal::ContainingShadowRoot(target) == this; });
  }

#pragma endregion

  void ShadowRoot::SetReferenceTarget(Maybe<DOMString> referenceTarget) noexcept
  {
    if (_referenceTarget == referenceTarget)
    {
      return;
    }
    // The setter steps are to set this's reference target to the given value.
    _referenceTarget = krys::move(referenceTarget);

    // When a shadow root shadow's reference target changes and shadow's host has an ID, the user agent must
    // reset the form owners with a form attribute given shadow's host's root and « shadow's host's ID ».
    NotifyHostIdTargetObservers();

    // References to the host, accessibility's relations among them, go somewhere else.
    if (auto *cache = NodeDocument().ExistingAXObjectCache())
    {
      cache->RelationsNeedUpdate();
    }
  }

  void ShadowRoot::NotifyHostIdTargetObservers() noexcept
  {
    auto *host = Host();
    if (!host)
    {
      return;
    }

    if (auto id = host->GetAttribute(u8"id"); id && !id->empty())
    {
      host->TreeScope().NotifyIdTargetObservers(*host, DOMStringAtom(*id));
    }
  }

  namespace
  {
    /// @brief One mapping of an `exportparts` list: `name` or `name : exported`.
    KRYS_NODISCARD Maybe<Pair<DOMStringAtom, DOMStringAtom>> ParsePartMapping(DOMStringView mapping) noexcept
    {
      auto skipWhitespace = [&](size_t position)
      {
        while (position < mapping.size() && krys::text::IsASCIIWhitespace(mapping[position]))
        {
          ++position;
        }

        return position;
      };

      auto collectValue = [&](size_t position)
      {
        while (position < mapping.size() && !krys::text::IsASCIIWhitespace(mapping[position])
               && mapping[position] != u8':')
        {
          ++position;
        }

        return position;
      };

      auto begin = skipWhitespace(0uz);
      auto firstPartEnd = collectValue(begin);
      if (firstPartEnd == begin)
      {
        return null;
      }

      auto firstPart = DOMStringAtom(mapping.substr(begin, firstPartEnd - begin));
      begin = skipWhitespace(firstPartEnd);
      if (begin == mapping.size())
      {
        return Pair {firstPart, firstPart};
      }

      if (mapping[begin] != u8':')
      {
        return null;
      }

      begin = skipWhitespace(begin + 1uz);
      auto secondPartEnd = collectValue(begin);
      if (secondPartEnd == begin)
      {
        return null;
      }

      auto secondPart = DOMStringAtom(mapping.substr(begin, secondPartEnd - begin));
      if (skipWhitespace(secondPartEnd) != mapping.size())
      {
        return null;
      }

      return Pair {firstPart, secondPart};
    }
  }

  const ShadowRoot::PartMappings &ShadowRoot::GetPartMappings() const noexcept
  {
    if (!_partMappings)
    {
      PartMappings mappings;
      if (auto exportParts = Host()->GetAttribute(u8"exportparts"))
      {
        DOMStringView remaining = *exportParts;
        while (true)
        {
          auto comma = remaining.find(u8',');
          if (auto mapping = ParsePartMapping(remaining.substr(0uz, comma)))
          {
            mappings[mapping->first].push_back(mapping->second);
          }

          if (comma == DOMStringView::npos)
          {
            break;
          }

          remaining.remove_prefix(comma + 1uz);
        }
      }
      _partMappings = krys::move(mappings);
    }

    return *_partMappings;
  }

  EventTarget *ShadowRoot::GetParent(Event &event) const noexcept
  {
    if (!event.Composed())
    {
      if (!event._path.empty())
      {
        auto &firstItem = event._path[0];
        if (auto *invocationTargetNode = DynamicDowncast<Node>(firstItem.InvocationTarget()))
        {
          if (&dom::TreeQueries::Root(*invocationTargetNode) == this)
          {
            return nullptr;
          }
        }
      }
    }

    if (auto host = _host.lock())
    {
      return host.get();
    }

    return nullptr;
  }

#pragma region Extension Hooks

  void ShadowRoot::OnInsert() noexcept
  {
    DocumentFragment::OnInsert();
    if (IsConnected())
    {
      NodeDocument().DidInsertInDocumentShadowRoot(*this);
    }

    if (!GetAdoptedStyleSheets().empty())
    {
      TreeScopeStyle().DidChangeActiveStyleSheetCandidates();
    }
  }

  void ShadowRoot::OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    DocumentFragment::OnRemove(isSubtreeRoot, oldAncestor);
    NodeDocument().DidRemoveInDocumentShadowRoot(*this);
  }

  void ShadowRoot::OnAdopt(Document &oldDocument) noexcept
  {
    DocumentFragment::OnAdopt(oldDocument);

    // Adopted sheets were constructed for the old document.
    (void)SetAdoptedStyleSheets({});

    // Style scopes are document specific.
    _treeScopeStyle = CreateUnique<css::TreeScopeStyle>(*this);
  }

#pragma endregion

  ExceptionOr<void> ShadowRoot::ReplaceChildrenWithMarkup(DOMStringView markup) noexcept
  {
    if (markup.empty())
    {
      return dom::MutationAlgorithms::ReplaceAll(nullptr, *this);
    }

    RefPtr<Element> host = ShareRefPtr(Host());
    krys_assert(host);

    auto fragment = CreateFragmentForInnerOuterHTML(*host, markup);
    if (fragment.HasException())
    {
      return fragment.ReleaseException();
    }

    return ReplaceChildrenWithFragment(*this, fragment.ReleaseValue());
  }

  List<Ref<ShadowRoot>> dom::AssignedShadowRootsIfSlotted(const Node &node) noexcept
  {
    List<Ref<ShadowRoot>> result;
    for (auto *slot = dom::SlotAlgorithms::GetAssignedSlot(node); slot;
         slot = dom::SlotAlgorithms::GetAssignedSlot(*slot))
    {
      auto *shadowRoot = dom::TreeTraversal::ContainingShadowRoot(*slot);
      krys_debug_assert(shadowRoot);
      result.push_back(ShareRef(*shadowRoot));
    }

    return result;
  }
}
