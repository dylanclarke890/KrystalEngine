#include "Krystal.Web/CSS/Resolution/StyleTreeResolver.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorPositioningTracker.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/AdjustComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/MatchResultCache.hpp"
#include "Krystal.Web/CSS/Resolution/StyleRelations.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/WritingModes/PrincipalWritingMode.hpp"
#include "Krystal.Web/DOM/Internals/Iterators/ComposedTreeIterator.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLMeterElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLProgressElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include <ranges>

namespace krys::web::css
{
  namespace
  {
    /// @brief The deepest an element can be in the render tree; deeper ones aren't styled.
    constexpr uint32 MaximumRenderTreeDepth = 512;

    /// @brief Whether a change from @p existingStyle to @p style changes what font-relative units resolve to.
    KRYS_NODISCARD bool ChangesFontRelativeUnits(const ComputedStyle &style,
                                                 const ComputedStyle *existingStyle) noexcept
    {
      return !existingStyle || !existingStyle->FontCascadeEqual(style)
             || existingStyle->ComputedLineHeight() != style.ComputedLineHeight();
    }

    void MarkStyleResolved(web::Element &element) noexcept
    {
      element.SetHasValidStyle();
      if (auto *before = element.BeforePseudoElement())
      {
        before->SetHasValidStyle();
      }
      if (auto *after = element.AfterPseudoElement())
      {
        after->SetHasValidStyle();
      }
    }

    /// @brief Whether a sheet in the body is still loading at @p element (or, if @p checkDescendants, in its
    /// subtree), which holds up rendering from there on.
    KRYS_NODISCARD bool HasLoadingSheetAt(const TreeScopeStyle &scope, const web::Element &element,
                                          bool checkDescendants) noexcept
    {
      auto &pending = scope.PendingSheets();
      if (!pending.AnyInBody())
      {
        return false;
      }
      if (pending.ContainsInBody(element))
      {
        return true;
      }
      if (!checkDescendants)
      {
        return false;
      }
      for (auto *descendant = dom::TreeQueries::Next(element, &element); descendant;
           descendant = dom::TreeQueries::Next(*descendant, &element))
      {
        if (auto *descendantElement = DynamicDowncast<web::Element>(*descendant);
            descendantElement && pending.ContainsInBody(*descendantElement))
        {
          return true;
        }
      }
      return false;
    }

    /// @brief The style of the anonymous inline a text node in a `display: contents` element is in, when it
    /// differs from its box parent's.
    KRYS_NODISCARD UniquePtr<ComputedStyle>
      InheritedDisplayContentsStyleIfNeeded(const ComputedStyle &parentStyle,
                                            const ComputedStyle *parentBoxStyle) noexcept
    {
      if (parentStyle.Display() != computed::Display::Contents
          || (parentBoxStyle && parentBoxStyle->InheritedEqual(parentStyle)
              && parentBoxStyle->InheritedEqualFastPath(parentStyle)))
      {
        return nullptr;
      }
      auto style = ComputedStyle::CreatePtr();
      Inheritance::Inherit(*style, parentStyle);
      return style;
    }
  }

  StyleTreeResolver::StyleTreeResolver(Document &document, UniquePtr<StyleUpdate> update) noexcept
      : _document(ShareRef(document)), _update(krys::move(update))
  {
  }

  StyleTreeResolver::~StyleTreeResolver() noexcept
  {
    _document->TreeScopeStyle().AnchorPositioning().DidResolveStyle(_document->GetRenderView());
  }

  StyleTreeResolver::Scope::Scope(Document &document, StyleUpdate &update) noexcept
      : Resolver(ShareRef(document.TreeScopeStyle().GetResolver()))
  {
    document.SetIsResolvingTreeStyle(true);
    // Every shadow tree's resolver is built first, so building one never depends on where the walk is.
    for (auto &shadowRoot : document.InDocumentShadowRoots())
    {
      if (shadowRoot)
      {
        (void)shadowRoot->TreeScopeStyle().GetResolver();
      }
    }
    SelectorMatchingState.ContainerQueryEvaluationState.StyleUpdate = ShareCheckedPtr(&update);
  }

  StyleTreeResolver::Scope::Scope(web::ShadowRoot &shadowRoot, Scope &enclosingScope) noexcept
      : Resolver(ShareRef(shadowRoot.TreeScopeStyle().GetResolver())), ShadowRoot(ShareRefPtr(&shadowRoot)),
        EnclosingScope(ShareRefPtr(&enclosingScope))
  {
    SelectorMatchingState.ContainerQueryEvaluationState =
      enclosingScope.SelectorMatchingState.ContainerQueryEvaluationState;
  }

  StyleTreeResolver::Scope::~Scope() noexcept
  {
    if (!ShadowRoot)
    {
      Resolver->Document().SetIsResolvingTreeStyle(false);
    }
  }

  StyleTreeResolver::Parent::Parent(Document &document) noexcept
      : Element(nullptr), Style(*document.InitialContainingBlockStyle())
  {
  }

  StyleTreeResolver::Parent::Parent(web::Element &element, const ComputedStyle &style,
                                    EnumSet<StyleChange> changes,
                                    StyleTreeResolver::DescendantsToResolve descendantsToResolve,
                                    css::IsInDisplayNoneTree isInDisplayNoneTree) noexcept
      : Element(&element), Style(style), Changes(changes), DescendantsToResolve(descendantsToResolve),
        IsInDisplayNoneTree(isInDisplayNoneTree)
  {
  }

  UniquePtr<StyleUpdate> StyleTreeResolver::Resolve() noexcept
  {
    bool isAfterInterleavedLayout = std::exchange(_needsInterleavedLayout, false);
    _didFirstInterleavedLayout = _didFirstInterleavedLayout || isAfterInterleavedLayout;

    auto documentElement = _document->DocumentElement();
    if (!documentElement)
    {
      // The resolver is still built, for what asks about the rules.
      (void)_document->TreeScopeStyle().GetResolver();
      return nullptr;
    }
    if (isAfterInterleavedLayout)
    {
      UpdateAnchorPositioningStatesAfterInterleavedLayout(*_document,
                                                          _treeResolutionState.AnchorPositionedStates);
    }
    if (!documentElement->ChildNeedsStyleRecalc() && !documentElement->NeedsStyleRecalc())
    {
      return krys::move(_update);
    }

    // Nothing is rendered while sheets in the head are loading.
    _didSeePendingStylesheet = _document->TreeScopeStyle().PendingSheets().AnyBeforeBody();
    if (!_update)
    {
      _update = CreateUnique<StyleUpdate>(*_document);
    }
    _scopeStack.push_back(CreateRef<Scope>(*_document, *_update));
    _parentStack.emplace_back(*_document);
    ResolveComposedTree();
    krys_debug_assert(_scopeStack.size() == 1 && _parentStack.size() == 1);
    _parentStack.clear();
    PopScope();

    InvalidateForInterleavedLayout();
    if (!_changedAnchorNames.empty() || _allAnchorNamesInvalid)
    {
      InvalidateForChangedAnchorNames();
    }
    if (_update->Roots().empty())
    {
      return {};
    }

    // Any style change can move anchors, so anchor-positioned boxes get at least one interleaved layout.
    if (!_didFirstInterleavedLayout
        && std::ranges::any_of(_document->TreeScopeStyle().AnchorPositioning().AnchorPositionedToAnchorMap(),
                               [](const auto &entry) { return entry.second.Element.get(); }))
    {
      _needsInterleavedLayout = true;
    }
    PropagatePrincipalWritingMode(*_document, *_update);
    return krys::move(_update);
  }

  void StyleTreeResolver::InvalidateForInterleavedLayout() noexcept
  {
    // Query containers whose contents were skipped get them resolved after layout.
    for (auto &[element, state] : _queryContainerStates)
    {
      if (!std::exchange(state.Invalidated, true))
      {
        element->InvalidateForResumingQueryContainerResolution();
        _needsInterleavedLayout = true;
      }
    }
    // So do anchor-positioned elements whose anchors aren't resolved yet, and boxes still choosing a position
    // option; their styles before this resolution are kept for transitions.
    auto resume = [&](const web::Element &element)
    {
      const_cast<web::Element &>(element).InvalidateForResumingAnchorPositionedElementResolution();
      _needsInterleavedLayout = true;
      SaveBeforeResolutionStyleForInterleaving(element);
    };
    for (auto &[key, state] : _treeResolutionState.AnchorPositionedStates)
    {
      if (state->Stage < AnchorPositionResolutionStage::Resolved)
      {
        resume(*key.first);
      }
    }
    for (auto &[key, options] : _positionOptions)
    {
      if (!options.Chosen)
      {
        krys_debug_assert(key.first);
        resume(*key.first);
      }
    }
  }

  void StyleTreeResolver::ResolveComposedTree() noexcept
  {
    krys_debug_assert(_parentStack.size() == 1 && _scopeStack.size() == 1);
    auto descendants = dom::ComposedTreeDescendants(*_document);
    for (auto it = descendants.begin(); it != descendants.end();)
    {
      PopParentsToDepth(it.Depth());
      auto &node = *it;
      auto &parent = GetParent();
      krys_debug_assert(node.IsConnected());
      krys_debug_assert(dom::TreeTraversal::ContainingShadowRoot(node) == GetScope().ShadowRoot.get());

      if (auto text = ShareRefPtr(DynamicDowncast<Text>(node)))
      {
        // A text node is restyled with its parent, unless its renderer depends on more than that.
        bool isWhitespace = text->ContainsOnlyASCIIWhitespace();
        bool needsUpdate =
          (text->HasInvalidRenderer() && parent.Changes != EnumSet<StyleChange> {StyleChange::Renderer})
          || parent.Style.Display() == computed::Display::Contents
          // FIXME: Only when whether the parent preserves newlines changed.
          || (!text->Renderer() && isWhitespace
              && computed::PreservesNewlines(parent.Style.WhiteSpaceCollapse()));
        if (needsUpdate)
        {
          TextStyleUpdate textUpdate;
          textUpdate.InheritedDisplayContentsStyle =
            InheritedDisplayContentsStyleIfNeeded(parent.Style, ParentBoxStyle());
          _update->AddText(*text, parent.Element, krys::move(textUpdate));
          if (auto *cache = text->NodeDocument().ExistingAXObjectCache())
          {
            cache->OnTextStyleChange(const_cast<Text &>(*text));
          }
        }
        if (!isWhitespace)
        {
          parent.IsPastFirstLine = true;
          parent.IsPastFirstLetter = true;
        }
        text->SetHasValidStyle();
        it.TraverseNextSkippingChildren();
        continue;
      }

      auto &element = Downcast<web::Element>(node);
      if (it.Depth() > MaximumRenderTreeDepth)
      {
        ResetStyleForNonRenderedDescendants(element);
        it.TraverseNextSkippingChildren();
        continue;
      }

      auto *style = ExistingStyle(element);
      EnumSet<StyleChange> changes;
      auto descendantsToResolve = DescendantsToResolve::None;
      if (auto resolutionType =
            DetermineResolutionType(element, style, parent.DescendantsToResolve, parent.Changes))
      {
        element.ResetComputedStyle();
        if (*resolutionType == ResolutionType::Full)
        {
          element.ResetStyleRelations();
        }
        if (element.HasCustomStyleResolveCallbacks())
        {
          element.WillRecalcStyle(parent.Changes);
        }
        auto [update, elementDescendantsToResolve] = ResolveElement(element, style, *resolutionType);
        if (element.HasCustomStyleResolveCallbacks())
        {
          element.DidRecalcStyle(update.Changes);
        }
        if (auto *cache = element.NodeDocument().ExistingAXObjectCache(); cache && !update.Changes.empty())
        {
          cache->OnStyleChange(element, style, update.Style.get());
        }

        style = update.Style.get();
        changes = update.Changes;
        descendantsToResolve = elementDescendantsToResolve;
        if (style || element.HasDisplayNone())
        {
          _update->AddElement(element, parent.Element, krys::move(update));
        }
        if (style && &element == _document->DocumentElement().get())
        {
          _computedDocumentElementStyle = ComputedStyle::ClonePtr(*style);
        }
        MarkStyleResolved(element);
      }
      if (!style)
      {
        ResetStyleForNonRenderedDescendants(element);
      }

      auto queryContainerAction = UpdateStateForQueryContainer(element, style, descendantsToResolve);
      auto anchorPositionedAction = UpdateAnchorPositioningState(element, style);
      ResumeDescendantResolutionIfNeeded(element, changes, descendantsToResolve);

      // Without a box, there's nothing below to style; a query container's or anchor-positioned box's
      // descendants wait for layout.
      bool resolvesChildren = false;
      if (style)
      {
        if (queryContainerAction == LayoutInterleavingAction::SkipDescendants
            || anchorPositionedAction == LayoutInterleavingAction::SkipDescendants)
        {
          DeferDescendantResolution(element, changes, descendantsToResolve);
        }
        else
        {
          resolvesChildren =
            element.ChildNeedsStyleRecalc() || descendantsToResolve != DescendantsToResolve::None;
        }
      }

      if (!_didSeePendingStylesheet)
      {
        _didSeePendingStylesheet = HasLoadingSheetAt(_document->TreeScopeStyle(), element, !resolvesChildren);
      }
      bool isFirstInFlow = !parent.IsPastFirstLine;
      bool isPastFirstLetter = parent.IsPastFirstLetter;
      if (style && computed::GeneratesBox(style->Display()) && IsStyleInFlow(*style))
      {
        parent.IsPastFirstLine = true;
        parent.IsPastFirstLetter |= !IsInlineOnParentsLines(style->Display());
      }
      if (!resolvesChildren)
      {
        it.TraverseNextSkippingChildren();
        continue;
      }

      ResetDescendantStyleRelations(element, descendantsToResolve);
      bool isInDisplayNoneTree =
        parent.IsInDisplayNoneTree == IsInDisplayNoneTree::Yes || style->Display() == computed::Display::None;
      PushParent(element, *style, changes, descendantsToResolve,
                 isInDisplayNoneTree ? IsInDisplayNoneTree::Yes : IsInDisplayNoneTree::No);
      GetParent().IsFirstInFlow = isFirstInFlow;
      if (style->Display() == computed::Display::Contents)
      {
        // Its children are in its parent's flow.
        GetParent().IsPastFirstLine = !isFirstInFlow;
        GetParent().IsPastFirstLetter = isPastFirstLetter;
      }
      it.TraverseNext();
    }
    PopParentsToDepth(1);
  }

  auto StyleTreeResolver::DetermineResolutionType(const web::Element &element,
                                                  const ComputedStyle *existingStyle,
                                                  DescendantsToResolve parentDescendantsToResolve,
                                                  EnumSet<StyleChange> parentChanges) noexcept
    -> Maybe<ResolutionType>
  {
    // ::before and ::after are restyled with their element.
    auto validity = element.StyleValidity();
    for (auto *pseudoElement : {element.BeforePseudoElement(), element.AfterPseudoElement()})
    {
      if (pseudoElement)
      {
        validity = std::max(validity, pseudoElement->StyleValidity());
      }
    }

    // What changed on the element itself, when its parent's change doesn't reach it.
    if (parentDescendantsToResolve == DescendantsToResolve::None)
    {
      if (validity == StyleValidity::AnimationInvalid)
      {
        return ResolutionType::AnimationOnly;
      }
      if (validity == StyleValidity::Valid && element.HasInvalidRenderer())
      {
        return existingStyle ? ResolutionType::RebuildUsingExisting : ResolutionType::Full;
      }
      if (validity == StyleValidity::InlineStyleInvalid && existingStyle)
      {
        return ResolutionType::FullWithMatchResultCache;
      }
    }
    if (validity > StyleValidity::Valid)
    {
      return ResolutionType::Full;
    }

    switch (parentDescendantsToResolve)
    {
      case DescendantsToResolve::None: return null;
      case DescendantsToResolve::RebuildAllUsingExisting:
        return existingStyle ? ResolutionType::RebuildUsingExisting : ResolutionType::Full;
      case DescendantsToResolve::Children:
      {
        // Only fast-path inherited properties changed, and the element can take them without the rest: a
        // non-inherited change matters only to explicitly inherited properties.
        bool canInheritFastPath = !parentChanges.contains(StyleChange::Inherited)
                                  && parentChanges.contains(StyleChange::InheritedFastPath) && existingStyle
                                  && !existingStyle->DisallowsInheritanceFastPath()
                                  && !(parentChanges.contains(StyleChange::NonInherited)
                                       && existingStyle->HasExplicitlyInheritedProperties());
        return canInheritFastPath ? ResolutionType::InheritFastPath : ResolutionType::Full;
      }
      case DescendantsToResolve::All: return ResolutionType::Full;
      case DescendantsToResolve::ChildrenWithExplicitInherit:
        if (!existingStyle || existingStyle->HasExplicitlyInheritedProperties())
        {
          return ResolutionType::Full;
        }
        return null;
    }
    krys_unreachable();
  }

  auto StyleTreeResolver::ResolveElement(web::Element &element, const ComputedStyle *existingStyle,
                                         ResolutionType resolutionType) noexcept
    -> Pair<ElementStyleUpdate, DescendantsToResolve>
  {
    // While a sheet before it is loading, an element that isn't rendered yet stays unstyled.
    if (_didSeePendingStylesheet && !element.RenderOrDisplayContentsStyle()
        && !_document->IsIgnoringPendingStylesheets())
    {
      _document->SetHasNodesWithMissingStyle();
      return {};
    }
    if (resolutionType == ResolutionType::RebuildUsingExisting)
    {
      return {ElementStyleUpdate {ComputedStyle::ClonePtr(*existingStyle), {StyleChange::Renderer}},
              DescendantsToResolve::RebuildAllUsingExisting};
    }

    auto resolutionContext = MakeResolutionContext();
    Styleable styleable {element, null};
    auto resolvedStyle = StyleForStyleable(styleable, resolutionType, resolutionContext, existingStyle);
    UpdateForPositionVisibility(*resolvedStyle.Style, styleable);
    auto update = CreateAnimatedElementUpdate(krys::move(resolvedStyle), styleable, GetParent().Changes,
                                              resolutionContext, GetParent().IsInDisplayNoneTree);
    if (!AffectsRenderedSubtree(element, *update.Style))
    {
      // FIXME: Clear the last style change event style.
      if (update.Style->Display() == computed::Display::None && element.HasDisplayNone())
      {
        return {krys::move(update), DescendantsToResolve::None};
      }
      return {};
    }

    auto descendantsToResolve = ComputeDescendantsToResolve(update, existingStyle, element.StyleValidity());
    bool isDocumentElement = &element == _document->DocumentElement().get();
    // `rem` and `rlh` units are relative to the document element.
    if (isDocumentElement && ChangesFontRelativeUnits(*update.Style, existingStyle))
    {
      GetScope().Resolver->InvalidateMatchedDeclarationsCache();
      descendantsToResolve = DescendantsToResolve::All;
    }
    // The document element's pseudo-elements, resolved below, use its new style for root-relative units.
    SetForScope newDocumentElementStyle(_newDocumentElementStyle,
                                        isDocumentElement ? update.Style.get() : nullptr);

    // FIXME: Resolving style shouldn't change the document; this is for the InternalDocumentTextColor
    // keyword.
    if (&element == _document->Body().get())
    {
      _document->SetTextColor(update.Style->ColorResolvingCurrentColor(PropertyId::Color));
    }

    // What a <select>'s contents match depends on its appearance, so it's known before they're resolved.
    if (auto *select = DynamicDowncast<HTMLSelectElement>(element);
        select
        && select->SetContentsUseBaseAppearance(update.Style->UsedAppearance()
                                                == computed::Appearance::BaseSelect))
    {
      descendantsToResolve = DescendantsToResolve::All;
    }
    // FIXME: These elements' renderers shouldn't depend on their appearance.
    if (auto *htmlElement = DynamicDowncast<HTMLElement>(element);
        htmlElement && existingStyle && update.Style->UsedAppearance() != existingStyle->UsedAppearance()
        && ((Is<HTMLInputElement>(*htmlElement) && Downcast<HTMLInputElement>(*htmlElement).IsSearchField())
            || Is<HTMLMeterElement>(*htmlElement) || Is<HTMLProgressElement>(*htmlElement)
            || Is<HTMLSelectElement>(*htmlElement)))
    {
      update.Changes.Add(StyleChange::Renderer);
      descendantsToResolve = DescendantsToResolve::All;
    }

    // The pseudo-elements' styles are kept in the element's. A changed ::first-line or ::first-letter
    // restyles the descendants it reaches.
    auto resolvePseudoElement = [&](PseudoElementType type)
    {
      PseudoElementIdentifier identifier {type};
      auto *existingPseudoStyle = existingStyle ? existingStyle->GetCachedPseudoStyle(identifier) : nullptr;
      auto pseudoUpdate = ResolvePseudoElement(element, identifier, update, GetParent().IsInDisplayNoneTree,
                                               existingPseudoStyle);
      EnumSet<StyleChange> changes;
      if (pseudoUpdate)
      {
        changes = pseudoUpdate->Changes.empty() ? EnumSet<StyleChange> {}
                                                : EnumSet<StyleChange> {StyleChange::NonInherited};
      }
      else if (existingPseudoStyle)
      {
        // A ::first-letter going away splits the text again.
        changes = type == PseudoElementType::FirstLetter ? EnumSet<StyleChange> {StyleChange::Renderer}
                                                         : EnumSet<StyleChange> {StyleChange::NonInherited};
      }
      update.Changes.Add(changes);
      if (!pseudoUpdate)
      {
        return changes;
      }
      update.RecompositeLayer = update.RecompositeLayer || pseudoUpdate->RecompositeLayer;
      update.Style->AddCachedPseudoStyle(krys::move(pseudoUpdate->Style));
      return pseudoUpdate->Changes;
    };
    if (!resolvePseudoElement(PseudoElementType::FirstLine).empty())
    {
      descendantsToResolve = DescendantsToResolve::All;
    }
    if (!resolvePseudoElement(PseudoElementType::FirstLetter).empty())
    {
      descendantsToResolve = DescendantsToResolve::All;
    }
    for (auto type : {PseudoElementType::Marker, PseudoElementType::Before, PseudoElementType::After,
                      PseudoElementType::Backdrop, PseudoElementType::Checkmark})
    {
      (void)resolvePseudoElement(type);
    }
    if (Is<HTMLSelectElement>(element))
    {
      (void)resolvePseudoElement(PseudoElementType::PickerIcon);
    }
    return {krys::move(update), descendantsToResolve};
  }

  ResolvedStyle StyleTreeResolver::StyleForStyleable(const Styleable &styleable,
                                                     ResolutionType resolutionType,
                                                     const StyleResolutionContext &resolutionContext,
                                                     const ComputedStyle *existingStyle) noexcept
  {
    // Only animations changed: the style before them still holds.
    if (resolutionType == ResolutionType::AnimationOnly && styleable.LastStyleChangeEventStyle()
        && !styleable.HasPropertiesOverridenAfterAnimation())
    {
      return {ComputedStyle::ClonePtr(*styleable.LastStyleChangeEventStyle())};
    }
    auto &element = styleable.Element;
    if (auto optionStyle = TryChoosePositionOption(styleable, resolutionContext))
    {
      return krys::move(*optionStyle);
    }
    // Only fast-path inherited properties changed on the parent: they're copied over.
    if (resolutionType == ResolutionType::InheritFastPath)
    {
      auto style = ComputedStyle::ClonePtr(*existingStyle);
      Inheritance::InheritFastPath(*style, GetParent().Style);
      _document->TreeScopeStyle().GetMatchResultCache().UpdateForInheritFastPath(element, GetParent().Style);
      return {krys::move(style)};
    }

    auto unadjusted = [&]
    {
      if (element.HasCustomStyleResolveCallbacks())
      {
        auto *hostStyle =
          GetScope().ShadowRoot ? _update->ElementStyle(*GetScope().ShadowRoot->Host()) : nullptr;
        if (auto customStyle = element.ResolveCustomStyle(resolutionContext, hostStyle))
        {
          return krys::move(*customStyle);
        }
      }
      // Only the inline style changed: the other declarations matched last time are reused.
      auto &matchResultCache = _document->TreeScopeStyle().GetMatchResultCache();
      if (resolutionType == ResolutionType::FullWithMatchResultCache)
      {
        if (auto cached = matchResultCache.ResultWithCurrentInlineStyle(element))
        {
          auto result = GetScope().Resolver->UnadjustedStyleForCachedMatchResult(element, resolutionContext,
                                                                                 krys::move(*cached));
          MatchResultCache::Update(*cached, *result.Style);
          return result;
        }
      }
      auto result = GetScope().Resolver->UnadjustedStyleForElement(element, resolutionContext);
      matchResultCache.Set(element, result);
      return result;
    }();
    if (unadjusted.Relations)
    {
      CommitRelations(krys::move(unadjusted.Relations), *_update);
    }

    // A style a user agent part builds itself, not from matched rules, is already as it should be.
    auto style = krys::move(unadjusted.Style);
    if (unadjusted.MatchResult)
    {
      AdjustComputedStyle(*style, {.ParentStyle = *resolutionContext.ParentStyle,
                                   .ParentBoxStyle = resolutionContext.ParentBoxStyle,
                                   .Element = &element});
    }
    ResolvedStyle resolved {
      .Style = krys::move(style), .Relations = {}, .MatchResult = krys::move(unadjusted.MatchResult)};
    // Only here are both the old and the new style at hand.
    ForgetLastSuccessfulPositionOptionIfNeeded(styleable, existingStyle, resolved.Style.get());
    GeneratePositionOptionsIfNeeded(resolved, styleable, resolutionContext);
    return resolved;
  }

  auto StyleTreeResolver::ComputeDescendantsToResolve(const ElementStyleUpdate &update,
                                                      const ComputedStyle *existingStyle,
                                                      StyleValidity validity) const noexcept
    -> DescendantsToResolve
  {
    if (GetParent().DescendantsToResolve == DescendantsToResolve::All
        || validity >= StyleValidity::SubtreeInvalid)
    {
      return DescendantsToResolve::All;
    }
    // Any descendant can depend on a changed custom property through a style query.
    if (!update.Changes.empty() && existingStyle)
    {
      auto &names = GetScope().Resolver->RuleSets().CustomPropertyNamesInStyleContainerQueries();
      if (std::ranges::any_of(names, [&](const auto &name)
                              { return !existingStyle->CustomPropertyValueEqual(*update.Style, name); }))
      {
        return DescendantsToResolve::All;
      }
    }
    if (update.Changes.ContainsAny({StyleChange::Container, StyleChange::Renderer}))
    {
      return DescendantsToResolve::All;
    }
    if (update.Changes.ContainsAny(InheritedChanges()))
    {
      return DescendantsToResolve::Children;
    }
    if (update.Changes.contains(StyleChange::NonInherited))
    {
      return DescendantsToResolve::ChildrenWithExplicitInherit;
    }
    krys_debug_assert(update.Changes.empty());
    return DescendantsToResolve::None;
  }

  bool StyleTreeResolver::AffectsRenderedSubtree(web::Element &element,
                                                 const ComputedStyle &newStyle) noexcept
  {
    return newStyle.Display() != computed::Display::None || element.RenderOrDisplayContentsStyle()
           || element.RendererIsNeeded(newStyle);
  }

  void StyleTreeResolver::ResetStyleForNonRenderedDescendants(web::Element &subtreeRoot) noexcept
  {
    // Elements without boxes keep no style; what they're waiting for is cleared instead.
    auto descendants = dom::ComposedTreeDescendants(subtreeRoot);
    for (auto it = descendants.begin(); it != descendants.end();)
    {
      if (auto *element = DynamicDowncast<web::Element>(*it); element && element->NeedsStyleRecalc())
      {
        element->ResetComputedStyle();
        element->ResetStyleRelations();
        element->SetHasValidStyle();
      }
      if (it->ChildNeedsStyleRecalc())
      {
        it->ClearChildNeedsStyleRecalc();
        it.TraverseNext();
      }
      else
      {
        it.TraverseNextSkippingChildren();
      }
    }
    std::erase_if(_positionOptions, [&](const auto &entry)
                  { return entry.first.first->IsComposedTreeDescendantOf(subtreeRoot); });
    subtreeRoot.ClearChildNeedsStyleRecalc();
  }

  void StyleTreeResolver::ResetDescendantStyleRelations(web::Element &element,
                                                        DescendantsToResolve descendantsToResolve) noexcept
  {
    switch (descendantsToResolve)
    {
      case DescendantsToResolve::None:
      case DescendantsToResolve::RebuildAllUsingExisting:
      case DescendantsToResolve::ChildrenWithExplicitInherit: break;
      case DescendantsToResolve::Children:                    element.ResetChildStyleRelations(); break;
      case DescendantsToResolve::All:                         element.ResetAllDescendantStyleRelations(); break;
    }
  }

  const ComputedStyle *StyleTreeResolver::ExistingStyle(const web::Element &element) noexcept
  {
    // The document element's style may have the principal writing mode from <body>, which its descendants
    // mustn't inherit.
    auto *style = element.RenderOrDisplayContentsStyle();
    if (style && &element == _document->DocumentElement().get())
    {
      _computedDocumentElementStyle = StyleWithoutPropagatedWritingMode(*style);
      if (_computedDocumentElementStyle)
      {
        style = _computedDocumentElementStyle.get();
      }
    }
    return style;
  }

  void StyleTreeResolver::PushScope(web::ShadowRoot &shadowRoot) noexcept
  {
    _scopeStack.push_back(CreateRef<Scope>(shadowRoot, GetScope()));
  }

  void StyleTreeResolver::PushEnclosingScope() noexcept
  {
    krys_debug_assert(GetScope().EnclosingScope);
    _scopeStack.push_back(ShareRef(*GetScope().EnclosingScope));
  }

  void StyleTreeResolver::PopScope() noexcept
  {
    _scopeStack.pop_back();
  }

  void StyleTreeResolver::PushParent(web::Element &element, const ComputedStyle &style,
                                     EnumSet<StyleChange> changes, DescendantsToResolve descendantsToResolve,
                                     IsInDisplayNoneTree isInDisplayNoneTree) noexcept
  {
    auto &matchingState = GetScope().SelectorMatchingState;
    matchingState.SelectorFilter.PushParent(element);
    if (style.ContainerType() != computed::ContainerType::Normal)
    {
      matchingState.ContainerQueryEvaluationState.SizeQueryContainers.push_back(
        ShareRef<const web::Element>(element));
    }

    // A shadow host's children are its shadow tree's; a slot's assigned nodes are in the tree around it.
    Parent parent(element, style, changes, descendantsToResolve, isInDisplayNoneTree);
    if (auto *shadowRoot = dom::TreeTraversal::GetShadowRoot(element))
    {
      PushScope(*shadowRoot);
      parent.DidPushScope = true;
    }
    else if (auto *slot = DynamicDowncast<HTMLSlotElement>(element); slot && slot->AssignedNodes())
    {
      PushEnclosingScope();
      parent.DidPushScope = true;
    }
    // Its inside marker or ::before is on its first line.
    auto *before = style.GetCachedPseudoStyle(PseudoElementIdentifier {PseudoElementType::Before});
    bool hasInsideMarker = style.Display() == computed::Display::ListItem
                           && style.ListStylePosition() == computed::ListStylePosition::Inside
                           && (!style.ListStyleType().IsNone() || !style.ListStyleImage().IsNone());
    parent.IsPastFirstLine = hasInsideMarker
                             || (before && before->Content().IsData()
                                 && computed::GeneratesBox(before->Display()) && IsStyleInFlow(*before));
    parent.NeedsUpdateQueryContainerDependentStyle =
      _parentStack.back().NeedsUpdateQueryContainerDependentStyle
      || element.NeedsUpdateQueryContainerDependentStyle();
    element.ClearNeedsUpdateQueryContainerDependentStyle();
    _parentStack.push_back(krys::move(parent));
  }

  void StyleTreeResolver::PopParent() noexcept
  {
    auto &element = *GetParent().Element;
    element.SetHasValidStyle();
    element.ClearChildNeedsStyleRecalc();
    // The after-change style is only needed while the children are resolved.
    // FIXME: Keep it in the parent stack instead.
    if (!element.HasKeyframeEffects(null))
    {
      element.SetLastStyleChangeEventStyle(null, nullptr);
    }
    if (GetParent().DidPushScope)
    {
      PopScope();
    }

    auto &matchingState = GetScope().SelectorMatchingState;
    matchingState.SelectorFilter.PopParent();
    auto &containers = matchingState.ContainerQueryEvaluationState.SizeQueryContainers;
    if (!containers.empty() && containers.back().get() == &element)
    {
      containers.pop_back();
    }
    bool isContents = GetParent().Style.Display() == computed::Display::Contents;
    bool isPastFirstLine = GetParent().IsPastFirstLine;
    bool isPastFirstLetter = GetParent().IsPastFirstLetter;
    _parentStack.pop_back();
    if (isContents)
    {
      GetParent().IsPastFirstLine = isPastFirstLine;
      GetParent().IsPastFirstLetter = isPastFirstLetter;
    }
  }

  void StyleTreeResolver::PopParentsToDepth(uint32 depth) noexcept
  {
    krys_debug_assert(depth && _parentStack.size() >= depth);
    while (_parentStack.size() > depth)
    {
      PopParent();
    }
  }

  StyleResolutionContext StyleTreeResolver::MakeResolutionContext() noexcept
  {
    return {&GetParent().Style, ParentBoxStyle(), DocumentElementStyle(), &GetScope().SelectorMatchingState,
            &_treeResolutionState};
  }

  const ComputedStyle *StyleTreeResolver::DocumentElementStyle() const noexcept
  {
    if (_newDocumentElementStyle)
    {
      return _newDocumentElementStyle;
    }
    if (_computedDocumentElementStyle)
    {
      return _computedDocumentElementStyle.get();
    }
    return _document->DocumentElement()->BoxStyle();
  }

  auto StyleTreeResolver::BoxGeneratingParent() const noexcept -> const Parent *
  {
    // `display: contents` parents generate no box; below `display: none` there's none at all.
    for (auto &parent : _parentStack | std::views::reverse)
    {
      if (parent.Style.Display() == computed::Display::None)
      {
        return nullptr;
      }
      if (parent.Style.Display() != computed::Display::Contents)
      {
        return &parent;
      }
    }
    krys_unreachable();
  }

  const ComputedStyle *StyleTreeResolver::ParentBoxStyle() const noexcept
  {
    auto *parent = BoxGeneratingParent();
    return parent ? &parent->Style : nullptr;
  }

  void StyleTreeResolver::DeferDescendantResolution(web::Element &element, EnumSet<StyleChange> changes,
                                                    DescendantsToResolve descendantsToResolve) noexcept
  {
    _deferredDescendantResolutionStates.emplace(
      ShareRef(element),
      DeferredDescendantResolutionState {.Changes = changes, .DescendantsToResolve = descendantsToResolve});
  }

  void StyleTreeResolver::ResumeDescendantResolutionIfNeeded(
    web::Element &element, EnumSet<StyleChange> &changes, DescendantsToResolve &descendantsToResolve) noexcept
  {
    auto it = _deferredDescendantResolutionStates.find(ShareRef(element));
    if (it == _deferredDescendantResolutionStates.end())
    {
      return;
    }
    changes.Add(it->second.Changes);
    descendantsToResolve = std::max(descendantsToResolve, it->second.DescendantsToResolve);
    _deferredDescendantResolutionStates.erase(it);
  }

  auto StyleTreeResolver::UpdateStateForQueryContainer(web::Element &element, const ComputedStyle *style,
                                                       DescendantsToResolve &descendantsToResolve) noexcept
    -> LayoutInterleavingAction
  {
    if (!style)
    {
      return LayoutInterleavingAction::None;
    }
    // A container already laid out for this resolution has its contents resolved now.
    if (auto it = _queryContainerStates.find(ShareRef(element));
        it != _queryContainerStates.end() && it->second.Invalidated)
    {
      return LayoutInterleavingAction::None;
    }
    auto *existingStyle = element.RenderOrDisplayContentsStyle();
    bool isContainer =
      style->ContainerType() != computed::ContainerType::Normal
      || (existingStyle && existingStyle->ContainerType() != computed::ContainerType::Normal);
    if (!isContainer)
    {
      return LayoutInterleavingAction::None;
    }
    // Queries in font-relative units change with the container's font.
    if (ChangesFontRelativeUnits(*style, existingStyle))
    {
      descendantsToResolve = DescendantsToResolve::All;
    }
    _queryContainerStates.try_emplace(ShareRef(element), QueryContainerState {});
    return LayoutInterleavingAction::SkipDescendants;
  }

  const ComputedStyle *StyleTreeResolver::BeforeResolutionStyle(
    const web::Element &element, const Maybe<PseudoElementIdentifier> &pseudoElementIdentifier) const noexcept
  {
    auto it = _savedBeforeResolutionStylesForInterleaving.find(ShareRef(element));
    const ComputedStyle *style = it != _savedBeforeResolutionStylesForInterleaving.end()
                                   ? it->second.get()
                                   : element.RenderOrDisplayContentsStyle();
    if (!pseudoElementIdentifier || !style)
    {
      return style;
    }
    return style->GetCachedPseudoStyle(*pseudoElementIdentifier);
  }

  void StyleTreeResolver::SaveBeforeResolutionStyleForInterleaving(const web::Element &element) noexcept
  {
    auto [it, isNew] = _savedBeforeResolutionStylesForInterleaving.try_emplace(ShareRef(element));
    if (!isNew)
    {
      return;
    }
    if (auto *style = element.RenderOrDisplayContentsStyle())
    {
      it->second = CreateUnique<ComputedStyle>(ComputedStyle::CloneIncludingPseudoElements(*style));
    }
  }
}
