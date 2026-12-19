/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 *           (C) 2001 Peter Kelly (pmk@post.com)
 *           (C) 2001 Dirk Mueller (mueller@kde.org)
 *           (C) 2007 David Smith (catfish.man@gmail.com)
 * Copyright (C) 2004-2025 Apple Inc. All rights reserved.
 *           (C) 2007 Eric Seidel (eric@webkit.org)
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

#include "Krystal.Web/CSS/Resolution/StyleTreeResolver.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/Animation/KeyframeEffectStack.hpp"
#include "Krystal.Web/Animation/Timelines/DocumentTimeline.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryOrder.hpp"
#include "Krystal.Web/CSS/AnchorPosition/DefaultAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionFallbackSelection.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionTryRule.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionVisibilityChecks.hpp"
#include "Krystal.Web/CSS/Animations/CSSAnimationUpdates.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/AdjustComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/Contain/Used/Contain.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/MatchResultCache.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/Resolution/StyleRelations.hpp"
#include "Krystal.Web/CSS/Resolution/StyleScope.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ScrollAnimationsQueries.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/CSSTimelineUpdates.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/StyleOriginatedTimelinesController.hpp"
#include "Krystal.Web/CSS/Transitions/CSSTransitionUpdates.hpp"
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
#include "Krystal.Web/Rendering/PositionedLayoutConstraints.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include <ranges>

namespace krys::web::css
{
  // The maximum depth of the render tree; deeper elements aren't styled.
  constexpr static uint32 DefaultMaximumRenderTreeDepth = 512;

  StyleTreeResolver::StyleTreeResolver(Document &document, UniquePtr<StyleUpdate> update) noexcept
      : _document(ShareRef(document)), _update(krys::move(update))
  {
  }

  StyleTreeResolver::~StyleTreeResolver() noexcept
  {
    _document->StyleScope().AnchorPositioning().DidResolveStyle(_document->GetRenderView());
  }

  StyleTreeResolver::Scope::Scope(Document &document, StyleUpdate &update) noexcept
      : Resolver(ShareRef(document.StyleScope().GetResolver()))
  {
    document.SetIsResolvingTreeStyle(true);

    // Ensure all shadow tree resolvers exist so their construction doesn't depend on traversal.
    for (auto &shadowRoot : document.InDocumentShadowRoots())
    {
      if (shadowRoot)
      {
        (void)shadowRoot->StyleScope().GetResolver();
      }
    }

    SelectorMatchingState.ContainerQueryEvaluationState.StyleUpdate = ShareCheckedPtr(&update);
  }

  StyleTreeResolver::Scope::Scope(web::ShadowRoot &shadowRoot, Scope &enclosingScope) noexcept
      : Resolver(ShareRef(shadowRoot.StyleScope().GetResolver())), ShadowRoot(ShareRefPtr(&shadowRoot)),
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

  // Takes an old style (from previous style resolution) and new style (from current style resolution),
  // determine if the last successful position option should be invalidated. This follows the criterias in the
  // @see https://drafts.csswg.org/css-anchor-position-1/#last-successful-position-option
  static bool ShouldInvalidateLastSuccessfulPositionOptionIndex(const ComputedStyle *oldStyle,
                                                                const ComputedStyle *newStyle) noexcept
  {
    if (oldStyle && newStyle)
    {
      if (oldStyle->PositionTryFallbacks() != newStyle->PositionTryFallbacks())
      {
        return true;
      }

      if (oldStyle->PositionTryOrder() != newStyle->PositionTryOrder())
      {
        return true;
      }

      // FIXME: add missing invalidation criterias in the spec.
    }

    return false;
  }

  ResolvedStyle StyleTreeResolver::StyleForStyleable(const Styleable &styleable,
                                                     ResolutionType resolutionType,
                                                     const StyleResolutionContext &resolutionContext,
                                                     const ComputedStyle *existingStyle) noexcept
  {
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

    if (resolutionType == ResolutionType::InheritFastPath)
    {
      // If the only reason we are computing the style is that some parent inherited properties changed, we
      // can just copy them.
      auto style = ComputedStyle::ClonePtr(*existingStyle);
      Inheritance::InheritFastPath(*style, GetParent().Style);
      _document->StyleScope().GetMatchResultCache().UpdateForInheritFastPath(element, GetParent().Style);
      return {krys::move(style)};
    }

    auto unadjustedStyle = [&]
    {
      if (element.HasCustomStyleResolveCallbacks())
      {
        auto *shadowHostStyle =
          GetScope().ShadowRoot ? _update->ElementStyle(*GetScope().ShadowRoot->Host()) : nullptr;
        if (auto customStyle = element.ResolveCustomStyle(resolutionContext, shadowHostStyle))
        {
          return krys::move(*customStyle);
        }
      }

      if (resolutionType == ResolutionType::FullWithMatchResultCache)
      {
        if (auto cachedResult =
              _document->StyleScope().GetMatchResultCache().ResultWithCurrentInlineStyle(element))
        {
          auto result = GetScope().Resolver->UnadjustedStyleForCachedMatchResult(element, resolutionContext,
                                                                                 krys::move(*cachedResult));
          MatchResultCache::Update(*cachedResult, *result.Style);
          return result;
        }
      }
      auto result = GetScope().Resolver->UnadjustedStyleForElement(element, resolutionContext);
      _document->StyleScope().GetMatchResultCache().Set(element, result);
      return result;
    }();

    if (unadjustedStyle.Relations)
    {
      CommitRelations(krys::move(unadjustedStyle.Relations), *_update);
    }

    auto style = krys::move(unadjustedStyle.Style);

    // Fully custom styles in UA shadow trees that don't originate from selector matching don't need
    // adjusting.
    if (unadjustedStyle.MatchResult)
    {
      AdjustComputedStyle(*style, {.ParentStyle = *resolutionContext.ParentStyle,
                                   .ParentBoxStyle = resolutionContext.ParentBoxStyle,
                                   .Element = &element});
    }

    ResolvedStyle resolvedStyle {
      .Style = krys::move(style), .Relations = {}, .MatchResult = krys::move(unadjustedStyle.MatchResult)};

    // Invalidate the last successful position option here. This is the only place where we have access to the
    // old and new style, and hence we could determine whether the style changes enough to invalidate.
    if (ShouldInvalidateLastSuccessfulPositionOptionIndex(existingStyle, resolvedStyle.Style.get()))
    {
      _document->StyleScope().AnchorPositioning().ForgetLastSuccessfulPositionOptionIndex(styleable);
    }

    GeneratePositionOptionsIfNeeded(resolvedStyle, styleable, resolutionContext);

    return resolvedStyle;
  }

  void StyleTreeResolver::ResetStyleForNonRenderedDescendants(web::Element &subtreeRoot) noexcept
  {
    auto descendants = dom::ComposedTreeDescendants(subtreeRoot);
    for (auto it = descendants.begin(); it != descendants.end();)
    {
      if (auto *element = DynamicDowncast<web::Element>(*it))
      {
        if (element->NeedsStyleRecalc())
        {
          element->ResetComputedStyle();
          element->ResetStyleRelations();
          element->SetHasValidStyle();
        }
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

    auto nonRenderedElementsWithPositionOptions = [&]
    {
      List<RefPtr<const web::Element>> result;
      for (const auto &[styleable, options] : _positionOptions)
      {
        if (styleable.first->IsComposedTreeDescendantOf(subtreeRoot))
        {
          result.push_back(styleable.first);
        }
      }

      return result;
    }();

    std::erase_if(_positionOptions, [&nonRenderedElementsWithPositionOptions](const auto &kv)
                  { return std::ranges::contains(nonRenderedElementsWithPositionOptions, kv.first.first); });

    subtreeRoot.ClearChildNeedsStyleRecalc();
  }

  static bool AffectsRenderedSubtree(web::Element &element, const ComputedStyle &newStyle) noexcept
  {
    if (newStyle.Display() != computed::Display::None)
    {
      return true;
    }
    if (element.RenderOrDisplayContentsStyle())
    {
      return true;
    }
    if (element.RendererIsNeeded(newStyle))
    {
      return true;
    }
    return false;
  }

  auto StyleTreeResolver::ComputeDescendantsToResolve(const ElementStyleUpdate &update,
                                                      const ComputedStyle *existingStyle,
                                                      StyleValidity validity) const noexcept
    -> DescendantsToResolve
  {
    if (GetParent().DescendantsToResolve == DescendantsToResolve::All)
    {
      return DescendantsToResolve::All;
    }
    if (validity >= StyleValidity::SubtreeInvalid)
    {
      return DescendantsToResolve::All;
    }

    if (!update.Changes.empty() && existingStyle)
    {
      auto customPropertyInStyleContainerQueryChanged = [&]
      {
        auto &namesInQueries = GetScope().Resolver->RuleSets().CustomPropertyNamesInStyleContainerQueries();
        for (auto &name : namesInQueries)
        {
          // Any descendant may depend on this changed custom property via a style query.
          if (!existingStyle->CustomPropertyValueEqual(*update.Style, name))
          {
            return true;
          }
        }
        return false;
      }();
      if (customPropertyInStyleContainerQueryChanged)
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

  static bool StyleChangeAffectsRelativeUnits(const ComputedStyle &style,
                                              const ComputedStyle *existingStyle) noexcept
  {
    if (!existingStyle)
    {
      return true;
    }
    return !existingStyle->FontCascadeEqual(style)
           || existingStyle->ComputedLineHeight() != style.ComputedLineHeight();
  }

  auto StyleTreeResolver::ResolveElement(web::Element &element, const ComputedStyle *existingStyle,
                                         ResolutionType resolutionType) noexcept
    -> Pair<ElementStyleUpdate, DescendantsToResolve>
  {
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
    if (isDocumentElement)
    {
      if (StyleChangeAffectsRelativeUnits(*update.Style, existingStyle))
      {
        // "rem" units are relative to the document element's font size so we need to recompute everything.
        GetScope().Resolver->InvalidateMatchedDeclarationsCache();
        descendantsToResolve = DescendantsToResolve::All;
      }
    }

    // The root's pseudo-elements, resolved below, use its new style for root-relative units.
    SetForScope newDocumentElementStyle(_newDocumentElementStyle,
                                        isDocumentElement ? update.Style.get() : nullptr);

    // This is needed for resolving color:-webkit-text for subsequent elements.
    // FIXME: We shouldn't mutate document when resolving style.
    if (&element == _document->Body().get())
    {
      _document->SetTextColor(update.Style->ColorResolvingCurrentColor(PropertyId::Color));
    }

    // What the contents of a select match depends on its appearance, so it's known before they're resolved.
    if (auto *select = DynamicDowncast<HTMLSelectElement>(element);
        select
        && select->SetContentsUseBaseAppearance(update.Style->UsedAppearance()
                                                == computed::Appearance::BaseSelect))
    {
      descendantsToResolve = DescendantsToResolve::All;
    }

    // FIXME: These elements should not change renderer based on appearance property.
    if (auto *htmlElement = DynamicDowncast<HTMLElement>(element);
        htmlElement
        && ((Is<HTMLInputElement>(*htmlElement) && Downcast<HTMLInputElement>(*htmlElement).IsSearchField())
            || Is<HTMLMeterElement>(*htmlElement) || Is<HTMLProgressElement>(*htmlElement)
            || Is<HTMLSelectElement>(*htmlElement)))
    {
      if (existingStyle && update.Style->UsedAppearance() != existingStyle->UsedAppearance())
      {
        update.Changes.Add(StyleChange::Renderer);
        descendantsToResolve = DescendantsToResolve::All;
      }
    }

    auto resolveAndAddPseudoElementStyle = [&](const PseudoElementIdentifier &pseudoElementIdentifier)
    {
      const ComputedStyle *existingPseudoStyle =
        existingStyle ? existingStyle->GetCachedPseudoStyle(pseudoElementIdentifier) : nullptr;
      auto pseudoElementUpdate = ResolvePseudoElement(element, pseudoElementIdentifier, update,
                                                      GetParent().IsInDisplayNoneTree, existingPseudoStyle);

      auto pseudoElementChanges = [&]() -> EnumSet<StyleChange>
      {
        if (pseudoElementUpdate)
        {
          if (pseudoElementUpdate->Changes.empty())
          {
            return {};
          }
          return {StyleChange::NonInherited};
        }
        if (!existingStyle || !existingStyle->GetCachedPseudoStyle(pseudoElementIdentifier))
        {
          return {};
        }
        // If ::first-letter goes aways rebuild the renderers.
        if (pseudoElementIdentifier.Type == css::PseudoElementType::FirstLetter)
        {
          return {StyleChange::Renderer};
        }
        return {StyleChange::NonInherited};
      }();
      update.Changes.Add(pseudoElementChanges);
      if (!pseudoElementUpdate)
      {
        return pseudoElementChanges;
      }
      if (pseudoElementUpdate->RecompositeLayer)
      {
        update.RecompositeLayer = true;
      }
      update.Style->AddCachedPseudoStyle(krys::move(pseudoElementUpdate->Style));
      return pseudoElementUpdate->Changes;
    };

    if (!resolveAndAddPseudoElementStyle({css::PseudoElementType::FirstLine}).empty())
    {
      descendantsToResolve = DescendantsToResolve::All;
    }
    if (!resolveAndAddPseudoElementStyle({css::PseudoElementType::FirstLetter}).empty())
    {
      descendantsToResolve = DescendantsToResolve::All;
    }

    (void)resolveAndAddPseudoElementStyle({css::PseudoElementType::Marker});
    (void)resolveAndAddPseudoElementStyle({css::PseudoElementType::Before});
    (void)resolveAndAddPseudoElementStyle({css::PseudoElementType::After});
    (void)resolveAndAddPseudoElementStyle({css::PseudoElementType::Backdrop});
    (void)resolveAndAddPseudoElementStyle({css::PseudoElementType::Checkmark});
    if (Is<HTMLSelectElement>(element))
    {
      (void)resolveAndAddPseudoElementStyle({css::PseudoElementType::PickerIcon});
    }

    return {krys::move(update), descendantsToResolve};
  }

  Maybe<ElementStyleUpdate> StyleTreeResolver::ResolvePseudoElement(
    web::Element &element, const PseudoElementIdentifier &pseudoElementIdentifier,
    const ElementStyleUpdate &elementUpdate, IsInDisplayNoneTree isInDisplayNoneTree,
    const ComputedStyle *existingStyle) noexcept
  {
    if (elementUpdate.Style->Display() == computed::Display::None)
    {
      return null;
    }

    if (pseudoElementIdentifier.Type == css::PseudoElementType::Backdrop && !element.IsInTopLayer())
    {
      return null;
    }
    if (pseudoElementIdentifier.Type == css::PseudoElementType::Marker
        && elementUpdate.Style->Display() != computed::Display::ListItem)
    {
      return null;
    }

    auto userAgentShadowTreeEnclosingResolver = [&]() -> StyleResolver *
    {
      if (element.IsInUserAgentShadowTree())
      {
        return GetScope().EnclosingScope->Resolver.get();
      }
      return nullptr;
    };

    if (pseudoElementIdentifier.Type == css::PseudoElementType::FirstLine
        && !GetScope().Resolver->UsesFirstLineRules())
    {
      // For user-agent shadow tree elements, also check the enclosing (document) scope
      // because user-agent pseudo-elements like details::details-content::first-line
      // are defined in the document scope but target elements in the shadow tree
      auto *resolver = userAgentShadowTreeEnclosingResolver();
      if (!resolver || !resolver->UsesFirstLineRules())
      {
        return null;
      }
    }

    if (pseudoElementIdentifier.Type == css::PseudoElementType::FirstLetter
        && !GetScope().Resolver->UsesFirstLetterRules())
    {
      auto *resolver = userAgentShadowTreeEnclosingResolver();
      if (!resolver || !resolver->UsesFirstLetterRules())
      {
        return null;
      }
    }

    if (!elementUpdate.Style->HasPseudoStyle(pseudoElementIdentifier.Type))
    {
      return ResolveAncestorPseudoElement(element, pseudoElementIdentifier, elementUpdate);
    }

    if ((pseudoElementIdentifier.Type == css::PseudoElementType::FirstLine
         || pseudoElementIdentifier.Type == css::PseudoElementType::FirstLetter)
        && !SupportsFirstLineAndLetterPseudoElement(*elementUpdate.Style))
    {
      return null;
    }

    auto resolutionContext = MakeResolutionContextForPseudoElement(elementUpdate, pseudoElementIdentifier);

    bool pseudoSupportsPositionTry = pseudoElementIdentifier.Type == css::PseudoElementType::Before
                                     || pseudoElementIdentifier.Type == css::PseudoElementType::After
                                     || pseudoElementIdentifier.Type == css::PseudoElementType::Backdrop;

    Styleable styleable {element, pseudoElementIdentifier};

    auto resolvedStyle = [&]
    {
      Maybe<ResolvedStyle> resolvedStyle;

      if (pseudoSupportsPositionTry)
      {
        resolvedStyle = TryChoosePositionOption(styleable, resolutionContext);
      }

      if (!resolvedStyle)
      {
        resolvedStyle = GetScope().Resolver->StyleForPseudoElement(
          element, PseudoElementRequest(pseudoElementIdentifier), resolutionContext);

        if (resolvedStyle && pseudoSupportsPositionTry)
        {
          if (ShouldInvalidateLastSuccessfulPositionOptionIndex(existingStyle, resolvedStyle->Style.get()))
          {
            _document->StyleScope().AnchorPositioning().ForgetLastSuccessfulPositionOptionIndex(styleable);
          }

          GeneratePositionOptionsIfNeeded(*resolvedStyle, styleable, resolutionContext);
        }
      }

      return resolvedStyle;
    }();

    if (!resolvedStyle)
    {
      return null;
    }

    auto animatedUpdate = CreateAnimatedElementUpdate(
      krys::move(*resolvedStyle), styleable, elementUpdate.Changes, resolutionContext, isInDisplayNoneTree);

    if (pseudoElementIdentifier.Type == css::PseudoElementType::Before
        || pseudoElementIdentifier.Type == css::PseudoElementType::After)
    {
      if (GetScope().Resolver->UsesFirstLineRules())
      {
        // ::first-line can inherit to ::before/::after
        if (auto firstLineContext =
              MakeResolutionContextForInheritedFirstLine(elementUpdate, *elementUpdate.Style))
        {
          auto firstLineStyle = GetScope().Resolver->StyleForPseudoElement(
            element, PseudoElementRequest(pseudoElementIdentifier), *firstLineContext);
          firstLineStyle->Style->SetPseudoElementIdentifier(
            PseudoElementIdentifier {css::PseudoElementType::FirstLine});
          animatedUpdate.Style->AddCachedPseudoStyle(krys::move(firstLineStyle->Style));
        }
      }
      if (GetScope().Resolver->UsesFirstLetterRules())
      {
        auto beforeAfterContext =
          MakeResolutionContextForPseudoElement(animatedUpdate, {css::PseudoElementType::FirstLetter});
        if (auto firstLetterStyle =
              ResolveAncestorFirstLetterPseudoElement(element, elementUpdate, beforeAfterContext))
        {
          animatedUpdate.Style->AddCachedPseudoStyle(krys::move(firstLetterStyle->Style));
        }
      }
    }

    return animatedUpdate;
  }

  Maybe<ElementStyleUpdate>
    StyleTreeResolver::ResolveAncestorPseudoElement(web::Element &element,
                                                    const PseudoElementIdentifier &pseudoElementIdentifier,
                                                    const ElementStyleUpdate &elementUpdate) noexcept
  {
    krys_debug_assert(!elementUpdate.Style->HasPseudoStyle(pseudoElementIdentifier.Type));

    auto pseudoElementStyle = [&]() -> Maybe<ResolvedStyle>
    {
      // ::first-line and ::first-letter defined on an ancestor element may need to be resolved for the
      // current element.
      if (pseudoElementIdentifier.Type == css::PseudoElementType::FirstLine)
      {
        return ResolveAncestorFirstLinePseudoElement(element, elementUpdate);
      }
      if (pseudoElementIdentifier.Type == css::PseudoElementType::FirstLetter)
      {
        auto resolutionContext =
          MakeResolutionContextForPseudoElement(elementUpdate, {css::PseudoElementType::FirstLetter});
        return ResolveAncestorFirstLetterPseudoElement(element, elementUpdate, resolutionContext);
      }
      return null;
    }();

    if (!pseudoElementStyle)
    {
      return null;
    }

    auto *oldStyle = element.RenderOrDisplayContentsStyle(pseudoElementIdentifier);
    auto changes = oldStyle ? DetermineChanges(*oldStyle, *pseudoElementStyle->Style)
                            : EnumSet<StyleChange> {StyleChange::Renderer};
    auto resolutionContext = MakeResolutionContextForPseudoElement(elementUpdate, pseudoElementIdentifier);

    return CreateAnimatedElementUpdate(krys::move(*pseudoElementStyle), {element, pseudoElementIdentifier},
                                       changes, resolutionContext);
  }

  static bool IsChildInBlockFormattingContext(const ComputedStyle &style) noexcept
  {
    // FIXME: Incomplete. There should be shared code with layout for this.
    if (style.Display() != computed::Display::Block && style.Display() != computed::Display::ListItem)
    {
      return false;
    }
    if (css::computed::IsOutOfFlow(style.Position()))
    {
      return false;
    }
    if (style.UsedFloat() != computed::Float::None)
    {
      return false;
    }
    if (style.OverflowX() != computed::Overflow::Visible || style.OverflowY() != computed::Overflow::Visible)
    {
      return false;
    }
    return true;
  }

  Maybe<ResolvedStyle>
    StyleTreeResolver::ResolveAncestorFirstLinePseudoElement(web::Element &element,
                                                             const ElementStyleUpdate &elementUpdate) noexcept
  {
    if (elementUpdate.Style->Display() == computed::Display::Inline)
    {
      auto *parent = BoxGeneratingParent();
      if (!parent)
      {
        return null;
      }

      auto resolutionContext = MakeResolutionContextForInheritedFirstLine(elementUpdate, parent->Style);
      if (!resolutionContext)
      {
        return null;
      }

      auto elementStyle = GetScope().Resolver->StyleForElement(element, *resolutionContext);
      elementStyle.Style->SetPseudoElementIdentifier(
        PseudoElementIdentifier {css::PseudoElementType::FirstLine});

      return elementStyle;
    }

    auto findFirstLineElementForBlock = [&]() -> web::Element *
    {
      if (!IsChildInBlockFormattingContext(*elementUpdate.Style))
      {
        return nullptr;
      }

      // ::first-line is only propagated to the first block.
      if (GetParent().ResolvedFirstLineAndLetterChild)
      {
        return nullptr;
      }

      for (auto &parent : _parentStack | std::views::reverse)
      {
        if (parent.Style.Display() == computed::Display::Contents)
        {
          continue;
        }
        if (!SupportsFirstLineAndLetterPseudoElement(parent.Style))
        {
          return nullptr;
        }
        if (parent.Style.HasPseudoStyle(css::PseudoElementType::FirstLine))
        {
          return parent.Element;
        }
        if (!IsChildInBlockFormattingContext(parent.Style))
        {
          return nullptr;
        }
      }
      return nullptr;
    };

    auto *firstLineElement = findFirstLineElementForBlock();
    if (!firstLineElement)
    {
      return null;
    }

    auto resolutionContext =
      MakeResolutionContextForPseudoElement(elementUpdate, {css::PseudoElementType::FirstLine});
    // Can't use the cached state since the element being resolved is not the current one.
    resolutionContext.SelectorMatchingState = nullptr;

    return GetScope().Resolver->StyleForPseudoElement(
      *firstLineElement, PseudoElementRequest(css::PseudoElementType::FirstLine), resolutionContext);
  }

  Maybe<ResolvedStyle> StyleTreeResolver::ResolveAncestorFirstLetterPseudoElement(
    web::Element &element, const ElementStyleUpdate &elementUpdate,
    StyleResolutionContext &resolutionContext) noexcept
  {
    auto findFirstLetterElement = [&]() -> web::Element *
    {
      if (elementUpdate.Style->HasPseudoStyle(css::PseudoElementType::FirstLetter)
          && SupportsFirstLineAndLetterPseudoElement(*elementUpdate.Style))
      {
        return &element;
      }

      // ::first-letter is only propagated to the first box.
      if (GetParent().ResolvedFirstLineAndLetterChild)
      {
        return nullptr;
      }

      bool skipInlines = elementUpdate.Style->Display() == computed::Display::Inline;
      if (!skipInlines && !IsChildInBlockFormattingContext(*elementUpdate.Style))
      {
        return nullptr;
      }

      for (auto &parent : _parentStack | std::views::reverse)
      {
        if (parent.Style.Display() == computed::Display::Contents)
        {
          continue;
        }
        if (skipInlines && parent.Style.Display() == computed::Display::Inline)
        {
          continue;
        }
        skipInlines = false;

        if (!SupportsFirstLineAndLetterPseudoElement(parent.Style))
        {
          return nullptr;
        }
        if (parent.Style.HasPseudoStyle(css::PseudoElementType::FirstLetter))
        {
          return parent.Element;
        }
        if (!IsChildInBlockFormattingContext(parent.Style))
        {
          return nullptr;
        }
      }
      return nullptr;
    };

    auto *firstLetterElement = findFirstLetterElement();
    if (!firstLetterElement)
    {
      return null;
    }

    // Can't use the cached state since the element being resolved is not the current one.
    resolutionContext.SelectorMatchingState = nullptr;

    return GetScope().Resolver->StyleForPseudoElement(
      *firstLetterElement, PseudoElementRequest(css::PseudoElementType::FirstLetter), resolutionContext);
  }

  StyleResolutionContext StyleTreeResolver::MakeResolutionContext() noexcept
  {
    return {&GetParent().Style, ParentBoxStyle(), DocumentElementStyle(), &GetScope().SelectorMatchingState,
            &_treeResolutionState};
  }

  StyleResolutionContext StyleTreeResolver::MakeResolutionContextForPseudoElement(
    const ElementStyleUpdate &elementUpdate, const PseudoElementIdentifier &pseudoElementIdentifier) noexcept
  {
    auto parentStyle = [&]() -> const ComputedStyle *
    {
      if (auto parentPseudoId = css::ParentPseudoElement(pseudoElementIdentifier.Type))
      {
        if (auto *parentPseudoStyle =
              elementUpdate.Style->GetCachedPseudoStyle(PseudoElementIdentifier {*parentPseudoId}))
        {
          return parentPseudoStyle;
        }
      }
      return elementUpdate.Style.get();
    };

    return {parentStyle(), ParentBoxStyleForPseudoElement(elementUpdate), DocumentElementStyle(),
            &GetScope().SelectorMatchingState, &_treeResolutionState};
  }

  Maybe<StyleResolutionContext>
    StyleTreeResolver::MakeResolutionContextForInheritedFirstLine(const ElementStyleUpdate &elementUpdate,
                                                                  const ComputedStyle &inheritStyle) noexcept
  {
    auto *parentFirstLineStyle = inheritStyle.GetCachedPseudoStyle({css::PseudoElementType::FirstLine});
    if (!parentFirstLineStyle)
    {
      return null;
    }

    // First line style for inlines is made by inheriting from parent first line style.
    return StyleResolutionContext {parentFirstLineStyle, ParentBoxStyleForPseudoElement(elementUpdate),
                                   DocumentElementStyle(), &GetScope().SelectorMatchingState,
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
    // 'display: contents' doesn't generate boxes.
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

  const ComputedStyle *
    StyleTreeResolver::ParentBoxStyleForPseudoElement(const ElementStyleUpdate &elementUpdate) const noexcept
  {
    switch (elementUpdate.Style->Display())
    {
      case computed::Display::None:     return nullptr;
      case computed::Display::Contents: return ParentBoxStyle();
      default:                          return elementUpdate.Style.get();
    }
  }

  ElementStyleUpdate StyleTreeResolver::CreateAnimatedElementUpdate(
    ResolvedStyle resolvedStyle, const Styleable &styleable, EnumSet<StyleChange> parentChanges,
    const StyleResolutionContext &resolutionContext, IsInDisplayNoneTree isInDisplayNoneTree) noexcept
  {
    auto &element = styleable.Element;
    auto *currentStyle = element.RenderOrDisplayContentsStyle(styleable.PseudoElementIdentifier);

    UniquePtr<ComputedStyle> startingStyle;

    auto *oldStyle = [&]() -> const ComputedStyle *
    {
      if (auto *styleBefore = BeforeResolutionStyle(element, styleable.PseudoElementIdentifier))
      {
        return styleBefore;
      }

      if (!resolvedStyle.Style->Transitions().IsInitial())
      {
        // @see https://drafts.csswg.org/css-transitions-2/#at-ruledef-starting-style
        // "If an element does not have a before-change style for a given style change event, the starting
        // style is used instead."
        startingStyle = ResolveStartingStyle(resolvedStyle, styleable, resolutionContext);
        return startingStyle.get();
      }

      return nullptr;
    }();

    auto unanimatedDisplay = resolvedStyle.Style->Display();
    auto hasUnresolvedAnchorPosition = HasUnresolvedAnchorPosition(styleable);

    WeakStyleOriginatedAnimations newStyleOriginatedAnimations;

    auto updateAnimations = [&]
    {
      if (hasUnresolvedAnchorPosition)
      {
        return;
      }

      if (oldStyle
          && (!oldStyle->Transitions().IsInitial() || !resolvedStyle.Style->Transitions().IsInitial()))
      {
        UpdateCSSTransitions(styleable, *oldStyle, *resolvedStyle.Style, newStyleOriginatedAnimations);
      }

      if ((oldStyle && css::computed::HasScrollTimelines(*oldStyle))
          || css::computed::HasScrollTimelines(*resolvedStyle.Style))
      {
        UpdateCSSScrollTimelines(styleable, oldStyle, *resolvedStyle.Style);
      }

      if ((oldStyle && css::computed::HasViewTimelines(*oldStyle))
          || css::computed::HasViewTimelines(*resolvedStyle.Style))
      {
        UpdateCSSViewTimelines(styleable, oldStyle, *resolvedStyle.Style);
      }

      if ((oldStyle && oldStyle->TimelineScope().Type != computed::NameScope::Type::None)
          || resolvedStyle.Style->TimelineScope().Type != computed::NameScope::Type::None)
      {
        auto &styleOriginatedTimelinesController =
          element.NodeDocument().EnsureStyleOriginatedTimelinesController();
        styleOriginatedTimelinesController.UpdateNamedTimelineMapForTimelineScope(
          resolvedStyle.Style->TimelineScope(), styleable);
      }

      // The order in which CSS Transitions and CSS Animations are updated matters since CSS Transitions
      // define the after-change style to use CSS Animations as defined in the previous style change event. As
      // such, we update CSS Animations after CSS Transitions such that when CSS Transitions are updated the
      // CSS Animations data is the same as during the previous style change event.
      if ((oldStyle && !oldStyle->Animations().IsInitial()) || !resolvedStyle.Style->Animations().IsInitial())
      {
        UpdateCSSAnimations(styleable, oldStyle, *resolvedStyle.Style, resolutionContext,
                            newStyleOriginatedAnimations, isInDisplayNoneTree);
      }
    };

    auto applyAnimations = [&]() -> Pair<UniquePtr<ComputedStyle>, EnumSet<AnimationImpact>>
    {
      if (hasUnresolvedAnchorPosition)
      {
        auto newStyle = krys::move(resolvedStyle.Style);
        krys_debug_assert(newStyle);

        // When display transitions to none, it keeps its old value throughout the transition, and only
        // switches to none after the transition ends. CSS transition machinery normally handles this, except
        // we skip applying transitions when anchor position hasn't been resolved. This results in display:
        // none until its anchor position is resolved, when it switches back to the old value. To remedy this,
        // we manually patch display to be the old value if:
        // 1. the old style's display is not none, and
        // 2. the new style has display: none and specifies a transition on display.
        if (oldStyle && !oldStyle->Transitions().IsInitial() && oldStyle->Display() != computed::Display::None
            && StyleHasDisplayTransition(*newStyle) && newStyle->Display() == computed::Display::None)
        {
          newStyle->SetDisplay(oldStyle->Display());
        }
        return {krys::move(newStyle), EnumSet<AnimationImpact> {}};
      }

      if (!styleable.HasKeyframeEffects())
      {
        // FIXME: Push after-change style into parent stack instead.
        styleable.SetLastStyleChangeEventStyle(
          ResolveAfterChangeStyleForNonAnimated(resolvedStyle, styleable, resolutionContext));
        styleable.SetHasPropertiesOverridenAfterAnimation(false);
        return {krys::move(resolvedStyle.Style), EnumSet<AnimationImpact> {}};
      }

      auto previousLastStyleChangeEventStyle =
        styleable.LastStyleChangeEventStyle()
          ? ComputedStyle::ClonePtr(*styleable.LastStyleChangeEventStyle())
          : nullptr;

      // Record the style prior to applying animations for this style change event.
      styleable.SetLastStyleChangeEventStyle(ComputedStyle::ClonePtr(*resolvedStyle.Style));

      // Apply all keyframe effects to the new style.
      AnimatableCSSPropertySet animatedProperties;
      auto animatedStyle = ComputedStyle::ClonePtr(*resolvedStyle.Style);

      auto animationImpact = styleable.ApplyKeyframeEffects(
        *animatedStyle, animatedProperties, previousLastStyleChangeEventStyle.get(), resolutionContext);

      if (*resolvedStyle.Style == *animatedStyle && animationImpact.empty()
          && previousLastStyleChangeEventStyle)
      {
        return {krys::move(resolvedStyle.Style), animationImpact};
      }

      if (resolvedStyle.MatchResult)
      {
        // The cascade may override animated properties and have dependencies to them.
        krys_debug_assert(styleable.GetKeyframeEffectStack());
        auto overriddenAnimatedProperties = ApplyCascadeAfterAnimation(
          *animatedStyle, animatedProperties,
          styleable.GetKeyframeEffectStack()->PropertiesAnimatedOnlyByTransitions(),
          *resolvedStyle.MatchResult, element, resolutionContext);
        styleable.GetKeyframeEffectStack()->CascadeDidOverrideProperties(
          AnimatableCSSPropertySet(overriddenAnimatedProperties.begin(), overriddenAnimatedProperties.end()));
        styleable.SetHasPropertiesOverridenAfterAnimation(!overriddenAnimatedProperties.empty());
      }

      AdjustAnimatedComputedStyle(
        *animatedStyle,
        {.ParentStyle = *resolutionContext.ParentStyle,
         .ParentBoxStyle = resolutionContext.ParentBoxStyle,
         .Element = !styleable.PseudoElementIdentifier ? &styleable.Element : nullptr},
        animationImpact.contains(AnimationImpact::ForcesStackingContext));

      return {krys::move(animatedStyle), animationImpact};
    };

    // FIXME: Something like this is also needed for viewport units.
    if (currentStyle && GetParent().NeedsUpdateQueryContainerDependentStyle)
    {
      styleable.QueryContainerDidChange();
    }

    // First, we need to make sure that any new CSS animation occuring on this element has a matching
    // WebAnimation on the document timeline.
    updateAnimations();

    // Now we can update all Web animations, which will include CSS Animations as well as animations created
    // via the JS API.
    auto [newStyle, animationImpact] = applyAnimations();

    // Deduplication speeds up equality comparisons as the properties inherit to descendants.
    // FIXME: There should be a more general mechanism for this.
    if (currentStyle)
    {
      newStyle->DeduplicateCustomProperties(*currentStyle);
    }

    auto changes = currentStyle ? DetermineChanges(*currentStyle, *newStyle)
                                : EnumSet<StyleChange> {StyleChange::Renderer};

    if (element.HasInvalidRenderer() || parentChanges.contains(StyleChange::Renderer))
    {
      changes.Add(StyleChange::Renderer);
    }

    CollectChangedAnchorNames(*newStyle, currentStyle);

    auto animationsAffectedDisplay = [&, animatedDisplay = newStyle->Display()]()
    {
      auto *keyframeEffectStack = styleable.GetKeyframeEffectStack();
      if (!keyframeEffectStack)
      {
        return false;
      }
      if (unanimatedDisplay != animatedDisplay)
      {
        return true;
      }
      return keyframeEffectStack->ContainsProperty(PropertyId::Display);
    }();

    if (!AffectsRenderedSubtree(styleable.Element, *newStyle) && !animationsAffectedDisplay)
    {
      // If after updating animations we end up not rendering this element or its subtree and the update did
      // not change the "display" value then we should cancel all style-originated animations while ensuring
      // that the new ones are canceled silently, as if they hadn't been created.
      styleable.CancelStyleOriginatedAnimations(newStyleOriginatedAnimations);
    }
    else if (!newStyleOriginatedAnimations.empty())
    {
      // If style-originated animations were not canceled, then we should make sure that the creation of new
      // style-originated animations during this update is known to the document's timeline as animation
      // scheduling was paused for any animation created during this update.
      if (auto *timeline = _document->ExistingTimeline())
      {
        timeline->StyleOriginatedAnimationsWereCreated();
      }
    }

    if (animationsAffectedDisplay)
    {
      newStyle->SetHasDisplayAffectedByAnimations();
    }

    bool shouldRecompositeLayer = animationImpact.contains(AnimationImpact::RequiresRecomposite)
                                  || element.StyleResolutionShouldRecompositeLayer();

    auto mayNeedRebuildRoot = [&, newStyle = newStyle.get()]
    {
      if (changes.contains(StyleChange::Renderer))
      {
        return true;
      }
      // We may need to rebuild the tree starting from further up if there is a position property change to
      // clean up continuations.
      if (currentStyle && currentStyle->Position() != newStyle->Position())
      {
        return true;
      }
      return false;
    }();

    return {krys::move(newStyle), changes, shouldRecompositeLayer, mayNeedRebuildRoot};
  }

  UniquePtr<ComputedStyle>
    StyleTreeResolver::ResolveStartingStyle(const ResolvedStyle &resolvedStyle, const Styleable &styleable,
                                            const StyleResolutionContext &resolutionContext) noexcept
  {
    if (!resolvedStyle.MatchResult
        || !resolvedStyle.MatchResult->UsedRuleTypes.contains(UsedRuleType::StartingStyle))
    {
      return nullptr;
    }

    // "Starting style inherits from the parent’s after-change style just like after-change style does."
    const auto &parentStyle = ParentAfterChangeStyle(styleable, resolutionContext);

    // We now resolve the starting style by applying all rules (including @starting-style ones) again. We
    // could compute it along with the primary style and include it in MatchedPropertiesCache but it is not
    // clear this would be benefitial as it is typically only used once.
    return ResolveAgainInDifferentContext(resolvedStyle, styleable, parentStyle,
                                          PropertyCascade::StartingStylePropertyTypes(), null,
                                          resolutionContext);
  }

  UniquePtr<ComputedStyle> StyleTreeResolver::ResolveAfterChangeStyleForNonAnimated(
    const ResolvedStyle &resolvedStyle, const Styleable &styleable,
    const StyleResolutionContext &resolutionContext) noexcept
  {
    // Element may have after-change style differing from the current style in case they are inheriting from a
    // transitioning element. We need after-change style for non-animating elements only in case there
    // @starting-style rules in the subtree.
    if (!GetScope().Resolver->UsesStartingStyleRules())
    {
      return nullptr;
    }

    if (!resolvedStyle.MatchResult)
    {
      return nullptr;
    }

    if (styleable.PseudoElementIdentifier)
    {
      return nullptr;
    }

    if (!GetParent().Element || !GetParent().Element->LastStyleChangeEventStyle(null))
    {
      return nullptr;
    }

    // "Likewise, define the after-change style as.. and inheriting from the after-change style of the
    // parent."
    const auto &parentStyle = ParentAfterChangeStyle(styleable, resolutionContext);

    return ResolveAgainInDifferentContext(resolvedStyle, styleable, parentStyle,
                                          PropertyCascade::NormalPropertyTypes(), null, resolutionContext);
  }

  UniquePtr<ComputedStyle> StyleTreeResolver::ResolveAgainInDifferentContext(
    const ResolvedStyle &resolvedStyle, const Styleable &styleable, const ComputedStyle &parentStyle,
    EnumSet<PropertyCascade::PropertyType> properties,
    Maybe<ComputedStyleBuilderPositionTryFallback> &&positionTryFallback,
    const StyleResolutionContext &resolutionContext) noexcept
  {
    krys_debug_assert(resolvedStyle.MatchResult);

    auto newStyle = ComputedStyle::CreatePtr();
    Inheritance::Inherit(*newStyle, parentStyle);
    newStyle->SetPseudoElementIdentifier(resolvedStyle.Style->GetPseudoElementIdentifier());
    newStyle->CopyPseudoElementBitsFrom(*resolvedStyle.Style);

    auto inputs = ComputationInputs {
      .Document = ShareRefPtr<const web::Document>(_document.get()),
      .ParentStyle = &parentStyle,
      .RootElementStyle = resolutionContext.DocumentElementStyle,
      .Element = ShareRefPtr<const web::Element>(&styleable.Element),
      .TreeResolutionState = &_treeResolutionState,
      .PositionTryFallback = krys::move(positionTryFallback),
    };

    auto styleBuilder =
      ComputedStyleBuilder {*newStyle, krys::move(inputs), *resolvedStyle.MatchResult, {properties}};

    styleBuilder.ApplyAllProperties();

    if (newStyle->Display() == computed::Display::None)
    {
      return nullptr;
    }

    AdjustComputedStyle(*newStyle,
                        {.ParentStyle = parentStyle,
                         .ParentBoxStyle = resolutionContext.ParentBoxStyle,
                         .Element = !styleable.PseudoElementIdentifier ? &styleable.Element : nullptr});

    return newStyle;
  }

  const ComputedStyle &
    StyleTreeResolver::ParentAfterChangeStyle(const Styleable &styleable,
                                              const StyleResolutionContext &resolutionContext) const noexcept
  {
    if (auto *parentElement = !styleable.PseudoElementIdentifier ? GetParent().Element : &styleable.Element)
    {
      if (auto *afterChangeStyle = parentElement->LastStyleChangeEventStyle(null))
      {
        return *afterChangeStyle;
      }
    }
    return *resolutionContext.ParentStyle;
  }

  HashSet<AnimatableCSSProperty> StyleTreeResolver::ApplyCascadeAfterAnimation(
    ComputedStyle &animatedStyle, const AnimatableCSSPropertySet &animatedProperties,
    const AnimatableCSSPropertySet &transitioningProperties, const MatchResult &matchResult,
    const web::Element &element, const StyleResolutionContext &resolutionContext) noexcept
  {
    auto inputs = ComputationInputs {
      .Document = ShareRefPtr<const web::Document>(_document.get()),
      .ParentStyle = resolutionContext.ParentStyle,
      .RootElementStyle = resolutionContext.DocumentElementStyle,
      .Element = ShareRefPtr(&element),
      .TreeResolutionState = &_treeResolutionState,
    };

    HashSet<AnimatableCSSProperty> properties(animatedProperties.begin(), animatedProperties.end());
    HashSet<AnimatableCSSProperty> transitioning(transitioningProperties.begin(),
                                                 transitioningProperties.end());

    auto styleBuilder = ComputedStyleBuilder {animatedStyle, krys::move(inputs),
                                              matchResult,   {PropertyCascade::PropertyType::AfterAnimation},
                                              &properties,   &transitioning};

    styleBuilder.ApplyAllProperties();

    return styleBuilder.OverriddenAnimatedProperties();
  }

  void StyleTreeResolver::PushParent(web::Element &element, const ComputedStyle &style,
                                     EnumSet<StyleChange> changes, DescendantsToResolve descendantsToResolve,
                                     IsInDisplayNoneTree isInDisplayNoneTree) noexcept
  {
    GetScope().SelectorMatchingState.SelectorFilter.PushParent(element);
    if (style.ContainerType() != computed::ContainerType::Normal)
    {
      GetScope().SelectorMatchingState.ContainerQueryEvaluationState.SizeQueryContainers.push_back(
        ShareRef<const web::Element>(element));
    }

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

    parent.NeedsUpdateQueryContainerDependentStyle =
      _parentStack.back().NeedsUpdateQueryContainerDependentStyle
      || element.NeedsUpdateQueryContainerDependentStyle();
    element.ClearNeedsUpdateQueryContainerDependentStyle();

    _parentStack.push_back(krys::move(parent));
  }

  void StyleTreeResolver::PopParent() noexcept
  {
    auto &parentElement = *GetParent().Element;

    parentElement.SetHasValidStyle();
    parentElement.ClearChildNeedsStyleRecalc();

    // FIXME: Push after-change style into parent stack instead.
    if (!parentElement.HasKeyframeEffects(null))
    {
      parentElement.SetLastStyleChangeEventStyle(null, nullptr);
    }

    if (GetParent().DidPushScope)
    {
      PopScope();
    }

    GetScope().SelectorMatchingState.SelectorFilter.PopParent();

    auto &queryContainers =
      GetScope().SelectorMatchingState.ContainerQueryEvaluationState.SizeQueryContainers;
    if (!queryContainers.empty() && queryContainers.back().get() == &parentElement)
    {
      queryContainers.pop_back();
    }

    _parentStack.pop_back();
  }

  void StyleTreeResolver::PopParentsToDepth(uint32 depth) noexcept
  {
    krys_debug_assert(depth);
    krys_debug_assert(_parentStack.size() >= depth);

    while (_parentStack.size() > depth)
    {
      PopParent();
    }
  }

  auto StyleTreeResolver::DetermineResolutionType(const web::Element &element,
                                                  const ComputedStyle *existingStyle,
                                                  DescendantsToResolve parentDescendantsToResolve,
                                                  EnumSet<StyleChange> parentChanges) noexcept
    -> Maybe<ResolutionType>
  {
    auto combinedValidity = [&]
    {
      auto validity = element.StyleValidity();
      if (auto *pseudoElement = element.BeforePseudoElement())
      {
        validity = std::max(validity, pseudoElement->StyleValidity());
      }
      if (auto *pseudoElement = element.AfterPseudoElement())
      {
        validity = std::max(validity, pseudoElement->StyleValidity());
      }
      return validity;
    }();

    if (parentDescendantsToResolve == DescendantsToResolve::None)
    {
      if (combinedValidity == StyleValidity::AnimationInvalid)
      {
        return ResolutionType::AnimationOnly;
      }
      if (combinedValidity == StyleValidity::Valid && element.HasInvalidRenderer())
      {
        return existingStyle ? ResolutionType::RebuildUsingExisting : ResolutionType::Full;
      }
      if (combinedValidity == StyleValidity::InlineStyleInvalid && existingStyle)
      {
        return ResolutionType::FullWithMatchResultCache;
      }
    }

    if (combinedValidity > StyleValidity::Valid)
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
        auto canInheritFastPath = [&]
        {
          if (parentChanges.contains(StyleChange::Inherited))
          {
            return false;
          }
          if (!parentChanges.contains(StyleChange::InheritedFastPath))
          {
            return false;
          }
          if (!existingStyle || existingStyle->DisallowsInheritanceFastPath())
          {
            return false;
          }
          // Some non-inherited property changed along with a fast-path property and we may need to inherit it
          // too.
          if (parentChanges.contains(StyleChange::NonInherited)
              && existingStyle->HasExplicitlyInheritedProperties())
          {
            return false;
          }
          return true;
        };
        return canInheritFastPath() ? ResolutionType::InheritFastPath : ResolutionType::Full;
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

  static void ClearNeedsStyleResolution(web::Element &element) noexcept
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

  static bool HasLoadingStylesheet(const StyleScope &styleScope, const web::Element &element,
                                   bool checkDescendants) noexcept
  {
    if (!styleScope.PendingSheets().AnyInBody())
    {
      return false;
    }
    if (styleScope.PendingSheets().ContainsInBody(element))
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
          descendantElement && styleScope.PendingSheets().ContainsInBody(*descendantElement))
      {
        return true;
      }
    }
    return false;
  }

  static UniquePtr<ComputedStyle>
    CreateInheritedDisplayContentsStyleIfNeeded(const ComputedStyle &parentElementStyle,
                                                const ComputedStyle *parentBoxStyle) noexcept
  {
    if (parentElementStyle.Display() != computed::Display::Contents)
    {
      return nullptr;
    }
    if (parentBoxStyle && parentBoxStyle->InheritedEqual(parentElementStyle)
        && parentBoxStyle->InheritedEqualFastPath(parentElementStyle))
    {
      return nullptr;
    }
    // Compute style for imaginary unstyled <span> around the text node.
    auto style = ComputedStyle::CreatePtr();
    Inheritance::Inherit(*style, parentElementStyle);
    return style;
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

  void StyleTreeResolver::ResolveComposedTree() noexcept
  {
    krys_debug_assert(_parentStack.size() == 1);
    krys_debug_assert(_scopeStack.size() == 1);

    auto descendants = dom::ComposedTreeDescendants(*_document);
    auto it = descendants.begin();
    auto end = descendants.end();

    while (it != end)
    {
      PopParentsToDepth(it.Depth());

      auto &node = *it;
      auto &parent = GetParent();

      krys_debug_assert(node.IsConnected());
      krys_debug_assert(dom::TreeTraversal::ContainingShadowRoot(node) == GetScope().ShadowRoot.get());

      if (auto text = ShareRefPtr(DynamicDowncast<Text>(node)))
      {
        auto containsOnlyASCIIWhitespace = text->ContainsOnlyASCIIWhitespace();
        auto needsTextUpdate = [&]
        {
          if ((text->HasInvalidRenderer() && parent.Changes != EnumSet<StyleChange> {StyleChange::Renderer})
              || parent.Style.Display() == computed::Display::Contents)
          {
            return true;
          }
          if (!text->Renderer() && containsOnlyASCIIWhitespace
              && css::computed::PreservesNewlines(parent.Style.WhiteSpaceCollapse()))
          {
            // FIXME: This really needs to be done only when parent.style.preserveNewline() changes value.
            return true;
          }
          return false;
        };
        if (needsTextUpdate())
        {
          TextStyleUpdate textUpdate;
          textUpdate.InheritedDisplayContentsStyle =
            CreateInheritedDisplayContentsStyleIfNeeded(parent.Style, ParentBoxStyle());

          _update->AddText(*text, parent.Element, krys::move(textUpdate));
        }

        if (!containsOnlyASCIIWhitespace)
        {
          parent.ResolvedFirstLineAndLetterChild = true;
        }

        text->SetHasValidStyle();
        it.TraverseNextSkippingChildren();
        continue;
      }

      auto &element = Downcast<web::Element>(node);

      if (it.Depth() > DefaultMaximumRenderTreeDepth)
      {
        ResetStyleForNonRenderedDescendants(element);
        it.TraverseNextSkippingChildren();
        continue;
      }

      auto *style = ExistingStyle(element);

      auto changes = EnumSet<StyleChange> {};
      auto descendantsToResolve = DescendantsToResolve::None;

      auto resolutionType =
        DetermineResolutionType(element, style, parent.DescendantsToResolve, parent.Changes);
      if (resolutionType)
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

        auto [elementUpdate, elementDescendantsToResolve] = ResolveElement(element, style, *resolutionType);

        if (element.HasCustomStyleResolveCallbacks())
        {
          element.DidRecalcStyle(elementUpdate.Changes);
        }
        if (auto *cache = element.NodeDocument().ExistingAXObjectCache();
            cache && !elementUpdate.Changes.empty())
        {
          cache->OnStyleChange(element, style, elementUpdate.Style.get());
        }

        style = elementUpdate.Style.get();
        changes = elementUpdate.Changes;
        descendantsToResolve = elementDescendantsToResolve;

        if (style || element.HasDisplayNone())
        {
          _update->AddElement(element, parent.Element, krys::move(elementUpdate));
        }
        if (style && &element == _document->DocumentElement().get())
        {
          _computedDocumentElementStyle = ComputedStyle::ClonePtr(*style);
        }
        ClearNeedsStyleResolution(element);
      }

      if (!style)
      {
        ResetStyleForNonRenderedDescendants(element);
      }

      auto queryContainerAction = UpdateStateForQueryContainer(element, style, descendantsToResolve);
      auto anchorPositionedElementAction = UpdateAnchorPositioningState(element, style);

      ResumeDescendantResolutionIfNeeded(element, changes, descendantsToResolve);

      bool shouldIterateChildren = [&]
      {
        // display::none, no need to resolve descendants.
        if (!style)
        {
          return false;
        }

        // Style resolution will be resumed after the container or anchor-positioned element has been
        // resolved.
        if (queryContainerAction == LayoutInterleavingAction::SkipDescendants
            || anchorPositionedElementAction == LayoutInterleavingAction::SkipDescendants)
        {
          DeferDescendantResolution(element, changes, descendantsToResolve);
          return false;
        }

        return element.ChildNeedsStyleRecalc() || descendantsToResolve != DescendantsToResolve::None;
      }();

      if (!_didSeePendingStylesheet)
      {
        _didSeePendingStylesheet =
          HasLoadingStylesheet(_document->StyleScope(), element, !shouldIterateChildren);
      }

      if (!parent.ResolvedFirstLineAndLetterChild && style && css::computed::GeneratesBox(style->Display())
          && SupportsFirstLineAndLetterPseudoElement(*style))
      {
        parent.ResolvedFirstLineAndLetterChild = true;
      }

      if (!shouldIterateChildren)
      {
        it.TraverseNextSkippingChildren();
        continue;
      }

      ResetDescendantStyleRelations(element, descendantsToResolve);

      auto isInDisplayNoneTree = parent.IsInDisplayNoneTree == IsInDisplayNoneTree::Yes || !style
                                 || style->Display() == computed::Display::None;
      PushParent(element, *style, changes, descendantsToResolve,
                 isInDisplayNoneTree ? IsInDisplayNoneTree::Yes : IsInDisplayNoneTree::No);
      it.TraverseNext();
    }

    PopParentsToDepth(1);
  }

  void StyleTreeResolver::PropagateWritingMode() noexcept
  {
    auto documentElement = _document->DocumentElement();
    const auto *rootStyle = _update->ElementStyle(*documentElement);
    if (!rootStyle)
    {
      return;
    }

    auto body = _document->Body();
    const auto *bodyStyle = body ? _update->ElementStyle(*body) : nullptr;
    // "Additionally, when any containments are active on either the HTML <html> or <body> elements,
    // propagation of properties from the <body> element to the initial containing block, the viewport, or the
    // canvas background, is disabled."
    // @see https://drafts.csswg.org/css-contain-2/#contain-property
    if (bodyStyle
        && (bodyStyle->Display() == computed::Display::None || !used::Contain(*rootStyle).IsNone()
            || !used::Contain(*bodyStyle).IsNone()))
    {
      bodyStyle = nullptr;
    }

    auto writingMode = computed::InitialWritingMode();
    if (bodyStyle && bodyStyle->HasExplicitlySetWritingMode())
    {
      writingMode = bodyStyle->GetWritingMode().ComputedWritingMode();
    }
    else if (rootStyle->HasExplicitlySetWritingMode())
    {
      writingMode = rootStyle->GetWritingMode().ComputedWritingMode();
    }

    auto direction = computed::InitialDirection();
    if (bodyStyle && bodyStyle->HasExplicitlySetDirection())
    {
      direction = bodyStyle->GetWritingMode().ComputedTextDirection();
    }
    else if (rootStyle->HasExplicitlySetDirection())
    {
      direction = rootStyle->GetWritingMode().ComputedTextDirection();
    }

    auto isPropagated = [&](const ComputedStyle &style)
    {
      return style.GetWritingMode().ComputedWritingMode() == writingMode
             && style.GetWritingMode().ComputedTextDirection() == direction;
    };

    if (const auto &viewStyle = _document->RenderViewStyle(); !isPropagated(viewStyle))
    {
      auto style = ComputedStyle::ClonePtr(viewStyle);
      style->SetWritingMode(writingMode);
      style->SetDirection(direction);
      _update->AddInitialContainingBlockUpdate(krys::move(style));
    }

    if (!isPropagated(*rootStyle))
    {
      if (!_update->GetElementUpdate(*documentElement))
      {
        _update->AddElement(*documentElement, nullptr, {ComputedStyle::ClonePtr(*rootStyle)});
      }
      auto *update = _update->GetElementUpdate(*documentElement);
      update->Style->SetWritingMode(writingMode);
      update->Style->SetDirection(direction);
      update->Changes.Add(StyleChange::Inherited);
    }
  }

  UniquePtr<ComputedStyle>
    StyleTreeResolver::StyleWithoutPropagatedWritingMode(const ComputedStyle &style) noexcept
  {
    auto writingMode = style.GetWritingMode();
    if (writingMode.ComputedWritingMode() == computed::InitialWritingMode()
        && writingMode.ComputedTextDirection() == computed::InitialDirection())
    {
      return {};
    }

    auto result = ComputedStyle::ClonePtr(style);
    if (!style.HasExplicitlySetWritingMode())
    {
      result->SetWritingMode(computed::InitialWritingMode());
    }
    if (!style.HasExplicitlySetDirection())
    {
      result->SetDirection(computed::InitialDirection());
    }
    return result;
  }

  const ComputedStyle *StyleTreeResolver::ExistingStyle(const web::Element &element) noexcept
  {
    auto *style = element.RenderOrDisplayContentsStyle();

    if (style && &element == _document->DocumentElement().get())
    {
      // Document element style may have got adjusted based on body style but we don't want to inherit those
      // adjustments.
      _computedDocumentElementStyle = StyleWithoutPropagatedWritingMode(*style);
      if (_computedDocumentElementStyle)
      {
        style = _computedDocumentElementStyle.get();
      }
    }

    return style;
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

    const auto &state = it->second;

    changes.Add(state.Changes);
    descendantsToResolve = std::max(descendantsToResolve, state.DescendantsToResolve);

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

    if (auto it = _queryContainerStates.find(ShareRef(element));
        it != _queryContainerStates.end() && it->second.Invalidated)
    {
      return LayoutInterleavingAction::None;
    }

    auto *existingStyle = element.RenderOrDisplayContentsStyle();
    if (style->ContainerType() != computed::ContainerType::Normal
        || (existingStyle && existingStyle->ContainerType() != computed::ContainerType::Normal))
    {
      // If any of the queries use font-size relative units then a font size change
      // may affect their evaluation, so force re-evaluating all descendants.
      if (StyleChangeAffectsRelativeUnits(*style, existingStyle))
      {
        descendantsToResolve = DescendantsToResolve::All;
      }

      _queryContainerStates.try_emplace(ShareRef(element), QueryContainerState {});

      return LayoutInterleavingAction::SkipDescendants;
    }

    return LayoutInterleavingAction::None;
  }

  UniquePtr<StyleUpdate> StyleTreeResolver::Resolve() noexcept
  {
    auto didInterleavedLayout = std::exchange(_needsInterleavedLayout, false);
    if (didInterleavedLayout)
    {
      _didFirstInterleavedLayout = true;
    }

    auto documentElement = _document->DocumentElement();
    if (!documentElement)
    {
      (void)_document->StyleScope().GetResolver();
      return nullptr;
    }

    if (didInterleavedLayout)
    {
      css::UpdateAnchorPositioningStatesAfterInterleavedLayout(*_document,
                                                               _treeResolutionState.AnchorPositionedStates);
    }

    if (!documentElement->ChildNeedsStyleRecalc() && !documentElement->NeedsStyleRecalc())
    {
      return krys::move(_update);
    }

    _didSeePendingStylesheet = _document->StyleScope().PendingSheets().AnyBeforeBody();

    if (!_update)
    {
      _update = CreateUnique<StyleUpdate>(*_document);
    }
    _scopeStack.push_back(CreateRef<Scope>(*_document, *_update));
    _parentStack.emplace_back(*_document);

    ResolveComposedTree();

    krys_debug_assert(_scopeStack.size() == 1);
    krys_debug_assert(_parentStack.size() == 1);
    _parentStack.clear();
    PopScope();

    for (auto &[element, state] : _queryContainerStates)
    {
      // Ensure that resumed resolution reaches the container.
      if (!state.Invalidated)
      {
        element->InvalidateForResumingQueryContainerResolution();
        state.Invalidated = true;

        _needsInterleavedLayout = true;
      }
    }

    for (auto &[key, state] : _treeResolutionState.AnchorPositionedStates)
    {
      // Ensure that style resolution visits any unresolved anchor-positioned elements.
      if (state->Stage < AnchorPositionResolutionStage::Resolved)
      {
        const_cast<web::Element &>(*key.first).InvalidateForResumingAnchorPositionedElementResolution();
        _needsInterleavedLayout = true;
        SaveBeforeResolutionStyleForInterleaving(*key.first);
      }
    }

    for (auto &[styleable, options] : _positionOptions)
    {
      if (!options.Chosen)
      {
        krys_debug_assert(styleable.first);
        const_cast<web::Element &>(*styleable.first).InvalidateForResumingAnchorPositionedElementResolution();
        _needsInterleavedLayout = true;
        SaveBeforeResolutionStyleForInterleaving(*styleable.first);
      }
    }

    if (!_changedAnchorNames.empty() || _allAnchorNamesInvalid)
    {
      // If there are changes to the anchor names then loop through the existing anchors and see if any of
      // them references those names.
      for (auto &[address, anchors] :
           _document->StyleScope().AnchorPositioning().AnchorPositionedToAnchorMap())
      {
        RefPtr<web::Element> anchorPositionedElement = ShareRefPtr(anchors.Element.get());
        if (!anchorPositionedElement)
        {
          continue;
        }

        bool anchorPositionedReferencesChangedAnchorNames = [&]
        {
          if (_allAnchorNamesInvalid)
          {
            return true;
          }

          for (const auto &anchor : anchors.Anchors)
          {
            if (_changedAnchorNames.contains(anchor.Name.Name()))
            {
              return true;
            }
          }

          return false;
        }();

        if (anchorPositionedReferencesChangedAnchorNames)
        {
          // Invalidate the anchor-positioned element, so subsequent style resolution rounds would visit it.
          anchorPositionedElement->InvalidateForResumingAnchorPositionedElementResolution();

          // Mark that additional style resolution round is needed.
          _needsInterleavedLayout = true;

          // If the anchor-positioned element is currently being tracked for resolution, reset the resolution
          // stage to FindAnchor. This re-runs anchor resolution to pick up new anchor name changes.
          AnchorPositionedKey anchorPositionedKey {anchorPositionedElement, anchors.PseudoElementIdentifier};
          auto stateIt = _treeResolutionState.AnchorPositionedStates.find(anchorPositionedKey);
          if (stateIt != _treeResolutionState.AnchorPositionedStates.end())
          {
            krys_debug_assert(stateIt->second);
            stateIt->second->Stage = AnchorPositionResolutionStage::FindAnchors;
          }
        }
      }

      _changedAnchorNames.clear();
      _allAnchorNamesInvalid = false;
    }

    if (_update->Roots().empty())
    {
      return {};
    }

    // Ensure we do at least one interleaved layout as any style change may affect existing anchor positions.
    if (!_didFirstInterleavedLayout
        && std::ranges::any_of(_document->StyleScope().AnchorPositioning().AnchorPositionedToAnchorMap(),
                               [](const auto &entry) { return entry.second.Element.get(); }))
    {
      _needsInterleavedLayout = true;
    }

    PropagateWritingMode();

    return krys::move(_update);
  }

  const ComputedStyle *StyleTreeResolver::BeforeResolutionStyle(
    const web::Element &element, const Maybe<PseudoElementIdentifier> &pseudoElementIdentifier) const noexcept
  {
    auto resolvePseudoStyle = [&](const ComputedStyle *style) -> const ComputedStyle *
    {
      if (!pseudoElementIdentifier)
      {
        return style;
      }
      if (!style)
      {
        return nullptr;
      }
      return style->GetCachedPseudoStyle(*pseudoElementIdentifier);
    };

    auto it = _savedBeforeResolutionStylesForInterleaving.find(ShareRef(element));
    if (it != _savedBeforeResolutionStylesForInterleaving.end())
    {
      return resolvePseudoStyle(it->second.get());
    }

    return resolvePseudoStyle(element.RenderOrDisplayContentsStyle());
  }

  void StyleTreeResolver::SaveBeforeResolutionStyleForInterleaving(const web::Element &element) noexcept
  {
    auto [it, inserted] = _savedBeforeResolutionStylesForInterleaving.try_emplace(ShareRef(element));
    if (!inserted)
    {
      return;
    }
    if (auto *style = element.RenderOrDisplayContentsStyle())
    {
      it->second = CreateUnique<ComputedStyle>(ComputedStyle::CloneIncludingPseudoElements(*style));
    }
  }

  auto StyleTreeResolver::UpdateAnchorPositioningState(web::Element &element,
                                                       const ComputedStyle *style) noexcept
    -> LayoutInterleavingAction
  {
    if (!style)
    {
      return LayoutInterleavingAction::None;
    }

    auto update = [&](const ComputedStyle *style)
    {
      if (!style)
      {
        return;
      }
      css::UpdateAnchorPositionedStateForDefaultAnchorAndPositionVisibility(
        element, *style, _treeResolutionState.AnchorPositionedStates);
    };

    update(style);
    update(style->GetCachedPseudoStyle({css::PseudoElementType::Before}));
    update(style->GetCachedPseudoStyle({css::PseudoElementType::After}));

    auto needsInterleavedLayout = HasUnresolvedAnchorPosition({element, null});
    if (needsInterleavedLayout)
    {
      return LayoutInterleavingAction::SkipDescendants;
    }

    return LayoutInterleavingAction::None;
  }

  static Maybe<LayoutSize> ScrollContainerSizeForPositionOptions(const Styleable &anchored) noexcept
  {
    auto *anchoredRenderer = anchored.Renderer();
    if (!anchoredRenderer)
    {
      return null;
    }
    // Overlay scrollbars can't affect anchor() function resolution so we don't need to save the size.
    const auto &containingBlock = *anchoredRenderer->ContainingBlock();
    if (containingBlock.CanUseOverlayScrollbars())
    {
      return null;
    }
    bool isOverflowScroller = containingBlock.IsScrollContainerX() || containingBlock.IsScrollContainerY();
    if (!containingBlock.IsRenderView() && !isOverflowScroller)
    {
      return null;
    }
    return containingBlock.ContentBoxSize();
  }

  void StyleTreeResolver::GeneratePositionOptionsIfNeeded(
    const ResolvedStyle &resolvedStyle, const Styleable &styleable,
    const StyleResolutionContext &resolutionContext) noexcept
  {
    // @see https://drafts.csswg.org/css-anchor-position-1/#fallback-apply

    if (!resolvedStyle.Style || resolvedStyle.Style->PositionTryFallbacks().IsNone())
    {
      return;
    }

    if (!css::computed::IsOutOfFlow(resolvedStyle.Style->Position()))
    {
      return;
    }

    AnchorPositionedKey positionOptionsKey {ShareRefPtr<const web::Element>(&styleable.Element),
                                            styleable.PseudoElementIdentifier};

    if (_positionOptions.contains(positionOptionsKey))
    {
      return;
    }

    auto generatePositionOptions = [&]
    {
      ResolvedStyle clonedResolvedStyle {.Style = ComputedStyle::ClonePtr(*resolvedStyle.Style),
                                         .Relations = {},
                                         .MatchResult = resolvedStyle.MatchResult};
      PositionOptions options {.OriginalResolvedStyle = krys::move(clonedResolvedStyle)};

      auto scrollContainerSizeOnGeneration = ScrollContainerSizeForPositionOptions(styleable);
      options.OptionStyles.push_back(
        {ComputedStyle::ClonePtr(*resolvedStyle.Style), null, scrollContainerSizeOnGeneration});

      size_t i = 0;
      for (const auto &fallback : resolvedStyle.Style->PositionTryFallbacks())
      {
        auto index = i++;
        auto optionStyle =
          GeneratePositionOption(fallback, options.OriginalResolvedStyle, styleable, resolutionContext);
        if (!optionStyle)
        {
          continue;
        }
        optionStyle->SetUsedPositionOptionIndex(index);

        options.OptionStyles.push_back({krys::move(optionStyle), fallback, scrollContainerSizeOnGeneration});
      }

      return options;
    };

    auto options = generatePositionOptions();

    // If the fallbacks contain anchor references we need to resolve the anchors first and regenerate the
    // options.
    if (HasUnresolvedAnchorPosition(styleable))
    {
      return;
    }

    _positionOptions.emplace(krys::move(positionOptionsKey), krys::move(options));
  }

  UniquePtr<ComputedStyle>
    StyleTreeResolver::GeneratePositionOption(const computed::PositionTryFallback &fallback,
                                              const ResolvedStyle &resolvedStyle, const Styleable &styleable,
                                              const StyleResolutionContext &resolutionContext) noexcept
  {
    // @see https://drafts.csswg.org/css-anchor-position-1/#fallback-apply

    if (!resolvedStyle.MatchResult)
    {
      return nullptr;
    }

    auto resolveFallbackProperties = [&] -> RefPtr<const StyleProperties>
    {
      if (fallback.PositionAreaFallback.Properties)
      {
        krys_debug_assert(!fallback.RuleAndTacticsFallback.Rule);
        krys_debug_assert(!fallback.RuleAndTacticsFallback.Tactics);
        return fallback.PositionAreaFallback.Properties;
      }
      if (!fallback.RuleAndTacticsFallback.Rule)
      {
        return nullptr;
      }

      // "If an at-rule or property defines a name that other CSS constructs can refer to it by, ... it must
      // be defined as a tree-scoped name."
      // @see https://drafts.csswg.org/css-shadow-1/#shadow-names
      return StyleScope::ResolveTreeScopedReference(
        styleable.Element, *fallback.RuleAndTacticsFallback.Rule,
        [](const StyleScope &scope, const CSSOMStringAtom &name) -> RefPtr<const StyleProperties>
        {
          const auto &ruleSet = scope.ResolverIfExists()->RuleSets().AuthorRules();
          auto rule = ruleSet.PositionTryRuleForName(name);
          if (!rule)
          {
            return nullptr;
          }
          return ShareRef(rule->Properties());
        });
    };

    auto builderFallback =
      ComputedStyleBuilderPositionTryFallback {.Properties = resolveFallbackProperties()};
    if (const auto &tactics = fallback.RuleAndTacticsFallback.Tactics)
    {
      builderFallback.Tactics.assign(tactics->begin(), tactics->end());
    }

    return ResolveAgainInDifferentContext(resolvedStyle, styleable, *resolutionContext.ParentStyle,
                                          PropertyCascade::NormalPropertyTypes(), krys::move(builderFallback),
                                          resolutionContext);
  }

  const ComputedStyle &StyleTreeResolver::PositionOptions::OriginalStyle() const noexcept
  {
    krys_debug_assert(!OptionStyles.empty());
    krys_debug_assert(OptionStyles[0].Style);
    return *OptionStyles[0].Style;
  }

  UniquePtr<ComputedStyle> StyleTreeResolver::PositionOptions::CurrentOption() const noexcept
  {
    krys_debug_assert(Index < OptionStyles.size());
    krys_debug_assert(OptionStyles[Index].Style);
    return ComputedStyle::ClonePtr(*OptionStyles[Index].Style);
  }

  void StyleTreeResolver::SortPositionOptionsIfNeeded(PositionOptions &options,
                                                      const Styleable &styleable) noexcept
  {
    if (options.Sorted)
    {
      return;
    }
    options.Sorted = true;

    auto *box = DynamicDowncast<RenderBox>(styleable.Renderer());
    if (!box || !box->IsOutOfFlowPositioned())
    {
      return;
    }

    auto order = options.OriginalStyle().PositionTryOrder();
    if (order != computed::PositionTryOrder::Normal && options.OptionStyles.size() > 2)
    {
      // "For each entry in the position options list, apply that position option to the box, and find the
      // specified inset-modified containing block size that results from those styles."
      // @see https://drafts.csswg.org/css-anchor-position-1/#position-try-order-property
      auto boxAxis = BoxAxisForPositionTryOrder(order, options.OriginalStyle().GetWritingMode());

      struct SortingOption
      {
        PositionOption Option;
        LayoutUnit ContainingBlockSize;
      };

      List<SortingOption> optionsForSorting;
      optionsForSorting.reserve(options.OptionStyles.size());

      for (size_t i = 1; i < options.OptionStyles.size(); ++i)
      {
        auto constraints = PositionedLayoutConstraints {*box, *options.OptionStyles[i].Style, boxAxis};
        constraints.ComputeInsets();
        optionsForSorting.push_back(
          {krys::move(options.OptionStyles[i]), constraints.InsetModifiedContainingSize()});
      }

      // "Stably sort the position options list according to this size, with the largest coming first."
      std::ranges::stable_sort(optionsForSorting, std::ranges::greater {},
                               &SortingOption::ContainingBlockSize);

      for (size_t i = 0; i < optionsForSorting.size(); ++i)
      {
        options.OptionStyles[i + 1] = krys::move(optionsForSorting[i].Option);
      }
    }

    // If the styleable has a last successful position option...
    if (auto lastSuccessfulIndex =
          _document->StyleScope().AnchorPositioning().LastSuccessfulPositionOptionIndexFor(styleable))
    {
      // ... find which style in options.OptionStyles has that index
      auto lastSuccessfulOption =
        std::ranges::find_if(options.OptionStyles,
                             [&](const auto &option)
                             {
                               krys_debug_assert(option.Style);
                               return option.Style->UsedPositionOptionIndex() == *lastSuccessfulIndex;
                             });

      // If there's one, move it to the beginning.
      // (if it's at index zero, do nothing since it's already at the beginning)
      if (lastSuccessfulOption != options.OptionStyles.end()
          && lastSuccessfulOption != options.OptionStyles.begin())
      {
        std::rotate(options.OptionStyles.begin(), lastSuccessfulOption, lastSuccessfulOption + 1);
      }
    }
  }

  Maybe<ResolvedStyle>
    StyleTreeResolver::TryChoosePositionOption(const Styleable &styleable,
                                               const StyleResolutionContext &resolutionContext) noexcept
  {
    // @see https://drafts.csswg.org/css-anchor-position-1/#fallback-apply

    AnchorPositionedKey anchorPositionedKey {ShareRefPtr<const web::Element>(&styleable.Element),
                                             styleable.PseudoElementIdentifier};

    auto optionIt = _positionOptions.find(anchorPositionedKey);
    if (optionIt == _positionOptions.end())
    {
      return null;
    }

    auto &options = optionIt->second;

    SortPositionOptionsIfNeeded(options, styleable);

    auto invalidateQueryContainer = [&]
    {
      // Pseudo-elements can't be query containers, so skip invalidating for pseudo-elements.
      if (styleable.PseudoElementIdentifier)
      {
        return;
      }

      auto iter = _queryContainerStates.find(ShareRef(styleable.Element));
      if (iter == _queryContainerStates.end())
      {
        return;
      }

      iter->second.Invalidated = false;
    };

    auto *renderer = DynamicDowncast<RenderBox>(styleable.Renderer());
    if (!renderer)
    {
      invalidateQueryContainer();

      options.Chosen = true;
      options.Index = 0;
      return ResolvedStyle {ComputedStyle::ClonePtr(options.OriginalStyle())};
    }

    // On the first try, we force apply the original style (which _could_ be different from the existing
    // style, since the original style might have a fallback applied to it)
    if (options.IsFirstTry)
    {
      invalidateQueryContainer();

      options.IsFirstTry = false;
      options.Index = 0;
      return ResolvedStyle {options.CurrentOption()};
    }

    if (!options.Chosen)
    {
      krys_debug_assert(options.Index < options.OptionStyles.size());

      auto &option = options.OptionStyles[options.Index];
      auto newScrollContainerSize = ScrollContainerSizeForPositionOptions(styleable);

      // Re-generate the options if a scrollbar change changes the view size. It may affect anchor() function
      // resolution.
      if (option.ScrollContainerSizeOnGeneration != newScrollContainerSize)
      {
        option.ScrollContainerSizeOnGeneration = newScrollContainerSize;
        if (option.Option)
        {
          option.Style = GeneratePositionOption(*option.Option, options.OriginalResolvedStyle, styleable,
                                                resolutionContext);
        }

        return ResolvedStyle {options.CurrentOption()};
      }
    }

    // We can't test for overflow before the box has been positioned.
    auto stateIt = _treeResolutionState.AnchorPositionedStates.find(anchorPositionedKey);
    if (stateIt != _treeResolutionState.AnchorPositionedStates.end()
        && stateIt->second->Stage < AnchorPositionResolutionStage::Positioned)
    {
      return ResolvedStyle {options.CurrentOption()};
    }

    if (!css::OverflowsInsetModifiedContainingBlock(*renderer))
    {
      // We don't overflow anymore so this is a good style.
      options.Chosen = true;
      return ResolvedStyle {options.CurrentOption()};
    }

    if (options.Chosen)
    {
      // We have already chosen.
      return ResolvedStyle {options.CurrentOption()};
    }

    // Next option to try if this doesn't work.
    ++options.Index;

    invalidateQueryContainer();

    if (options.Index >= options.OptionStyles.size())
    {
      // None of the options worked, return back to the original.
      options.Index = 0;
      options.Chosen = true;
      return ResolvedStyle {options.CurrentOption()};
    }

    return ResolvedStyle {options.CurrentOption()};
  }

  void StyleTreeResolver::UpdateForPositionVisibility(ComputedStyle &style,
                                                      const Styleable &styleable) noexcept
  {
    if (!HasResolvedAnchorPosition(styleable))
    {
      return;
    }

    auto shouldHideAnchorPositioned = [&]
    {
      auto *anchored = DynamicDowncast<RenderBox>(styleable.Renderer());
      if (!anchored)
      {
        return false;
      }

      if (style.PositionVisibility().Contains(computed::PositionVisibilityValue::AnchorsVisible))
      {
        // "If the box has a default anchor box but that anchor box is invisible or clipped by intervening
        // boxes, the box’s visibility property computes to force-hidden."
        if (css::IsDefaultAnchorInvisibleOrClippedByInterveningBoxes(*anchored))
        {
          return true;
        }
      }
      if (style.PositionVisibility().Contains(computed::PositionVisibilityValue::NoOverflow))
      {
        if (css::OverflowsInsetModifiedContainingBlock(*anchored))
        {
          return true;
        }
      }
      if (style.PositionVisibility().Contains(computed::PositionVisibilityValue::AnchorsValid))
      {
        auto stateIt = _treeResolutionState.AnchorPositionedStates.find(
          {ShareRefPtr<const web::Element>(&styleable.Element), styleable.PseudoElementIdentifier});
        if (stateIt != _treeResolutionState.AnchorPositionedStates.end())
        {
          for (const auto &[name, anchorElement] : stateIt->second->AnchorElements)
          {
            if (!anchorElement)
            {
              return true;
            }
          }
        }
      }
      return false;
    };

    // FIXME: Implement via "visibility: force-hidden".
    if (shouldHideAnchorPositioned())
    {
      style.SetIsForceHidden();
    }
  }

  bool StyleTreeResolver::HasUnresolvedAnchorPosition(const Styleable &styleable) const noexcept
  {
    auto it = _treeResolutionState.AnchorPositionedStates.find(
      {ShareRefPtr<const web::Element>(&styleable.Element), styleable.PseudoElementIdentifier});
    return it != _treeResolutionState.AnchorPositionedStates.end()
           && it->second->Stage < AnchorPositionResolutionStage::Resolved;
  }

  bool StyleTreeResolver::HasResolvedAnchorPosition(const Styleable &styleable) const noexcept
  {
    auto it = _treeResolutionState.AnchorPositionedStates.find(
      {ShareRefPtr<const web::Element>(&styleable.Element), styleable.PseudoElementIdentifier});
    return it != _treeResolutionState.AnchorPositionedStates.end()
           && it->second->Stage >= AnchorPositionResolutionStage::Resolved;
  }

  void StyleTreeResolver::CollectChangedAnchorNames(const ComputedStyle &newStyle,
                                                    const ComputedStyle *currentStyle) noexcept
  {
    // A changed anchor name is either a name being added, a name being removed, or a name whose
    // interpretation changes. This may change which elements get anchored to it.

    if (!currentStyle || currentStyle->AnchorNames() != newStyle.AnchorNames())
    {
      // This could check which individual names differ but usually there is just one.
      auto addChanged = [&](const ComputedStyle &style)
      {
        for (const auto &name : style.AnchorNames())
        {
          _changedAnchorNames.insert(name.Name);
        }
      };
      if (currentStyle)
      {
        addChanged(*currentStyle);
      }
      addChanged(newStyle);
    }

    // Only anchor-names in self and descendants are affected by anchor-scope so we need to check only if
    // there is an existing style.
    if (currentStyle && currentStyle->AnchorScope() != newStyle.AnchorScope())
    {
      auto addChanged = [&](const ComputedStyle &style)
      {
        switch (style.AnchorScope().Type)
        {
          case computed::NameScope::Type::None: break;
          case computed::NameScope::Type::All:
            // This affects desdendants too so lets just say all names are invalid.
            _allAnchorNamesInvalid = true;
            break;
          case computed::NameScope::Type::Ident:
            // A scope change changes interpretation of these names.
            for (const auto &name : style.AnchorScope().Names)
            {
              _changedAnchorNames.insert(name.Value);
            }
            break;
        }
      };
      addChanged(*currentStyle);
      addChanged(newStyle);
    }
  }

  static List<Func<void()>> &PostResolutionCallbackQueue() noexcept
  {
    static List<Func<void()>> vector;
    return vector;
  }

  void DeprecatedQueuePostResolutionCallback(Func<void()> &&callback) noexcept
  {
    PostResolutionCallbackQueue().push_back(krys::move(callback));
  }

  static uint32 ResolutionNestingDepth = 0;

  PostResolutionCallbackDisabler::PostResolutionCallbackDisabler(Document &,
                                                                 DrainCallbacks drainCallbacks) noexcept
      : _drainCallbacks(drainCallbacks)
  {
    ++ResolutionNestingDepth;

    // FIXME: Suspend the loader's pending requests and the page's memory cache client calls.
  }

  PostResolutionCallbackDisabler::~PostResolutionCallbackDisabler() noexcept
  {
    if (ResolutionNestingDepth == 1)
    {
      if (_drainCallbacks == DrainCallbacks::Yes)
      {
        // Get size each time through the loop because a callback can add more callbacks to the end of the
        // queue.
        auto &queue = PostResolutionCallbackQueue();
        for (size_t i = 0; i < queue.size(); ++i)
        {
          auto callback = krys::move(queue[i]);
          callback();
        }
        queue.clear();
      }

      // FIXME: Resume the page's memory cache client calls and the loader's pending requests.
    }

    --ResolutionNestingDepth;
  }

  bool PostResolutionCallbacksAreSuspended() noexcept
  {
    return ResolutionNestingDepth;
  }
}
