/*
 * Copyright (C) 2008-2020 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 * 3.  Neither the name of Apple Inc. ("Apple") nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Accessibility/AXNodeObject.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/Accessibility/AXSVGObject.hpp"
#include "Krystal.Web/Accessibility/AXTableHelpers.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/MenuListLayout.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/HTML/Elements/HTMLAreaElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLLabelElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSummaryElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"

namespace krys::web
{
  namespace
  {
    /// @brief Whether an alt text (on an image, or from CSS) includes the object or leaves it out: an empty
    /// one marks it decorative.
    KRYS_NODISCARD AXObjectInclusion ObjectInclusionFromAltText(const Maybe<DOMString> &altText) noexcept
    {
      if (!altText)
      {
        return AXObjectInclusion::DefaultBehavior;
      }
      // Don't ignore an image that has alt text.
      if (!infra::StringAlgorithms::StripLeadingAndTrailingWhitespace(*altText).empty())
      {
        return AXObjectInclusion::IncludeObject;
      }
      // An image with an empty alt is decorative (https://html.spec.whatwg.org/multipage/images.html#alt).
      return AXObjectInclusion::IgnoreObject;
    }
  }

  AXRole AXNodeObject::DetermineAccessibilityRole() noexcept
  {
    if (const auto role = NativeControlRole())
    {
      return *role;
    }
    // A list's role is worked out the same way rendered or not.
    if (IsAccessibilityList())
    {
      if (!_childrenDirty && _childrenInitialized)
      {
        return DetermineListRoleWithCleanChildren();
      }
      return IsDescriptionList() ? AXRole::DescriptionList : AXRole::List;
    }
    // A tree item outside a tree loses its role; a tree with other children isn't one.
    if (_ariaRole == AXRole::TreeItem)
    {
      _isValidTreeItem = ContainingTree() != nullptr;
    }
    if (_ariaRole == AXRole::Tree)
    {
      return IsValidTree() ? AXRole::Tree : AXRole::Generic;
    }
    return IsRendered() ? RoleOfRenderedNode() : RoleOfUnrenderedNode();
  }

  AXRole AXNodeObject::RoleOfRenderedNode() const noexcept
  {
    auto *node = GetNode();
    if (Is<web::Text>(*node))
    {
      return AXRole::StaticText;
    }
    if (auto *pseudoElement = DynamicDowncast<PseudoElement>(*node))
    {
      // What it generates is one object: its text, or if there's only an image, that.
      const auto *style = Style();
      const auto *content = style ? style->Content().TryData() : nullptr;
      const auto isImage = [](const auto &item)
      {
        return krys::HoldsAlternative<css::computed::Content::Image>(item);
      };
      return content && !std::ranges::empty(content->List) && std::ranges::all_of(content->List, isImage)
               ? AXRole::Image
             : GeneratedTextOf(*pseudoElement).empty() ? AXRole::Unknown
                                                       : AXRole::StaticText;
    }

    if (_ariaRole != AXRole::Unknown && !(_ariaRole == AXRole::TreeItem && !_isValidTreeItem))
    {
      return _ariaRole;
    }

    if (IsExposableTable())
    {
      return AXRole::Table;
    }
    if (IsExposedTableRow())
    {
      return AXRole::Row;
    }

    if (IsRenderedAsListItem(*node))
    {
      // The details' disclosure triangle is a list item, but it's the summary.
      auto *summary = DynamicDowncast<HTMLSummaryElement>(node);
      if (!summary || !summary->IsActiveSummary())
      {
        return AXRole::ListItem;
      }
    }
    if (IsRenderedLineBreak(*node))
    {
      return AXRole::LineBreak;
    }
    if (HTMLTagNameOf(node) == TagName::img && DynamicDowncast<Element>(node)->HasAttribute(u8"usemap"))
    {
      return AXRole::ImageMap;
    }
    if (IsRenderedAsImage(*node))
    {
      if (Is<HTMLInputElement>(node))
      {
        return HasPopup() ? AXRole::PopUpButton : AXRole::Button;
      }
      // An image of an SVG document with something to expose is that document's root.
      if (auto *svgRoot = RemoteSVGRoot(); svgRoot && svgRoot->IsRootWithAccessibleContent())
      {
        return AXRole::SVGRoot;
      }
      return AXRole::Image;
    }
    if (Is<Document>(*node))
    {
      return AXRole::WebArea;
    }
    if (auto *input = DynamicDowncast<HTMLInputElement>(*node); input && input->IsTextField())
    {
      return RoleFromInputElement(*input);
    }
    if (Is<HTMLTextAreaElement>(*node))
    {
      return AXRole::TextArea;
    }
    auto *element = GetElement();
    if (layout::MenuListOf(element))
    {
      return AXRole::PopUpButton;
    }
    if (layout::ListBoxOf(element))
    {
      return AXRole::ListBox;
    }

    if (const auto *style = Style())
    {
      switch (style->EffectiveDisplay())
      {
        case css::computed::Display::Ruby:           return AXRole::RubyInline;
        case css::computed::Display::RubyAnnotation: return AXRole::RubyText;
        case css::computed::Display::RubyBlock:
        case css::computed::Display::RubyBase:       return AXRole::Group;
        default:                                     break;
      }
    }

    if (IsRenderedAsTableSection(*node))
    {
      return AXRole::Ignored;
    }

    const auto isInlineBox = IsRenderedAsInlineBox(*node);
    auto roleFromNode = DetermineAccessibilityRoleFromNode(isInlineBox ? TreatStyleFormatGroupAsInline::Yes
                                                                       : TreatStyleFormatGroupAsInline::No);

    // A cell is a text group unless its table is exposed.
    if (IsTableCell())
    {
      auto *parentTable = ParentTable();
      if (parentTable && parentTable->IsExposableTable())
      {
        return parentTable->HasGridRole() ? AXRole::GridCell : AXRole::Cell;
      }
    }

    if (roleFromNode != AXRole::Unknown)
    {
      return roleFromNode;
    }

    if (IsRenderedAsBlockContainer(*node))
    {
      return AXRole::Generic;
    }

    // Inline is the last fallback before Unknown: it tells a non-focusable inline element with an event
    // handler or something suggesting the platform include it apart from one that's truly unknown.
    if (isInlineBox
        && (HasAttributesRequiredForInclusion() || !node->EventListeners().empty()
            || (HTMLTagNameOf(node) == TagName::time && !GetAttribute(u8"datetime").empty())))
    {
      return AXRole::Inline;
    }
    return AXRole::Unknown;
  }

  AXRole AXNodeObject::RoleOfUnrenderedNode() const noexcept
  {
    if (_ariaRole != AXRole::Unknown)
    {
      return _ariaRole;
    }
    if (IsExposableTable())
    {
      return AXRole::Table;
    }
    if (IsExposedTableRow())
    {
      return AXRole::Row;
    }
    if (auto *area = DynamicDowncast<HTMLAreaElement>(GetNode()))
    {
      // (The cache works the role out again when the href changes.)
      return !area->Href().empty() ? AXRole::Link : AXRole::Generic;
    }

    auto roleFromNode = DetermineAccessibilityRoleFromNode();
    if (IsTableCell() && roleFromNode != AXRole::ColumnHeader && roleFromNode != AXRole::RowHeader
        && roleFromNode != AXRole::Cell && roleFromNode != AXRole::GridCell)
    {
      auto *parentTable = ParentTable();
      if (parentTable && parentTable->IsExposableTable())
      {
        return parentTable->HasGridRole() ? AXRole::GridCell : AXRole::Cell;
      }
    }
    return roleFromNode;
  }

  bool AXNodeObject::ComputeIsIgnored() const noexcept
  {
    if (const auto *select = SelectOfOption())
    {
      return IsOptionIgnored(*select);
    }
    if (NativeControlRole() == AXRole::ProgressIndicator || NativeControlRole() == AXRole::Meter || IsTree())
    {
      return IsIgnoredByDefault();
    }
    if (!GetNode())
    {
      return true;
    }
    return IsRendered() ? IsRenderedNodeIgnored() : IsUnrenderedNodeIgnored();
  }

  bool AXNodeObject::IsRenderedNodeIgnored() const noexcept
  {
    auto *node = GetNode();
    // The common reasons first, then the rules for each kind of object.
    auto decision = DefaultObjectInclusion();
    if (decision == AXObjectInclusion::IncludeObject)
    {
      return false;
    }
    if (decision == AXObjectInclusion::IgnoreObject)
    {
      return true;
    }

    if (Role() == AXRole::Ignored)
    {
      return true;
    }

    // Before the presentational role check: an exposed table's cells are in the tree even with a
    // presentational role.
    if (IsTableCell())
    {
      if (IsExposedTableCell())
      {
        return false;
      }
    }

    // A presentational role leaves the object out (its children stay).
    if (_ariaRole == AXRole::Presentational)
    {
      return true;
    }

    // A tree's children are its tree items (and their content) and text.
    if (!IsAllowedChildOfTree())
    {
      return true;
    }
    if (IsAccessibilityList() || IsExposableTable())
    {
      return false;
    }

    // A select's pop-up menu items are its menu list's.
    for (auto *ancestor = node->ParentElementInComposedTree(); ancestor;
         ancestor = ancestor->ParentElementInComposedTree())
    {
      if (layout::MenuListOf(ancestor))
      {
        return true;
      }
    }

    if (IsRenderedLineBreak(*node))
    {
      return true;
    }

    if (Is<PseudoElement>(*node))
    {
      // The alternative text that `content` gives decides: an empty one marks it decorative.
      const auto *style = Style();
      const auto *content = style ? style->Content().TryData() : nullptr;
      const auto inclusion =
        ObjectInclusionFromAltText(content && content->AltText ? Maybe<DOMString>(*content->AltText) : null);
      if (inclusion != AXObjectInclusion::DefaultBehavior)
      {
        return inclusion == AXObjectInclusion::IgnoreObject;
      }
    }
    if (Role() == AXRole::StaticText)
    {
      auto *text = DynamicDowncast<web::Text>(*node);
      // Text that doesn't show, or is only white space, isn't in the tree.
      if ((text && !HasRenderedText(*text))
          || infra::StringAlgorithms::StripLeadingAndTrailingWhitespace(StringValue()).empty())
      {
        return true;
      }

      bool checkForIgnored = true;
      for (auto *ancestor = ParentObject(); ancestor; ancestor = ancestor->ParentObject())
      {
        // Static text beneath text controls is reported along with the text control's text.
        if (ancestor->Role() == AXRole::TextField)
        {
          return true;
        }
        if (checkForIgnored && !ancestor->IsIgnored())
        {
          checkForIgnored = false;
          // Static text beneath menu items is reported along with the menu item.
          if (ancestor->IsMenuItem())
          {
            return true;
          }
        }
      }
      return false;
    }

    if (IsHeading() || IsLink() || IsLandmark() || IsControl() || IsSummary())
    {
      return false;
    }
    switch (Role())
    {
      case AXRole::Audio:
      case AXRole::DescriptionListTerm:
      case AXRole::DescriptionListDetail:
      case AXRole::Details:
      case AXRole::DocumentArticle:
      case AXRole::Figure:
      case AXRole::LandmarkRegion:
      case AXRole::ListItem:
      case AXRole::SectionFooter:
      case AXRole::SectionHeader:
      case AXRole::Time:
      case AXRole::Video:                 return false;
      default:                            break;
    }

    const auto isAPixelAcross = [&]
    {
      auto *element = GetElement();
      const auto size = element ? RenderedSizeOf(*element) : LayoutSize {};
      return size.Height() <= 1 || size.Width() <= 1;
    };
    if (IsImage())
    {
      // An image that can take focus is kept, lest the user be unable to reach something important.
      if (CanSetFocusAttribute())
      {
        return false;
      }
      // An image in a figure is kept: the figure may use it in its name
      // (https://github.com/w3c/aria/pull/2224).
      for (auto *ancestor = node->ParentNode(); ancestor; ancestor = ancestor->ParentNode())
      {
        if (HTMLTagNameOf(ancestor) == TagName::figure)
        {
          return false;
        }
      }

      // A decorative image (alt="") is ignored even if a title, aria-label and so on is given.
      auto *element = GetElement();
      auto inclusion =
        ObjectInclusionFromAltText(element ? element->GetAttribute(u8"alt") : Maybe<DOMString> {});
      if (inclusion == AXObjectInclusion::IgnoreObject)
      {
        return true;
      }
      if (inclusion == AXObjectInclusion::IncludeObject)
      {
        return false;
      }
      // An image with an accessible name from an attribute is kept (as ARIA allows).
      if (HasAccNameAttribute())
      {
        return false;
      }
      // A one-pixel image (a spacer or tracker) is ignored.
      return GetElement() && !Is<PseudoElement>(*node) && isAPixelAcross();
    }

    // What's between an exposed row and its cells is ignored.
    if (!IsTableCell() && CanHaveChildren() && IgnoredByRowAncestor())
    {
      return true;
    }

    if (_ariaRole != AXRole::Unknown)
    {
      return false;
    }
    if (Role() == AXRole::HorizontalRule)
    {
      return false;
    }

    // Labels aren't ignored: they title their controls.
    if (HTMLTagNameOf(node) == TagName::label)
    {
      return false;
    }
    // The top of a contenteditable region isn't ignored (its editable descendants are part of it).
    if (HasContentEditableAttributeSet())
    {
      return false;
    }
    // If this element has aria attributes on it, it should not be ignored.
    if (SupportsARIAAttributes())
    {
      return false;
    }

    // The math tree's unexposed elements are left out; the rest of it is in.
    if (IsIgnoredElementWithinMathTree())
    {
      return true;
    }
    if (IsMathElement())
    {
      return false;
    }

    // A block of inline content with no lines with content (and nothing clickable) is ignored.
    if (!CanSetFocusAttribute())
    {
      if (const auto hasContent = HasContentOnLines(*node))
      {
        return !*hasContent && !ClickableSelfOrAncestor();
      }
    }

    if (Role() == AXRole::Canvas)
    {
      // A canvas with an element child may have fallback content.
      if (auto *element = GetElement())
      {
        for (auto *child = element->FirstChild(); child; child = child->NextSibling())
        {
          if (Is<Element>(*child))
          {
            return false;
          }
        }
      }
      if (isAPixelAcross())
      {
        return true;
      }
      // Otherwise its name decides, below.
    }

    if (IsWebArea())
    {
      return false;
    }

    // Having an accessible name is a weaker reason than the ones above, so it comes late.
    if (HasAttributesRequiredForInclusion())
    {
      return false;
    }

    // A generic focusable element (<div tabindex=0>) is kept unless it's empty.
    if (IsGenericFocusableElement() && node->FirstChild())
    {
      // The generic div a user agent renders within a text input is still ignored.
      auto *shadowRoot = dom::TreeTraversal::ContainingShadowRoot(*node);
      if (shadowRoot && shadowRoot->Mode() == dom::ShadowRootMode::UserAgent
          && Is<HTMLInputElement>(shadowRoot->Host()))
      {
        return true;
      }
      return false;
    }

    // A span conveys nothing without other ARIA information, and exposing it (as a group) could make its
    // parent's text look like its own.
    auto tagName = HTMLTagNameOf(node);
    if (tagName == TagName::span)
    {
      return true;
    }
    if (tagName == TagName::dfn || IsStyleFormatGroup())
    {
      return false;
    }

    if (const auto *style = Style())
    {
      switch (style->EffectiveDisplay())
      {
        case css::computed::Display::Ruby:
        case css::computed::Display::RubyBlock:
        case css::computed::Display::RubyAnnotation:
        case css::computed::Display::RubyBase:       return false;
        default:                                     break;
      }
    }

    // Inside the label of a checkbox or radio button that has no label relation (a title element), the
    // label's contents are part of the control.
    if (auto *control = ControlForLabelElement();
        control && control->IsCheckboxOrRadio() && control->LabeledByObjects().empty())
    {
      return true;
    }

    if (IsExposedTableRow())
    {
      return IsRenderHidden() || _ariaRole == AXRole::Presentational;
    }

    // By default, objects should be ignored so that the tree isn't filled with unnecessary items.
    return true;
  }

  bool AXNodeObject::IsUnrenderedNodeIgnored() const noexcept
  {
    auto *node = GetNode();
    if (auto *text = DynamicDowncast<web::Text>(*node))
    {
      // Whitespace only text elements are ignored.
      if (StringAlgorithms::StripLeadingAndTrailingWhitespace(text->Data()).empty())
      {
        return true;
      }
    }

    auto decision = DefaultObjectInclusion();
    if (decision == AXObjectInclusion::IncludeObject)
    {
      return false;
    }
    if (decision == AXObjectInclusion::IgnoreObject)
    {
      return true;
    }

    if (auto *area = DynamicDowncast<HTMLAreaElement>(*node); area && !area->Href().empty())
    {
      return false;
    }

    auto role = Role();
    if (role == AXRole::Ignored || role == AXRole::Unknown)
    {
      return true;
    }

    if (IsRenderHidden())
    {
      // Only canvas fallback content is in the tree while display: none or visibility: hidden.
      for (auto *ancestor = node->ParentElement(); ancestor; ancestor = ancestor->ParentElement())
      {
        if (HTMLTagNameOf(ancestor) == TagName::canvas)
        {
          return false;
        }
      }
      return true;
    }
    if (IsTableCell())
    {
      return !IsExposedTableCell();
    }
    return false;
  }

  AXObject *AXNodeObject::ControlForLabelElement() const noexcept
  {
    // The control isn't part of its own label.
    auto *cache = AxObjectCache();
    if (IsControl() || !cache)
    {
      return nullptr;
    }
    for (auto *node = GetNode(); node; node = node->ParentNode())
    {
      if (auto *label = DynamicDowncast<HTMLLabelElement>(*node))
      {
        auto control = label->Control();
        return control ? cache->GetOrCreate(*control) : nullptr;
      }
    }
    return nullptr;
  }

  AXObject *AXNodeObject::ContainingTree() const noexcept
  {
    for (auto *ancestor = ParentObject(); ancestor; ancestor = ancestor->ParentObject())
    {
      if (ancestor->IsTree())
      {
        return ancestor;
      }
    }
    return nullptr;
  }

  bool AXNodeObject::IsAllowedChildOfTree() const noexcept
  {
    // Inside a tree, only tree items, their descendants and static text are exposed.
    bool isTreeItemDescendant = false;
    for (auto *ancestor = ParentObject(); ancestor; ancestor = ancestor->ParentObject())
    {
      if (ancestor->IsTreeItem())
      {
        isTreeItemDescendant = true;
      }
      if (ancestor->IsTree())
      {
        return isTreeItemDescendant || IsTreeItem() || IsStaticText();
      }
    }
    return true;
  }

  bool AXNodeObject::IgnoredByRowAncestor() const noexcept
  {
    // A cell above the object (before a row) means it's a cell's contents; a table above it (before a row)
    // means it could be a row, a row group or another container: neither is ignored.
    for (auto *ancestor = ParentObject(); ancestor; ancestor = ancestor->ParentObject())
    {
      if (ancestor->IsTableCell() || ancestor->IsTable())
      {
        return false;
      }
      if (ancestor->IsExposedTableRow())
      {
        return true;
      }
    }
    return false;
  }
}
