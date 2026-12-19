/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2003, 2004, 2005, 2006, 2007, 2008, 2009, 2010, 2011 Apple Inc. All rights reserved.
 * Copyright (C) 2013 Google Inc. All rights reserved.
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
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/RuleFeature.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/UserAgentRules.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorList.hpp"

namespace krys::web
{
  class CSSStyleSheet;
}

namespace krys::web::css::mq
{
  class MediaQueryEvaluator;
}

namespace krys::web::css
{
  enum class DeclarationOrigin : uint8;
  class StyleResolver;

  struct InvalidationRuleSet
  {
    RefPtr<css::RuleSet> RuleSet;
    // Invalidation selectors are used for attribute selector and :has() invalidation.
    // For attributes selectors it contains the simple selectors for fast testing of whether an attribute
    // mutation may have an effect. For :has() it contains the complex argument selectors for testing if
    // adding or removing a node may affect :has() matching. Otherwise the list is empty.
    SelectorList InvalidationSelectors;
    css::MatchElement MatchElement;
    css::IsNegation IsNegation;
  };

  enum class SelectorsForStyleAttribute : uint8
  {
    None,
    SubjectPositionOnly,
    NonSubjectPosition,
  };

  /// @brief The rule sets of a resolver: author, user and the document-dependent user agent rules, and the
  /// features and invalidation rule sets collected from them and the default style.
  class ScopeRuleSets
  {
    KRYS_NON_COPY_MOVABLE(ScopeRuleSets);

    template <typename T>
    using AtomMap = HashMap<CSSOMStringAtom, UniquePtr<T>>;
    template <typename T>
    using PseudoClassMap = HashMap<PseudoClassInvalidationKey, UniquePtr<T>, PseudoClassInvalidationKeyHash>;

  private:
    RefPtr<RuleSet> _authorStyle;
    mutable RefPtr<RuleSet> _userAgentMediaQueryStyle;
    RefPtr<RuleSet> _userStyle;

    StyleResolver &_styleResolver;
    mutable RuleFeatureSet _features;
    HashSet<CSSOMStringAtom> _contentAttributeNames;
    mutable RefPtr<RuleSet> _scopeBreakingHasPseudoClassInvalidationRuleSet;
    mutable AtomMap<List<InvalidationRuleSet>> _idInvalidationRuleSets;
    mutable AtomMap<List<InvalidationRuleSet>> _classInvalidationRuleSets;
    mutable AtomMap<List<InvalidationRuleSet>> _attributeInvalidationRuleSets;
    mutable PseudoClassMap<List<InvalidationRuleSet>> _pseudoClassInvalidationRuleSets;
    mutable PseudoClassMap<List<InvalidationRuleSet>> _hasPseudoClassInvalidationRuleSets;

    mutable Maybe<HashSet<CSSOMStringAtom>> _customPropertyNamesInStyleContainerQueries;

    mutable Maybe<SelectorsForStyleAttribute> _cachedSelectorsForStyleAttribute;

    mutable uint32 _defaultStyleVersionOnFeatureCollection {0};
    mutable uint32 _userAgentMediaQueryStyleVersion {0};

    bool _usesSharedUserStyle {false};
    bool _isAuthorStyleDefined {false};

    bool _isInvalidatingStyleWithRuleSets {false};

  public:
    explicit ScopeRuleSets(StyleResolver &styleResolver) noexcept;

    ~ScopeRuleSets() noexcept;

    KRYS_NODISCARD bool IsAuthorStyleDefined() const noexcept
    {
      return _isAuthorStyleDefined;
    }

    KRYS_NODISCARD RuleSet *UserAgentMediaQueryStyle() const noexcept;

    KRYS_NODISCARD RuleSet &AuthorStyle() const noexcept
    {
      return *_authorStyle;
    }

    KRYS_NODISCARD RuleSet *UserStyle() const noexcept;

    KRYS_NODISCARD RuleSet *StyleForDeclarationOrigin(DeclarationOrigin origin) noexcept;

    KRYS_NODISCARD const RuleFeatureSet &Features() const noexcept;

    KRYS_NODISCARD RuleSet *ScopeBreakingHasPseudoClassInvalidationRuleSet() const noexcept
    {
      return _scopeBreakingHasPseudoClassInvalidationRuleSet.get();
    }

    KRYS_NODISCARD const List<InvalidationRuleSet> *
      IdInvalidationRuleSets(const CSSOMStringAtom &id) const noexcept;

    KRYS_NODISCARD const List<InvalidationRuleSet> *
      ClassInvalidationRuleSets(const CSSOMStringAtom &className) const noexcept;

    KRYS_NODISCARD const List<InvalidationRuleSet> *
      AttributeInvalidationRuleSets(const CSSOMStringAtom &attributeName) const noexcept;

    KRYS_NODISCARD const List<InvalidationRuleSet> *
      PseudoClassInvalidationRuleSets(const PseudoClassInvalidationKey &pseudoClassKey) const noexcept;

    KRYS_NODISCARD const List<InvalidationRuleSet> *
      HasPseudoClassInvalidationRuleSets(const PseudoClassInvalidationKey &key) const noexcept;

    KRYS_NODISCARD const HashSet<CSSOMStringAtom> &
      CustomPropertyNamesInStyleContainerQueries() const noexcept;

    KRYS_NODISCARD SelectorsForStyleAttribute GetSelectorsForStyleAttribute() const noexcept;

    void SetUsesSharedUserStyle(bool b) noexcept
    {
      _usesSharedUserStyle = b;
    }

    void InitializeUserStyle() noexcept;

    void ResetAuthorStyle() noexcept;

    void AppendAuthorStyleSheets(Span<const RefPtr<CSSStyleSheet>> styleSheets,
                                 const mq::MediaQueryEvaluator &mediaQueryEvaluator) noexcept;

    void ResetUserAgentMediaQueryStyle() noexcept;

    KRYS_NODISCARD bool HasViewportDependentMediaQueries() const noexcept;

    KRYS_NODISCARD bool HasContainerQueries() const noexcept;

    KRYS_NODISCARD bool HasScopeRules() const noexcept;

    /// @brief Whether a media query that decided which rules a rule set holds gives another result now, so
    /// the rule sets must be built again.
    KRYS_NODISCARD bool MediaQueryResultsChanged(const mq::MediaQueryEvaluator &evaluator) noexcept;

    /// @brief Registers an attribute that generated content reads with `attr()`, so changing it restyles the
    /// element. Registrations outlast collecting the features again.
    void RegisterContentAttribute(const CSSOMStringAtom &attributeName) noexcept;

    /// @brief Marks the rule sets as used by invalidation until the returned guard goes; the features mustn't
    /// be collected again meanwhile.
    KRYS_NODISCARD SetForScope<bool> InvalidatingStyleScope() noexcept
    {
      return {_isInvalidatingStyleWithRuleSets, true};
    }

    KRYS_NODISCARD bool HasMatchingUserOrAuthorStyle(const Func<bool(RuleSet &)> &predicate) noexcept;

  private:
    void CollectFeatures() const noexcept;

    void UpdateUserAgentMediaQueryStyleIfNeeded() const noexcept;
  };

  inline const RuleFeatureSet &ScopeRuleSets::Features() const noexcept
  {
    if (_defaultStyleVersionOnFeatureCollection < UserAgentRules::Singleton().Version())
    {
      CollectFeatures();
    }
    return _features;
  }
}
