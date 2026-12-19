#include "Krystal.Web/CSS/CSSOM/TreeScopeStyleSheets.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/DOM/Mixins/DocumentOrShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/ProcessingInstruction.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLLinkElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLStyleElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGStyleElement.hpp"
#include <algorithm>

namespace krys::web::css
{
  namespace
  {
    /// @brief An owner node's sheet, and what decides whether it applies.
    struct OwnedSheet
    {
      RefPtr<StyleSheet> Sheet;
      DOMString Title;
      /// @brief Whether it's an alternative style sheet, which applies only when its set is chosen.
      bool IsAlternate {false};
      /// @brief Whether script enabled it, which makes it apply whatever its set.
      bool IsExplicitlyEnabled {false};
      /// @brief Whether it's a `<link>` whose sheet is still loading.
      bool IsLoading {false};
    };

    KRYS_NODISCARD Maybe<OwnedSheet> OwnedSheetOf(Node &node) noexcept
    {
      // A processing instruction's sheet is persistent.
      if (auto *processingInstruction = DynamicDowncast<ProcessingInstruction>(node))
      {
        if (!processingInstruction->IsCSS())
        {
          return null;
        }
        return OwnedSheet {.Sheet = ShareRefPtr(processingInstruction->Sheet())};
      }

      auto *element = DynamicDowncast<Element>(node);
      if (!element)
      {
        return null;
      }
      // Titles in shadow trees are ignored: their sheets are in no set.
      auto titleOf = [&]
      {
        return dom::TreeQueries::IsInShadowTree(*element) ? DOMString()
                                                          : element->GetAttribute(u8"title").value_or(u8"");
      };
      if (auto *htmlElement = DynamicDowncast<HTMLElement>(*element))
      {
        if (auto *link = DynamicDowncast<HTMLLinkElement>(*htmlElement))
        {
          if (link->IsDisabled())
          {
            return null;
          }
          return OwnedSheet {.Sheet = ShareRefPtr(link->Sheet()),
                             .Title = titleOf(),
                             .IsAlternate = link->IsAlternate(),
                             .IsExplicitlyEnabled = link->IsEnabledViaScript(),
                             .IsLoading = link->StyleSheetIsLoading()};
        }
        if (auto *style = DynamicDowncast<HTMLStyleElement>(*htmlElement))
        {
          return OwnedSheet {.Sheet = ShareRefPtr(style->Sheet()), .Title = titleOf()};
        }
        return null;
      }
      if (auto *svgElement = DynamicDowncast<SVGElement>(*element))
      {
        if (auto *style = DynamicDowncast<SVGStyleElement>(*svgElement))
        {
          return OwnedSheet {.Sheet = ShareRefPtr(style->Sheet()), .Title = titleOf()};
        }
      }
      return null;
    }

    /// @brief Whether @p sheet's rules are worth building: it's loaded, enabled and has rules.
    KRYS_NODISCARD bool HasApplicableRules(const CSSStyleSheet &sheet) noexcept
    {
      return !sheet.IsLoading() && !sheet.Disabled() && sheet.Length();
    }
  }

  TreeScopeStyleSheets::TreeScopeStyleSheets() noexcept = default;

  TreeScopeStyleSheets::~TreeScopeStyleSheets() noexcept = default;

  void TreeScopeStyleSheets::AddOwnerNode(Node &node, bool createdByParser) noexcept
  {
    if (!node.IsConnected())
    {
      return;
    }
    std::erase_if(_ownerNodes, [](const WeakPtr<Node> &ownerNode) { return !ownerNode; });

    // Once the parser is in the body, what it creates comes after everything else. Before that, nodes outside
    // the head and body are moved into the head, so they can end up before ones added earlier.
    if ((createdByParser && node.NodeDocument().Body()) || _ownerNodes.empty())
    {
      _ownerNodes.push_back(CreateWeakPtr(&node));
      return;
    }
    auto after = std::find_if(_ownerNodes.rbegin(), _ownerNodes.rend(),
                              [&](const WeakPtr<Node> &ownerNode)
                              {
                                return ownerNode->CompareDocumentPosition(node)
                                       == dom::DocumentPosition::DOCUMENT_POSITION_FOLLOWING;
                              });
    _ownerNodes.insert(after.base(), CreateWeakPtr(&node));
  }

  bool TreeScopeStyleSheets::RemoveOwnerNode(const Node &node) noexcept
  {
    return std::erase_if(_ownerNodes,
                         [&](const WeakPtr<Node> &ownerNode) { return ownerNode.get() == &node; });
  }

  bool TreeScopeStyleSheets::ChangePreferredSetName(const DOMString &name) noexcept
  {
    // 1. Let current be the preferred CSS style sheet set name.
    // 2. Set preferred CSS style sheet set name to name.
    // 3. If name is not a case-sensitive match for current and last CSS style sheet set name is null enable a
    //    CSS style sheet set with name name.
    // (Nothing selects a set, so the last name is always null; which sets are enabled is worked out when the
    // sheets are collected.)
    if (_preferredSetName == name)
    {
      return false;
    }
    _preferredSetName = name;
    return true;
  }

  auto TreeScopeStyleSheets::Collect(const DocumentOrShadowRoot &treeScope) noexcept -> Collection
  {
    Collection collection;
    for (auto &ownerNode : _ownerNodes)
    {
      auto owned = ownerNode ? OwnedSheetOf(*ownerNode) : null;
      if (!owned)
      {
        continue;
      }

      // The first titled sheet that isn't an alternative one names the preferred set. A loading <link> does
      // too, so the set follows tree order rather than the order sheets load in.
      // @see https://drafts.csswg.org/cssom-1/#add-a-css-style-sheet
      bool hasSheet = owned->IsLoading || owned->Sheet;
      bool namesPreferredSet = !owned->Title.empty() && !owned->IsAlternate && !owned->IsExplicitlyEnabled;
      if (hasSheet && namesPreferredSet && _preferredSetName.empty())
      {
        _preferredSetName = owned->Title;
      }
      if (owned->IsLoading || !owned->Sheet)
      {
        continue;
      }
      collection.Sheets.push_back(owned->Sheet);

      // FIXME: Set the disabled flag of the sheets outside the enabled set, rather than leaving them out
      // here. A sheet applies if it's persistent (untitled) or in the preferred set, or script enabled it. An
      // alternative sheet without a title is in no set, so nothing chooses it.
      bool applies = owned->IsExplicitlyEnabled
                     || (owned->Title.empty() ? !owned->IsAlternate : owned->Title == _preferredSetName);
      auto *cssSheet = DynamicDowncast<CSSStyleSheet>(*owned->Sheet);
      if (applies && cssSheet && HasApplicableRules(*cssSheet))
      {
        collection.ActiveSheets.push_back(ShareRefPtr(cssSheet));
      }
    }

    // The final CSS style sheets end with the adopted ones, which are in no set.
    // @see https://drafts.csswg.org/cssom-1/#documentorshadowroot-final-css-style-sheets
    for (auto &adopted : treeScope.GetAdoptedStyleSheets())
    {
      if (HasApplicableRules(*adopted))
      {
        collection.ActiveSheets.push_back(adopted);
      }
    }
    return collection;
  }

  void TreeScopeStyleSheets::Commit(Collection &&collection) noexcept
  {
    _sheets = krys::move(collection.Sheets);
    _activeSheets = krys::move(collection.ActiveSheets);
  }

  bool TreeScopeStyleSheets::IsActive(const CSSStyleSheet &sheet) const noexcept
  {
    return std::ranges::any_of(_activeSheets,
                               [&](const RefPtr<CSSStyleSheet> &active) { return active.get() == &sheet; });
  }
}
