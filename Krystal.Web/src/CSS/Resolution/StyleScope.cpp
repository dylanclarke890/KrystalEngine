/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 *           (C) 2001 Dirk Mueller (mueller@kde.org)
 *           (C) 2006 Alexey Proskuryakov (ap@webkit.org)
 * Copyright (C) 2004-2009, 2011-2012, 2015-2017 Apple Inc. All rights reserved.
 * Copyright (C) 2008, 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 * Copyright (C) 2008, 2009, 2011, 2012 Google Inc. All rights reserved.
 * Copyright (C) 2010 Nokia Corporation and/or its subsidiary(-ies)
 * Copyright (C) Research In Motion Limited 2010-2011. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "Krystal.Web/CSS/Resolution/StyleScope.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorScrollAdjuster.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionFallbackSelection.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRegistry.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheet.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/StyleInvalidator.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/MatchResultCache.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/ProcessingInstruction.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/SlotAlgorithms.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHeadElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include <algorithm>
#include <utility>

namespace krys::web::css
{
  namespace
  {
  }

  ScopeIdentifier ScopeIdentifier::Generate() noexcept
  {
    static uint64 next = 0;
    return ScopeIdentifier {++next};
  }

  StyleScope::StyleScope(web::Document &document) noexcept
      : _document(&document), _customPropertyRegistry(CreateUnique<CustomPropertyRegistry>(*this)),
        _counterStyleRegistry(CreateUnique<CounterStyleRegistry>())
  {
  }

  StyleScope::StyleScope(web::ShadowRoot &shadowRoot) noexcept
      : _document(&shadowRoot.NodeDocument()), _shadowRoot(&shadowRoot),
        _customPropertyRegistry(CreateUnique<CustomPropertyRegistry>(*this)),
        _counterStyleRegistry(CreateUnique<CounterStyleRegistry>())
  {
  }

  StyleScope::~StyleScope() noexcept
  {
    krys_debug_assert(!_pendingSheets.Any());
  }

  size_t StyleScope::ResolverSharingKeyHash::operator()(const ResolverSharingKey &key) const noexcept
  {
    size_t seed = CombineFastHashes(std::get<1>(key), std::get<2>(key));
    for (auto &contents : std::get<0>(key))
    {
      seed = CombineFastHashes(seed, contents.get());
    }
    return seed;
  }

  StyleResolver &StyleScope::GetResolver() noexcept
  {
    if (!_resolver)
    {
      if (_shadowRoot)
      {
        CreateOrFindSharedShadowTreeResolver();
      }
      else
      {
        CreateDocumentResolver();
      }

      if (_resolver->RuleSets().Features().UsesHasPseudoClass())
      {
        _usesHasPseudoClass = true;
      }
    }
    return *_resolver;
  }

  StyleResolver *StyleScope::ResolverIfExists() noexcept
  {
    return _resolver.get();
  }

  const StyleResolver *StyleScope::ResolverIfExists() const noexcept
  {
    return _resolver.get();
  }

  void StyleScope::CreateDocumentResolver() noexcept
  {
    krys_debug_assert(!_resolver);
    krys_debug_assert(!_shadowRoot);

    auto isUpdatingStyleResolver = std::exchange(_isUpdatingStyleResolver, true);

    _resolver = StyleResolver::Create(*_document, StyleResolver::ScopeType::Document);

    _document->GetFontSelector().BuildStarted();

    _resolver->AppendAuthorStyleSheets(_styleSheets.ActiveSheets());

    _document->GetFontSelector().BuildCompleted();

    _isUpdatingStyleResolver = isUpdatingStyleResolver;
  }

  void StyleScope::CreateOrFindSharedShadowTreeResolver() noexcept
  {
    krys_debug_assert(!_resolver);
    krys_debug_assert(_shadowRoot);

    krys_assert(!_isUpdatingStyleResolver);

    auto key = MakeResolverSharingKey();

    auto &sharedShadowTreeResolvers = DocumentScope()._sharedShadowTreeResolvers;
    if (auto it = sharedShadowTreeResolvers.find(key); it != sharedShadowTreeResolvers.end())
    {
      _resolver = it->second;
      _resolver->SetSharedBetweenShadowTrees();
      return;
    }

    {
      auto isUpdatingStyleResolver = std::exchange(_isUpdatingStyleResolver, true);

      _resolver = StyleResolver::Create(*_document, StyleResolver::ScopeType::ShadowTree);

      _resolver->AppendAuthorStyleSheets(_styleSheets.ActiveSheets());

      _isUpdatingStyleResolver = isUpdatingStyleResolver;
    }

    Ref<StyleResolver> sharedResolver = _resolver;
    sharedShadowTreeResolvers.emplace(krys::move(key), krys::move(sharedResolver));

    constexpr static auto maximimumSharedResolverCount = 256;
    if (sharedShadowTreeResolvers.size() > maximimumSharedResolverCount)
    {
      sharedShadowTreeResolvers.erase(sharedShadowTreeResolvers.begin());
    }
  }

  void StyleScope::UnshareShadowTreeResolverBeforeMutation() noexcept
  {
    krys_debug_assert(_shadowRoot);

    DocumentScope()._sharedShadowTreeResolvers.erase(MakeResolverSharingKey());
  }

  StyleScope::ResolverSharingKey StyleScope::MakeResolverSharingKey() noexcept
  {
    constexpr bool isNonEmptyHashTableValue = true;
    List<RefPtr<StyleSheetContents>> contents;
    contents.reserve(_styleSheets.ActiveSheets().size());
    for (auto &sheet : _styleSheets.ActiveSheets())
    {
      contents.push_back(ShareRefPtr(&sheet->Contents()));
    }
    return {krys::move(contents), IsForUserAgentShadowTree(), isNonEmptyHashTableValue};
  }

  bool StyleScope::IsForUserAgentShadowTree() const noexcept
  {
    return _shadowRoot && _shadowRoot->Mode() == dom::ShadowRootMode::UserAgent;
  }

  void StyleScope::ClearResolver() noexcept
  {
    krys_assert(!_isUpdatingStyleResolver);
    krys_assert(!_document->IsResolvingTreeStyle());

    _resolver = nullptr;
    GetCustomPropertyRegistry().ClearRegisteredFromStylesheets();
    GetCounterStyleRegistry().ClearAuthorCounterStyles();
  }

  void StyleScope::InvalidateMatchedDeclarationsCache() noexcept
  {
    if (!_shadowRoot)
    {
      for (auto &descendantShadowRoot : _document->InDocumentShadowRoots())
      {
        if (descendantShadowRoot)
        {
          descendantShadowRoot->StyleScope().InvalidateMatchedDeclarationsCache();
        }
      }
    }

    if (auto *resolver = ResolverIfExists())
    {
      resolver->InvalidateMatchedDeclarationsCache();
    }
  }

  MatchResultCache &StyleScope::GetMatchResultCache() noexcept
  {
    if (!_matchResultCache)
    {
      _matchResultCache = CreateUnique<MatchResultCache>();
    }
    return *_matchResultCache;
  }

  void StyleScope::ReleaseMemory() noexcept
  {
    if (!_shadowRoot)
    {
      for (auto &descendantShadowRoot : _document->InDocumentShadowRoots())
      {
        if (descendantShadowRoot)
        {
          descendantShadowRoot->StyleScope().ReleaseMemory();
        }
      }
    }

    ClearResolver();

    _sharedShadowTreeResolvers.clear();
    _matchResultCache = nullptr;
  }

  StyleScope *StyleScope::ForOrdinal(Element &element, TreeContext ordinal) noexcept
  {
    if (auto *pseudoElement = DynamicDowncast<PseudoElement>(element))
    {
      return pseudoElement->HostElement() ? ForOrdinal(*pseudoElement->HostElement(), ordinal) : nullptr;
    }

    if (ordinal == TreeContext::Element)
    {
      return &ForNode(element);
    }
    if (ordinal == TreeContext::Shadow)
    {
      auto *shadowRoot = dom::TreeTraversal::GetShadowRoot(element);
      return shadowRoot ? &shadowRoot->StyleScope() : nullptr;
    }
    if (ordinal <= TreeContext::ContainingHost)
    {
      auto *host = HostForTreeContext(element, ordinal);
      return host ? &ForNode(*host) : nullptr;
    }
    auto *slot = AssignedSlotForTreeContext(element, ordinal);
    return slot ? &ForNode(*slot) : nullptr;
  }

  const StyleScope *StyleScope::ForOrdinal(const Element &element, TreeContext ordinal) noexcept
  {
    return ForOrdinal(const_cast<Element &>(element), ordinal);
  }

  StyleScope &StyleScope::ForNode(Node &node) noexcept
  {
    if (auto *shadowRoot = DynamicDowncast<web::ShadowRoot>(dom::TreeQueries::Root(node)))
    {
      return shadowRoot->StyleScope();
    }
    return node.NodeDocument().StyleScope();
  }

  const StyleScope &StyleScope::ForNode(const Node &node) noexcept
  {
    return ForNode(const_cast<Node &>(node));
  }

  void StyleScope::ChangePreferredStyleSheetSetName(const DOMString &name) noexcept
  {
    if (_styleSheets.ChangePreferredSetName(name))
    {
      DidChangeActiveStyleSheetCandidates();
    }
  }

  void StyleScope::AddPendingSheet(const Element &element) noexcept
  {
    _pendingSheets.Add(element);
  }

  void StyleScope::RemovePendingSheet(const Element &element) noexcept
  {
    bool wasPending = _pendingSheets.Remove(element);
    krys_debug_assert(wasPending);
    DidRemovePendingStylesheet();
  }

  void StyleScope::AddPendingSheet(const ProcessingInstruction &processingInstruction) noexcept
  {
    _pendingSheets.Add(processingInstruction);
  }

  void StyleScope::RemovePendingSheet(const ProcessingInstruction &processingInstruction) noexcept
  {
    bool wasPending = _pendingSheets.Remove(processingInstruction);
    krys_debug_assert(wasPending);
    DidRemovePendingStylesheet();
  }

  void StyleScope::DidRemovePendingStylesheet() noexcept
  {
    // Once the last pending sheet loads, the loaded ones apply, and a document can render and run scripts.
    if (_pendingSheets.Any())
    {
      return;
    }
    DidChangeActiveStyleSheetCandidates();
    if (!_shadowRoot)
    {
      _document->DidRemoveAllPendingStylesheet();
    }
  }

  void StyleScope::AddStyleSheetOwnerNode(Node &node, bool createdByParser) noexcept
  {
    _styleSheets.AddOwnerNode(node, createdByParser);
  }

  void StyleScope::RemoveStyleSheetOwnerNode(Node &node) noexcept
  {
    if (_styleSheets.RemoveOwnerNode(node))
    {
      DidChangeActiveStyleSheetCandidates();
    }
  }

  void StyleScope::UpdateActiveStyleSheets(UpdateType updateType) noexcept
  {
    krys_debug_assert(!_pendingUpdate);

    if (_document->InStyleRecalc() || _document->InRenderTreeUpdate())
    {
      // Protect against deleting the resolver in the middle of a style resolution.
      _pendingUpdate = UpdateType::ContentsOrInterpretation;
      if (_shadowRoot)
      {
        DocumentScope()._hasDescendantWithPendingUpdate = true;
      }
      _document->ScheduleFullStyleRebuild();
      return;
    }

    // FIXME: The injected author style sheets, once there are extension style sheets.
    auto collection = _styleSheets.Collect(TreeScope());
    auto styleSheetChange = StyleSheetChange {ResolverUpdateType::Reconstruct};
    if (updateType == UpdateType::ActiveSet)
    {
      styleSheetChange = AnalyzeStyleSheetChange(collection.ActiveSheets);
    }
    UpdateResolver(collection.ActiveSheets, styleSheetChange.UpdateType);
    _styleSheets.Commit(krys::move(collection));

    if (_resolver && _resolver->RuleSets().Features().UsesHasPseudoClass())
    {
      _usesHasPseudoClass = true;
    }

    // Nothing is styled without a render tree. The sheets are still kept current above: they're listed by
    // StyleSheets, and a document parsed before it gets its frame styles with them later.
    if (_document->HasLivingRenderTree())
    {
      InvalidateStyleAfterStyleSheetChange(styleSheetChange);
    }
  }

  void StyleScope::InvalidateStyleAfterStyleSheetChange(const StyleSheetChange &styleSheetChange) noexcept
  {
    if (_shadowRoot && !_shadowRoot->IsConnected())
    {
      return;
    }

    // The first body or frameset child of the html element.
    auto hasBodyOrFrameset = [&]
    {
      auto isHTMLElement = [](const Element &element, TagName tagName)
      {
        return Is<HTMLElement>(element) && element.TagQualifiedName().TagName() == tagName;
      };
      auto *documentElement = dom::TreeQueries::DocumentElement(*_document);
      if (!documentElement || !isHTMLElement(*documentElement, TagName::html))
      {
        return false;
      }
      for (auto *child = dom::TreeTraversal::FirstElementChild(*documentElement); child;
           child = dom::TreeTraversal::NextElementSibling(*child))
      {
        if (isHTMLElement(*child, TagName::body) || isHTMLElement(*child, TagName::frameset))
        {
          return true;
        }
      }
      return false;
    };

    // If we are already parsing the body and so may have significant amount of elements, put some effort into
    // trying to avoid style recalcs.
    bool invalidateAll = !hasBodyOrFrameset() || _document->HasNodesWithMissingStyle();

    if (styleSheetChange.UpdateType == ResolverUpdateType::Reconstruct || invalidateAll)
    {
      StyleInvalidator::InvalidateAllStyle(*this);
      return;
    }

    StyleInvalidator invalidator(styleSheetChange.AddedSheets, _resolver->MediaQueryEvaluator());
    invalidator.InvalidateStyle(*this);
  }

  StyleScope::StyleSheetChange
    StyleScope::AnalyzeStyleSheetChange(const List<RefPtr<CSSStyleSheet>> &newStylesheets) noexcept
  {
    size_t newStylesheetCount = newStylesheets.size();

    auto *resolver = ResolverIfExists();
    if (!resolver)
    {
      return {ResolverUpdateType::Reconstruct};
    }

    if (resolver->IsSharedBetweenShadowTrees())
    {
      return {ResolverUpdateType::Reconstruct};
    }

    // Find out which stylesheets are new.
    size_t oldStylesheetCount = _styleSheets.ActiveSheets().size();
    if (newStylesheetCount < oldStylesheetCount)
    {
      return {ResolverUpdateType::Reconstruct};
    }

    List<Ref<StyleSheetContents>> addedSheets;
    size_t newIndex = 0;
    for (size_t oldIndex = 0; oldIndex < oldStylesheetCount; ++oldIndex)
    {
      if (newIndex >= newStylesheetCount)
      {
        return {ResolverUpdateType::Reconstruct};
      }

      while (_styleSheets.ActiveSheets()[oldIndex] != newStylesheets[newIndex])
      {
        addedSheets.push_back(ShareRef(newStylesheets[newIndex]->Contents()));
        ++newIndex;
        if (newIndex == newStylesheetCount)
        {
          return {ResolverUpdateType::Reconstruct};
        }
      }
      ++newIndex;
    }
    bool hasInsertions = !addedSheets.empty();
    while (newIndex < newStylesheetCount)
    {
      addedSheets.push_back(ShareRef(newStylesheets[newIndex]->Contents()));
      ++newIndex;
    }

    // If all new sheets were added at the end of the list we can just add them to existing StyleResolver.
    // If there were insertions we need to re-add all the stylesheets so rules are ordered correctly.
    return {hasInsertions ? ResolverUpdateType::Reset : ResolverUpdateType::Additive,
            krys::move(addedSheets)};
  }

  void StyleScope::UpdateResolver(Span<const RefPtr<CSSStyleSheet>> activeStyleSheets,
                                  ResolverUpdateType updateType) noexcept
  {
    if (updateType == ResolverUpdateType::Reconstruct)
    {
      ClearResolver();
      return;
    }

    if (_shadowRoot)
    {
      UnshareShadowTreeResolverBeforeMutation();
    }

    auto isUpdatingStyleResolver = std::exchange(_isUpdatingStyleResolver, true);

    if (updateType == ResolverUpdateType::Reset)
    {
      GetCustomPropertyRegistry().ClearRegisteredFromStylesheets();
      GetCounterStyleRegistry().ClearAuthorCounterStyles();
      _resolver->RuleSets().ResetAuthorRules();
      _resolver->AppendAuthorStyleSheets(activeStyleSheets);
    }
    else
    {
      krys_debug_assert(updateType == ResolverUpdateType::Additive);
      krys_debug_assert(activeStyleSheets.size() >= _styleSheets.ActiveSheets().size());

      auto firstNewIndex = _styleSheets.ActiveSheets().size();
      _resolver->AppendAuthorStyleSheets(activeStyleSheets.subspan(firstNewIndex));
    }

    _isUpdatingStyleResolver = isUpdatingStyleResolver;
  }

  bool StyleScope::ActiveStyleSheetsContains(const CSSStyleSheet &sheet) const noexcept
  {
    return _styleSheets.IsActive(sheet);
  }

  void StyleScope::FlushPendingUpdate() noexcept
  {
    if (_hasDescendantWithPendingUpdate)
    {
      FlushPendingDescendantUpdates();
    }
    if (_pendingUpdate)
    {
      FlushPendingSelfUpdate();
    }
  }

  void StyleScope::FlushPendingSelfUpdate() noexcept
  {
    krys_debug_assert(_pendingUpdate);

    auto updateType = *_pendingUpdate;

    ClearPendingUpdate();

    UpdateActiveStyleSheets(updateType);
  }

  void StyleScope::FlushPendingDescendantUpdates() noexcept
  {
    krys_debug_assert(_hasDescendantWithPendingUpdate);
    krys_debug_assert(!_shadowRoot);
    // Cleared first: an update deferred during style resolution sets it again.
    _hasDescendantWithPendingUpdate = false;
    for (auto &descendantShadowRoot : _document->InDocumentShadowRoots())
    {
      if (descendantShadowRoot)
      {
        descendantShadowRoot->StyleScope().FlushPendingUpdate();
      }
    }
  }

  void StyleScope::ClearPendingUpdate() noexcept
  {
    _pendingUpdate = null;
  }

  void StyleScope::ScheduleUpdate(UpdateType update) noexcept
  {
    if (update == UpdateType::ContentsOrInterpretation)
    {
      // :host and ::slotted rules might go away.
      if (_shadowRoot)
      {
        StyleInvalidator::InvalidateHostAndSlottedStyleIfNeeded(*_shadowRoot);
        UnshareShadowTreeResolverBeforeMutation();
      }

      ClearResolver();

      _matchResultCache = nullptr;
    }

    if (!_pendingUpdate || *_pendingUpdate < update)
    {
      _pendingUpdate = update;
      if (_shadowRoot)
      {
        DocumentScope()._hasDescendantWithPendingUpdate = true;
      }
    }

    if (_isPendingUpdateTaskQueued)
    {
      return;
    }
    _isPendingUpdateTaskQueued = true;
    html::EventLoop::Current().QueueTask(html::TaskSource::DOMManipulation, Document(),
                                         [scope = CreateWeakPtr(this)]
                                         {
                                           if (scope)
                                           {
                                             scope->_isPendingUpdateTaskQueued = false;
                                             scope->FlushPendingUpdate();
                                           }
                                         });
  }

  void StyleScope::DidChangeActiveStyleSheetCandidates() noexcept
  {
    ScheduleUpdate(UpdateType::ActiveSet);
  }

  void StyleScope::DidChangeStyleSheetContents() noexcept
  {
    ScheduleUpdate(UpdateType::ContentsOrInterpretation);
  }

  void StyleScope::DidChangeStyleSheetEnvironment() noexcept
  {
    if (!_shadowRoot)
    {
      for (auto &descendantShadowRoot : _document->InDocumentShadowRoots())
      {
        if (descendantShadowRoot)
        {
          descendantShadowRoot->StyleScope().ScheduleUpdate(UpdateType::ContentsOrInterpretation);
        }
      }

      _document->InvalidateCachedCSSParserContext();
    }

    ScheduleUpdate(UpdateType::ContentsOrInterpretation);
  }

  auto StyleScope::MediaQueryViewportStateForDocument(const web::Document &document) noexcept
    -> MediaQueryViewportState
  {
    // These things affect evaluation of viewport dependent media queries.
    return {document.View()->GetLayoutSize(), document.Frame()->PageZoomFactor(), document.Printing()};
  }

  void StyleScope::EvaluateMediaQueriesForViewportChange() noexcept
  {
    auto viewportState = MediaQueryViewportStateForDocument(*_document);

    if (_viewportStateOnPreviousMediaQueryEvaluation
        && *_viewportStateOnPreviousMediaQueryEvaluation == viewportState)
    {
      return;
    }
    // This doesn't need to be invalidated as any changes to the rules will compute their media queries to
    // correct values.
    _viewportStateOnPreviousMediaQueryEvaluation = viewportState;

    EvaluateMediaQueries();
  }

  void StyleScope::EvaluateMediaQueriesForAccessibilitySettingsChange() noexcept
  {
    EvaluateMediaQueries();
  }

  void StyleScope::EvaluateMediaQueriesForAppearanceChange() noexcept
  {
    EvaluateMediaQueries();
  }

  auto StyleScope::CollectResolverScopes() noexcept -> ResolverScopes
  {
    krys_debug_assert(!_shadowRoot);

    ResolverScopes resolverScopes;

    auto add = [&](StyleResolver &resolver, StyleScope &scope)
    {
      auto it =
        std::ranges::find_if(resolverScopes, [&](auto &entry) { return entry.first.get() == &resolver; });
      if (it == resolverScopes.end())
      {
        resolverScopes.emplace_back(ShareRef(resolver), List<WeakPtr<StyleScope>> {});
        it = std::prev(resolverScopes.end());
      }
      it->second.push_back(CreateWeakPtr(&scope));
    };

    if (auto *resolver = ResolverIfExists())
    {
      add(*resolver, *this);
    }

    for (auto &shadowRoot : _document->InDocumentShadowRoots())
    {
      if (!shadowRoot)
      {
        continue;
      }
      auto &scope = shadowRoot->StyleScope();

      if (auto *resolver = scope.ResolverIfExists())
      {
        add(*resolver, scope);
      }
    }
    return resolverScopes;
  }

  void StyleScope::EvaluateMediaQueries() noexcept
  {
    // A rule set holds the rules whose media queries matched when it was built, so it's built again when a
    // result changes.
    auto resolverScopes = CollectResolverScopes();
    for (auto &[resolver, scopes] : resolverScopes)
    {
      if (!resolver->MediaQueryResultsChanged())
      {
        continue;
      }
      for (auto &scope : scopes)
      {
        if (scope)
        {
          scope->ScheduleUpdate(UpdateType::ContentsOrInterpretation);
        }
      }
    }
  }

  void StyleScope::DidChangeViewportSize() noexcept
  {
    ContainerNode *rootNode = _document;
    if (_shadowRoot)
    {
      rootNode = _shadowRoot;
    }
    else
    {
      if (!_document->HasStyleWithViewportUnits())
      {
        return;
      }

      for (auto &descendantShadowRoot : _document->InDocumentShadowRoots())
      {
        if (descendantShadowRoot && descendantShadowRoot->Mode() != dom::ShadowRootMode::UserAgent)
        {
          descendantShadowRoot->StyleScope().DidChangeViewportSize();
        }
      }
    }

    auto *resolver = ResolverIfExists();
    if (!resolver)
    {
      return;
    }
    resolver->ClearCachedDeclarationsAffectedByViewportUnits();

    if (GetCustomPropertyRegistry().InvalidatePropertiesWithViewportUnits(*_document))
    {
      if (!_shadowRoot)
      {
        if (auto element = _document->DocumentElement())
        {
          element->InvalidateStyleForSubtree();
        }
      }
      return;
    }

    // An element is noted for its pseudo-elements' styles too (nextIncludingPseudo), as they aren't nodes.
    std::erase_if(_elementsWithViewportUnits,
                  [&](const auto &entry)
                  {
                    auto *element = entry.second.get();
                    auto *style = element ? element->BoxStyle() : nullptr;
                    // Those no longer using them, or no longer here, are noted again if they do.
                    if (!style || !UsesViewportUnits(*style) || &ForNode(*element) != this)
                    {
                      return true;
                    }
                    element->InvalidateStyle();
                    return false;
                  });
  }

  bool StyleScope::UsesViewportUnits(const ComputedStyle &style) noexcept
  {
    if (style.UsesViewportUnits())
    {
      return true;
    }
    auto *pseudoStyles = style.CachedPseudoStyles();
    return pseudoStyles
           && std::any_of(pseudoStyles->Styles.begin(), pseudoStyles->Styles.end(),
                          [](const auto &entry) { return entry.second && UsesViewportUnits(*entry.second); });
  }

  void StyleScope::AddElementWithViewportUnits(Element &element) noexcept
  {
    _elementsWithViewportUnits.insert_or_assign(&element, CreateWeakPtr<Element>(&element));
    if (_elementsWithViewportUnits.size() >= _elementsWithViewportUnitsPruneSize)
    {
      std::erase_if(_elementsWithViewportUnits, [](const auto &entry) { return !entry.second.get(); });
      _elementsWithViewportUnitsPruneSize = std::max(64uz, _elementsWithViewportUnits.size() * 2);
    }
  }

  const List<RefPtr<StyleSheet>> &StyleScope::StyleSheetsForStyleSheetList() noexcept
  {
    // FIXME: StyleSheetList content should be updated separately from style resolver updates.
    FlushPendingUpdate();
    return _styleSheets.Sheets();
  }

  StyleScope &StyleScope::DocumentScope() noexcept
  {
    return _document->StyleScope();
  }

  DocumentOrShadowRoot &StyleScope::TreeScope() noexcept
  {
    if (_shadowRoot)
    {
      return *_shadowRoot;
    }
    return *_document;
  }

  const StyleScope *StyleScope::HostScope() const noexcept
  {
    if (!_shadowRoot || !_shadowRoot->Host())
    {
      return nullptr;
    }
    return &ForNode(*_shadowRoot->Host());
  }

  HTMLSlotElement *AssignedSlotForTreeContext(const Element &element, TreeContext treeContext) noexcept
  {
    krys_debug_assert(treeContext >= TreeContext::FirstSlot);
    auto *slot = dom::SlotAlgorithms::GetAssignedSlot(element);
    for (auto scopeDepth = TreeContext::FirstSlot; slot && scopeDepth != treeContext; ++scopeDepth)
    {
      slot = dom::SlotAlgorithms::GetAssignedSlot(*slot);
    }
    return slot;
  }

  Element *HostForTreeContext(const Element &element, TreeContext treeContext) noexcept
  {
    krys_debug_assert(treeContext <= TreeContext::ContainingHost);
    auto *host = dom::TreeTraversal::ShadowHost(element);
    for (auto scopeDepth = TreeContext::ContainingHost; host && scopeDepth != treeContext; --scopeDepth)
    {
      host = dom::TreeTraversal::ShadowHost(*host);
    }
    return host;
  }

  bool StyleScope::InvalidateForLayoutDependencies(LayoutDependencyUpdateContext &context) noexcept
  {
    krys_debug_assert(!_shadowRoot);
    auto *renderView = _document->GetRenderView();
    if (!renderView)
    {
      return false;
    }
    bool didInvalidate =
      _containerSizes.InvalidateResizedContainers(*renderView, context.InvalidatedContainers);
    didInvalidate |=
      _anchorPositioning.InvalidateForMovedAnchors(*renderView, context.InvalidatedAnchorPositioned);
    didInvalidate |= AnchorPositioningTracker::InvalidateForOverflowingBoxes(
      *renderView, context.InvalidatedAnchorPositioned);
    return didInvalidate;
  }
}
