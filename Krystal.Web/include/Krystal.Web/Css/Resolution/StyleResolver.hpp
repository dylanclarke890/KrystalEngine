/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2003, 2004, 2005, 2006, 2007, 2008, 2009, 2010, 2011, 2012, 2013 Apple Inc. All rights
 * reserved.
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
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/CanMakeWeakPtr.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Animations/KeyframesRule.hpp"
#include "Krystal.Web/Css/Cascade/PropertyCascade.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementRequest.hpp"
#include "Krystal.Web/Css/Resolution/Rules/MatchedDeclarationsCache.hpp"
#include "Krystal.Web/Css/Resolution/Rules/ScopeRuleSets.hpp"
#include "Krystal.Web/Css/Resolution/StyleTreeResolutionState.hpp"
#include "Krystal.Web/Css/Selectors/SelectorEnums.hpp"

namespace krys
{
  class TimingFunction;
}

namespace krys::web::css
{
  class MutableStyleProperties;
  class StyleRule;
}

namespace krys::web
{
  class BlendingKeyframe;
  class BlendingKeyframes;
  class CSSStyleSheet;
  class Document;
  class Element;
  class RenderStyle;

  // MatchOnlyUserAgentRules is used in media queries, where relative units
  // are interpreted according to the document root element style, and styled only
  // from the User Agent Stylesheet rules.
  enum class RuleMatchingBehavior : uint8
  {
    MatchAllRules,
    MatchAllRulesExcludingSMIL,
    MatchOnlyUserAgentRules,
  };
}

namespace krys::web::css
{
  struct CachedMatchResult;
  struct ResolvedStyle;
  struct SelectorMatchingState;
  struct StyleBuilderContext;
  class StyleBuilderState;
  struct UnadjustedStyle;

  struct StyleResolutionContext
  {
    const RenderStyle *ParentStyle;
    const RenderStyle *ParentBoxStyle {nullptr};
    // This needs to be provided during style resolution when up-to-date document element style is not
    // available via DOM.
    const RenderStyle *DocumentElementStyle {nullptr};
    css::SelectorMatchingState *SelectorMatchingState {nullptr};
    css::StyleTreeResolutionState *TreeResolutionState {nullptr};

    bool IsSVGUseTreeRoot {false};
  };

  using KeyframesRuleMap = HashMap<CSSOMStringAtom, RefPtr<css::KeyframesRule>>;

  /// @brief Resolves the style of the elements of a document or of shadow trees from the rule sets of their
  /// style sheets.
  class StyleResolver : public RefCounted<StyleResolver>, public CanMakeWeakPtr<StyleResolver>
  {
    KRYS_NON_COPY_MOVABLE(StyleResolver);

  public:
    // Style resolvers are shared between shadow trees with identical styles. That's why we don't simply
    // provide a Style::Scope.
    enum class ScopeType : bool
    {
      Document,
      ShadowTree,
    };

    // These methods will give back the set of rules that matched for a given element (or a pseudo-element).
    enum CSSRuleFilter : uint32
    {
      UAAndUserCSSRules = 1 << 1,
      AuthorCSSRules = 1 << 2,
      EmptyCSSRules = 1 << 3,
      AllButEmptyCSSRules = UAAndUserCSSRules | AuthorCSSRules,
      AllCSSRules = AllButEmptyCSSRules | EmptyCSSRules,
    };

  private:
    class State;

    WeakPtr<web::Document> _document;
    const ScopeType _scopeType;

    ScopeRuleSets _ruleSets;

    KeyframesRuleMap _keyframesRuleMap;

    css::mq::MediaQueryEvaluator _mediaQueryEvaluator;
    UniquePtr<RenderStyle> _rootDefaultStyle;

    MatchedDeclarationsCache _matchedDeclarationsCache;

    bool _matchAuthorAndUserStyles {true};
    bool _isSharedBetweenShadowTrees {false};

    StyleResolver(web::Document &document, ScopeType scopeType) noexcept;

  public:
    ~StyleResolver() noexcept;

    KRYS_NODISCARD static Ref<StyleResolver> Create(web::Document &document, ScopeType scopeType) noexcept;

    KRYS_NODISCARD UnadjustedStyle
      UnadjustedStyleForElement(Element &element, const StyleResolutionContext &context,
                                RuleMatchingBehavior = RuleMatchingBehavior::MatchAllRules) noexcept;

    KRYS_NODISCARD UnadjustedStyle UnadjustedStyleForCachedMatchResult(
      Element &element, const StyleResolutionContext &context, CachedMatchResult cachedResult) noexcept;

    KRYS_NODISCARD ResolvedStyle
      StyleForElement(Element &element, const StyleResolutionContext &context,
                      RuleMatchingBehavior = RuleMatchingBehavior::MatchAllRules) noexcept;

    KRYS_NODISCARD Maybe<ResolvedStyle>
      StyleForPseudoElement(Element &element, const PseudoElementRequest &pseudoElementRequest,
                            const StyleResolutionContext &context) noexcept;

    KRYS_NODISCARD web::Document &Document() noexcept;

    KRYS_NODISCARD const web::Document &Document() const noexcept;

    KRYS_NODISCARD ScopeType GetScopeType() const noexcept
    {
      return _scopeType;
    }

    void AppendAuthorStyleSheets(Span<const RefPtr<CSSStyleSheet>> styleSheets) noexcept;

    KRYS_NODISCARD ScopeRuleSets &RuleSets() noexcept
    {
      return _ruleSets;
    }

    KRYS_NODISCARD const ScopeRuleSets &RuleSets() const noexcept
    {
      return _ruleSets;
    }

    KRYS_NODISCARD const css::mq::MediaQueryEvaluator &MediaQueryEvaluator() const noexcept
    {
      return _mediaQueryEvaluator;
    }

    KRYS_NODISCARD bool IsAnimationNameValid(const CSSOMString &name) const noexcept;

    /// @brief Fills @p list with the keyframes of the `@keyframes` rule it names, each with its style.
    /// @return Whether there's such a rule.
    bool KeyframeStylesForAnimation(Element &element, const RenderStyle &elementStyle,
                                    const StyleResolutionContext &context, BlendingKeyframes &list,
                                    const TimingFunction *defaultTimingFunction) const noexcept;

    /// @brief The style of @p elementStyle with @p keyframe's declarations applied; adds the properties it
    /// animates to @p blendingKeyframe.
    KRYS_NODISCARD UniquePtr<RenderStyle> StyleForKeyframe(Element &element, const RenderStyle &elementStyle,
                                                           const StyleResolutionContext &context,
                                                           const css::KeyframeRule &keyframe,
                                                           BlendingKeyframe &blendingKeyframe) const noexcept;

    KRYS_NODISCARD List<RefPtr<const css::StyleRule>>
      StyleRulesForElement(const Element *element, uint32 rulesToInclude = AllButEmptyCSSRules) noexcept;

    KRYS_NODISCARD List<RefPtr<const css::StyleRule>>
      PseudoStyleRulesForElement(const Element *element,
                                 const Maybe<PseudoElementRequest> &pseudoElementIdentifier,
                                 uint32 rulesToInclude = AllButEmptyCSSRules) noexcept;

    KRYS_NODISCARD bool HasSelectorForId(const CSSOMStringAtom &idValue) const noexcept;

    KRYS_NODISCARD bool HasSelectorForAttribute(const Element &element,
                                                const CSSOMStringAtom &attributeName) const noexcept;

    KRYS_NODISCARD bool HasViewportDependentMediaQueries() const noexcept;

    KRYS_NODISCARD Maybe<DynamicMediaQueryEvaluationChanges> EvaluateDynamicMediaQueries() noexcept;

    KRYS_NODISCARD static KeyframesRuleMap &UserAgentKeyframes() noexcept;

    static void AddUserAgentKeyframeStyle(Ref<css::KeyframesRule> &&rule) noexcept;

    void AddKeyframeStyle(Ref<css::KeyframesRule> &&rule) noexcept;

    KRYS_NODISCARD List<Ref<css::KeyframeRule>>
      KeyframeRulesForName(const CSSOMStringAtom &animationName,
                           const TimingFunction *defaultTimingFunction) const noexcept;

    /// @brief A style with the initial values and the document's default font (`medium`), for @p element
    /// (which may be null).
    KRYS_NODISCARD static UniquePtr<RenderStyle> DefaultStyleForElement(const web::Document &document,
                                                                        const Element *element) noexcept;

    KRYS_NODISCARD bool UsesFirstLineRules() const noexcept
    {
      return _ruleSets.Features().UsesFirstLineRules;
    }

    KRYS_NODISCARD bool UsesFirstLetterRules() const noexcept
    {
      return _ruleSets.Features().UsesFirstLetterRules;
    }

    KRYS_NODISCARD bool UsesStartingStyleRules() const noexcept
    {
      return _ruleSets.Features().HasStartingStyleRules;
    }

    void InvalidateMatchedDeclarationsCache() noexcept;

    void ClearCachedDeclarationsAffectedByViewportUnits() noexcept;

    KRYS_NODISCARD bool IsSharedBetweenShadowTrees() const noexcept
    {
      return _isSharedBetweenShadowTrees;
    }

    void SetSharedBetweenShadowTrees() noexcept
    {
      _isSharedBetweenShadowTrees = true;
    }

    KRYS_NODISCARD const RenderStyle *RootDefaultStyle() const noexcept
    {
      return _rootDefaultStyle.get();
    }

  private:
    void Initialize() noexcept;

    KRYS_NODISCARD State InitializeStateAndStyle(const Element &element,
                                                 const StyleResolutionContext &context,
                                                 UniquePtr<RenderStyle> &&initialStyle = {}) noexcept;

    KRYS_NODISCARD StyleBuilderContext GetBuilderContext(State &state) const noexcept;

    void ApplyMatchedProperties(State &state, const MatchResult &matchResult,
                                PropertyCascade::IncludedProperties &&includedProperties) noexcept;

    void SetGlobalStateAfterApplyingProperties(const StyleBuilderState &builderState) noexcept;
  };
}
