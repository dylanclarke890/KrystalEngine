#include "Krystal.Web/CSS/AnchorPosition/AnchorGeometry.hpp"
#include "Krystal.Web/CSS/AnchorPosition/AnchorPositioningTracker.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryOrder.hpp"
#include "Krystal.Web/CSS/AnchorPosition/DefaultAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionFallbackSelection.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionTryRule.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionVisibilityChecks.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Resolution/StyleTreeResolver.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Rendering/PositionedLayoutConstraints.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include <algorithm>

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD AnchorPositionedKey AnchorPositionedKeyFor(const Styleable &styleable) noexcept
    {
      return {ShareRefPtr<const web::Element>(&styleable.Element), styleable.PseudoElementIdentifier};
    }

    /// @brief The element, or `::before` or `::after`, that @p styleable is, if it has a box.
    KRYS_NODISCARD const web::Element *AnchoredElementOf(const Styleable &styleable) noexcept
    {
      const auto *element = &styleable.Element;
      if (styleable.PseudoElementIdentifier)
      {
        element = element->PseudoElementIfExists(*styleable.PseudoElementIdentifier).get();
      }
      return element && element->BoxStyle() ? element : nullptr;
    }

    /// @brief The content box size of the scroll container (or viewport) @p anchored is positioned in, if its
    /// scrollbars take space: their appearing or going changes what anchor() resolves to.
    KRYS_NODISCARD Maybe<LayoutSize> ScrollContainerSizeForPositionOptions(const Styleable &anchored) noexcept
    {
      if (UsesBoxLayoutForAnchors(anchored.Element.NodeDocument()))
      {
        const auto *element = AnchoredElementOf(anchored);
        return element ? ScrollbarSpaceAround(*element) : null;
      }
      auto *renderer = anchored.Renderer();
      if (!renderer)
      {
        return null;
      }
      const auto &containingBlock = *renderer->ContainingBlock();
      bool isScrollContainer = containingBlock.IsScrollContainerX() || containingBlock.IsScrollContainerY();
      if (containingBlock.CanUseOverlayScrollbars()
          || (!containingBlock.IsRenderView() && !isScrollContainer))
      {
        return null;
      }
      return containingBlock.ContentBoxSize();
    }
  }

  void StyleTreeResolver::ForgetLastSuccessfulPositionOptionIfNeeded(const Styleable &styleable,
                                                                     const ComputedStyle *oldStyle,
                                                                     const ComputedStyle *newStyle) noexcept
  {
    // FIXME: The spec's other conditions.
    if (oldStyle && newStyle
        && (oldStyle->PositionTryFallbacks() != newStyle->PositionTryFallbacks()
            || oldStyle->PositionTryOrder() != newStyle->PositionTryOrder()))
    {
      _document->TreeScopeStyle().AnchorPositioning().ForgetLastSuccessfulPositionOptionIndex(styleable);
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
    // The element and its ::before and ::after note their default anchors and position-visibility.
    auto update = [&](const ComputedStyle *anchoredStyle)
    {
      if (anchoredStyle)
      {
        UpdateAnchorPositionedStateForDefaultAnchorAndPositionVisibility(
          element, *anchoredStyle, _treeResolutionState.AnchorPositionedStates);
      }
    };
    update(style);
    update(style->GetCachedPseudoStyle({PseudoElementType::Before}));
    update(style->GetCachedPseudoStyle({PseudoElementType::After}));
    // Its descendants wait until its anchors are laid out.
    return HasUnresolvedAnchorPosition({element, null}) ? LayoutInterleavingAction::SkipDescendants
                                                        : LayoutInterleavingAction::None;
  }

  bool StyleTreeResolver::HasUnresolvedAnchorPosition(const Styleable &styleable) const noexcept
  {
    auto it = _treeResolutionState.AnchorPositionedStates.find(AnchorPositionedKeyFor(styleable));
    return it != _treeResolutionState.AnchorPositionedStates.end()
           && it->second->Stage < AnchorPositionResolutionStage::Resolved;
  }

  bool StyleTreeResolver::HasResolvedAnchorPosition(const Styleable &styleable) const noexcept
  {
    auto it = _treeResolutionState.AnchorPositionedStates.find(AnchorPositionedKeyFor(styleable));
    return it != _treeResolutionState.AnchorPositionedStates.end()
           && it->second->Stage >= AnchorPositionResolutionStage::Resolved;
  }

  void StyleTreeResolver::CollectChangedAnchorNames(const ComputedStyle &newStyle,
                                                    const ComputedStyle *currentStyle) noexcept
  {
    // A name that's added, removed or means something else can change which elements anchor to it.
    if (!currentStyle || currentStyle->AnchorNames() != newStyle.AnchorNames())
    {
      // Usually only one name changes; all of both styles' are noted.
      for (const auto *style : {currentStyle, &newStyle})
      {
        if (style)
        {
          for (const auto &name : style->AnchorNames())
          {
            _changedAnchorNames.insert(name.Name);
          }
        }
      }
    }
    // anchor-scope changes what names mean in the element's subtree, which only matters if it had a style.
    if (currentStyle && currentStyle->AnchorScope() != newStyle.AnchorScope())
    {
      for (const auto *style : {currentStyle, &newStyle})
      {
        switch (style->AnchorScope().Type)
        {
          case computed::NameScope::Type::None: break;
          case computed::NameScope::Type::All:  _allAnchorNamesInvalid = true; break;
          case computed::NameScope::Type::Ident:
            for (const auto &name : style->AnchorScope().Names)
            {
              _changedAnchorNames.insert(name.Value);
            }
            break;
        }
      }
    }
  }

  void StyleTreeResolver::InvalidateForChangedAnchorNames() noexcept
  {
    for (auto &[address, anchors] :
         _document->TreeScopeStyle().AnchorPositioning().AnchorPositionedToAnchorMap())
    {
      auto anchored = ShareRefPtr(anchors.Element.get());
      bool usesChangedName =
        _allAnchorNamesInvalid
        || std::ranges::any_of(anchors.Anchors, [&](const auto &anchor)
                               { return _changedAnchorNames.contains(anchor.Name.Name()); });
      if (!anchored || !usesChangedName)
      {
        continue;
      }
      // It's resolved again in another pass, finding its anchors again if it was being resolved.
      anchored->InvalidateForResumingAnchorPositionedElementResolution();
      _needsInterleavedLayout = true;
      auto state =
        _treeResolutionState.AnchorPositionedStates.find({anchored, anchors.PseudoElementIdentifier});
      if (state != _treeResolutionState.AnchorPositionedStates.end())
      {
        krys_debug_assert(state->second);
        state->second->Stage = AnchorPositionResolutionStage::FindAnchors;
      }
    }
    _changedAnchorNames.clear();
    _allAnchorNamesInvalid = false;
  }

  const ComputedStyle &StyleTreeResolver::PositionOptions::OriginalStyle() const noexcept
  {
    krys_debug_assert(!OptionStyles.empty() && OptionStyles[0].Style);
    return *OptionStyles[0].Style;
  }

  UniquePtr<ComputedStyle> StyleTreeResolver::PositionOptions::CurrentOption() const noexcept
  {
    krys_debug_assert(Index < OptionStyles.size() && OptionStyles[Index].Style);
    return ComputedStyle::ClonePtr(*OptionStyles[Index].Style);
  }

  void StyleTreeResolver::GeneratePositionOptionsIfNeeded(
    const ResolvedStyle &resolvedStyle, const Styleable &styleable,
    const StyleResolutionContext &resolutionContext) noexcept
  {
    // The position options: the box's own style, then one per position-try-fallbacks entry.
    // @see https://drafts.csswg.org/css-anchor-position-1/#fallback-apply
    auto &style = resolvedStyle.Style;
    if (!style || style->PositionTryFallbacks().IsNone() || !computed::IsOutOfFlow(style->Position()))
    {
      return;
    }
    auto key = AnchorPositionedKeyFor(styleable);
    if (_positionOptions.contains(key))
    {
      return;
    }

    PositionOptions options {.OriginalResolvedStyle = {.Style = ComputedStyle::ClonePtr(*style),
                                                       .Relations = {},
                                                       .MatchResult = resolvedStyle.MatchResult}};
    auto scrollContainerSize = ScrollContainerSizeForPositionOptions(styleable);
    options.OptionStyles.push_back({ComputedStyle::ClonePtr(*style), null, scrollContainerSize});
    size_t index = 0;
    for (const auto &fallback : style->PositionTryFallbacks())
    {
      auto optionIndex = index++;
      if (auto optionStyle =
            GeneratePositionOption(fallback, options.OriginalResolvedStyle, styleable, resolutionContext))
      {
        optionStyle->SetUsedPositionOptionIndex(optionIndex);
        options.OptionStyles.push_back({krys::move(optionStyle), fallback, scrollContainerSize});
      }
    }
    // Options with anchor references are generated again once the anchors are resolved.
    if (!HasUnresolvedAnchorPosition(styleable))
    {
      _positionOptions.emplace(krys::move(key), krys::move(options));
    }
  }

  UniquePtr<ComputedStyle>
    StyleTreeResolver::GeneratePositionOption(const computed::PositionTryFallback &fallback,
                                              const ResolvedStyle &resolvedStyle, const Styleable &styleable,
                                              const StyleResolutionContext &resolutionContext) noexcept
  {
    // An option is the box's declarations with the option's applied over them.
    // @see https://drafts.csswg.org/css-anchor-position-1/#fallback-apply
    if (!resolvedStyle.MatchResult)
    {
      return nullptr;
    }
    auto fallbackProperties = [&]() -> RefPtr<const StyleProperties>
    {
      if (fallback.PositionAreaFallback.Properties)
      {
        krys_debug_assert(!fallback.RuleAndTacticsFallback.Rule && !fallback.RuleAndTacticsFallback.Tactics);
        return fallback.PositionAreaFallback.Properties;
      }
      if (!fallback.RuleAndTacticsFallback.Rule)
      {
        return nullptr;
      }
      // @position-try names are tree-scoped.
      // @see https://drafts.csswg.org/css-shadow-1/#shadow-names
      return TreeScopeStyle::ResolveTreeScopedReference(
        styleable.Element, *fallback.RuleAndTacticsFallback.Rule,
        [](const TreeScopeStyle &scope, const CSSOMStringAtom &name) -> RefPtr<const StyleProperties>
        {
          auto rule = scope.ResolverIfExists()->RuleSets().AuthorRules().PositionTryRuleForName(name);
          return rule ? RefPtr<const StyleProperties> {ShareRef(rule->Properties())} : nullptr;
        });
    };
    ComputedStyleBuilderPositionTryFallback builderFallback {.Properties = fallbackProperties()};
    if (const auto &tactics = fallback.RuleAndTacticsFallback.Tactics)
    {
      builderFallback.Tactics.assign(tactics->begin(), tactics->end());
    }
    return ResolveAgainInDifferentContext(resolvedStyle, styleable, *resolutionContext.ParentStyle,
                                          PropertyCascade::NormalPropertyTypes(), krys::move(builderFallback),
                                          resolutionContext);
  }

  void StyleTreeResolver::SortPositionOptionsIfNeeded(PositionOptions &options,
                                                      const Styleable &styleable) noexcept
  {
    if (std::exchange(options.Sorted, true))
    {
      return;
    }
    const auto usesBoxLayout = UsesBoxLayoutForAnchors(*_document);
    const auto *element = AnchoredElementOf(styleable);
    auto *box = usesBoxLayout ? nullptr : DynamicDowncast<RenderBox>(styleable.Renderer());
    if (!element || !computed::IsOutOfFlow(element->BoxStyle()->Position()) || (!usesBoxLayout && !box))
    {
      return;
    }

    auto order = options.OriginalStyle().PositionTryOrder();
    if (order != computed::PositionTryOrder::Normal && options.OptionStyles.size() > 2)
    {
      // "For each entry in the position options list, apply that position option to the box, and find the
      // specified inset-modified containing block size that results from those styles."
      // "Stably sort the position options list according to this size, with the largest coming first."
      // @see https://drafts.csswg.org/css-anchor-position-1/#position-try-order-property
      auto boxAxis = BoxAxisForPositionTryOrder(order, options.OriginalStyle().GetWritingMode());

      struct SortingOption
      {
        PositionOption Option;
        LayoutUnit ContainingBlockSize;
      };

      List<SortingOption> sorting;
      sorting.reserve(options.OptionStyles.size() - 1);
      for (size_t i = 1; i < options.OptionStyles.size(); ++i)
      {
        if (usesBoxLayout)
        {
          const auto &optionStyle = *options.OptionStyles[i].Style;
          const auto size = InsetModifiedSizeWith(
            *element, optionStyle, MapAxisLogicalToPhysical(optionStyle.GetWritingMode(), boxAxis));
          sorting.push_back({krys::move(options.OptionStyles[i]), size});
          continue;
        }
        PositionedLayoutConstraints constraints {*box, *options.OptionStyles[i].Style, boxAxis};
        constraints.ComputeInsets();
        sorting.push_back({krys::move(options.OptionStyles[i]), constraints.InsetModifiedContainingSize()});
      }
      std::ranges::stable_sort(sorting, std::ranges::greater {}, &SortingOption::ContainingBlockSize);
      for (size_t i = 0; i < sorting.size(); ++i)
      {
        options.OptionStyles[i + 1] = krys::move(sorting[i].Option);
      }
    }

    // The last successful option is tried first.
    // @see https://drafts.csswg.org/css-anchor-position-1/#last-successful-position-option
    auto lastSuccessful =
      _document->TreeScopeStyle().AnchorPositioning().LastSuccessfulPositionOptionIndexFor(styleable);
    if (!lastSuccessful)
    {
      return;
    }
    auto option = std::ranges::find_if(options.OptionStyles,
                                       [&](const PositionOption &candidate)
                                       {
                                         krys_debug_assert(candidate.Style);
                                         return candidate.Style->UsedPositionOptionIndex() == *lastSuccessful;
                                       });
    if (option != options.OptionStyles.end())
    {
      std::rotate(options.OptionStyles.begin(), option, option + 1);
    }
  }

  Maybe<ResolvedStyle>
    StyleTreeResolver::TryChoosePositionOption(const Styleable &styleable,
                                               const StyleResolutionContext &resolutionContext) noexcept
  {
    // Each pass tries the next option, until one doesn't overflow the box's containing block.
    // @see https://drafts.csswg.org/css-anchor-position-1/#fallback-apply
    auto key = AnchorPositionedKeyFor(styleable);
    auto optionsIt = _positionOptions.find(key);
    if (optionsIt == _positionOptions.end())
    {
      return null;
    }
    auto &options = optionsIt->second;
    SortPositionOptionsIfNeeded(options, styleable);

    // A query container's contents are resolved again for each option tried (pseudo-elements aren't query
    // containers).
    auto resumeQueryContainer = [&]
    {
      if (styleable.PseudoElementIdentifier)
      {
        return;
      }
      if (auto it = _queryContainerStates.find(ShareRef(styleable.Element));
          it != _queryContainerStates.end())
      {
        it->second.Invalidated = false;
      }
    };
    auto currentOption = [&]
    {
      return ResolvedStyle {options.CurrentOption()};
    };

    const auto usesBoxLayout = UsesBoxLayoutForAnchors(*_document);
    const auto *element = AnchoredElementOf(styleable);
    auto *renderer = usesBoxLayout ? nullptr : DynamicDowncast<RenderBox>(styleable.Renderer());
    if (!element || (!usesBoxLayout && !renderer))
    {
      resumeQueryContainer();
      options.Chosen = true;
      options.Index = 0;
      return ResolvedStyle {ComputedStyle::ClonePtr(options.OriginalStyle())};
    }
    // The first option (which may differ from the existing style) is tried first.
    if (std::exchange(options.IsFirstTry, false))
    {
      resumeQueryContainer();
      options.Index = 0;
      return currentOption();
    }

    // Scrollbars appearing or going change what anchor() resolves to, so the option is generated again.
    if (!options.Chosen)
    {
      krys_debug_assert(options.Index < options.OptionStyles.size());
      auto &option = options.OptionStyles[options.Index];
      auto scrollContainerSize = ScrollContainerSizeForPositionOptions(styleable);
      if (option.ScrollContainerSizeOnGeneration != scrollContainerSize)
      {
        option.ScrollContainerSizeOnGeneration = scrollContainerSize;
        if (option.Option)
        {
          option.Style = GeneratePositionOption(*option.Option, options.OriginalResolvedStyle, styleable,
                                                resolutionContext);
        }
        return currentOption();
      }
    }

    // Overflow can't be tested before the box is positioned; once it doesn't overflow, or an option was
    // chosen, the current one stays.
    auto state = _treeResolutionState.AnchorPositionedStates.find(key);
    if (state != _treeResolutionState.AnchorPositionedStates.end()
        && state->second->Stage < AnchorPositionResolutionStage::Positioned)
    {
      return currentOption();
    }
    if (!(usesBoxLayout ? OverflowsItsArea(*element) : OverflowsInsetModifiedContainingBlock(*renderer)))
    {
      options.Chosen = true;
      return currentOption();
    }
    if (options.Chosen)
    {
      return currentOption();
    }

    // The next option; if none fits, the first.
    ++options.Index;
    resumeQueryContainer();
    if (options.Index >= options.OptionStyles.size())
    {
      options.Index = 0;
      options.Chosen = true;
    }
    return currentOption();
  }

  void StyleTreeResolver::UpdateForPositionVisibility(ComputedStyle &style,
                                                      const Styleable &styleable) noexcept
  {
    const auto usesBoxLayout = UsesBoxLayoutForAnchors(*_document);
    const auto *element = HasResolvedAnchorPosition(styleable) ? AnchoredElementOf(styleable) : nullptr;
    const auto *anchored =
      element && !usesBoxLayout ? DynamicDowncast<RenderBox>(styleable.Renderer()) : nullptr;
    if (!element || (!usesBoxLayout && !anchored))
    {
      return;
    }
    auto visibility = style.PositionVisibility();
    // "If the box has a default anchor box but that anchor box is invisible or clipped by intervening boxes,
    // the box’s visibility property computes to force-hidden."
    bool hide = visibility.Contains(computed::PositionVisibilityValue::AnchorsVisible)
                && (usesBoxLayout ? IsDefaultAnchorHidden(*element)
                                  : IsDefaultAnchorInvisibleOrClippedByInterveningBoxes(*anchored));
    hide = hide
           || (visibility.Contains(computed::PositionVisibilityValue::NoOverflow)
               && (usesBoxLayout ? OverflowsItsArea(*element) || HasFollowedOutOfContainingBlock(*element)
                                 : OverflowsInsetModifiedContainingBlock(*anchored)));
    if (!hide && visibility.Contains(computed::PositionVisibilityValue::AnchorsValid))
    {
      auto state = _treeResolutionState.AnchorPositionedStates.find(AnchorPositionedKeyFor(styleable));
      hide = state != _treeResolutionState.AnchorPositionedStates.end()
             && std::ranges::any_of(state->second->AnchorElements,
                                    [](const auto &entry) { return !entry.second; });
    }
    // FIXME: Implement via `visibility: force-hidden`.
    if (hide)
    {
      style.SetIsForceHidden();
    }
  }
}
