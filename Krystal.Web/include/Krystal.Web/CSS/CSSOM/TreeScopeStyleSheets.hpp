#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"

namespace krys::web
{
  class CSSStyleSheet;
  class DocumentOrShadowRoot;
  class Node;
  class StyleSheet;
}

namespace krys::web::css
{
  /// @brief The style sheets of a document or shadow root: those of its owner nodes, in tree order, and its
  /// adopted ones, with the style sheet sets that decide which apply.
  /// @see https://drafts.csswg.org/cssom-1/#css-style-sheet-collections
  class TreeScopeStyleSheets
  {
    KRYS_NON_COPY_MOVABLE(TreeScopeStyleSheets);

  public:
    /// @brief The sheets, as collected from the owner nodes.
    struct Collection
    {
      /// @brief The owner nodes' sheets, as `styleSheets` lists them.
      List<RefPtr<StyleSheet>> Sheets;
      /// @brief Of the final CSS style sheets, those whose rules apply: enabled, loaded and not empty.
      List<RefPtr<CSSStyleSheet>> ActiveSheets;
    };

  private:
    /// @brief The nodes that may own a sheet (`<link>`, `<style>`, SVG `<style>`, `<?xml-stylesheet?>`), in
    /// tree order.
    List<WeakPtr<Node>> _ownerNodes;
    DOMString _preferredSetName;
    List<RefPtr<StyleSheet>> _sheets;
    List<RefPtr<CSSStyleSheet>> _activeSheets;

  public:
    TreeScopeStyleSheets() noexcept;

    ~TreeScopeStyleSheets() noexcept;

    /// @brief Adds @p node, which may own a sheet, in tree order; @p createdByParser says it's after the
    /// others once the parser is in the body.
    void AddOwnerNode(Node &node, bool createdByParser) noexcept;

    /// @return Whether @p node was an owner node.
    bool RemoveOwnerNode(const Node &node) noexcept;

    /// @brief The title of the style sheet set that applies.
    /// @see https://drafts.csswg.org/cssom-1/#preferred-css-style-sheet-set-name
    KRYS_NODISCARD const DOMString &PreferredSetName() const noexcept
    {
      return _preferredSetName;
    }

    /// @return Whether the name changed, so another set applies.
    /// @see https://drafts.csswg.org/cssom-1/#change-the-preferred-css-style-sheet-set-name
    bool ChangePreferredSetName(const DOMString &name) noexcept;

    /// @brief Collects the sheets @p treeScope's owner nodes and adopted sheets have now. The first titled
    /// sheet that isn't an alternative one makes its title the preferred set name, if there's none yet.
    KRYS_NODISCARD Collection Collect(const DocumentOrShadowRoot &treeScope) noexcept;

    /// @brief Makes @p collection the current sheets.
    void Commit(Collection &&collection) noexcept;

    /// @brief The document or shadow root CSS style sheets, as last collected.
    /// @see https://drafts.csswg.org/cssom-1/#documentorshadowroot-document-or-shadow-root-css-style-sheets
    KRYS_NODISCARD const List<RefPtr<StyleSheet>> &Sheets() const noexcept
    {
      return _sheets;
    }

    /// @brief The sheets whose rules apply, as last collected.
    KRYS_NODISCARD const List<RefPtr<CSSStyleSheet>> &ActiveSheets() const noexcept
    {
      return _activeSheets;
    }

    KRYS_NODISCARD bool IsActive(const CSSStyleSheet &sheet) const noexcept;
  };
}
