#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/StyleTreeResolver.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include <ranges>

namespace krys::web::css
{
  namespace
  {
    /// @brief Whether a box with @p style is a block container in its parent's block formatting context,
    /// whose first line is its parent's too if it comes first there.
    /// @see https://drafts.csswg.org/css-pseudo-4/#first-formatted-line
    KRYS_NODISCARD bool IsInFlowBlockContainer(const ComputedStyle &style) noexcept
    {
      auto display = style.Display();
      return (display == computed::Display::Block || display == computed::Display::ListItem
              || display == computed::Display::FlowRoot)
             && IsStyleInFlow(style);
    }
  }

  Maybe<ElementStyleUpdate> StyleTreeResolver::ResolvePseudoElement(
    web::Element &element, const PseudoElementIdentifier &identifier, const ElementStyleUpdate &elementUpdate,
    IsInDisplayNoneTree isInDisplayNoneTree, const ComputedStyle *existingStyle) noexcept
  {
    // Pseudo-elements that can't exist on this element: none on `display: none`, ::backdrop only in the top
    // layer, ::marker only on list items.
    auto type = identifier.Type;
    auto &style = *elementUpdate.Style;
    if (style.Display() == computed::Display::None
        || (type == PseudoElementType::Backdrop && !element.IsInTopLayer())
        || (type == PseudoElementType::Marker && style.Display() != computed::Display::ListItem))
    {
      return null;
    }

    // ::first-line and ::first-letter only exist if some rule uses them. A user agent part's can come from
    // the tree around its shadow tree (`details::details-content::first-line`).
    auto rulesUse = [&](bool (StyleResolver::*uses)() const noexcept)
    {
      if ((*GetScope().Resolver.*uses)())
      {
        return true;
      }
      auto *enclosing = element.IsInUserAgentShadowTree() ? GetScope().EnclosingScope.get() : nullptr;
      return enclosing && (*enclosing->Resolver.*uses)();
    };
    if ((type == PseudoElementType::FirstLine && !rulesUse(&StyleResolver::UsesFirstLineRules))
        || (type == PseudoElementType::FirstLetter && !rulesUse(&StyleResolver::UsesFirstLetterRules)))
    {
      return null;
    }

    // Without rules of its own, or if it can't have any, it can still be an ancestor's ::first-line or
    // ::first-letter.
    bool isFirstLineOrLetter = type == PseudoElementType::FirstLine || type == PseudoElementType::FirstLetter;
    if (!style.HasPseudoStyle(type)
        || (isFirstLineOrLetter && !SupportsFirstLineAndLetterPseudoElement(style)))
    {
      return ResolveAncestorPseudoElement(element, identifier, elementUpdate);
    }

    auto resolutionContext = MakeResolutionContextForPseudoElement(elementUpdate, identifier);
    // Its ::first-line is inside those of the ancestors whose first line is the same.
    // @see https://drafts.csswg.org/css-pseudo-4/#first-formatted-line
    auto enclosingFirstLine = type == PseudoElementType::FirstLine
                                ? ResolveAncestorFirstLinePseudoElement(element, elementUpdate)
                                : null;
    if (enclosingFirstLine)
    {
      resolutionContext.ParentStyle = enclosingFirstLine->Style.get();
    }

    // ::before, ::after and ::backdrop can be anchor-positioned, with position options.
    bool canHavePositionOptions = type == PseudoElementType::Before || type == PseudoElementType::After
                                  || type == PseudoElementType::Backdrop;
    Styleable styleable {element, identifier};
    Maybe<ResolvedStyle> resolvedStyle;
    if (canHavePositionOptions)
    {
      resolvedStyle = TryChoosePositionOption(styleable, resolutionContext);
    }
    if (!resolvedStyle)
    {
      resolvedStyle = GetScope().Resolver->StyleForPseudoElement(element, PseudoElementRequest(identifier),
                                                                 resolutionContext);
      if (resolvedStyle && canHavePositionOptions)
      {
        ForgetLastSuccessfulPositionOptionIfNeeded(styleable, existingStyle, resolvedStyle->Style.get());
        GeneratePositionOptionsIfNeeded(*resolvedStyle, styleable, resolutionContext);
      }
    }
    if (!resolvedStyle)
    {
      return null;
    }
    auto update = CreateAnimatedElementUpdate(krys::move(*resolvedStyle), styleable, elementUpdate.Changes,
                                              resolutionContext, isInDisplayNoneTree);

    // ::before and ::after are inline at the start and end of the element's contents, so its ::first-line and
    // ::first-letter can apply to them too.
    if (type == PseudoElementType::Before || type == PseudoElementType::After)
    {
      if (GetScope().Resolver->UsesFirstLineRules())
      {
        if (auto firstLineContext = MakeResolutionContextForInheritedFirstLine(elementUpdate, style))
        {
          auto firstLineStyle = GetScope().Resolver->StyleForPseudoElement(
            element, PseudoElementRequest(identifier), *firstLineContext);
          firstLineStyle->Style->SetPseudoElementIdentifier(
            PseudoElementIdentifier {PseudoElementType::FirstLine});
          update.Style->AddCachedPseudoStyle(krys::move(firstLineStyle->Style));
        }
      }
      if (GetScope().Resolver->UsesFirstLetterRules())
      {
        auto firstLetterContext =
          MakeResolutionContextForPseudoElement(update, {PseudoElementType::FirstLetter});
        if (auto firstLetterStyle =
              ResolveAncestorFirstLetterPseudoElement(element, elementUpdate, firstLetterContext))
        {
          update.Style->AddCachedPseudoStyle(krys::move(firstLetterStyle->Style));
        }
      }
    }
    return update;
  }

  Maybe<ElementStyleUpdate>
    StyleTreeResolver::ResolveAncestorPseudoElement(web::Element &element,
                                                    const PseudoElementIdentifier &identifier,
                                                    const ElementStyleUpdate &elementUpdate) noexcept
  {
    Maybe<ResolvedStyle> style;
    if (identifier.Type == PseudoElementType::FirstLine)
    {
      style = ResolveAncestorFirstLinePseudoElement(element, elementUpdate);
    }
    else if (identifier.Type == PseudoElementType::FirstLetter)
    {
      auto context = MakeResolutionContextForPseudoElement(elementUpdate, {PseudoElementType::FirstLetter});
      style = ResolveAncestorFirstLetterPseudoElement(element, elementUpdate, context);
    }
    if (!style)
    {
      return null;
    }

    auto *oldStyle = element.RenderOrDisplayContentsStyle(identifier);
    auto changes =
      oldStyle ? DetermineChanges(*oldStyle, *style->Style) : EnumSet<StyleChange> {StyleChange::Renderer};
    auto context = MakeResolutionContextForPseudoElement(elementUpdate, identifier);
    return CreateAnimatedElementUpdate(krys::move(*style), {element, identifier}, changes, context);
  }

  Maybe<ResolvedStyle>
    StyleTreeResolver::ResolveAncestorFirstLinePseudoElement(web::Element &element,
                                                             const ElementStyleUpdate &elementUpdate) noexcept
  {
    // An inline on the first line takes the ::first-line style of its parent, inheriting from it.
    if (IsInlineOnParentsLines(elementUpdate.Style->Display()))
    {
      auto context = MakeResolutionContextForInheritedFirstLine(elementUpdate, GetParent().Style);
      if (!context)
      {
        return null;
      }
      auto style = GetScope().Resolver->StyleForElement(element, *context);
      style.Style->SetPseudoElementIdentifier(PseudoElementIdentifier {PseudoElementType::FirstLine});
      return style;
    }

    // The first line of a block that comes first in its parent is its parent's too, and so on up: each of
    // them with a ::first-line gives it one, the outermost's around the others.
    if (!IsInFlowBlockContainer(*elementUpdate.Style) || GetParent().IsPastFirstLine)
    {
      return null;
    }
    List<web::Element *> firstLineElements;
    for (auto &parent : _parentStack | std::views::reverse)
    {
      if (parent.Style.Display() == computed::Display::Contents)
      {
        continue;
      }
      if (!SupportsFirstLineAndLetterPseudoElement(parent.Style))
      {
        break;
      }
      if (parent.Style.HasPseudoStyle(PseudoElementType::FirstLine))
      {
        firstLineElements.push_back(parent.Element);
      }
      if (!IsInFlowBlockContainer(parent.Style) || !parent.IsFirstInFlow)
      {
        break;
      }
    }

    auto context = MakeResolutionContextForPseudoElement(elementUpdate, {PseudoElementType::FirstLine});
    // The matching state is the current element's, not the ancestor's.
    context.SelectorMatchingState = nullptr;
    Maybe<ResolvedStyle> firstLineStyle;
    for (auto *firstLineElement : firstLineElements | std::views::reverse)
    {
      if (auto style = GetScope().Resolver->StyleForPseudoElement(
            *firstLineElement, PseudoElementRequest(PseudoElementType::FirstLine), context))
      {
        firstLineStyle = krys::move(style);
        context.ParentStyle = firstLineStyle->Style.get();
      }
    }
    return firstLineStyle;
  }

  Maybe<ResolvedStyle> StyleTreeResolver::ResolveAncestorFirstLetterPseudoElement(
    web::Element &element, const ElementStyleUpdate &elementUpdate,
    StyleResolutionContext &resolutionContext) noexcept
  {
    // The first letter belongs to the nearest ancestor with a ::first-letter, through the first boxes on the
    // way: inlines (when the element is one) and blocks in the same formatting context.
    auto findFirstLetterElement = [&]() -> web::Element *
    {
      if (elementUpdate.Style->HasPseudoStyle(PseudoElementType::FirstLetter)
          && SupportsFirstLineAndLetterPseudoElement(*elementUpdate.Style))
      {
        return &element;
      }
      if (GetParent().IsPastFirstLetter)
      {
        return nullptr;
      }
      bool skipInlines = IsInlineOnParentsLines(elementUpdate.Style->Display());
      if (!skipInlines && !IsInFlowBlockContainer(*elementUpdate.Style))
      {
        return nullptr;
      }
      for (auto &parent : _parentStack | std::views::reverse)
      {
        auto display = parent.Style.Display();
        if (display == computed::Display::Contents || (skipInlines && IsInlineOnParentsLines(display)))
        {
          continue;
        }
        skipInlines = false;
        if (!SupportsFirstLineAndLetterPseudoElement(parent.Style))
        {
          return nullptr;
        }
        if (parent.Style.HasPseudoStyle(PseudoElementType::FirstLetter))
        {
          return parent.Element;
        }
        if (!IsInFlowBlockContainer(parent.Style))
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
    // The matching state is the current element's, not the ancestor's.
    resolutionContext.SelectorMatchingState = nullptr;
    return GetScope().Resolver->StyleForPseudoElement(
      *firstLetterElement, PseudoElementRequest(PseudoElementType::FirstLetter), resolutionContext);
  }

  StyleResolutionContext StyleTreeResolver::MakeResolutionContextForPseudoElement(
    const ElementStyleUpdate &elementUpdate, const PseudoElementIdentifier &identifier) noexcept
  {
    // A pseudo-element of a pseudo-element (::before::marker) inherits from that one.
    const ComputedStyle *parentStyle = elementUpdate.Style.get();
    if (auto parentType = ParentPseudoElement(identifier.Type))
    {
      if (auto *parentPseudoStyle =
            elementUpdate.Style->GetCachedPseudoStyle(PseudoElementIdentifier {*parentType}))
      {
        parentStyle = parentPseudoStyle;
      }
    }
    return {parentStyle, ParentBoxStyleForPseudoElement(elementUpdate), DocumentElementStyle(),
            &GetScope().SelectorMatchingState, &_treeResolutionState};
  }

  Maybe<StyleResolutionContext>
    StyleTreeResolver::MakeResolutionContextForInheritedFirstLine(const ElementStyleUpdate &elementUpdate,
                                                                  const ComputedStyle &inheritStyle) noexcept
  {
    // An inline's ::first-line style inherits from its parent's.
    auto *parentFirstLineStyle = inheritStyle.GetCachedPseudoStyle({PseudoElementType::FirstLine});
    if (!parentFirstLineStyle)
    {
      return null;
    }
    return StyleResolutionContext {parentFirstLineStyle, ParentBoxStyleForPseudoElement(elementUpdate),
                                   DocumentElementStyle(), &GetScope().SelectorMatchingState,
                                   &_treeResolutionState};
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
}
