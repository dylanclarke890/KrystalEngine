/*
 * Copyright (C) 2013-2025 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryFallback.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/PropertyCascade.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementIdentifier.hpp"
#include "Krystal.Web/CSS/Resolution/ResolvedStyle.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/SelectorMatchingState.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/Resolution/StyleChange.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Resolution/StyleTreeResolutionState.hpp"
#include "Krystal.Web/CSS/Resolution/StyleUpdate.hpp"
#include "Krystal.Web/CSS/Resolution/StyleValidity.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"

namespace krys::web
{
  class Document;
  class Element;
  class ShadowRoot;
}

namespace krys::web::css
{
  enum class IsInDisplayNoneTree : bool
  {
    No,
    Yes,
  };

  /// @brief Resolves the styles of a document's elements that need resolving, walking the composed tree, and
  /// collects what changed into a StyleUpdate for the render tree. Elements whose styles depend on layout
  /// (query containers' contents, anchor-positioned boxes) are resolved over several passes, with layout in
  /// between.
  /// @note Its members are defined by area: the walk here, and pseudo-elements, animations and anchor
  /// positioning in the files named after them.
  class StyleTreeResolver
  {
    KRYS_NON_COPY_MOVABLE(StyleTreeResolver);

    enum class ResolutionType : uint8
    {
      RebuildUsingExisting,
      AnimationOnly,
      InheritFastPath,
      FullWithMatchResultCache,
      Full,
    };

    enum class LayoutInterleavingAction : uint8
    {
      None,
      SkipDescendants,
    };

    enum class DescendantsToResolve : uint8
    {
      None,
      RebuildAllUsingExisting,
      ChildrenWithExplicitInherit,
      Children,
      All,
    };

    struct Scope : RefCounted<Scope>
    {
      Ref<StyleResolver> Resolver;
      css::SelectorMatchingState SelectorMatchingState;
      RefPtr<web::ShadowRoot> ShadowRoot;
      RefPtr<Scope> EnclosingScope;

      Scope(Document &document, StyleUpdate &update) noexcept;

      Scope(web::ShadowRoot &shadowRoot, Scope &enclosingScope) noexcept;

      ~Scope() noexcept;
    };

    struct Parent
    {
      web::Element *Element;
      const ComputedStyle &Style;
      EnumSet<StyleChange> Changes;
      StyleTreeResolver::DescendantsToResolve DescendantsToResolve {
        StyleTreeResolver::DescendantsToResolve::None};
      bool DidPushScope {false};

      /// @brief Whether something in the flow comes before the child being resolved, so that no block from it
      /// on has this element's first formatted line.
      bool IsPastFirstLine {false};

      /// @brief Whether that's more than inline boxes, so that nothing from it on has its first letter.
      bool IsPastFirstLetter {false};

      /// @brief Whether nothing in the flow comes before its box in its parent's.
      bool IsFirstInFlow {true};

      bool NeedsUpdateQueryContainerDependentStyle {false};
      css::IsInDisplayNoneTree IsInDisplayNoneTree {css::IsInDisplayNoneTree::No};

      explicit Parent(Document &document) noexcept;

      Parent(web::Element &element, const ComputedStyle &style, EnumSet<StyleChange> changes,
             StyleTreeResolver::DescendantsToResolve descendantsToResolve,
             css::IsInDisplayNoneTree isInDisplayNoneTree) noexcept;
    };

    // States relevant to deferring and resuming descendant resolution.
    // Also see deferDescendantResolution and resumeDescendantResolutionIfNeeded.
    struct DeferredDescendantResolutionState
    {
      EnumSet<StyleChange> Changes;
      StyleTreeResolver::DescendantsToResolve DescendantsToResolve {
        StyleTreeResolver::DescendantsToResolve::None};
    };

    struct QueryContainerState
    {
      bool Invalidated {false};
    };

    struct PositionOption
    {
      // New style after applying the option.
      UniquePtr<ComputedStyle> Style;

      // The position option used to generate the style. If option is null, no position option is used.
      Maybe<computed::PositionTryFallback> Option;

      // The size of the content box of the element when the style is generated.
      // Non-overlay scrollbars appearing or disappearing may affect the content box size that anchor
      // functions are resolved against.
      Maybe<LayoutSize> ScrollContainerSizeOnGeneration;
    };

    struct PositionOptions
    {
      // Array of option styles. By convention, the original style is at index 0.
      List<PositionOption> OptionStyles;
      ResolvedStyle OriginalResolvedStyle;
      size_t Index {0};
      bool Sorted {false};
      bool Chosen {false};
      bool IsFirstTry {true};

      KRYS_NODISCARD const ComputedStyle &OriginalStyle() const noexcept;

      KRYS_NODISCARD UniquePtr<ComputedStyle> CurrentOption() const noexcept;
    };

  private:
    Ref<Document> _document;
    UniquePtr<ComputedStyle> _computedDocumentElementStyle;
    /// @brief The document element's new style while its pseudo-elements are resolved.
    const ComputedStyle *_newDocumentElementStyle {nullptr};

    List<Ref<Scope>> _scopeStack;
    List<Parent> _parentStack;
    bool _didSeePendingStylesheet {false};

    HashMap<Ref<web::Element>, DeferredDescendantResolutionState> _deferredDescendantResolutionStates;
    bool _needsInterleavedLayout {false};
    bool _didFirstInterleavedLayout {false};

    HashMap<Ref<web::Element>, QueryContainerState> _queryContainerStates;

    // This state gets passes to the style builder and holds state for a single tree resolution, including
    // over any interleaving.
    StyleTreeResolutionState _treeResolutionState;
    HashMap<Ref<const web::Element>, UniquePtr<ComputedStyle>> _savedBeforeResolutionStylesForInterleaving;

    HashMap<AnchorPositionedKey, PositionOptions, AnchorPositionedKeyHash> _positionOptions;

    HashSet<CSSOMStringAtom> _changedAnchorNames;
    bool _allAnchorNamesInvalid {false};

    UniquePtr<StyleUpdate> _update;

  public:
    explicit StyleTreeResolver(Document &document, UniquePtr<StyleUpdate> update = {}) noexcept;

    ~StyleTreeResolver() noexcept;

    /// @brief Resolves the styles that need resolving.
    /// @return The update to apply to the render tree, or null if nothing changed.
    KRYS_NODISCARD UniquePtr<StyleUpdate> Resolve() noexcept;

    KRYS_NODISCARD bool NeedsInterleavedLayout() const noexcept
    {
      return _needsInterleavedLayout;
    }

  private:
    /// @brief Invalidates the elements whose layout-dependent resolution isn't finished (query containers,
    /// anchor-positioned elements, unchosen position options), so the next pass after layout reaches them.
    void InvalidateForInterleavedLayout() noexcept;

    /// @brief Invalidates the anchor-positioned elements that use an anchor name whose meaning changed.
    void InvalidateForChangedAnchorNames() noexcept;

    KRYS_NODISCARD ResolvedStyle StyleForStyleable(const Styleable &styleable, ResolutionType resolutionType,
                                                   const StyleResolutionContext &resolutionContext,
                                                   const ComputedStyle *existingStyle) noexcept;

    void ResolveComposedTree() noexcept;

    KRYS_NODISCARD const ComputedStyle *ExistingStyle(const web::Element &element) noexcept;

    KRYS_NODISCARD LayoutInterleavingAction UpdateStateForQueryContainer(
      web::Element &element, const ComputedStyle *style, DescendantsToResolve &descendantsToResolve) noexcept;

    KRYS_NODISCARD LayoutInterleavingAction UpdateAnchorPositioningState(web::Element &element,
                                                                         const ComputedStyle *style) noexcept;

    void GeneratePositionOptionsIfNeeded(const ResolvedStyle &resolvedStyle, const Styleable &styleable,
                                         const StyleResolutionContext &resolutionContext) noexcept;

    KRYS_NODISCARD UniquePtr<ComputedStyle>
      GeneratePositionOption(const computed::PositionTryFallback &fallback,
                             const ResolvedStyle &resolvedStyle, const Styleable &styleable,
                             const StyleResolutionContext &resolutionContext) noexcept;

    void SortPositionOptionsIfNeeded(PositionOptions &options, const Styleable &styleable) noexcept;

    KRYS_NODISCARD Maybe<ResolvedStyle>
      TryChoosePositionOption(const Styleable &styleable,
                              const StyleResolutionContext &resolutionContext) noexcept;

    void UpdateForPositionVisibility(ComputedStyle &style, const Styleable &styleable) noexcept;

    // For elements requiring style/layout interleaving (anchor-positioned and query
    // containers), descendant resolution is deferred on the first style resolution
    // pass and resumed in subsequent passes.
    // When deferral is needed, deferDescendantResolution saves the internal state
    // relevant to which descendants should be resolved.
    void DeferDescendantResolution(web::Element &element, EnumSet<StyleChange> changes,
                                   DescendantsToResolve descendantsToResolve) noexcept;

    // When descendant resolution can be resumed, resumeDescendantResolutionIfNeeded
    // restores the previously saved state (if there is)
    void ResumeDescendantResolutionIfNeeded(web::Element &element, EnumSet<StyleChange> &changes,
                                            DescendantsToResolve &descendantsToResolve) noexcept;

    KRYS_NODISCARD Pair<ElementStyleUpdate, DescendantsToResolve>
      ResolveElement(web::Element &element, const ComputedStyle *existingStyle,
                     ResolutionType resolutionType) noexcept;

    KRYS_NODISCARD ElementStyleUpdate CreateAnimatedElementUpdate(
      ResolvedStyle resolvedStyle, const Styleable &styleable, EnumSet<StyleChange> parentChanges,
      const StyleResolutionContext &resolutionContext,
      css::IsInDisplayNoneTree isInDisplayNoneTree = css::IsInDisplayNoneTree::No) noexcept;

    /// @brief Applies @p styleable's keyframe effects to @p resolvedStyle, and the declarations that win over
    /// or depend on them.
    KRYS_NODISCARD Pair<UniquePtr<ComputedStyle>, EnumSet<AnimationImpact>>
      ApplyAnimations(ResolvedStyle resolvedStyle, const Styleable &styleable, const ComputedStyle *oldStyle,
                      bool hasUnresolvedAnchorPosition,
                      const StyleResolutionContext &resolutionContext) noexcept;

    KRYS_NODISCARD UniquePtr<ComputedStyle>
      ResolveStartingStyle(const ResolvedStyle &resolvedStyle, const Styleable &styleable,
                           const StyleResolutionContext &resolutionContext) noexcept;

    KRYS_NODISCARD UniquePtr<ComputedStyle>
      ResolveAfterChangeStyleForNonAnimated(const ResolvedStyle &resolvedStyle, const Styleable &styleable,
                                            const StyleResolutionContext &resolutionContext) noexcept;

    KRYS_NODISCARD UniquePtr<ComputedStyle>
      ResolveAgainInDifferentContext(const ResolvedStyle &resolvedStyle, const Styleable &styleable,
                                     const ComputedStyle &parentStyle,
                                     EnumSet<PropertyCascade::PropertyType> properties,
                                     Maybe<ComputedStyleBuilderPositionTryFallback> &&positionTryFallback,
                                     const StyleResolutionContext &resolutionContext) noexcept;

    KRYS_NODISCARD const ComputedStyle &
      ParentAfterChangeStyle(const Styleable &styleable,
                             const StyleResolutionContext &resolutionContext) const noexcept;

    KRYS_NODISCARD HashSet<AnimatableCSSProperty> ApplyCascadeAfterAnimation(
      ComputedStyle &animatedStyle, const AnimatableCSSPropertySet &animatedProperties,
      const AnimatableCSSPropertySet &transitioningProperties, const MatchResult &matchResult,
      const web::Element &element, const StyleResolutionContext &resolutionContext) noexcept;

    KRYS_NODISCARD Maybe<ElementStyleUpdate>
      ResolvePseudoElement(web::Element &element, const PseudoElementIdentifier &pseudoElementIdentifier,
                           const ElementStyleUpdate &elementUpdate,
                           css::IsInDisplayNoneTree isInDisplayNoneTree,
                           const ComputedStyle *existingStyle) noexcept;

    KRYS_NODISCARD Maybe<ElementStyleUpdate>
      ResolveAncestorPseudoElement(web::Element &element,
                                   const PseudoElementIdentifier &pseudoElementIdentifier,
                                   const ElementStyleUpdate &elementUpdate) noexcept;

    KRYS_NODISCARD Maybe<ResolvedStyle>
      ResolveAncestorFirstLinePseudoElement(web::Element &element,
                                            const ElementStyleUpdate &elementUpdate) noexcept;

    KRYS_NODISCARD Maybe<ResolvedStyle>
      ResolveAncestorFirstLetterPseudoElement(web::Element &element, const ElementStyleUpdate &elementUpdate,
                                              StyleResolutionContext &resolutionContext) noexcept;

    void ResetStyleForNonRenderedDescendants(web::Element &subtreeRoot) noexcept;

    KRYS_NODISCARD Scope &GetScope() noexcept
    {
      return *_scopeStack.back();
    }

    KRYS_NODISCARD const Scope &GetScope() const noexcept
    {
      return *_scopeStack.back();
    }

    KRYS_NODISCARD Parent &GetParent() noexcept
    {
      return _parentStack.back();
    }

    KRYS_NODISCARD const Parent &GetParent() const noexcept
    {
      return _parentStack.back();
    }

    void PushScope(web::ShadowRoot &shadowRoot) noexcept;

    void PushEnclosingScope() noexcept;

    void PopScope() noexcept;

    void PushParent(web::Element &element, const ComputedStyle &style, EnumSet<StyleChange> changes,
                    DescendantsToResolve descendantsToResolve,
                    css::IsInDisplayNoneTree isInDisplayNoneTree) noexcept;

    void PopParent() noexcept;

    void PopParentsToDepth(uint32 depth) noexcept;

    KRYS_NODISCARD DescendantsToResolve ComputeDescendantsToResolve(const ElementStyleUpdate &update,
                                                                    const ComputedStyle *existingStyle,
                                                                    StyleValidity validity) const noexcept;

    KRYS_NODISCARD static Maybe<ResolutionType>
      DetermineResolutionType(const web::Element &element, const ComputedStyle *existingStyle,
                              DescendantsToResolve parentDescendantsToResolve,
                              EnumSet<StyleChange> parentChanges) noexcept;

    static void ResetDescendantStyleRelations(web::Element &element,
                                              DescendantsToResolve descendantsToResolve) noexcept;

    KRYS_NODISCARD StyleResolutionContext MakeResolutionContext() noexcept;

    KRYS_NODISCARD StyleResolutionContext
      MakeResolutionContextForPseudoElement(const ElementStyleUpdate &elementUpdate,
                                            const PseudoElementIdentifier &pseudoElementIdentifier) noexcept;

    KRYS_NODISCARD Maybe<StyleResolutionContext>
      MakeResolutionContextForInheritedFirstLine(const ElementStyleUpdate &elementUpdate,
                                                 const ComputedStyle &inheritStyle) noexcept;

    KRYS_NODISCARD const Parent *BoxGeneratingParent() const noexcept;

    KRYS_NODISCARD const ComputedStyle *ParentBoxStyle() const noexcept;

    KRYS_NODISCARD const ComputedStyle *
      ParentBoxStyleForPseudoElement(const ElementStyleUpdate &elementUpdate) const noexcept;

    KRYS_NODISCARD const ComputedStyle *DocumentElementStyle() const noexcept;

    // This returns the style that was in effect (applied to the render tree) before we started the style
    // resolution. Layout interleaving may cause different styles to be applied during the style resolution.
    KRYS_NODISCARD const ComputedStyle *
      BeforeResolutionStyle(const web::Element &element,
                            const Maybe<PseudoElementIdentifier> &pseudoElementIdentifier) const noexcept;

    void SaveBeforeResolutionStyleForInterleaving(const web::Element &element) noexcept;

    KRYS_NODISCARD bool HasUnresolvedAnchorPosition(const Styleable &styleable) const noexcept;

    KRYS_NODISCARD bool HasResolvedAnchorPosition(const Styleable &styleable) const noexcept;

    void CollectChangedAnchorNames(const ComputedStyle &newStyle, const ComputedStyle *currentStyle) noexcept;

    /// @brief Forgets @p styleable's last successful position option if its style changed in a way that makes
    /// it stale.
    /// @see https://drafts.csswg.org/css-anchor-position-1/#last-successful-position-option
    void ForgetLastSuccessfulPositionOptionIfNeeded(const Styleable &styleable, const ComputedStyle *oldStyle,
                                                    const ComputedStyle *newStyle) noexcept;

    /// @brief Whether @p element with @p newStyle has or needs a box, or had one.
    KRYS_NODISCARD static bool AffectsRenderedSubtree(web::Element &element,
                                                      const ComputedStyle &newStyle) noexcept;
  };

  KRYS_NODISCARD inline bool SupportsFirstLineAndLetterPseudoElement(const ComputedStyle &style) noexcept
  {
    auto display = style.Display();
    return display == computed::Display::Block || display == computed::Display::ListItem
           || display == computed::Display::InlineBlock || display == computed::Display::TableCell
           || display == computed::Display::TableCaption || display == computed::Display::FlowRoot;
  }

  /// @brief Whether a box with @p style is in the flow: it neither floats nor is absolutely positioned.
  KRYS_NODISCARD inline bool IsStyleInFlow(const ComputedStyle &style) noexcept
  {
    return !computed::IsOutOfFlow(style.Position()) && style.UsedFloat() == computed::Float::None;
  }

  /// @brief Whether what an element with @p display shows on its parent's lines is in inline boxes, which
  /// take their `::first-line` styles from its parent's.
  KRYS_NODISCARD constexpr bool IsInlineOnParentsLines(computed::Display display) noexcept
  {
    return display == computed::Display::Inline || display == computed::Display::Contents
           || display == computed::Display::Ruby || display == computed::Display::RubyBase;
  }
}
