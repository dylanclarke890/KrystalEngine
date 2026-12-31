#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorGeometry.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRegistry.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheet.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/StyleInvalidator.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/MatchResultCache.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/ProcessingInstruction.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/SlotAlgorithms.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include <algorithm>
#include <utility>

namespace krys::web::css
{
  namespace
  {
    /// @brief The most shadow tree resolvers a document keeps for sharing.
    constexpr size_t MaximumSharedResolverCount = 256;

    /// @brief Whether the document element is an HTML `<html>` with a `<body>` or `<frameset>` child yet.
    KRYS_NODISCARD bool HasBodyOrFrameset(const Document &document) noexcept
    {
      auto isHTMLElement = [](const Element &element, TagName tagName)
      {
        return Is<HTMLElement>(element) && element.TagQualifiedName().TagName() == tagName;
      };
      auto *documentElement = dom::TreeQueries::DocumentElement(document);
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
    }
  }

  ScopeIdentifier ScopeIdentifier::Generate() noexcept
  {
    static uint64 next = 0;
    return ScopeIdentifier {++next};
  }

  size_t TreeScopeStyle::ResolverSharingKeyHash::operator()(const ResolverSharingKey &key) const noexcept
  {
    size_t hash = CombineFastHashes(key.IsUserAgentShadowTree, key.Contents.size());
    for (auto &contents : key.Contents)
    {
      hash = CombineFastHashes(hash, contents.get());
    }
    return hash;
  }

  TreeScopeStyle::TreeScopeStyle(web::Document &document) noexcept
      : _document(&document), _customPropertyRegistry(CreateUnique<CustomPropertyRegistry>(*this)),
        _counterStyleRegistry(CreateUnique<CounterStyleRegistry>())
  {
  }

  TreeScopeStyle::TreeScopeStyle(web::ShadowRoot &shadowRoot) noexcept
      : _document(&shadowRoot.NodeDocument()), _shadowRoot(&shadowRoot),
        _customPropertyRegistry(CreateUnique<CustomPropertyRegistry>(*this)),
        _counterStyleRegistry(CreateUnique<CounterStyleRegistry>())
  {
  }

  TreeScopeStyle::~TreeScopeStyle() noexcept
  {
    krys_debug_assert(!_pendingSheets.Any());
  }

  TreeScopeStyle &TreeScopeStyle::ForNode(Node &node) noexcept
  {
    if (auto *shadowRoot = DynamicDowncast<web::ShadowRoot>(dom::TreeQueries::Root(node)))
    {
      return shadowRoot->TreeScopeStyle();
    }
    return node.NodeDocument().TreeScopeStyle();
  }

  const TreeScopeStyle &TreeScopeStyle::ForNode(const Node &node) noexcept
  {
    return ForNode(const_cast<Node &>(node));
  }

  TreeScopeStyle *TreeScopeStyle::ForTreeContext(Element &element, TreeContext treeContext) noexcept
  {
    // A pseudo-element is in its host's trees.
    if (auto *pseudoElement = DynamicDowncast<PseudoElement>(element))
    {
      auto *host = pseudoElement->HostElement();
      return host ? ForTreeContext(*host, treeContext) : nullptr;
    }
    if (treeContext == TreeContext::Element)
    {
      return &ForNode(element);
    }
    if (treeContext == TreeContext::Shadow)
    {
      auto *shadowRoot = dom::TreeTraversal::GetShadowRoot(element);
      return shadowRoot ? &shadowRoot->TreeScopeStyle() : nullptr;
    }
    if (treeContext <= TreeContext::ContainingHost)
    {
      auto *host = HostForTreeContext(element, treeContext);
      return host ? &ForNode(*host) : nullptr;
    }
    auto *slot = AssignedSlotForTreeContext(element, treeContext);
    return slot ? &ForNode(*slot) : nullptr;
  }

  const TreeScopeStyle *TreeScopeStyle::ForTreeContext(const Element &element,
                                                       TreeContext treeContext) noexcept
  {
    return ForTreeContext(const_cast<Element &>(element), treeContext);
  }

  const TreeScopeStyle *TreeScopeStyle::HostScope() const noexcept
  {
    auto *host = _shadowRoot ? _shadowRoot->Host() : nullptr;
    return host ? &ForNode(*host) : nullptr;
  }

  TreeScopeStyle &TreeScopeStyle::DocumentScope() noexcept
  {
    return _document->TreeScopeStyle();
  }

  DocumentOrShadowRoot &TreeScopeStyle::TreeScope() noexcept
  {
    if (_shadowRoot)
    {
      return *_shadowRoot;
    }
    return *_document;
  }

  template <typename TFunction>
  void TreeScopeStyle::ForEachShadowTreeScope(const TFunction &function) noexcept
  {
    if (_shadowRoot)
    {
      return;
    }
    for (auto &shadowRoot : _document->InDocumentShadowRoots())
    {
      if (shadowRoot)
      {
        function(shadowRoot->TreeScopeStyle());
      }
    }
  }

  bool TreeScopeStyle::ActiveStyleSheetsContains(const CSSStyleSheet &sheet) const noexcept
  {
    return _styleSheets.IsActive(sheet);
  }

  const List<RefPtr<StyleSheet>> &TreeScopeStyle::StyleSheetsForStyleSheetList() noexcept
  {
    // FIXME: Collect the listed sheets without applying the whole update, which can rebuild the rule sets.
    FlushPendingUpdate();
    return _styleSheets.Sheets();
  }

  void TreeScopeStyle::AddStyleSheetOwnerNode(Node &node, bool createdByParser) noexcept
  {
    _styleSheets.AddOwnerNode(node, createdByParser);
  }

  void TreeScopeStyle::RemoveStyleSheetOwnerNode(Node &node) noexcept
  {
    if (_styleSheets.RemoveOwnerNode(node))
    {
      DidChangeActiveStyleSheetCandidates();
    }
  }

  void TreeScopeStyle::ChangePreferredStyleSheetSetName(const DOMString &name) noexcept
  {
    if (_styleSheets.ChangePreferredSetName(name))
    {
      DidChangeActiveStyleSheetCandidates();
    }
  }

  void TreeScopeStyle::AddPendingSheet(const Element &element) noexcept
  {
    _pendingSheets.Add(element);
  }

  void TreeScopeStyle::AddPendingSheet(const ProcessingInstruction &processingInstruction) noexcept
  {
    _pendingSheets.Add(processingInstruction);
  }

  void TreeScopeStyle::RemovePendingSheet(const Element &element) noexcept
  {
    KRYS_MAYBE_UNUSED bool wasPending = _pendingSheets.Remove(element);
    krys_debug_assert(wasPending);
    DidRemovePendingSheet();
  }

  void TreeScopeStyle::RemovePendingSheet(const ProcessingInstruction &processingInstruction) noexcept
  {
    KRYS_MAYBE_UNUSED bool wasPending = _pendingSheets.Remove(processingInstruction);
    krys_debug_assert(wasPending);
    DidRemovePendingSheet();
  }

  void TreeScopeStyle::DidRemovePendingSheet() noexcept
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

  void TreeScopeStyle::DidChangeActiveStyleSheetCandidates() noexcept
  {
    ScheduleUpdate(UpdateType::ActiveSet);
  }

  void TreeScopeStyle::DidChangeStyleSheetContents() noexcept
  {
    ScheduleUpdate(UpdateType::ContentsOrInterpretation);
  }

  void TreeScopeStyle::DidChangeStyleSheetEnvironment() noexcept
  {
    ForEachShadowTreeScope([](TreeScopeStyle &scope)
                           { scope.ScheduleUpdate(UpdateType::ContentsOrInterpretation); });
    if (!_shadowRoot)
    {
      _document->InvalidateCachedCSSParserContext();
    }
    ScheduleUpdate(UpdateType::ContentsOrInterpretation);
  }

  void TreeScopeStyle::ScheduleUpdate(UpdateType update) noexcept
  {
    // New rules: the resolver and the cached match results go now, so nothing uses the old ones meanwhile.
    if (update == UpdateType::ContentsOrInterpretation)
    {
      if (_shadowRoot)
      {
        // `:host` and `::slotted()` rules can go, which restyles elements outside the shadow tree.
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
    if (std::exchange(_isPendingUpdateTaskQueued, true))
    {
      return;
    }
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

  void TreeScopeStyle::FlushPendingUpdate() noexcept
  {
    if (_hasDescendantWithPendingUpdate)
    {
      FlushPendingDescendantUpdates();
    }
    if (auto update = std::exchange(_pendingUpdate, null))
    {
      UpdateActiveStyleSheets(*update);
    }
  }

  void TreeScopeStyle::FlushPendingDescendantUpdates() noexcept
  {
    krys_debug_assert(!_shadowRoot);
    // Cleared first: an update deferred during style resolution sets it again.
    _hasDescendantWithPendingUpdate = false;
    ForEachShadowTreeScope([](TreeScopeStyle &scope) { scope.FlushPendingUpdate(); });
  }

  void TreeScopeStyle::UpdateActiveStyleSheets(UpdateType updateType) noexcept
  {
    krys_debug_assert(!_pendingUpdate);
    // The resolver can't change during style resolution or a render tree update: the update waits for the
    // next one, which rebuilds the whole tree.
    if (_document->InStyleRecalc() || _document->InRenderTreeUpdate())
    {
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
    auto change = updateType == UpdateType::ActiveSet ? AnalyzeStyleSheetChange(collection.ActiveSheets)
                                                      : StyleSheetChange {ResolverUpdateType::Reconstruct};
    UpdateResolver(collection.ActiveSheets, change.UpdateType);
    _styleSheets.Commit(krys::move(collection));
    if (_resolver && _resolver->RuleSets().Features().UsesHasPseudoClass())
    {
      _usesHasPseudoClass = true;
    }

    // Nothing is styled without a render tree. The sheets are still kept current: StyleSheets lists them,
    // and a document parsed before it has a frame is styled with them later.
    if (_document->HasLivingRenderTree())
    {
      InvalidateStyleAfterStyleSheetChange(change);
    }
  }

  auto TreeScopeStyle::AnalyzeStyleSheetChange(const List<RefPtr<CSSStyleSheet>> &newSheets) noexcept
    -> StyleSheetChange
  {
    // A shared resolver can't change for one tree; nor can a removed sheet's rules be taken out.
    auto &oldSheets = _styleSheets.ActiveSheets();
    if (!_resolver || _resolver->IsSharedBetweenShadowTrees() || newSheets.size() < oldSheets.size())
    {
      return {ResolverUpdateType::Reconstruct};
    }

    // The old sheets must all still be there, in the same order; the rest are new.
    List<Ref<StyleSheetContents>> addedSheets;
    bool hasInsertions = false;
    size_t newIndex = 0;
    for (auto &oldSheet : oldSheets)
    {
      while (newIndex < newSheets.size() && newSheets[newIndex] != oldSheet)
      {
        addedSheets.push_back(ShareRef(newSheets[newIndex++]->Contents()));
        hasInsertions = true;
      }
      if (newIndex == newSheets.size())
      {
        return {ResolverUpdateType::Reconstruct};
      }
      ++newIndex;
    }
    for (; newIndex < newSheets.size(); ++newIndex)
    {
      addedSheets.push_back(ShareRef(newSheets[newIndex]->Contents()));
    }
    // Sheets appended after the others add their rules to the resolver's; sheets inserted among them change
    // the rules' order, so all are added again.
    return {hasInsertions ? ResolverUpdateType::Reset : ResolverUpdateType::Additive,
            krys::move(addedSheets)};
  }

  void TreeScopeStyle::UpdateResolver(Span<const RefPtr<CSSStyleSheet>> activeSheets,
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

    auto wasUpdatingResolver = std::exchange(_isUpdatingResolver, true);
    if (updateType == ResolverUpdateType::Reset)
    {
      GetCustomPropertyRegistry().ClearRegisteredFromStylesheets();
      GetCounterStyleRegistry().ClearAuthorCounterStyles();
      _resolver->RuleSets().ResetAuthorRules();
      _resolver->AppendAuthorStyleSheets(activeSheets);
    }
    else
    {
      auto oldCount = _styleSheets.ActiveSheets().size();
      krys_debug_assert(activeSheets.size() >= oldCount);
      _resolver->AppendAuthorStyleSheets(activeSheets.subspan(oldCount));
    }
    _isUpdatingResolver = wasUpdatingResolver;
  }

  void TreeScopeStyle::InvalidateStyleAfterStyleSheetChange(const StyleSheetChange &change) noexcept
  {
    if (_shadowRoot && !_shadowRoot->IsConnected())
    {
      return;
    }
    // Before the body is parsed there are few elements, so restyling them all costs less than working out
    // which the new sheets match; the same goes when some are unstyled anyway.
    bool invalidateAll = !HasBodyOrFrameset(*_document) || _document->HasNodesWithMissingStyle();
    if (change.UpdateType == ResolverUpdateType::Reconstruct || invalidateAll)
    {
      StyleInvalidator::InvalidateAllStyle(*this);
      return;
    }
    StyleInvalidator invalidator(change.AddedSheets, _resolver->MediaQueryEvaluator());
    invalidator.InvalidateStyle(*this);
  }

  StyleResolver &TreeScopeStyle::GetResolver() noexcept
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

  StyleResolver *TreeScopeStyle::ResolverIfExists() noexcept
  {
    return _resolver.get();
  }

  const StyleResolver *TreeScopeStyle::ResolverIfExists() const noexcept
  {
    return _resolver.get();
  }

  void TreeScopeStyle::CreateDocumentResolver() noexcept
  {
    krys_debug_assert(!_resolver && !_shadowRoot);
    auto wasUpdatingResolver = std::exchange(_isUpdatingResolver, true);
    _resolver = StyleResolver::Create(*_document, StyleResolver::ScopeType::Document);
    // The sheets' @font-face rules are added as one batch.
    auto &fontSelector = _document->GetFontSelector();
    fontSelector.BuildStarted();
    _resolver->AppendAuthorStyleSheets(_styleSheets.ActiveSheets());
    fontSelector.BuildCompleted();
    _isUpdatingResolver = wasUpdatingResolver;
  }

  void TreeScopeStyle::CreateOrFindSharedShadowTreeResolver() noexcept
  {
    krys_debug_assert(!_resolver && _shadowRoot);
    krys_assert(!_isUpdatingResolver);

    // Shadow trees with the same sheets (as every instance of a component has) share a resolver.
    auto key = MakeResolverSharingKey();
    auto &sharedResolvers = DocumentScope()._sharedShadowTreeResolvers;
    if (auto it = sharedResolvers.find(key); it != sharedResolvers.end())
    {
      _resolver = it->second;
      _resolver->SetSharedBetweenShadowTrees();
      return;
    }

    auto wasUpdatingResolver = std::exchange(_isUpdatingResolver, true);
    _resolver = StyleResolver::Create(*_document, StyleResolver::ScopeType::ShadowTree);
    _resolver->AppendAuthorStyleSheets(_styleSheets.ActiveSheets());
    _isUpdatingResolver = wasUpdatingResolver;

    sharedResolvers.emplace(krys::move(key), ShareRef(*_resolver));
    // Past the limit, an arbitrary one stops being shared; the trees using it keep it.
    if (sharedResolvers.size() > MaximumSharedResolverCount)
    {
      sharedResolvers.erase(sharedResolvers.begin());
    }
  }

  void TreeScopeStyle::UnshareShadowTreeResolverBeforeMutation() noexcept
  {
    krys_debug_assert(_shadowRoot);
    DocumentScope()._sharedShadowTreeResolvers.erase(MakeResolverSharingKey());
  }

  auto TreeScopeStyle::MakeResolverSharingKey() const noexcept -> ResolverSharingKey
  {
    ResolverSharingKey key {.IsUserAgentShadowTree =
                              _shadowRoot && _shadowRoot->Mode() == dom::ShadowRootMode::UserAgent};
    key.Contents.reserve(_styleSheets.ActiveSheets().size());
    for (auto &sheet : _styleSheets.ActiveSheets())
    {
      key.Contents.push_back(ShareRefPtr(&sheet->Contents()));
    }
    return key;
  }

  void TreeScopeStyle::ClearResolver() noexcept
  {
    krys_assert(!_isUpdatingResolver);
    krys_assert(!_document->IsResolvingTreeStyle());
    _resolver = nullptr;
    // What the sheets registered comes back when the resolver is built again.
    GetCustomPropertyRegistry().ClearRegisteredFromStylesheets();
    GetCounterStyleRegistry().ClearAuthorCounterStyles();
  }

  void TreeScopeStyle::InvalidateMatchedDeclarationsCache() noexcept
  {
    ForEachShadowTreeScope([](TreeScopeStyle &scope) { scope.InvalidateMatchedDeclarationsCache(); });
    if (_resolver)
    {
      _resolver->InvalidateMatchedDeclarationsCache();
    }
  }

  MatchResultCache &TreeScopeStyle::GetMatchResultCache() noexcept
  {
    if (!_matchResultCache)
    {
      _matchResultCache = CreateUnique<MatchResultCache>();
    }
    return *_matchResultCache;
  }

  void TreeScopeStyle::ReleaseMemory() noexcept
  {
    ForEachShadowTreeScope([](TreeScopeStyle &scope) { scope.ReleaseMemory(); });
    ClearResolver();
    _sharedShadowTreeResolvers.clear();
    _matchResultCache = nullptr;
  }

  void TreeScopeStyle::EvaluateMediaQueriesForViewportChange() noexcept
  {
    // Only these decide viewport-dependent media queries, so a change that keeps them needs nothing.
    MediaQueryViewportState state {.LayoutSize = _document->View()->GetLayoutSize(),
                                   .PageZoom = _document->Frame()->PageZoomFactor(),
                                   .IsPrinting = _document->Printing()};
    if (_viewportStateOnPreviousMediaQueryEvaluation
        && *_viewportStateOnPreviousMediaQueryEvaluation == state)
    {
      return;
    }
    _viewportStateOnPreviousMediaQueryEvaluation = state;
    EvaluateMediaQueries();
  }

  void TreeScopeStyle::EvaluateMediaQueriesForAccessibilitySettingsChange() noexcept
  {
    EvaluateMediaQueries();
  }

  void TreeScopeStyle::EvaluateMediaQueriesForAppearanceChange() noexcept
  {
    EvaluateMediaQueries();
  }

  void TreeScopeStyle::EvaluateMediaQueries() noexcept
  {
    krys_debug_assert(!_shadowRoot);
    // A rule set holds the rules whose media queries matched when it was built, so it's built again when a
    // result changes. A resolver shared by several trees is evaluated once, for all of them.
    List<Pair<Ref<StyleResolver>, List<WeakPtr<TreeScopeStyle>>>> scopesByResolver;
    auto add = [&](TreeScopeStyle &scope)
    {
      if (!scope._resolver)
      {
        return;
      }
      auto it = std::ranges::find_if(scopesByResolver, [&](const auto &entry)
                                     { return entry.first.get() == scope._resolver.get(); });
      if (it == scopesByResolver.end())
      {
        it = scopesByResolver.emplace(scopesByResolver.end(), ShareRef(*scope._resolver),
                                      List<WeakPtr<TreeScopeStyle>> {});
      }
      it->second.push_back(CreateWeakPtr(&scope));
    };
    add(*this);
    ForEachShadowTreeScope(add);

    for (auto &[resolver, scopes] : scopesByResolver)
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

  void TreeScopeStyle::DidChangeViewportSize() noexcept
  {
    if (!_shadowRoot)
    {
      if (!_document->HasStyleWithViewportUnits())
      {
        return;
      }
      // User agent shadow trees' styles don't use viewport units.
      ForEachShadowTreeScope(
        [](TreeScopeStyle &scope)
        {
          if (scope._shadowRoot->Mode() != dom::ShadowRootMode::UserAgent)
          {
            scope.DidChangeViewportSize();
          }
        });
    }
    if (!_resolver)
    {
      return;
    }
    _resolver->ClearCachedDeclarationsAffectedByViewportUnits();

    // A registered custom property's initial value in viewport units changes every style.
    if (GetCustomPropertyRegistry().InvalidatePropertiesWithViewportUnits(*_document))
    {
      if (auto documentElement = _document->DocumentElement(); documentElement && !_shadowRoot)
      {
        documentElement->InvalidateStyleForSubtree();
      }
      return;
    }

    // Those that no longer use them, or are no longer here, are noted again if they do.
    std::erase_if(_elementsWithViewportUnits,
                  [&](const auto &entry)
                  {
                    auto *element = entry.second.get();
                    auto *style = element ? element->BoxStyle() : nullptr;
                    if (!style || !UsesViewportUnits(*style) || &ForNode(*element) != this)
                    {
                      return true;
                    }
                    element->InvalidateStyle();
                    return false;
                  });
  }

  void TreeScopeStyle::AddElementWithViewportUnits(Element &element) noexcept
  {
    _elementsWithViewportUnits.insert_or_assign(&element, CreateWeakPtr<Element>(&element));
    // The destroyed elements are forgotten once there are twice as many as there were after the last time.
    if (_elementsWithViewportUnits.size() >= _elementsWithViewportUnitsPruneSize)
    {
      std::erase_if(_elementsWithViewportUnits, [](const auto &entry) { return !entry.second.get(); });
      _elementsWithViewportUnitsPruneSize = std::max(64uz, _elementsWithViewportUnits.size() * 2);
    }
  }

  bool TreeScopeStyle::UsesViewportUnits(const ComputedStyle &style) noexcept
  {
    if (style.UsesViewportUnits())
    {
      return true;
    }
    auto *pseudoStyles = style.CachedPseudoStyles();
    return pseudoStyles
           && std::ranges::any_of(pseudoStyles->Styles, [](const auto &entry)
                                  { return entry.second && UsesViewportUnits(*entry.second); });
  }

  bool TreeScopeStyle::InvalidateForLayoutDependencies(LayoutDependencyUpdateContext &context) noexcept
  {
    krys_debug_assert(!_shadowRoot);
    auto *renderView = _document->GetRenderView();
    if (!renderView)
    {
      return false;
    }
    const auto hasAnchored = !_anchorPositioning.AnchorPositionedToAnchorMap().empty();
    if (_document->HasQueryContainers() || hasAnchored || !_document->PositionTryElements().empty())
    {
      _document->View()->UpdateFragmentsForStyle();
    }
    bool didInvalidate =
      _containerSizes.InvalidateResizedContainers(*_document, context.InvalidatedContainers);
    if (UsesBoxLayoutForAnchors(*_document))
    {
      return _anchorPositioning.InvalidateAnchored(*_document, context.InvalidatedAnchorPositioned)
             || didInvalidate;
    }
    didInvalidate |=
      _anchorPositioning.InvalidateForMovedAnchors(*renderView, context.InvalidatedAnchorPositioned);
    didInvalidate |= AnchorPositioningTracker::InvalidateForOverflowingBoxes(
      *renderView, context.InvalidatedAnchorPositioned);
    return didInvalidate;
  }

  HTMLSlotElement *AssignedSlotForTreeContext(const Element &element, TreeContext treeContext) noexcept
  {
    krys_debug_assert(treeContext >= TreeContext::FirstSlot);
    auto *slot = dom::SlotAlgorithms::GetAssignedSlot(element);
    for (auto context = TreeContext::FirstSlot; slot && context != treeContext; ++context)
    {
      slot = dom::SlotAlgorithms::GetAssignedSlot(*slot);
    }
    return slot;
  }

  Element *HostForTreeContext(const Element &element, TreeContext treeContext) noexcept
  {
    krys_debug_assert(treeContext <= TreeContext::ContainingHost);
    auto *host = dom::TreeTraversal::ShadowHost(element);
    for (auto context = TreeContext::ContainingHost; host && context != treeContext; --context)
    {
      host = dom::TreeTraversal::ShadowHost(*host);
    }
    return host;
  }
}
