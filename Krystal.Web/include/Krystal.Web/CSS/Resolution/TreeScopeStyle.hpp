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
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorPositioningTracker.hpp"
#include "Krystal.Web/CSS/Conditional/ContainerSizeTracker.hpp"
#include "Krystal.Web/CSS/CSSOM/PendingStyleSheets.hpp"
#include "Krystal.Web/CSS/CSSOM/TreeScopeStyleSheets.hpp"
#include "Krystal.Web/CSS/Shadow/Computed/ScopedName.hpp"
#include "Krystal.Web/CSS/Shadow/ScopeIdentifier.hpp"
#include "Krystal.Web/CSS/Shadow/TreeContext.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"

namespace krys::web
{
  class CSSStyleSheet;
  class Document;
  class DocumentOrShadowRoot;
  class Element;
  class HTMLSlotElement;
  class Node;
  class ProcessingInstruction;
  class ShadowRoot;
  class StyleSheet;
}

namespace krys::web::css
{
  class ComputedStyle;
  class CounterStyleRegistry;
  class CustomPropertyRegistry;
  class MatchResultCache;
  class StyleResolver;
  class StyleSheetContents;

  /// @brief The style of a document or shadow root: its style sheets, the resolver built from them, its
  /// registered custom properties and counter styles, and what invalidates its elements' styles. Changes to
  /// the sheets are applied by a task on the event loop, or sooner when something needs them current.
  class TreeScopeStyle final : public CanMakeWeakPtr<TreeScopeStyle>, public CanMakeCheckedPtr<TreeScopeStyle>
  {
    KRYS_NON_COPY_MOVABLE(TreeScopeStyle);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(TreeScopeStyle);

    /// @brief What a pending update has to do, the larger including the smaller.
    enum class UpdateType : uint8
    {
      /// @brief Collect the sheets again: some were added, removed, enabled or disabled.
      ActiveSet,
      /// @brief Also build the rule sets again: the sheets' rules, or what they mean, changed.
      ContentsOrInterpretation,
    };

    /// @brief How the resolver follows a change to the active sheets.
    enum class ResolverUpdateType : uint8
    {
      /// @brief Drop it, to be built again when needed.
      Reconstruct,
      /// @brief Build its author rules again from all the sheets.
      Reset,
      /// @brief Add the sheets appended after the others.
      Additive,
    };

    struct StyleSheetChange
    {
      ResolverUpdateType UpdateType;
      List<Ref<StyleSheetContents>> AddedSheets;
    };

    /// @brief What shadow trees that share a resolver have in common.
    struct ResolverSharingKey
    {
      List<RefPtr<StyleSheetContents>> Contents;
      bool IsUserAgentShadowTree;

      KRYS_NODISCARD bool operator==(const ResolverSharingKey &) const noexcept = default;
    };

    struct ResolverSharingKeyHash
    {
      KRYS_NODISCARD size_t operator()(const ResolverSharingKey &key) const noexcept;
    };

    /// @brief What viewport-dependent media queries depend on.
    struct MediaQueryViewportState
    {
      SizeI LayoutSize;
      float PageZoom;
      bool IsPrinting;

      KRYS_NODISCARD bool operator==(const MediaQueryViewportState &) const noexcept = default;
    };

  private:
    const ScopeIdentifier _identifier {ScopeIdentifier::Generate()};
    web::Document *_document;
    web::ShadowRoot *_shadowRoot {nullptr};

    TreeScopeStyleSheets _styleSheets;
    PendingStyleSheets _pendingSheets;

    RefPtr<StyleResolver> _resolver;
    /// @brief Whether the resolver is being built or changed, when it mustn't be dropped.
    bool _isUpdatingResolver {false};
    /// @brief The document's resolvers for shadow trees, which those with the same sheets share.
    HashMap<ResolverSharingKey, Ref<StyleResolver>, ResolverSharingKeyHash> _sharedShadowTreeResolvers;

    Maybe<UpdateType> _pendingUpdate;
    bool _hasDescendantWithPendingUpdate {false};
    bool _isPendingUpdateTaskQueued {false};
    bool _usesHasPseudoClass {false};

    const UniquePtr<CustomPropertyRegistry> _customPropertyRegistry;
    const UniquePtr<CounterStyleRegistry> _counterStyleRegistry;
    UniquePtr<MatchResultCache> _matchResultCache;

    Maybe<MediaQueryViewportState> _viewportStateOnPreviousMediaQueryEvaluation;
    /// @brief The elements whose styles were resolved using viewport units, by address; the weak pointer
    /// tells a destroyed element from a new one at the same address. Some may no longer use them or be in the
    /// scope.
    HashMap<Element *, WeakPtr<Element>> _elementsWithViewportUnits;
    /// @brief The size at which to forget the destroyed elements among them.
    size_t _elementsWithViewportUnitsPruneSize {64};

    /// @brief The document's container sizes and anchor positioning, which layout can change; a shadow tree's
    /// scope leaves them empty.
    ContainerSizeTracker _containerSizes;
    AnchorPositioningTracker _anchorPositioning;

  public:
    /// @brief What the invalidations for layout dependencies have already invalidated in one layout.
    struct LayoutDependencyUpdateContext
    {
      HashSet<const Element *> InvalidatedContainers;
      HashSet<const Element *> InvalidatedAnchorPositioned;
    };

    explicit TreeScopeStyle(web::Document &document) noexcept;

    explicit TreeScopeStyle(web::ShadowRoot &shadowRoot) noexcept;

    ~TreeScopeStyle() noexcept;

    /// @brief The scope of the shadow root @p node is in, or else of its document.
    KRYS_NODISCARD static TreeScopeStyle &ForNode(Node &node) noexcept;

    KRYS_NODISCARD static const TreeScopeStyle &ForNode(const Node &node) noexcept;

    /// @brief The scope of the tree @p treeContext names from @p element (its own, its shadow root's, a
    /// host's or a slot's), if any.
    KRYS_NODISCARD static TreeScopeStyle *ForTreeContext(Element &element, TreeContext treeContext) noexcept;

    KRYS_NODISCARD static const TreeScopeStyle *ForTreeContext(const Element &element,
                                                               TreeContext treeContext) noexcept;

    /// @brief Dereferences the tree-scoped name @p reference: calls @p function with the scope it's from,
    /// then with each scope of the hosts above, until it returns a truthy result.
    /// @see https://drafts.csswg.org/css-shadow-1/#shadow-names
    template <typename TFunction>
    KRYS_NODISCARD static auto ResolveTreeScopedReference(const Element &element,
                                                          const computed::ScopedName &reference,
                                                          const TFunction &function) noexcept;

    KRYS_NODISCARD web::Document &Document() noexcept
    {
      return *_document;
    }

    KRYS_NODISCARD const web::Document &Document() const noexcept
    {
      return *_document;
    }

    KRYS_NODISCARD web::ShadowRoot *ShadowRoot() noexcept
    {
      return _shadowRoot;
    }

    KRYS_NODISCARD const web::ShadowRoot *ShadowRoot() const noexcept
    {
      return _shadowRoot;
    }

    KRYS_NODISCARD ScopeIdentifier Identifier() const noexcept
    {
      return _identifier;
    }

    /// @brief The scope of the shadow root's host, or null for a document's scope.
    KRYS_NODISCARD const TreeScopeStyle *HostScope() const noexcept;

    /// @name Style sheets
    /// @{

    /// @brief The sheets whose rules apply, as last collected.
    KRYS_NODISCARD const List<RefPtr<CSSStyleSheet>> &ActiveStyleSheets() const noexcept
    {
      return _styleSheets.ActiveSheets();
    }

    KRYS_NODISCARD bool ActiveStyleSheetsContains(const CSSStyleSheet &sheet) const noexcept;

    /// @brief The sheets `styleSheets` lists, after applying any pending update.
    KRYS_NODISCARD const List<RefPtr<StyleSheet>> &StyleSheetsForStyleSheetList() noexcept;

    void AddStyleSheetOwnerNode(Node &node, bool createdByParser) noexcept;

    void RemoveStyleSheetOwnerNode(Node &node) noexcept;

    void ChangePreferredStyleSheetSetName(const DOMString &name) noexcept;

    /// @brief The tree's top-level sheets that are still loading.
    KRYS_NODISCARD const PendingStyleSheets &PendingSheets() const noexcept
    {
      return _pendingSheets;
    }

    void AddPendingSheet(const Element &element) noexcept;

    void AddPendingSheet(const ProcessingInstruction &processingInstruction) noexcept;

    void RemovePendingSheet(const Element &element) noexcept;

    void RemovePendingSheet(const ProcessingInstruction &processingInstruction) noexcept;

    /// @brief Schedules collecting the sheets again, after one was added, removed, enabled or disabled.
    void DidChangeActiveStyleSheetCandidates() noexcept;

    /// @brief Schedules building the rule sets again, after a sheet's rules changed.
    void DidChangeStyleSheetContents() noexcept;

    /// @brief Schedules building the rule sets of the scope (and, for the document, of its shadow trees)
    /// again, after something that changes what the sheets mean, such as printing.
    void DidChangeStyleSheetEnvironment() noexcept;

    KRYS_NODISCARD bool HasPendingUpdate() const noexcept
    {
      return _pendingUpdate || _hasDescendantWithPendingUpdate;
    }

    /// @brief Applies the scheduled updates of the scope and, for the document, of its shadow trees.
    void FlushPendingUpdate() noexcept;

    /// @}

    /// @name The resolver
    /// @{

    /// @brief The style resolver, built if needed (shared with shadow trees that have the same sheets).
    KRYS_NODISCARD StyleResolver &GetResolver() noexcept;

    KRYS_NODISCARD StyleResolver *ResolverIfExists() noexcept;

    KRYS_NODISCARD const StyleResolver *ResolverIfExists() const noexcept;

    /// @brief Drops the resolver, and what the sheets registered.
    void ClearResolver() noexcept;

    /// @brief Whether the rules ever used `:has()`, which makes invalidation look at more elements.
    KRYS_NODISCARD bool UsesHasPseudoClass() const noexcept
    {
      return _usesHasPseudoClass;
    }

    /// @brief Drops the cached styles of the resolvers of this scope (and, for the document, of its shadow
    /// trees), after a change that can change the styles built from the same declarations.
    void InvalidateMatchedDeclarationsCache() noexcept;

    KRYS_NODISCARD MatchResultCache &GetMatchResultCache() noexcept;

    /// @brief Drops the resolvers and caches of this scope (and, for the document, of its shadow trees).
    void ReleaseMemory() noexcept;

    KRYS_NODISCARD CustomPropertyRegistry &GetCustomPropertyRegistry() noexcept
    {
      return *_customPropertyRegistry;
    }

    KRYS_NODISCARD const CustomPropertyRegistry &GetCustomPropertyRegistry() const noexcept
    {
      return *_customPropertyRegistry;
    }

    KRYS_NODISCARD CounterStyleRegistry &GetCounterStyleRegistry() noexcept
    {
      return *_counterStyleRegistry;
    }

    KRYS_NODISCARD const CounterStyleRegistry &GetCounterStyleRegistry() const noexcept
    {
      return *_counterStyleRegistry;
    }

    /// @}

    /// @name The environment
    /// @{

    /// @brief Rebuilds the rule sets whose media query results changed, if the viewport changed in a way
    /// they can depend on.
    void EvaluateMediaQueriesForViewportChange() noexcept;

    void EvaluateMediaQueriesForAccessibilitySettingsChange() noexcept;

    void EvaluateMediaQueriesForAppearanceChange() noexcept;

    /// @brief Invalidates the styles that use viewport units, after the viewport changed size.
    void DidChangeViewportSize() noexcept;

    /// @brief Notes that @p element, in the scope, has a resolved style that uses viewport units.
    void AddElementWithViewportUnits(Element &element) noexcept;

    /// @brief Whether @p style, or the style of one of its pseudo-elements, uses viewport units.
    /// Pseudo-elements aren't nodes: their styles are in their element's, which is restyled for them.
    KRYS_NODISCARD static bool UsesViewportUnits(const ComputedStyle &style) noexcept;

    /// @brief Invalidates the styles that depend on the last layout.
    /// @return Whether anything was invalidated, so the document needs another style update and layout.
    bool InvalidateForLayoutDependencies(LayoutDependencyUpdateContext &context) noexcept;

    /// @brief The document's anchor positioning state; only the document's scope has one in use.
    KRYS_NODISCARD AnchorPositioningTracker &AnchorPositioning() noexcept
    {
      return _anchorPositioning;
    }

    KRYS_NODISCARD const AnchorPositioningTracker &AnchorPositioning() const noexcept
    {
      return _anchorPositioning;
    }

    /// @}

  private:
    KRYS_NODISCARD TreeScopeStyle &DocumentScope() noexcept;

    KRYS_NODISCARD DocumentOrShadowRoot &TreeScope() noexcept;

    /// @brief Calls @p function with the scope of each of the document's shadow trees, if this is the
    /// document's scope.
    template <typename TFunction>
    void ForEachShadowTreeScope(const TFunction &function) noexcept;

    void ScheduleUpdate(UpdateType update) noexcept;

    void FlushPendingDescendantUpdates() noexcept;

    void UpdateActiveStyleSheets(UpdateType updateType) noexcept;

    KRYS_NODISCARD StyleSheetChange
      AnalyzeStyleSheetChange(const List<RefPtr<CSSStyleSheet>> &newSheets) noexcept;

    void UpdateResolver(Span<const RefPtr<CSSStyleSheet>> activeSheets,
                        ResolverUpdateType updateType) noexcept;

    void InvalidateStyleAfterStyleSheetChange(const StyleSheetChange &change) noexcept;

    void DidRemovePendingSheet() noexcept;

    void CreateDocumentResolver() noexcept;

    void CreateOrFindSharedShadowTreeResolver() noexcept;

    /// @brief Stops sharing the resolver with new shadow trees, before it changes.
    void UnshareShadowTreeResolverBeforeMutation() noexcept;

    KRYS_NODISCARD ResolverSharingKey MakeResolverSharingKey() const noexcept;

    /// @brief Schedules rebuilding the rule sets of the resolvers whose media query results changed.
    void EvaluateMediaQueries() noexcept;
  };

  template <typename TFunction>
  auto TreeScopeStyle::ResolveTreeScopedReference(const Element &element,
                                                  const computed::ScopedName &reference,
                                                  const TFunction &function) noexcept
  {
    using ReturnType = std::invoke_result_t<TFunction, const TreeScopeStyle &, const CSSOMStringAtom &>;

    // "Whenever a tree-scoped reference is dereferenced to find the CSS construct it is referencing, first
    // search only the tree-scoped names associated with the same root as the tree-scoped reference must be
    // searched."
    const auto *scope = TreeScopeStyle::ForTreeContext(element, reference.TreeContext);
    if (!scope)
    {
      return ReturnType {};
    }
    // "If no relevant tree-scoped name is found, and the root is a shadow root, then repeat this search in
    // the root’s host’s node tree."
    for (; scope; scope = scope->HostScope())
    {
      if (auto result = function(*scope, reference.Name))
      {
        return result;
      }
    }
    return ReturnType {};
  }

  /// @return The slot @p treeContext slots up the assignment chain from @p element, if any.
  KRYS_NODISCARD HTMLSlotElement *AssignedSlotForTreeContext(const Element &element,
                                                             TreeContext treeContext) noexcept;

  /// @return The shadow host @p treeContext scopes up from @p element, if any.
  KRYS_NODISCARD Element *HostForTreeContext(const Element &element, TreeContext treeContext) noexcept;
}
