# css-cascade-5 review checklist

Generated from <https://drafts.csswg.org/css-cascade-5/> (the 2026-04-13 draft) on 2026-12-11 by `Krystal.Web/tools/spec_checklist.py`: 3 algorithms. Regenerating keeps each section's status line and the `>` notes under it, and each algorithm's checkbox and the `>` notes under it. `python Krystal.Web/tools/spec_status.py css-cascade-5` reports where each algorithm is implemented and tested.

Reviewing a section: find each algorithm's implementation (its `@see` link), label its steps as below (`// 1.`, `// 1a.`, `// 1a.i.` with the step's text), fix or record divergences (a step left out on purpose as `// 3. (Skipped: <reason>.)` with a `DIFFERENCES.md` entry, a bug as a `// FIXME:`, a `[!shouldfail]` test and a `KNOWN-ISSUES.md` entry), tag the tests that cover it (`[css-cascade-5:<anchor>]`), tick it, and set the section's status. A section without algorithms still has definitions and requirements to check against the code: note where they live in `>` lines under its status, and tag their tests with the definition's or the section's anchor.

Statuses: `unreviewed`, `in review`, `reviewed (<date>)`, `n/a (<reason>)`, and `outdated (<status>)` for a section whose algorithms changed in the specification since: regenerating unticks a changed algorithm with a `> changed since` note, and notes one that's gone with `> removed since`, for the section to be reviewed again. An algorithm is ticked once it's reviewed; one that doesn't apply is ticked with a `> n/a: <reason>` note. `python Krystal.Web/tools/spec_status.py css-cascade-5 --tick <section anchor>` ticks a section's algorithms and sets its status.

## [Abstract](https://drafts.csswg.org/css-cascade-5/#abstract)

Status: unreviewed

## [Status of this document](https://drafts.csswg.org/css-cascade-5/#sotd)

Status: unreviewed

## [1. Introduction](https://drafts.csswg.org/css-cascade-5/#intro)

Status: unreviewed
<!-- definitions: css-property -->

### [1.1. Module Interactions](https://drafts.csswg.org/css-cascade-5/#placement)

Status: unreviewed

## [2. Importing Style Sheets: the @import rule](https://drafts.csswg.org/css-cascade-5/#at-import)

Status: unreviewed
<!-- definitions: at-ruledef-import -->

### [2.1. Conditional @import Rules](https://drafts.csswg.org/css-cascade-5/#conditional-import)

Status: unreviewed
<!-- definitions: import-conditions -->

### [2.2. Processing Stylesheet Imports](https://drafts.csswg.org/css-cascade-5/#import-processing)

Status: unreviewed

### [2.3. Content-Type of CSS Style Sheets](https://drafts.csswg.org/css-cascade-5/#content-type)

Status: unreviewed

## [3. Shorthand Properties](https://drafts.csswg.org/css-cascade-5/#shorthand)

Status: unreviewed
<!-- definitions: shorthand-property longhand reset-only-sub-property -->

### [3.1. Property Aliasing](https://drafts.csswg.org/css-cascade-5/#aliasing)

Status: unreviewed
<!-- definitions: legacy-name-alias legacy-shorthand -->

### [3.2. Resetting All Properties: the all property](https://drafts.csswg.org/css-cascade-5/#all-shorthand)

Status: unreviewed

## [4. Value Processing](https://drafts.csswg.org/css-cascade-5/#value-stages)

Status: unreviewed

### [4.1. Declared Values](https://drafts.csswg.org/css-cascade-5/#declared)

Status: unreviewed
<!-- definitions: declared-value -->

#### [4.1.1. Value Aliasing](https://drafts.csswg.org/css-cascade-5/#value-aliasing)

Status: unreviewed
<!-- definitions: css-legacy-value-alias -->

### [4.2. Cascaded Values](https://drafts.csswg.org/css-cascade-5/#cascaded)

Status: unreviewed
<!-- definitions: cascaded-value -->

### [4.3. Specified Values](https://drafts.csswg.org/css-cascade-5/#specified)

Status: unreviewed

- [ ] [specified value](https://drafts.csswg.org/css-cascade-5/#specified-value) — The specified value is the value of a given property that the style sheet authors intended for that element. It is the result of putting the cascaded value through the defaulting processes, guaranteeing that a specified value exists for every property on every element.

### [4.4. Computed Values](https://drafts.csswg.org/css-cascade-5/#computed)

Status: unreviewed

- [ ] [computed value](https://drafts.csswg.org/css-cascade-5/#computed-value) — The computed value is the result of resolving the specified value as defined in the “Computed Value” line of the property definition table, generally absolutizing it in preparation for inheritance.

### [4.5. Used Values](https://drafts.csswg.org/css-cascade-5/#used)

Status: unreviewed

- [ ] [used value](https://drafts.csswg.org/css-cascade-5/#used-value) — The used value is the result of taking the computed value and completing any remaining calculations to make it the absolute theoretical value used in the formatting of the document.

#### [4.5.1. Applicable Properties](https://drafts.csswg.org/css-cascade-5/#applies-to)

Status: unreviewed
<!-- definitions: apply -->

### [4.6. Actual Values](https://drafts.csswg.org/css-cascade-5/#actual)

Status: unreviewed
<!-- definitions: actual-value -->

### [4.7. Examples](https://drafts.csswg.org/css-cascade-5/#stages-examples)

Status: unreviewed

### [4.8. Per-Fragment Value Processing](https://drafts.csswg.org/css-cascade-5/#fragments)

Status: unreviewed

## [5. Filtering](https://drafts.csswg.org/css-cascade-5/#filtering)

Status: unreviewed

## [6. Cascading](https://drafts.csswg.org/css-cascade-5/#cascading)

Status: unreviewed
<!-- definitions: cascade -->

### [6.1. Cascade Sorting Order](https://drafts.csswg.org/css-cascade-5/#cascade-sort)

Status: reviewed (2026-12-11)
> Code: ElementRuleCollector's CompareRules sorts each origin's rules by context (ScopeOrdinal, outer last), layer, specificity, then scope proximity (css-cascade-6) and position; the style attribute's declarations follow its own tree's rules (AddElementInlineStyleProperties). PropertyCascade::BuildCascade adds declarations so the later one wins: normal by origin, then the position fallback origin, then important in reverse origin order, which AddImportantMatches re-sorts (inner context, the style attribute, then the earlier layer last). Animations are applied separately; PropertyType::AfterAnimation reapplies important declarations over them, except over transitions (ShouldApplyAfterAnimation).
<!-- definitions: encapsulation-contexts output-of-the-cascade -->

### [6.2. Cascading Origins](https://drafts.csswg.org/css-cascade-5/#cascading-origins)

Status: reviewed (2026-12-11)
> Code: Css/Cascade/DeclarationOrigin.hpp (user agent, user, author) and MatchResult's per-origin lists; PropertyCascade::Origin adds the position fallback origin. The animation and transition origins aren't origins in the code: see cascade-sort. No user style sheets yet (KNOWN-ISSUES.md).
<!-- definitions: origin cascade-origin-author cascade-origin-user cascade-origin-ua cascade-origin-animation cascade-origin-transition -->

### [6.3. Important Declarations: the !important annotation](https://drafts.csswg.org/css-cascade-5/#importance)

Status: reviewed (2026-12-11)
> Code: Property::IsImportant; PropertyCascade::AddImportantMatches and ShouldApplyAfterAnimation.
<!-- definitions: important normal -->

### [6.4. Cascade Layers](https://drafts.csswg.org/css-cascade-5/#layering)

Status: reviewed (2026-12-11)
> Code: RuleSetBuilder gives each style rule its layer (RuleSet::CascadeLayerPriorityFor), which ElementRuleCollector's CompareRules and PropertyCascade sort by. At-rules that change the resolver (@keyframes, @font-face, @property, @counter-style, @position-try, @font-palette-values, @font-feature-values) are added in layer order by RuleSetBuilder::AddMutatingRulesToResolver, again for every build once there are layers.
<!-- definitions: cascade-layers -->

#### [6.4.1. Declaring Cascade Layers](https://drafts.csswg.org/css-cascade-5/#layer-declaration)

Status: reviewed (2026-12-11)
> Code: RuleSetBuilder::AddRulesFromSheetContents (@import layer, also when its sheet isn't loaded, under its conditions) and AddChildRule (@layer block and statement).

#### [6.4.2. Layer Naming and Nesting](https://drafts.csswg.org/css-cascade-5/#layer-names)

Status: reviewed (2026-12-11)
> Code: ConsumeCascadeLayerName in Css/Syntax/Parser.cpp (rejects the CSS-wide keywords); RuleSetBuilder::PushCascadeLayer resolves nested names.
<!-- definitions: layer-name -->

##### [6.4.2.1. Anonymous Layers](https://drafts.csswg.org/css-cascade-5/#unnamed-layers)

Status: reviewed (2026-12-11)
> Code: RuleSetBuilder::PushCascadeLayer gives an anonymous segment a random 64-bit name.

#### [6.4.3. Layer Ordering](https://drafts.csswg.org/css-cascade-5/#layer-ordering)

Status: reviewed (2026-12-11)
> Code: RuleSetBuilder::UpdateCascadeLayerPriorities (first declaration order, nested layers below their parent's own rules, unlayered highest). Layers in false @media/@supports and conditional @import aren't declared; layers in @container and @scope always are.

#### [6.4.4. Declaring Layers Inline: the @layer rule](https://drafts.csswg.org/css-cascade-5/#at-layer)

Status: reviewed (2026-12-11)
<!-- definitions: at-ruledef-layer -->

##### [6.4.4.1. Assigning Styles Inline: the @layer block at-rule](https://drafts.csswg.org/css-cascade-5/#layer-block)

Status: reviewed (2026-12-11)
> Code: Parser::ConsumeLayerRule and RuleSetBuilder::AddChildRule.

##### [6.4.4.2. Declaring Without Styles: the @layer statement at-rule](https://drafts.csswg.org/css-cascade-5/#layer-empty)

Status: reviewed (2026-12-11)
> Code: Parser::ConsumeLayerRule and StyleSheetContents::LayerRulesBeforeImportRules; a @layer statement after @import ends the @import rules.

### [6.5. Precedence of Non-CSS Presentational Hints](https://drafts.csswg.org/css-cascade-5/#preshint)

Status: reviewed (2026-12-11)
> Code: hints are author-origin declarations below every author layer (RuleSet::CascadeLayerPriorityForPresentationalHints), added first by ElementRuleCollector::MatchAllRules: above user declarations, rolled back by revert like author ones, and kept by revert-layer. HTML's user agent style sheet rules (dir, hidden) are in html.css, not hints.
<!-- definitions: author-presentational-hint-origin -->

## [7. Defaulting](https://drafts.csswg.org/css-cascade-5/#defaulting)

Status: reviewed (2026-12-11)
> Code: StyleBuilder applies each winning declaration; properties without one keep the initial or inherited value their style starts with (StyleResolver).

### [7.1. Initial Values](https://drafts.csswg.org/css-cascade-5/#initial-values)

Status: reviewed (2026-12-11)
> Code: the generated ComputedStyle::Initial* values and PropertyInitialValues.
<!-- definitions: initial-value -->

### [7.2. Inheritance](https://drafts.csswg.org/css-cascade-5/#inheriting)

Status: reviewed (2026-12-11)
> Code: StyleTreeResolver resolves each element against its flat tree parent's style (slotted elements inherit from their slot); the root inherits from Document::InitialContainingBlockStyle().
<!-- definitions: css-inheritance inherited-value inherited-property -->

### [7.3. Explicit Defaulting](https://drafts.csswg.org/css-cascade-5/#defaulting-keywords)

Status: reviewed (2026-12-11)
> Code: StyleBuilder::ValueTypeFor and ApplyProperty (css::GlobalKeyword).
<!-- definitions: cascade-dependent-keyword -->

#### [7.3.1. Resetting a Property: the initial keyword](https://drafts.csswg.org/css-cascade-5/#initial)

Status: reviewed (2026-12-11)
> Code: StyleBuilder::ValueTypeFor.
<!-- definitions: valdef-all-initial -->

#### [7.3.2. Explicit Inheritance: the inherit keyword](https://drafts.csswg.org/css-cascade-5/#inherit)

Status: reviewed (2026-12-11)
> Code: StyleBuilder::ValueTypeFor.
<!-- definitions: valdef-all-inherit -->

#### [7.3.3. Erasing All Declarations: the unset keyword](https://drafts.csswg.org/css-cascade-5/#inherit-initial)

Status: reviewed (2026-12-11)
> Code: StyleBuilder::ValueTypeFor.
<!-- definitions: valdef-all-unset -->

#### [7.3.4. Rolling Back Cascade Origins: the revert keyword](https://drafts.csswg.org/css-cascade-5/#default)

Status: reviewed (2026-12-11)
> Code: StyleBuilder::EnsureRollbackCascadeForRevert; in the user agent origin it's unset. Keyframes collect the user agent and user rules to roll back to (StyleResolver::StyleForKeyframe).
<!-- definitions: valdef-all-revert -->

#### [7.3.5. Rolling Back Cascade Layers: the revert-layer keyword](https://drafts.csswg.org/css-cascade-5/#revert-layer)

Status: reviewed (2026-12-11)
> Code: StyleBuilder::EnsureRollbackCascadeForRevertLayer and PropertyCascade's rollback filter (AddMatch); in keyframes the base style's value is kept.
<!-- definitions: valdef-all-revert-layer -->

#### [7.3.6. Rolling Back Rules: the revert-rule keyword](https://drafts.csswg.org/css-cascade-5/#revert-rule-keyword)

Status: n/a (not implemented: FIXME in Css/Values/Keywords/GlobalKeyword.hpp)
<!-- definitions: valdef-all-revert-rule -->

## [8. Layer APIs](https://drafts.csswg.org/css-cascade-5/#layer-apis)

Status: unreviewed

### [8.1. The CSSLayerBlockRule interface](https://drafts.csswg.org/css-cascade-5/#the-csslayerblockrule-interface)

Status: unreviewed
<!-- definitions: dom-csslayerblockrule-name -->

### [8.2. The CSSLayerStatementRule interface](https://drafts.csswg.org/css-cascade-5/#the-csslayerstatementrule-interface)

Status: unreviewed
<!-- definitions: dom-csslayerstatementrule-namelist -->

## [9. Changes](https://drafts.csswg.org/css-cascade-5/#changes)

Status: unreviewed

### [9.1. Changes since the 13 Jan 2022 Candidate Recommendation Snapshot](https://drafts.csswg.org/css-cascade-5/#changes-2022-01)

Status: unreviewed

### [9.2. Changes since the 15 Oct 2021 Working Draft](https://drafts.csswg.org/css-cascade-5/#changes-2021-10)

Status: unreviewed

### [9.3. Changes since the 29 August 2021 Working Draft](https://drafts.csswg.org/css-cascade-5/#changes-2021-08)

Status: unreviewed

### [9.4. Changes since the 8 June 2021 Working Draft](https://drafts.csswg.org/css-cascade-5/#changes-2021-06)

Status: unreviewed

### [9.5. Changes since the 19 March 2021 Working Draft](https://drafts.csswg.org/css-cascade-5/#changes-2021-03)

Status: unreviewed

### [9.6. Changes since the 19 January 2021 Working Draft](https://drafts.csswg.org/css-cascade-5/#changes-2021-01)

Status: unreviewed

### [9.7. Additions Since Level 4](https://drafts.csswg.org/css-cascade-5/#additions-l4)

Status: unreviewed

### [9.8. Additions Since Level 3](https://drafts.csswg.org/css-cascade-5/#additions-l3)

Status: unreviewed

### [9.9. Additions Since Level 2](https://drafts.csswg.org/css-cascade-5/#changes-2)

Status: unreviewed

## [Acknowledgments](https://drafts.csswg.org/css-cascade-5/#acknowledgments)

Status: unreviewed

## [Privacy Considerations](https://drafts.csswg.org/css-cascade-5/#privacy)

Status: unreviewed

## [Security Considerations](https://drafts.csswg.org/css-cascade-5/#security)

Status: unreviewed

## [Conformance](https://drafts.csswg.org/css-cascade-5/#w3c-conformance)

Status: unreviewed

### [Document conventions](https://drafts.csswg.org/css-cascade-5/#w3c-conventions)

Status: unreviewed

### [Conformance classes](https://drafts.csswg.org/css-cascade-5/#w3c-conformance-classes)

Status: unreviewed

### [Partial implementations](https://drafts.csswg.org/css-cascade-5/#w3c-partial)

Status: unreviewed

#### [Implementations of Unstable and Proprietary Features](https://drafts.csswg.org/css-cascade-5/#w3c-conform-future-proofing)

Status: unreviewed

### [Non-experimental implementations](https://drafts.csswg.org/css-cascade-5/#w3c-testing)

Status: unreviewed

## [Index](https://drafts.csswg.org/css-cascade-5/#index)

Status: unreviewed

### [Terms defined by this specification](https://drafts.csswg.org/css-cascade-5/#index-defined-here)

Status: unreviewed

### [Terms defined by reference](https://drafts.csswg.org/css-cascade-5/#index-defined-elsewhere)

Status: unreviewed

## [References](https://drafts.csswg.org/css-cascade-5/#references)

Status: unreviewed

### [Normative References](https://drafts.csswg.org/css-cascade-5/#normative)

Status: unreviewed

### [Non-Normative References](https://drafts.csswg.org/css-cascade-5/#informative)

Status: unreviewed

## [Property Index](https://drafts.csswg.org/css-cascade-5/#property-index)

Status: unreviewed

## [IDL Index](https://drafts.csswg.org/css-cascade-5/#idl-index)

Status: unreviewed

## [Issues Index](https://drafts.csswg.org/css-cascade-5/#issues-index)

Status: unreviewed
