#include "Krystal.Web/CSS/Cascade/MatchedDeclarationsCollector.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/Animations/KeyframeRule.hpp"
#include "Krystal.Web/CSS/Cascade/DeclarationOrigin.hpp"
#include "Krystal.Web/CSS/Conditional/ContainerQueryEvaluator.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/CSS/CSSOM/ImmutableStyleProperties.hpp"
#include "Krystal.Web/CSS/CSSOM/Rule.hpp"
#include "Krystal.Web/CSS/CSSOM/StylePropertiesInlines.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/SelectorMatchingState.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/TreeScopeRuleSets.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/UserAgentRules.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/Selectors/Selector.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorList.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/StyledElement.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/SlotAlgorithms.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include <algorithm>

namespace krys::web::css
{
  /// @brief A rule set to collect from, and where its rules sit in the cascade.
  struct MatchRequest
  {
    const css::RuleSet &RuleSet;
    TreeContext Context {TreeContext::Element};
    uint8 RuleSetIndex {0};
    /// @brief Whether the rules are `::part()` rules of an enclosing tree, which affects container queries.
    bool IsForParts {false};
  };

  bool CascadeSortKey::operator<(const CascadeSortKey &other) const noexcept
  {
    if (Context != other.Context)
    {
      return Context > other.Context;
    }
    if (LayerPriority != other.LayerPriority)
    {
      return LayerPriority < other.LayerPriority;
    }
    if (Specificity != other.Specificity)
    {
      return Specificity < other.Specificity;
    }
    if (ScopeProximity != other.ScopeProximity)
    {
      return ScopeProximity > other.ScopeProximity;
    }
    if (RuleSetIndex != other.RuleSetIndex)
    {
      return RuleSetIndex < other.RuleSetIndex;
    }
    return Position < other.Position;
  }

  MatchedDeclarationsCollector::MatchedDeclarationsCollector(const web::Element &element,
                                                             const TreeScopeRuleSets &ruleSets,
                                                             SelectorMatchingState *selectorMatchingState,
                                                             SelectorChecker::Mode mode) noexcept
      : MatchedDeclarationsCollector(element, ruleSets.AuthorRules(), selectorMatchingState, mode)
  {
    _userAgentMediaQueryStyle = ShareRefPtr(ruleSets.UserAgentMediaRules());
  }

  MatchedDeclarationsCollector::MatchedDeclarationsCollector(const web::Element &element,
                                                             const RuleSet &authorStyle,
                                                             SelectorMatchingState *selectorMatchingState,
                                                             SelectorChecker::Mode mode) noexcept
      : _element(ShareRef(element)), _authorStyle(ShareRef(authorStyle)),
        _selectorMatchingState(selectorMatchingState), _mode(mode),
        _result(MatchResult::Create(IsLink(element)))
  {
    krys_debug_assert(
      !_selectorMatchingState
      || _selectorMatchingState->SelectorFilter.ParentStackIsConsistent(element.ParentNode()));
  }

  MatchedDeclarationsCollector::~MatchedDeclarationsCollector() noexcept = default;

  void MatchedDeclarationsCollector::SetMedium(const mq::MediaQueryEvaluator &medium) noexcept
  {
    _isPrintStyle = medium.IsPrintMedia();
  }

  const MatchResult &MatchedDeclarationsCollector::GetMatchResult() const noexcept
  {
    krys_debug_assert(_mode == SelectorChecker::Mode::ResolvingStyle);
    return *_result;
  }

  Ref<MatchResult> MatchedDeclarationsCollector::ReleaseMatchResult() noexcept
  {
    return krys::move(_result);
  }

  const List<RefPtr<const StyleRule>> &MatchedDeclarationsCollector::MatchedRuleList() const noexcept
  {
    krys_debug_assert(_mode == SelectorChecker::Mode::CollectingRules);
    return _matchedRuleList;
  }

  void MatchedDeclarationsCollector::ClearMatchedRules() noexcept
  {
    _matchedRules.clear();
    _transferredRuleCount = 0;
  }

  void MatchedDeclarationsCollector::MatchAllRules(bool matchAuthorStyles,
                                                   bool includeSMILProperties) noexcept
  {
    MatchUserAgentRules();
    AddPresentationalHints();
    if (!matchAuthorStyles)
    {
      return;
    }

    ClearMatchedRules();
    CollectAuthorRules();
    std::ranges::sort(_matchedRules,
                      [](const MatchedRule &a, const MatchedRule &b) { return a.Key < b.Key; });
    // The style attribute sits after the rules of the element's own tree, and before those of the trees it's
    // in a shadow tree of, whose normal declarations win over it.
    // @see https://drafts.csswg.org/css-cascade-5/#cascade-context
    TransferMatchedRules(DeclarationOrigin::Author, TreeContext::Element);
    AddInlineStyle(includeSMILProperties);
    TransferMatchedRules(DeclarationOrigin::Author);
  }

  void MatchedDeclarationsCollector::MatchUserAgentRules() noexcept
  {
    // The user agent's rule sets are one origin, sorted together: the shared rules, the quirks mode rules in
    // quirks mode, then the shared rules under media queries the document evaluates.
    ClearMatchedRules();
    auto &userAgentRules = UserAgentRules::Singleton();
    CollectUserAgentRules(_isPrintStyle ? userAgentRules.PrintRules() : userAgentRules.ScreenRules(), 0);
    if (Element().NodeDocument().InQuirksMode())
    {
      CollectUserAgentRules(userAgentRules.QuirksRules(), 1);
    }
    if (_userAgentMediaQueryStyle)
    {
      CollectUserAgentRules(*_userAgentMediaQueryStyle, 2);
    }
    SortAndTransferMatchedRules(DeclarationOrigin::UserAgent);
  }

  void MatchedDeclarationsCollector::MatchAuthorRules() noexcept
  {
    ClearMatchedRules();
    CollectAuthorRules();
    SortAndTransferMatchedRules(DeclarationOrigin::Author);
  }

  bool MatchedDeclarationsCollector::MatchesAnyAuthorRules() noexcept
  {
    ClearMatchedRules();
    CollectAuthorRules();
    return !_matchedRules.empty();
  }

  void MatchedDeclarationsCollector::CollectUserAgentRules(const RuleSet &rules, uint8 ruleSetIndex) noexcept
  {
    CollectFromRuleSet({.RuleSet = rules, .RuleSetIndex = ruleSetIndex});
  }

  void MatchedDeclarationsCollector::CollectAuthorRules() noexcept
  {
    krys_debug_assert_msg(!(StopsAtFirstMatch() && _pseudoElementRequest),
                          "Invalidation matches elements, not pseudo-elements.");

    CollectFromRuleSet({.RuleSet = *_authorStyle});
    auto *parent = Element().ParentElement();
    if (!HasStoppedAtFirstMatch() && parent && dom::TreeTraversal::GetShadowRoot(*parent))
    {
      CollectSlottedRules();
    }
    if (!HasStoppedAtFirstMatch() && dom::TreeTraversal::GetShadowRoot(Element()))
    {
      CollectHostRules();
    }
    if (!HasStoppedAtFirstMatch() && dom::TreeTraversal::ContainingShadowRoot(Element()))
    {
      CollectUserAgentPartRulesFromHost();
      if (!HasStoppedAtFirstMatch())
      {
        CollectPartRules();
      }
    }
  }

  void MatchedDeclarationsCollector::CollectHostRules() noexcept
  {
    // `:host` rules are in the shadow tree the element hosts.
    auto &shadowRules =
      dom::TreeTraversal::GetShadowRoot(Element())->TreeScopeStyle().GetResolver().RuleSets().AuthorRules();
    MatchRequest request {.RuleSet = shadowRules, .Context = TreeContext::Shadow};
    if (shadowRules.HasHostOrScopePseudoClassRulesInUniversalBucket())
    {
      CollectFromList(&shadowRules.Rules(RuleBucket::Universal), request);
    }
    CollectFromList(&shadowRules.Rules(RuleBucket::Host), request);
  }

  void MatchedDeclarationsCollector::CollectSlottedRules() noexcept
  {
    // `::slotted()` rules are in the shadow tree of the slot the element is assigned to, and of the slots
    // that slot is assigned to in turn.
    auto context = TreeContext::FirstSlot;
    for (auto *slot = dom::SlotAlgorithms::GetAssignedSlot(Element()); slot;
         slot = dom::SlotAlgorithms::GetAssignedSlot(*slot), ++context)
    {
      auto &ruleSets = TreeScopeStyle::ForNode(*slot).GetResolver().RuleSets();
      if (ruleSets.AreAuthorRulesDefined())
      {
        CollectFromList(&ruleSets.AuthorRules().Rules(RuleBucket::Slotted),
                        {.RuleSet = ruleSets.AuthorRules(), .Context = context});
      }
      if (context == TreeContext::SlotLimit)
      {
        break;
      }
    }
  }

  void MatchedDeclarationsCollector::CollectPartRules() noexcept
  {
    // A user agent part is matched as its host's part.
    auto *shadowRoot = dom::TreeTraversal::ContainingShadowRoot(Element());
    bool isUserAgentPart =
      shadowRoot->Mode() == dom::ShadowRootMode::UserAgent && Element().UserAgentPart() != null;
    const auto &partElement = isUserAgentPart ? *dom::TreeTraversal::ShadowHost(Element()) : Element();
    if (!partElement.HasAttribute(u8"part") || !dom::TreeTraversal::ContainingShadowRoot(partElement))
    {
      return;
    }

    // `::part()` rules are in the trees around the part's, as far out as `exportparts` exposes it.
    auto context = TreeContext::Element;
    for (const auto *element = &partElement; element;
         element = dom::TreeTraversal::ShadowHost(*element), --context)
    {
      auto &ruleSets = TreeScopeStyle::ForNode(const_cast<web::Element &>(*element)).GetResolver().RuleSets();
      if (ruleSets.AreAuthorRulesDefined())
      {
        CollectFromList(&ruleSets.AuthorRules().Rules(RuleBucket::Part),
                        {.RuleSet = ruleSets.AuthorRules(), .Context = context, .IsForParts = true});
      }
      bool exportsParts =
        element == &partElement || !dom::TreeTraversal::GetShadowRoot(*element)->GetPartMappings().empty();
      if (!exportsParts || context == TreeContext::ContainingHostLimit)
      {
        break;
      }
    }
  }

  void MatchedDeclarationsCollector::CollectUserAgentPartRulesFromHost() noexcept
  {
    // User agent parts are exposed to the host's tree.
    auto *shadowRoot = dom::TreeTraversal::ContainingShadowRoot(Element());
    if (shadowRoot && shadowRoot->Mode() == dom::ShadowRootMode::UserAgent)
    {
      auto &hostRules = TreeScopeStyle::ForNode(*shadowRoot->Host()).GetResolver().RuleSets().AuthorRules();
      CollectUserAgentPartRules({.RuleSet = hostRules, .Context = TreeContext::ContainingHost});
    }
  }

  void MatchedDeclarationsCollector::CollectFromRuleSet(const MatchRequest &request) noexcept
  {
    auto &element = Element();
    auto &rules = request.RuleSet;
    auto *shadowRoot = dom::TreeTraversal::ContainingShadowRoot(element);
    if (shadowRoot && shadowRoot->Mode() == dom::ShadowRootMode::UserAgent)
    {
      CollectUserAgentPartRules(request);
    }

    // HTML elements in HTML documents match names case-insensitively, through the lowercase buckets.
    bool isHTML = Is<HTMLElement>(element) && Is<HTMLDocument>(element.NodeDocument());
    if (auto id = element.IdForStyleResolution(); !id.empty())
    {
      CollectFromList(rules.Rules(KeyedRuleBucket::Id, CSSOMStringAtom(id)), request);
    }
    for (auto &className : element.ClassNames())
    {
      CollectFromList(rules.Rules(KeyedRuleBucket::Class, className), request);
    }
    if (element.HasAttributes() && rules.HasRules(KeyedRuleBucket::AttributeName))
    {
      auto bucket = isHTML ? KeyedRuleBucket::AttributeNameLowercase : KeyedRuleBucket::AttributeName;
      // Matching can change the attributes (lazy ones are brought up to date), so look the buckets up first.
      SmallList<const RuleSet::RuleEntryList *, 4> attributeRules;
      for (auto &attribute : element.AttributeList())
      {
        if (auto *found = rules.Rules(bucket, attribute->LocalName()))
        {
          attributeRules.push_back(found);
        }
      }
      for (auto *found : attributeRules)
      {
        CollectFromList(found, request);
      }
    }
    if (IsLink(element))
    {
      CollectFromList(&rules.Rules(RuleBucket::Link), request);
    }
    if (MatchesFocusPseudoClass(element))
    {
      CollectFromList(&rules.Rules(RuleBucket::Focus), request);
    }
    if (MatchesFocusVisiblePseudoClass(element))
    {
      CollectFromList(&rules.Rules(RuleBucket::FocusVisible), request);
    }
    if (&element == element.NodeDocument().DocumentElement().get())
    {
      CollectFromList(&rules.Rules(RuleBucket::Root), request);
    }
    CollectFromList(
      rules.Rules(isHTML ? KeyedRuleBucket::TagNameLowercase : KeyedRuleBucket::TagName, element.LocalName()),
      request);
    CollectFromList(&rules.Rules(RuleBucket::Universal), request);
  }

  void MatchedDeclarationsCollector::CollectUserAgentPartRules(const MatchRequest &request) noexcept
  {
    krys_debug_assert(Element().IsInUserAgentShadowTree());
    // FIXME: ::cue rules for WebVTT elements, with media.
    if (auto part = Element().UserAgentPart(); !part.View().empty())
    {
      CollectFromList(request.RuleSet.Rules(KeyedRuleBucket::UserAgentPart, part), request);
    }
  }

  void MatchedDeclarationsCollector::CollectFromList(const RuleSet::RuleEntryList *rules,
                                                     const MatchRequest &request) noexcept
  {
    if (!rules)
    {
      return;
    }
    for (auto &entry : *rules)
    {
      // Cheap rejections first: a pseudo-element request, the ancestor filter, nothing to apply.
      if (_pseudoElementRequest && !entry.CanMatchPseudoElement())
      {
        continue;
      }
      if (_selectorMatchingState
          && _selectorMatchingState->SelectorFilter.FastRejectSelector(entry.AncestorHashes()))
      {
        continue;
      }
      if (entry.StyleRule().Properties().empty())
      {
        continue;
      }
      if (request.RuleSet.HasContainerQueries() && !ContainerQueriesMatch(entry, request))
      {
        continue;
      }

      auto scopingRoots = ScopingRootsFor(entry, request);
      if (!scopingRoots)
      {
        continue;
      }

      uint32 specificity = 0;
      if (scopingRoots->empty())
      {
        if (SelectorMatches(entry, specificity, request.Context, nullptr))
        {
          AddMatchedRule(entry, specificity, std::numeric_limits<uint32>::max(), request);
        }
        if (HasStoppedAtFirstMatch())
        {
          return;
        }
        continue;
      }
      // The rule applies once for each scoping root it matches within, each with its proximity.
      for (auto &root : *scopingRoots)
      {
        if (SelectorMatches(entry, specificity, request.Context, &root))
        {
          AddMatchedRule(entry, specificity, root.Proximity, request);
        }
      }
    }
  }

  bool MatchedDeclarationsCollector::SelectorMatches(const RuleEntry &entry, uint32 &specificity,
                                                     TreeContext context,
                                                     const ScopingRoot *scopingRoot) noexcept
  {
    // A selector that is one simple selector matches every HTML element its bucket is looked up for.
    if (auto bucketMatch = entry.BucketMatch();
        bucketMatch != BucketMatch::None && Is<HTMLElement>(Element()))
    {
      krys_debug_assert_msg(!_pseudoElementRequest, "Bucket matches can't match pseudo-elements.");
      specificity = SpecificityOf(bucketMatch);
      return true;
    }

    SelectorChecker::CheckingContext checkingContext(_mode);
    if (_pseudoElementRequest)
    {
      checkingContext.SetRequestedPseudoElement(_pseudoElementRequest->Identifier());
    }
    checkingContext.TreeContext = context;
    checkingContext.SelectorMatchingState = _selectorMatchingState;
    if (scopingRoot)
    {
      checkingContext.Scope = scopingRoot->Root;
    }

    const auto &selector = *entry.Selector();
    bool matches = SelectorChecker(Element().NodeDocument()).Match(selector, Element(), checkingContext);
    if (matches)
    {
      specificity = selector.ComputeSpecificity();
    }
    _matchedPseudoElements.Add(checkingContext.PublicPseudoElements);
    _styleRelations.append_range(checkingContext.StyleRelations);
    return matches;
  }

  bool MatchedDeclarationsCollector::ContainerQueriesMatch(const RuleEntry &entry,
                                                           const MatchRequest &request) const noexcept
  {
    auto queries = request.RuleSet.ContainerQueriesFor(entry);
    if (queries.empty())
    {
      return true;
    }

    // Which container a query looks for depends on whether it's for a part, a pseudo-element or the element.
    auto selectionMode = ContainerQueryEvaluator::SelectionMode::Element;
    if (request.IsForParts)
    {
      selectionMode = ContainerQueryEvaluator::SelectionMode::PartPseudoElement;
    }
    else if (entry.CanMatchPseudoElement()
             && !ComplexSelectorMatchesElementBackedPseudoElement(*entry.Selector()))
    {
      selectionMode = ContainerQueryEvaluator::SelectionMode::PseudoElement;
    }
    auto *evaluationState =
      _selectorMatchingState ? &_selectorMatchingState->ContainerQueryEvaluationState : nullptr;
    ContainerQueryEvaluator evaluator(Element(), selectionMode, request.Context, evaluationState);

    // "Style rules defined on an element inside multiple nested container queries apply when all of the
    // wrapping container queries are true for that element." "A container query list is true if any of its
    // component <container-condition>s are true."
    // @see https://drafts.csswg.org/css-conditional-5/#container-rule
    return std::ranges::all_of(
      queries, [&](const cq::ContainerQueryList *list)
      { return std::ranges::any_of(*list, [&](const auto &query) { return evaluator.Evaluate(query); }); });
  }

  Maybe<MatchedDeclarationsCollector::ScopingRoots>
    MatchedDeclarationsCollector::ScopingRootsFor(const RuleEntry &entry,
                                                  const MatchRequest &request) const noexcept
  {
    ScopingRoots roots;
    if (!request.RuleSet.HasScopeRules())
    {
      return roots;
    }

    SelectorChecker::CheckingContext context(_mode);
    context.TreeContext = request.Context;
    // Each `@scope` rule, from the outermost in, scopes the next: its roots are within the outer one's.
    // @see https://drafts.csswg.org/css-cascade-6/#scope-atrule
    for (const auto *rule : request.RuleSet.ScopeRulesFor(entry))
    {
      if (!rule->ScopeStart().IsEmpty())
      {
        roots = ExplicitScopingRoots(rule->ScopeStart(), roots, context);
      }
      else
      {
        roots = ImplicitScopingRoots(*rule);
      }
      if (!rule->ScopeEnd().IsEmpty())
      {
        roots = WithoutLimitedRoots(roots, rule->ScopeEnd(), context);
      }
      if (roots.empty())
      {
        return null;
      }
    }
    return roots;
  }

  MatchedDeclarationsCollector::ScopingRoots MatchedDeclarationsCollector::ExplicitScopingRoots(
    const SelectorList &scopeStart, const ScopingRoots &outerRoots,
    const SelectorChecker::CheckingContext &context) const noexcept
  {
    SelectorChecker checker(Element().NodeDocument());
    ScopingRoots roots;
    uint32 proximity = 0;
    // The element's inclusive ancestors, up to its tree's shadow host.
    for (const web::Element *ancestor = &Element(); ancestor;
         ancestor = dom::TreeTraversal::ParentOrShadowHostElement(*ancestor), ++proximity)
    {
      auto ancestorContext = context;
      bool isHost = dom::TreeTraversal::GetShadowRoot(*ancestor) != nullptr;
      if (isHost)
      {
        ancestorContext.TreeContext = TreeContext::Shadow;
      }

      auto matchesWithin = [&](const Selector &selector, const ScopingRoot *outer)
      {
        if (outer)
        {
          ancestorContext.Scope = outer->Root;
        }
        return checker.Match(selector, *ancestor, ancestorContext);
      };
      auto matches = [&](const Selector &selector)
      {
        if (outerRoots.empty())
        {
          return matchesWithin(selector, nullptr);
        }
        return std::ranges::any_of(outerRoots,
                                   [&](const ScopingRoot &outer) { return matchesWithin(selector, &outer); });
      };
      // An ancestor is a root once, however many selectors (or outer roots) it matches.
      if (std::ranges::any_of(scopeStart, matches))
      {
        roots.push_back({ShareRefPtr(ancestor), proximity});
      }
      if (isHost)
      {
        break;
      }
    }
    return roots;
  }

  const MatchedDeclarationsCollector::ScopingRoots &
    MatchedDeclarationsCollector::ImplicitScopingRoots(const ScopeRule &rule) const noexcept
  {
    auto sheet = rule.GetStyleSheetContents();
    const StyleSheetContents *rootSheet = sheet ? sheet->RootStyleSheet() : nullptr;
    auto [it, isNew] = _implicitScopingRoots.try_emplace(rootSheet);
    auto &roots = it->second;
    if (!isNew || !rootSheet)
    {
      return roots;
    }

    // A root scopes the element if the element is its inclusive descendant. The proximity is the number of
    // elements up to it, crossing into shadow hosts; a tree root is one past the element at its top.
    auto addIfAncestor = [&](const ContainerNode &root)
    {
      uint32 proximity = 0;
      for (const web::Element *ancestor = &Element(); ancestor;
           ancestor = dom::TreeTraversal::ParentOrShadowHostElement(*ancestor), ++proximity)
      {
        if (ancestor == &root)
        {
          roots.push_back({ShareRefPtr(&root), proximity});
          return;
        }
        if (!Is<web::Element>(root) && ancestor->ParentNode() == &root)
        {
          roots.push_back({ShareRefPtr(&root), proximity + 1});
          return;
        }
      }
    };
    // "If no such element exists and the containing node tree is a shadow tree, then the scoping root is the
    // shadow host. Otherwise, the scoping root is the root of the containing node tree."
    auto addTreeRoot = [&](const ContainerNode &treeRoot)
    {
      if (auto *shadowRoot = DynamicDowncast<ShadowRoot>(treeRoot))
      {
        if (auto *host = shadowRoot->Host())
        {
          addIfAncestor(*host);
        }
        return;
      }
      addIfAncestor(treeRoot);
    };

    // "If no <scope-start> is specified, the scoping root is the parent element of the owner node of the
    // stylesheet where the @scope rule is defined."
    // @see https://drafts.csswg.org/css-cascade-6/#scope-limits
    for (auto *client : rootSheet->Clients())
    {
      if (auto *owner = client->OwnerNode())
      {
        if (auto *parentElement = owner->ParentElement())
        {
          addIfAncestor(*parentElement);
        }
        else if (auto *parent = owner->ParentNode())
        {
          addTreeRoot(*parent);
        }
        continue;
      }
      // A constructed style sheet has no owner node: it's in each tree that adopts it.
      for (auto &treeScope : client->AdoptingTreeScopes())
      {
        if (auto *treeRoot = treeScope.get();
            treeRoot && &treeRoot->NodeDocument() == &Element().NodeDocument())
        {
          addTreeRoot(*treeRoot);
        }
      }
    }
    return roots;
  }

  MatchedDeclarationsCollector::ScopingRoots MatchedDeclarationsCollector::WithoutLimitedRoots(
    const ScopingRoots &roots, const SelectorList &scopeEnd,
    const SelectorChecker::CheckingContext &context) const noexcept
  {
    // "An element is in scope if it is an inclusive descendant of the scoping root, and it is not an
    // inclusive descendant of a scoping limit." A limit is between the root and the element, inclusive.
    SelectorChecker checker(Element().NodeDocument());
    auto limited = [&](const ScopingRoot &root)
    {
      auto limitContext = context;
      limitContext.Scope = root.Root;
      for (const web::Element *ancestor = &Element(); ancestor;
           ancestor = dom::TreeTraversal::ParentOrShadowHostElement(*ancestor))
      {
        if (std::ranges::any_of(scopeEnd, [&](const Selector &selector)
                                { return checker.Match(selector, *ancestor, limitContext); }))
        {
          return true;
        }
        if (ancestor == root.Root.get())
        {
          return false;
        }
      }
      return false;
    };

    ScopingRoots inScope;
    for (auto &root : roots)
    {
      if (!limited(root))
      {
        inScope.push_back(root);
      }
    }
    return inScope;
  }

  void MatchedDeclarationsCollector::AddMatchedRule(const RuleEntry &entry, uint32 specificity,
                                                    uint32 scopeProximity,
                                                    const MatchRequest &request) noexcept
  {
    _matchedRules.push_back({.Entry = &entry,
                             .Key = {.Context = request.Context,
                                     .LayerPriority = request.RuleSet.CascadeLayerPriorityFor(entry),
                                     .Specificity = specificity,
                                     .ScopeProximity = scopeProximity,
                                     .RuleSetIndex = request.RuleSetIndex,
                                     .Position = entry.Position()}});
  }

  List<MatchedProperties> &
    MatchedDeclarationsCollector::DeclarationsForOrigin(DeclarationOrigin origin) noexcept
  {
    switch (origin)
    {
      case DeclarationOrigin::UserAgent: return _result->UserAgentDeclarations;
      case DeclarationOrigin::User:      return _result->UserDeclarations;
      case DeclarationOrigin::Author:    return _result->AuthorDeclarations;
    }
    krys_debug_assert(false);
    return _result->AuthorDeclarations;
  }

  void MatchedDeclarationsCollector::SortAndTransferMatchedRules(DeclarationOrigin origin) noexcept
  {
    std::ranges::sort(_matchedRules,
                      [](const MatchedRule &a, const MatchedRule &b) { return a.Key < b.Key; });
    TransferMatchedRules(origin);
  }

  void MatchedDeclarationsCollector::TransferMatchedRules(DeclarationOrigin origin,
                                                          Maybe<TreeContext> downTo) noexcept
  {
    bool isCollectingRules = _mode == SelectorChecker::Mode::CollectingRules;
    if (!isCollectingRules)
    {
      DeclarationsForOrigin(origin).reserve(_matchedRules.size());
    }
    for (; _transferredRuleCount < _matchedRules.size(); ++_transferredRuleCount)
    {
      auto &matched = _matchedRules[_transferredRuleCount];
      if (downTo && matched.Key.Context < *downTo)
      {
        break;
      }
      const auto &rule = matched.Entry->StyleRule();
      if (isCollectingRules)
      {
        _matchedRuleList.push_back(ShareRefPtr(&rule));
        continue;
      }
      AddMatchedProperties({ShareRef(rule.Properties()), matched.Entry->GetPropertyAllowlist(),
                            matched.Key.Context, FromStyleAttribute::No, matched.Key.LayerPriority,
                            matched.Entry->UsedRuleTypes()},
                           origin);
    }
  }

  void MatchedDeclarationsCollector::AddElementStyleProperties(const StyleProperties *properties,
                                                               CascadeLayerPriority priority,
                                                               IsCacheable isCacheable,
                                                               FromStyleAttribute fromStyleAttribute) noexcept
  {
    if (!properties || properties->empty())
    {
      return;
    }
    MatchedProperties matched {ShareRef(*properties)};
    matched.CascadeLayerPriority = priority;
    matched.FromStyleAttribute = fromStyleAttribute;
    matched.IsCacheable = isCacheable;
    AddMatchedProperties(krys::move(matched), DeclarationOrigin::Author);
  }

  void MatchedDeclarationsCollector::AddPresentationalHints() noexcept
  {
    // Presentational hints are author declarations below every layer.
    // @see https://html.spec.whatwg.org/multipage/rendering.html#presentational-hints
    auto *styledElement = DynamicDowncast<StyledElement>(Element());
    if (!styledElement)
    {
      return;
    }
    if (auto *hints = styledElement->PresentationalHintStyle())
    {
      // SVG presentation attributes are seldom shared between elements, so caching every one would mostly
      // fill the matched declarations cache; only hints several elements hold are cached whole.
      constexpr static uint32 sharedHintReferenceCount = 4;
      bool cacheWhole = !Is<SVGElement>(*styledElement) || hints->GetRefCount() > sharedHintReferenceCount;
      AddElementStyleProperties(hints, RuleSet::CascadeLayerPriorityForPresentationalHints,
                                cacheWhole ? IsCacheable::Yes : IsCacheable::Partially);
    }
    // Table hints that depend on several attributes come after the others.
    AddElementStyleProperties(styledElement->AdditionalPresentationalHintStyle(),
                              RuleSet::CascadeLayerPriorityForPresentationalHints);
  }

  void MatchedDeclarationsCollector::AddInlineStyle(bool includeSMILProperties) noexcept
  {
    auto *styledElement = DynamicDowncast<StyledElement>(Element());
    if (!styledElement)
    {
      return;
    }
    if (auto *inlineStyle = styledElement->InlineStyle())
    {
      // A mutable inline style can change without the element being restyled through its attribute.
      AddElementStyleProperties(inlineStyle, RuleSet::CascadeLayerPriorityForUnlayered,
                                inlineStyle->IsMutable() ? IsCacheable::No : IsCacheable::Yes,
                                FromStyleAttribute::Yes);
    }
    if (auto *svgElement = DynamicDowncast<SVGElement>(Element()); svgElement && includeSMILProperties)
    {
      AddElementStyleProperties(svgElement->AnimatedSMILStyleProperties(),
                                RuleSet::CascadeLayerPriorityForUnlayered, IsCacheable::No);
    }
  }

  void MatchedDeclarationsCollector::AddMatchedProperties(MatchedProperties &&matchedProperties,
                                                          DeclarationOrigin origin) noexcept
  {
    auto &declarations = DeclarationsForOrigin(origin);
    // The same block twice in a row adds nothing.
    if (!declarations.empty() && declarations.back() == matchedProperties)
    {
      return;
    }
    if (matchedProperties.UsedRuleTypes.contains(UsedRuleType::StartingStyle))
    {
      _result->UsedRuleTypes.Add(UsedRuleType::StartingStyle);
    }
    if (matchedProperties.IsCacheable == IsCacheable::Partially && !_result->IsCompletelyNonCacheable)
    {
      for (const auto &property : *matchedProperties.Properties)
      {
        _result->NonCacheablePropertyIds.push_back(property.Id());
      }
    }
    if (matchedProperties.IsCacheable == IsCacheable::No)
    {
      _result->IsCompletelyNonCacheable = true;
      _result->NonCacheablePropertyIds.clear();
    }
    declarations.push_back(krys::move(matchedProperties));
  }

  void MatchedDeclarationsCollector::AddAuthorKeyframeRules(const KeyframeRule &keyframe) noexcept
  {
    krys_debug_assert(_result->AuthorDeclarations.empty());
    auto allowlist = _pseudoElementRequest
                       ? PropertyAllowlistForPseudoElement(_pseudoElementRequest->GetType())
                       : PropertyAllowlist::None;
    _result->AuthorDeclarations.push_back({ShareRef(keyframe.Properties()), allowlist});
  }
}
