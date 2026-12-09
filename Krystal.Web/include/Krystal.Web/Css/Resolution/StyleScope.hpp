/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 *           (C) 2001 Dirk Mueller (mueller@kde.org)
 *           (C) 2006 Alexey Proskuryakov (ap@webkit.org)
 * Copyright (C) 2004-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2008, 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 * Copyright (C) 2010 Nokia Corporation and/or its subsidiary(-ies)
 * Copyright (C) 2011 Google Inc. All rights reserved.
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
 *
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/CanMakeCheckedPtr.hpp"
#include "Krystal.Core/Memory/CanMakeWeakPtr.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Css/AnchorPosition/AnchorPositionEvaluator.hpp"
#include "Krystal.Web/Css/Scoping/Computed/ScopedName.hpp"
#include "Krystal.Web/Css/Scoping/ScopeIdentifier.hpp"
#include "Krystal.Web/Css/Scoping/ScopeOrdinal.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include <tuple>

namespace krys::web
{
  class CSSStyleSheet;
  class Document;
  class DocumentOrShadowRoot;
  class Element;
  class HTMLSlotElement;
  class Node;
  class ProcessingInstruction;
  class RenderBoxModelObject;
  class RenderObject;
  class RenderStyle;
  class ShadowRoot;
  class StyleSheet;
}

namespace krys::web::css
{
  class CounterStyleRegistry;
  class StyleSheetContents;
}

namespace krys::web::css
{
  class CustomPropertyRegistry;
  class MatchResultCache;
  class RuleSet;
  class StyleResolver;
  struct Styleable;

  /// @brief The style sheets of a document or shadow root: the nodes that can provide a style sheet (in tree
  /// order), the sheets that are still loading, the preferred style sheet set, and the active style sheets
  /// that result. Changes are batched and applied by a task on the event loop, or when something needs the
  /// up-to-date sheets.
  class StyleScope final : public CanMakeWeakPtr<StyleScope>, public CanMakeCheckedPtr<StyleScope>
  {
    KRYS_NON_COPY_MOVABLE(StyleScope);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(StyleScope);

    enum class UpdateType : uint8
    {
      ActiveSet,
      ContentsOrInterpretation,
    };

    struct ActiveStyleSheetCollection
    {
      List<RefPtr<StyleSheet>> ActiveStyleSheets;
      List<RefPtr<StyleSheet>> StyleSheetsForStyleSheetList;
    };

    enum class ResolverUpdateType : uint8
    {
      Reconstruct,
      Reset,
      Additive,
    };

    struct StyleSheetChange
    {
      ResolverUpdateType UpdateType;
      List<Ref<css::StyleSheetContents>> AddedSheets;
    };

    using ResolverSharingKey = std::tuple<List<RefPtr<css::StyleSheetContents>>, bool, bool>;

    // These things affect evaluation of viewport dependent media queries.
    using MediaQueryViewportState = std::tuple<SizeI, float, bool>;

    using ResolverScopes = List<Pair<Ref<StyleResolver>, List<WeakPtr<StyleScope>>>>;

    struct ResolverSharingKeyHash
    {
      KRYS_NODISCARD size_t operator()(const ResolverSharingKey &key) const noexcept;
    };

  private:
    const ScopeIdentifier _identifier {ScopeIdentifier::Generate()};
    web::Document *_document;
    web::ShadowRoot *_shadowRoot {nullptr};

    RefPtr<StyleResolver> _resolver;

    List<RefPtr<StyleSheet>> _styleSheetsForStyleSheetList;
    List<RefPtr<CSSStyleSheet>> _activeStyleSheets;

    // Track the currently loading top-level stylesheets needed for rendering.
    // Sheets loaded using the @import directive are not included in this count.
    // We use this count of pending sheets to detect when we can begin attaching
    // elements and when it is safe to execute scripts.
    List<WeakPtr<const Element>> _elementsInHeadWithPendingSheets;
    List<WeakPtr<const Element>> _elementsInBodyWithPendingSheets;
    List<WeakPtr<const ProcessingInstruction>> _processingInstructionsWithPendingSheets;

    List<WeakPtr<Node>> _styleSheetCandidateNodes;

    DOMString _preferredStylesheetSetName;

    Maybe<UpdateType> _pendingUpdate;

    bool _hasDescendantWithPendingUpdate {false};
    bool _isPendingUpdateTaskQueued {false};
    bool _usesHasPseudoClass {false};
    bool _isUpdatingStyleResolver {false};

    const UniquePtr<CustomPropertyRegistry> _customPropertyRegistry;
    const UniquePtr<css::CounterStyleRegistry> _counterStyleRegistry;

    HashMap<ResolverSharingKey, Ref<StyleResolver>, ResolverSharingKeyHash> _sharedShadowTreeResolvers;

    Maybe<MediaQueryViewportState> _viewportStateOnPreviousMediaQueryEvaluation;

    /// @brief The elements whose styles were resolved using viewport units, by address; the weak pointer
    /// tells a destroyed element from a new one at the same address. Some may no longer use them or be in the
    /// scope.
    HashMap<Element *, WeakPtr<Element>> _elementsWithViewportUnits;
    /// @brief The size at which to forget the destroyed elements among them.
    size_t _elementsWithViewportUnitsPruneSize {64};

    UniquePtr<MatchResultCache> _matchResultCache;

    // Keyed by address; the weak pointer tells a destroyed container from a new one at the same address.
    HashMap<const Element *, Pair<WeakPtr<const Element>, LayoutSize>> _queryContainerDimensionsOnLastUpdate;

    css::AnchorPositionedToAnchorMap _anchorPositionedToAnchorMap;

    struct AnchorPosition
    {
      LayoutRect AbsoluteRect;
      List<LayoutSize> ContainingBlockSizes;

      KRYS_NODISCARD bool operator==(const AnchorPosition &) const noexcept = default;
    };

    // Keyed by address, like the query containers' dimensions.
    HashMap<const RenderBoxModelObject *, Pair<WeakPtr<const RenderObject>, AnchorPosition>>
      _anchorPositionsOnLastUpdate;

    HashMap<AnchorPositionedKey, size_t, AnchorPositionedKeyHash> _lastSuccessfulPositionOptionIndexes;

  public:
    /// @brief What the invalidations for layout dependencies have already invalidated in one layout.
    struct LayoutDependencyUpdateContext
    {
      HashSet<const Element *> InvalidatedContainers;
      HashSet<const Element *> InvalidatedAnchorPositioned;
    };

    explicit StyleScope(web::Document &document) noexcept;

    explicit StyleScope(web::ShadowRoot &shadowRoot) noexcept;

    ~StyleScope() noexcept;

    KRYS_NODISCARD const List<RefPtr<CSSStyleSheet>> &ActiveStyleSheets() const noexcept
    {
      return _activeStyleSheets;
    }

    KRYS_NODISCARD const List<RefPtr<StyleSheet>> &StyleSheetsForStyleSheetList() noexcept;

    void AddStyleSheetCandidateNode(Node &node, bool createdByParser) noexcept;

    void RemoveStyleSheetCandidateNode(Node &node) noexcept;

    void SetPreferredStylesheetSetName(const DOMString &name) noexcept;

    void AddPendingSheet(const Element &element) noexcept;

    void RemovePendingSheet(const Element &element) noexcept;

    void AddPendingSheet(const ProcessingInstruction &processingInstruction) noexcept;

    void RemovePendingSheet(const ProcessingInstruction &processingInstruction) noexcept;

    KRYS_NODISCARD bool HasPendingSheets() const noexcept;

    KRYS_NODISCARD bool HasPendingSheetsBeforeBody() const noexcept;

    KRYS_NODISCARD bool HasPendingSheetsInBody() const noexcept;

    KRYS_NODISCARD bool HasPendingSheet(const Element &element) const noexcept;

    KRYS_NODISCARD bool HasPendingSheetInBody(const Element &element) const noexcept;

    KRYS_NODISCARD bool HasPendingSheet(const ProcessingInstruction &processingInstruction) const noexcept;

    KRYS_NODISCARD bool ActiveStyleSheetsContains(const CSSStyleSheet &sheet) const noexcept;

    /// @brief Called when some stylesheet becomes newly enabled or disabled.
    void DidChangeActiveStyleSheetCandidates() noexcept;

    /// @brief Called when contents of a stylesheet is mutated.
    void DidChangeStyleSheetContents() noexcept;

    /// @brief Called when the environment where we interpret the stylesheets changes (for example switching
    /// to printing). The change is assumed to potentially affect all author and user stylesheets including
    /// shadow roots.
    void DidChangeStyleSheetEnvironment() noexcept;

    /// @brief Re-evaluates the media queries of the style sheets after the viewport changed, and invalidates
    /// the styles whose rules started or stopped applying.
    void EvaluateMediaQueriesForViewportChange() noexcept;

    void EvaluateMediaQueriesForAccessibilitySettingsChange() noexcept;

    void EvaluateMediaQueriesForAppearanceChange() noexcept;

    /// @brief Invalidates the styles that use viewport units, after the viewport changed size.
    void DidChangeViewportSize() noexcept;

    /// @brief Notes that @p element, in the scope, has a resolved style that uses viewport units.
    void AddElementWithViewportUnits(Element &element) noexcept;

    /// @brief Whether @p style, or the style of one of its pseudo-elements, uses viewport units.
    /// Pseudo-elements aren't nodes: their styles are in their element's, which is restyled for them.
    KRYS_NODISCARD static bool UsesViewportUnits(const RenderStyle &style) noexcept;

    KRYS_NODISCARD bool HasPendingUpdate() const noexcept
    {
      return _pendingUpdate || _hasDescendantWithPendingUpdate;
    }

    void FlushPendingUpdate() noexcept;

    KRYS_NODISCARD bool UsesHasPseudoClass() const noexcept
    {
      return _usesHasPseudoClass;
    }

    /// @brief The style resolver, created if needed (shared with shadow trees that have the same style
    /// sheets).
    KRYS_NODISCARD StyleResolver &GetResolver() noexcept;

    /// @brief The style resolver, if one has been created.
    KRYS_NODISCARD StyleResolver *ResolverIfExists() noexcept;

    KRYS_NODISCARD const StyleResolver *ResolverIfExists() const noexcept;

    void ClearResolver() noexcept;

    /// @brief Drops the cached styles of the resolvers of this scope (and, for the document, of its shadow
    /// trees), after a change that can change the styles built from the same declarations.
    void InvalidateMatchedDeclarationsCache() noexcept;

    KRYS_NODISCARD MatchResultCache &GetMatchResultCache() noexcept;

    void ReleaseMemory() noexcept;

    KRYS_NODISCARD const CustomPropertyRegistry &GetCustomPropertyRegistry() const noexcept
    {
      return *_customPropertyRegistry;
    }

    KRYS_NODISCARD CustomPropertyRegistry &GetCustomPropertyRegistry() noexcept
    {
      return *_customPropertyRegistry;
    }

    KRYS_NODISCARD const css::CounterStyleRegistry &GetCounterStyleRegistry() const noexcept
    {
      return *_counterStyleRegistry;
    }

    KRYS_NODISCARD css::CounterStyleRegistry &GetCounterStyleRegistry() noexcept
    {
      return *_counterStyleRegistry;
    }

    KRYS_NODISCARD const web::Document &Document() const noexcept
    {
      return *_document;
    }

    KRYS_NODISCARD web::Document &Document() noexcept
    {
      return *_document;
    }

    KRYS_NODISCARD const web::ShadowRoot *ShadowRoot() const noexcept
    {
      return _shadowRoot;
    }

    KRYS_NODISCARD web::ShadowRoot *ShadowRoot() noexcept
    {
      return _shadowRoot;
    }

    KRYS_NODISCARD ScopeIdentifier Identifier() const noexcept
    {
      return _identifier;
    }

    /// @brief The scope of the shadow root's host, or null for a document's scope.
    KRYS_NODISCARD const StyleScope *HostScope() const noexcept;

    /// @brief The scope of the shadow root `node` is in, or else of its document.
    KRYS_NODISCARD static StyleScope &ForNode(Node &node) noexcept;

    KRYS_NODISCARD static const StyleScope &ForNode(const Node &node) noexcept;

    /// @brief The scope @p ordinal names from @p element (its own, its shadow root's, a host's or a slot's),
    /// if any.
    KRYS_NODISCARD static StyleScope *ForOrdinal(Element &element, ScopeOrdinal ordinal) noexcept;

    KRYS_NODISCARD static const StyleScope *ForOrdinal(const Element &element, ScopeOrdinal ordinal) noexcept;

    /// @brief Dereferences the tree-scoped name @p reference: calls @p function with the scope it's from,
    /// then with each scope of the hosts above, until it returns a truthy result.
    /// @see https://drafts.csswg.org/css-scoping-1/#shadow-names
    template <typename TFunction>
    KRYS_NODISCARD static auto ResolveTreeScopedReference(const Element &element,
                                                          const css::computed::ScopedName &reference,
                                                          const TFunction &function) noexcept;

    /// @brief Invalidates the styles that depend on the last layout.
    /// @return Whether anything was invalidated, so the document needs another style update and layout.
    bool InvalidateForLayoutDependencies(LayoutDependencyUpdateContext &context) noexcept;

    /// @brief The anchors each anchor-positioned element was last resolved against.
    KRYS_NODISCARD css::AnchorPositionedToAnchorMap &AnchorPositionedToAnchorMap() noexcept
    {
      return _anchorPositionedToAnchorMap;
    }

    KRYS_NODISCARD const css::AnchorPositionedToAnchorMap &AnchorPositionedToAnchorMap() const noexcept
    {
      return _anchorPositionedToAnchorMap;
    }

    void UpdateAnchorPositioningStateAfterStyleResolution() noexcept;

    /// @brief The index of the position option @p styleable last chose, from the last rendering update.
    /// @see https://drafts.csswg.org/css-anchor-position-1/#last-successful-position-option
    KRYS_NODISCARD Maybe<size_t>
      LastSuccessfulPositionOptionIndexFor(const Styleable &styleable) const noexcept;

    void SetLastSuccessfulPositionOptionIndexMap(
      HashMap<AnchorPositionedKey, size_t, AnchorPositionedKeyHash> &&map) noexcept;

    void ForgetLastSuccessfulPositionOptionIndex(const Styleable &styleable) noexcept;

  private:
    bool InvalidateForContainerDependencies(LayoutDependencyUpdateContext &context) noexcept;

    bool InvalidateForAnchorDependencies(LayoutDependencyUpdateContext &context) noexcept;

    bool InvalidateForPositionTryFallbacks(LayoutDependencyUpdateContext &context) noexcept;

    KRYS_NODISCARD StyleScope &DocumentScope() noexcept;

    KRYS_NODISCARD DocumentOrShadowRoot &TreeScope() noexcept;

    void DidRemovePendingStylesheet() noexcept;

    void UpdateActiveStyleSheets(UpdateType updateType) noexcept;

    KRYS_NODISCARD StyleSheetChange
      AnalyzeStyleSheetChange(const List<RefPtr<CSSStyleSheet>> &newStylesheets) noexcept;

    void InvalidateStyleAfterStyleSheetChange(const StyleSheetChange &styleSheetChange) noexcept;

    void UpdateResolver(Span<const RefPtr<CSSStyleSheet>> activeStyleSheets,
                        ResolverUpdateType updateType) noexcept;

    void CreateDocumentResolver() noexcept;

    void CreateOrFindSharedShadowTreeResolver() noexcept;

    void UnshareShadowTreeResolverBeforeMutation() noexcept;

    KRYS_NODISCARD ResolverSharingKey MakeResolverSharingKey() noexcept;

    KRYS_NODISCARD bool IsForUserAgentShadowTree() const noexcept;

    void ScheduleUpdate(UpdateType update) noexcept;

    void FlushPendingSelfUpdate() noexcept;

    void FlushPendingDescendantUpdates() noexcept;

    void ClearPendingUpdate() noexcept;

    KRYS_NODISCARD ActiveStyleSheetCollection CollectActiveStyleSheets() noexcept;

    KRYS_NODISCARD ResolverScopes CollectResolverScopes() noexcept;

    template <typename TFunction>
    void EvaluateMediaQueries(TFunction testFunction) noexcept;

    KRYS_NODISCARD static MediaQueryViewportState
      MediaQueryViewportStateForDocument(const web::Document &document) noexcept;
  };

  template <typename TFunction>
  auto StyleScope::ResolveTreeScopedReference(const Element &element,
                                              const css::computed::ScopedName &reference,
                                              const TFunction &function) noexcept
  {
    using ReturnType = std::invoke_result_t<TFunction, const StyleScope &, const CSSOMStringAtom &>;

    // https://drafts.csswg.org/css-scoping-1/#shadow-names
    // "Whenever a tree-scoped reference is dereferenced to find the CSS construct it is referencing, first
    // search only the tree-scoped names associated with the same root as the tree-scoped reference must be
    // searched."
    const auto *firstScope = StyleScope::ForOrdinal(element, reference.ScopeOrdinal);
    if (!firstScope)
    {
      return ReturnType {};
    }

    if (auto result = function(*firstScope, reference.Name))
    {
      return result;
    }

    // "If no relevant tree-scoped name is found, and the root is a shadow root, then repeat this search in
    // the root’s host’s node tree."
    for (const auto *hostScope = firstScope->HostScope(); hostScope; hostScope = hostScope->HostScope())
    {
      if (auto result = function(*hostScope, reference.Name))
      {
        return result;
      }
    }

    return ReturnType {};
  }

  /// @return The slot @p scopeOrdinal slots up the assignment chain from @p element, if any.
  KRYS_NODISCARD HTMLSlotElement *AssignedSlotForScopeOrdinal(const Element &element,
                                                              ScopeOrdinal scopeOrdinal) noexcept;

  /// @return The shadow host @p scopeOrdinal scopes up from @p element, if any.
  KRYS_NODISCARD Element *HostForScopeOrdinal(const Element &element, ScopeOrdinal scopeOrdinal) noexcept;
}
