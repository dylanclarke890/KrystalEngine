/*
 * Copyright (C) 2012 Google Inc. All rights reserved.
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
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.I18n/Locale.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/Accessibility/AXObjectRareData.hpp"
#include "Krystal.Web/Accessibility/AXPart.hpp"
#include "Krystal.Web/Accessibility/AXSVGObject.hpp"
#include "Krystal.Web/Accessibility/AXTableHelpers.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/DOM/Collections/NodeList.hpp"
#include "Krystal.Web/DOM/Events/EventDispatcher.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Internals/Iterators/ComposedTreeIterator.hpp"
#include "Krystal.Web/DOM/Internals/Iterators/SubtreeRanges.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/HTML/Elements/HTMLAnchorElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLAreaElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDetailsElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormControlElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHeadingElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLLabelElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLMapElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLMeterElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLProgressElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSummaryElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableRowElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableSectionElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextFormControlElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/SpinButtonElement.hpp"
#include "Krystal.Web/HTML/Images/HTMLImageLoader.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusAlgorithms.hpp"
#include "Krystal.Web/HTML/Interaction/PopoverData.hpp"
#include "Krystal.Web/HTML/Microsyntaxes/Numbers.hpp"
#include "Krystal.Web/HTML/Window.hpp"
#include "Krystal.Web/Infra/Namespaces.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Input/UIEvents/KeyboardEvent.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestRequest.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"
#include "Krystal.Web/SVG/UrlReferences.hpp"
#include <algorithm>
#include <charconv>
#include <limits>
#include <numeric>

namespace krys::web
{
  namespace
  {
    using infra::StringAlgorithms;

    /// @brief @p node's HTML tag name, `Unknown` for anything that isn't an HTML element.
    KRYS_NODISCARD TagName HTMLTagNameOf(const Node *node) noexcept
    {
      auto *element = DynamicDowncast<HTMLElement>(node);
      return element ? element->TagQualifiedName().TagName() : TagName::Unknown;
    }

    KRYS_NODISCARD bool EqualsIgnoringCase(DOMStringView a, DOMStringView b) noexcept
    {
      return StringAlgorithms::ASCIICaseInsensitiveMatch(a, b);
    }

    /// @brief @p value as a number, if it's one (ARIA's numeric attributes).
    KRYS_NODISCARD Maybe<float> ParseFloatAttribute(DOMStringView value) noexcept
    {
      if (value.empty())
      {
        return null;
      }
      float result = 0;
      const auto *begin = reinterpret_cast<const char *>(value.data());
      auto [end, error] = std::from_chars(begin, begin + value.size(), result);
      if (error != std::errc {} || end != begin + value.size())
      {
        return null;
      }
      return result;
    }

    /// @brief Whether @p node's ::before draws list markers that are in the tree (a list styled with
    /// `list-style: none` that draws its own).
    KRYS_NODISCARD bool ChildHasPseudoVisibleListItemMarkers(const Node &node) noexcept
    {
      auto *element = DynamicDowncast<Element>(node);
      auto *before = element ? element->BeforePseudoElement() : nullptr;
      auto *cache = before ? before->NodeDocument().ExistingAXObjectCache() : nullptr;
      auto *object = cache ? cache->GetOrCreate(*before) : nullptr;
      if (!object)
      {
        return false;
      }
      if (!object->IsIgnored())
      {
        return true;
      }
      for (const auto &child : object->Children())
      {
        if (!child->IsIgnored())
        {
          return true;
        }
      }
      return false;
    }

    /// @brief Whether @p element has `aria-label`, `aria-labelledby` or `title`, which name it.
    KRYS_NODISCARD bool HasAccNameAttribute(const AXObject &object) noexcept
    {
      return !object.GetAttributeTrimmed(u8"aria-label").empty()
             || !object.GetAttributeTrimmed(u8"aria-labelledby").empty()
             || !object.GetAttributeTrimmed(u8"title").empty();
    }

    KRYS_NODISCARD bool ContentEditableAttributeIsEnabled(const Element &element) noexcept
    {
      auto value = element.GetAttribute(u8"contenteditable");
      if (!value)
      {
        return false;
      }
      // Both "true" (case-insensitive) and the empty string count as true.
      return value->empty() || EqualsIgnoringCase(*value, u8"true")
             || EqualsIgnoringCase(*value, u8"plaintext-only");
    }

    /// @brief Whether a role's accessible name comes from its content (ARIA's "Name From: contents").
    KRYS_NODISCARD bool RoleAllowsNameFromContent(AXRole role) noexcept
    {
      switch (role)
      {
        case AXRole::Button:
        case AXRole::Cell:
        case AXRole::Checkbox:
        case AXRole::ColumnHeader:
        case AXRole::GridCell:
        case AXRole::Heading:
        case AXRole::Link:
        case AXRole::ListBoxOption:
        case AXRole::MenuItem:
        case AXRole::MenuItemCheckbox:
        case AXRole::MenuItemRadio:
        case AXRole::MenuListOption:
        case AXRole::PopUpButton:
        case AXRole::RadioButton:
        case AXRole::Row:
        case AXRole::RowHeader:
        case AXRole::SectionFooter:
        case AXRole::SectionHeader:
        case AXRole::Summary:
        case AXRole::Switch:
        case AXRole::Tab:
        case AXRole::ToggleButton:
        case AXRole::TreeItem:
        case AXRole::UserInterfaceTooltip: return true;
        default:                           return false;
      }
    }

    /// @brief Computes a text alternative (an accessible name or description), as accname's "Computing
    /// the Text Alternative" does.
    /// @see https://w3c.github.io/accname/#computation-steps
    class TextAlternativeComputation
    {
    public:
      enum class Kind : uint8
      {
        Name,
        Description,
      };

    private:
      AXObjectCache &_cache;
      Kind _kind;
      const Node &_root;
      HashSet<const Node *> _visited;

      struct Context
      {
        /// @brief In an aria-labelledby or aria-describedby traversal, and whether the node it referred
        /// to was hidden.
        bool InLabelledByTraversal {false};
        bool ReferencedNodeWasHidden {false};
        /// @brief In a native text alternative element's traversal (a label), and whether its root was
        /// hidden.
        bool InNativeTextAlternativeTraversal {false};
        bool NativeRootWasHidden {false};
        /// @brief Recursing into a node's content or referenced nodes, rather than at the root.
        bool IsRecursion {false};
        /// @brief Referenced by aria-labelledby or aria-describedby itself.
        bool IsReferenced {false};
        /// @brief Inside a label (a native text alternative element).
        bool InNativeTextAlternative {false};
        /// @brief In the content of an element whose name is being computed from its content.
        bool InNameFromContent {false};
      };

    public:
      TextAlternativeComputation(AXObjectCache &cache, Kind kind, const Node &root) noexcept
          : _cache(cache), _kind(kind), _root(root)
      {
      }

      KRYS_NODISCARD DOMString Compute() noexcept
      {
        // 1. Set the root node to the given element, the current node to the root node, and the total
        //    accumulated text to the empty string. ...
        // 2. Compute the text alternative for the current node: ...
        // 3. Return the accumulated text.
        // (The result is a flat string: whitespace collapsed and trimmed.)
        if (_kind == Kind::Description)
        {
          // A description is the text of the elements aria-describedby refers to (step 2B for descriptions);
          // AccessibleDescription falls back to aria-description and the host language's.
          auto *element = DynamicDowncast<Element>(_root);
          _visited.insert(&_root);
          if (!element)
          {
            return {};
          }
          auto description = StringAlgorithms::StripAndCollapseASCIIWhitespace(
            ComputeFromReferences(*element, u8"aria-describedby"));
          if (description.empty() && Is<SVGElement>(*element))
          {
            description =
              StringAlgorithms::StripAndCollapseASCIIWhitespace(AXSVGObject::DescriptionOf(*element));
          }
          return description;
        }
        return StringAlgorithms::StripAndCollapseASCIIWhitespace(ComputeNode(_root, {}));
      }

    private:
      KRYS_NODISCARD AXObject *ObjectFor(const Node &node) const noexcept
      {
        return _cache.GetOrCreate(const_cast<Node &>(node), AXObjectCache::IsPartOfRelation::Yes);
      }

      /// @brief Whether @p node is hidden, as accname defines it: not rendered, or `aria-hidden="true"` on it
      /// or an ancestor.
      /// @see https://w3c.github.io/accname/#dfn-hidden
      KRYS_NODISCARD static bool IsHidden(const Node &node) noexcept
      {
        const Element *element = DynamicDowncast<Element>(node);
        if (!element)
        {
          element = node.ParentElementInComposedTree();
        }
        if (!element)
        {
          return false;
        }
        // An area isn't rendered, but is drawn as part of its image.
        if (auto *area = DynamicDowncast<HTMLAreaElement>(*element))
        {
          auto image = area->ImageElement();
          return !image || IsHidden(*image);
        }
        if (!web::IsRendered(node) && !element->HasDisplayContents())
        {
          return !DynamicDowncast<web::Text>(node) || !web::IsRendered(*element);
        }
        if (const auto *style = element->ExistingComputedStyle();
            style && css::used::Visibility(*style) != css::computed::Visibility::Visible)
        {
          return true;
        }
        for (const Element *ancestor = element; ancestor; ancestor = ancestor->ParentElementInComposedTree())
        {
          if (EqualsIgnoringCase(ancestor->GetAttribute(u8"aria-hidden").value_or(DOMString {}), u8"true"))
          {
            return true;
          }
        }
        return false;
      }

      KRYS_NODISCARD static bool IsInline(const Node &node) noexcept
      {
        return !RenderedStyleOf(node) || IsRenderedInline(node);
      }

      KRYS_NODISCARD DOMString ComputeNode(const Node &current, Context context) noexcept
      {
        if (!_visited.insert(&current).second)
        {
          // A node already visited in this computation (a cycle of references) adds nothing more.
          return {};
        }
        auto *element = DynamicDowncast<Element>(current);
        auto *object = element ? ObjectFor(current) : nullptr;
        bool hidden = IsHidden(current);

        // 2A. Hidden Not Referenced: If the current node is hidden and is: not part of an aria-labelledby or
        //     aria-describedby traversal, where the node directly referenced by that relation was hidden; nor
        //     part of a native host language text alternative element (e.g. label in HTML) or attribute
        //     traversal, where the root of that traversal was hidden. Return the empty string.
        if (hidden && !(context.InLabelledByTraversal && context.ReferencedNodeWasHidden)
            && !(context.InNativeTextAlternativeTraversal && context.NativeRootWasHidden))
        {
          return {};
        }

        if (element && object)
        {
          // 2B. LabelledBy: if computing a name, and the current node has an aria-labelledby attribute that
          //     contains at least one valid IDREF, and the current node is not already part of an ongoing
          //     aria-labelledby or aria-describedby traversal, process its IDREFs in order; likewise for a
          //     description and aria-describedby.
          // (Descriptions start at step 2B in Compute; the nodes they refer to are named as for a name.)
          if (!context.InLabelledByTraversal)
          {
            if (auto text = ComputeFromReferences(*element, u8"aria-labelledby"); !text.empty())
            {
              // 2B.iii. Return the accumulated text if it is not the empty string ("").
              return text;
            }
          }

          // 2C. Embedded Control: Otherwise, if the current node is a control embedded within the label (e.g.
          //     any element directly referenced by aria-labelledby) for another widget, where the user can
          //     adjust the embedded control's value, then return the embedded control as part of the text
          //     alternative.
          bool isEmbeddedControl = context.IsRecursion && IsEmbeddedControl(*object);
          if (isEmbeddedControl)
          {
            return EmbeddedControlText(*element, *object);
          }

          // 2D. AriaLabel: Otherwise, if the current node has an aria-label attribute whose value is not
          //     undefined, not the empty string, nor, when trimmed of whitespace, is not the empty string:
          //     ... return the value of aria-label.
          if (auto label = object->GetAttributeTrimmed(u8"aria-label"); !label.empty())
          {
            return label;
          }

          // 2E. Host Language Label: Otherwise, if the current node's native markup provides an attribute
          //     (e.g. alt) or element (e.g. HTML label or SVG title) that defines a text alternative, return
          //     that alternative in the form of a flat string as defined by the host language, unless the
          //     element is marked as presentational (role="presentation" or role="none").
          if (object->AriaRoleAttribute() != AXRole::Presentational)
          {
            if (auto text = HostLanguageLabel(*element, *object, hidden, context); !text.empty())
            {
              return text;
            }
          }
        }

        // 2F. Name From Content: Otherwise, if the current node's role allows name from content, or if the
        //     current node is referenced by aria-labelledby, aria-describedby, or is a native host language
        //     text alternative element (e.g. label in HTML), or is a descendant of a native host language
        //     text alternative element:
        // 2H. Recursive Name From Content: Otherwise, if the current node is a descendant of an element whose
        //     name is being computed, and contains descendants, proceed to 2F.i.
        if (element && object
            && (RoleAllowsNameFromContent(object->Role()) || context.IsReferenced
                || context.InNativeTextAlternative || context.InNameFromContent))
        {
          if (auto text = NameFromContent(*element, context); !text.empty())
          {
            // 2F.v. Return the accumulated text if it is not the empty string ("").
            return text;
          }
        }

        // 2G. Text Node: Otherwise, if the current node is a Text Node, return its textual contents.
        if (auto *text = DynamicDowncast<web::Text>(current))
        {
          return DOMString(text->Data());
        }

        // 2I. Tooltip Attribute: Otherwise, if the current node has a Tooltip attribute, return its value.
        if (object)
        {
          if (auto title = object->GetAttribute(u8"title"); !title.empty())
          {
            return title;
          }
        }
        return {};
      }

      KRYS_NODISCARD DOMString ComputeFromReferences(const Element &element, DOMStringView attribute) noexcept
      {
        // The resolved targets, through shadow hosts' reference targets.
        auto references = element.ResolvedElementsForAttribute(DOMStringAtom(attribute));
        if (references.empty())
        {
          return {};
        }
        // 2B.i. Set the accumulated text to the empty string.
        DOMString accumulated;
        // 2B.ii. For each IDREF:
        for (const auto &reference : references)
        {
          // 2B.ii.a. Set the current node to the node referenced by the IDREF.
          // 2B.ii.b. Compute the text alternative of the current node beginning with step 2. Set the result
          //          to that text alternative.
          Context referenced;
          referenced.InLabelledByTraversal = true;
          referenced.ReferencedNodeWasHidden = IsHidden(*reference);
          referenced.IsRecursion = true;
          referenced.IsReferenced = true;
          _visited.erase(reference.get());
          auto result = ComputeNode(*reference, referenced);
          // 2B.ii.c. Append the result, with a space, to the accumulated text.
          if (!result.empty())
          {
            if (!accumulated.empty())
            {
              accumulated += u8' ';
            }
            accumulated += result;
          }
        }
        return accumulated;
      }

      KRYS_NODISCARD static bool IsEmbeddedControl(const AXObject &object) noexcept
      {
        return object.IsTextControl() || object.IsListBox() || object.IsComboBox()
               || object.Role() == AXRole::PopUpButton || object.IsRangeControl();
      }

      KRYS_NODISCARD static DOMString EmbeddedControlText(const Element &element,
                                                          const AXObject &object) noexcept
      {
        // 2C. ... textbox: return the value of the textbox.
        if (object.IsTextControl() && !object.IsComboBox())
        {
          return object.StringValue();
        }
        // 2C. ... combobox or listbox: return the text alternative of the chosen option.
        if (auto *select = DynamicDowncast<HTMLSelectElement>(element))
        {
          auto index = select->SelectedIndex();
          if (index >= 0 && static_cast<size_t>(index) < select->ListItems().size())
          {
            if (auto *option = DynamicDowncast<HTMLOptionElement>(select->ListItems()[index].get()))
            {
              return option->Label();
            }
          }
          return {};
        }
        if (object.IsComboBox())
        {
          return object.StringValue();
        }
        // (Like Chrome, a list box that has several chosen options gives all their names.)
        if (object.IsListBox())
        {
          DOMString chosen;
          for (const auto &option : const_cast<AXObject &>(object).SelectedChildren())
          {
            auto name = option->AccessibleName();
            if (!name.empty())
            {
              if (!chosen.empty())
              {
                chosen += u8' ';
              }
              chosen += name;
            }
          }
          return chosen;
        }
        // 2C. ... range: if the embedded control has aria-valuetext, return its value; otherwise, if it has
        //     aria-valuenow, return its value; otherwise, use the value as specified by a host language
        //     attribute.
        if (auto valueText = object.GetAttributeTrimmed(u8"aria-valuetext"); !valueText.empty())
        {
          return valueText;
        }
        if (auto valueNow = object.GetAttributeTrimmed(u8"aria-valuenow"); !valueNow.empty())
        {
          return valueNow;
        }
        return object.StringValue();
      }

      /// @brief The text alternative HTML-AAM gives @p element from its markup.
      /// @see https://w3c.github.io/html-aam/#accessible-name-computations-by-html-element
      KRYS_NODISCARD DOMString HostLanguageLabel(const Element &element, const AXObject &object, bool hidden,
                                                 const Context &context) noexcept
      {
        auto tagName = HTMLTagNameOf(&element);
        if (tagName == TagName::Unknown)
        {
          if (Is<SVGElement>(element))
          {
            return AXSVGObject::TextAlternativeOf(element);
          }
          // A math element's text alternative is its alttext.
          if (Is<MathMLElement>(element))
          {
            return element.GetAttribute(u8"alttext").value_or(DOMString {});
          }
          return {};
        }

        auto *input = DynamicDowncast<HTMLInputElement>(element);
        if (input && (input->IsTextButton() || input->IsImageButton()))
        {
          // input type=button, submit and reset: the value attribute, else submit's and reset's default
          // label. input type=image: alt, else value, else "Submit Query".
          if (input->IsImageButton())
          {
            if (auto alt = element.GetAttribute(u8"alt"); alt && !alt->empty())
            {
              return *alt;
            }
          }
          if (auto value = element.GetAttribute(u8"value"); value && !value->empty())
          {
            return *value;
          }
          auto type = element.GetAttribute(u8"type").value_or(DOMString {});
          if (input->IsImageButton())
          {
            return element.HasAttribute(u8"title") ? DOMString {} : DOMString(u8"Submit Query");
          }
          if (EqualsIgnoringCase(type, u8"submit"))
          {
            return DOMString(u8"Submit");
          }
          if (EqualsIgnoringCase(type, u8"reset"))
          {
            return DOMString(u8"Reset");
          }
          return {};
        }

        // Labelable elements: their label elements' text alternatives, in tree order.
        if (auto *htmlElement = DynamicDowncast<HTMLElement>(element);
            htmlElement && htmlElement->IsLabelable() && !context.InNativeTextAlternative)
        {
          if (auto labels = const_cast<HTMLElement *>(htmlElement)->Labels())
          {
            DOMString accumulated;
            for (size_t index = 0; index < labels->Length(); ++index)
            {
              auto label = labels->Item(index);
              if (!label)
              {
                continue;
              }
              Context labelContext;
              labelContext.InNativeTextAlternativeTraversal = true;
              labelContext.NativeRootWasHidden = hidden || IsHidden(*label);
              labelContext.IsRecursion = true;
              labelContext.InNativeTextAlternative = true;
              _visited.erase(label.get());
              auto result = ComputeNode(*label, labelContext);
              if (!result.empty())
              {
                if (!accumulated.empty())
                {
                  accumulated += u8' ';
                }
                accumulated += result;
              }
            }
            if (!accumulated.empty())
            {
              return accumulated;
            }
          }
        }

        switch (tagName)
        {
          case TagName::img:
          case TagName::area:
            if (auto alt = element.GetAttribute(u8"alt"))
            {
              return *alt;
            }
            return {};
          case TagName::input:
          case TagName::textarea:
            // The title, then the placeholder (title is step 2I's, but comes first here).
            if (auto title = element.GetAttribute(u8"title"); title && !title->empty())
            {
              return *title;
            }
            if (auto placeholder = element.GetAttribute(u8"placeholder"))
            {
              return *placeholder;
            }
            return object.GetAttribute(u8"aria-placeholder");
          case TagName::fieldset: return ChildElementText(element, TagName::legend, context);
          case TagName::figure:   return ChildElementText(element, TagName::figcaption, context);
          case TagName::table:    return ChildElementText(element, TagName::caption, context);
          default:                return {};
        }
      }

      /// @brief The text alternative of @p element's first child with @p childTagName.
      KRYS_NODISCARD DOMString ChildElementText(const Element &element, TagName childTagName,
                                                const Context &context) noexcept
      {
        for (auto *child = element.FirstChild(); child; child = child->NextSibling())
        {
          if (HTMLTagNameOf(child) == childTagName)
          {
            Context childContext = context;
            childContext.IsRecursion = true;
            childContext.InNameFromContent = true;
            return NameFromContent(*DynamicDowncast<Element>(child), childContext);
          }
        }
        return {};
      }

      KRYS_NODISCARD DOMString NameFromContent(const Element &element, const Context &context) noexcept
      {
        // 2F.i. Set the accumulated text to the empty string.
        DOMString accumulated;
        // 2F.ii. Name From Generated Content: Set the result to the empty string. For each of the current
        //        node's ::before and ::after pseudo elements: ... If the pseudo element has an alternative
        //        text, use it; otherwise, its textual content. Prepend ::before's result and append
        //        ::after's to the accumulated text (block-level ones separated by a space).
        auto [before, after] = GeneratedContentText(element);

        // 2F.iii. Determine Child Nodes: Set the set of child nodes to contain the children of the current
        //         node and append the nodes specified by aria-owns on the current node.
        List<Ref<Node>> childNodes;
        for (auto &child : dom::ComposedTreeChildren(const_cast<Element &>(element)))
        {
          childNodes.push_back(ShareRef(child));
        }
        {
          for (auto &ownedElement : element.ResolvedElementsForAttribute(u8"aria-owns"))
          {
            // (A child it also owns isn't counted twice.)
            if (std::ranges::none_of(childNodes,
                                     [&](const auto &node) { return node.get() == ownedElement.get(); }))
            {
              childNodes.emplace_back(ownedElement);
            }
          }
        }
        // 2F.iv. Name From Each Child: For each child node of the current node:
        for (auto &childNode : childNodes)
        {
          auto &child = *childNode;
          // 2F.iv.a. Set the current node to the child node.
          // 2F.iv.b. Compute the text alternative of the current node beginning with step 2. Set the result
          //          to that text alternative.
          Context childContext = context;
          childContext.IsRecursion = true;
          childContext.IsReferenced = false;
          childContext.InNameFromContent = true;
          auto result = ComputeNode(child, childContext);
          // 2F.iv.c. Append the result to the accumulated text.
          // (Block-level children are separated by a space, as their text would be if laid out.)
          if (!IsInline(child))
          {
            accumulated += u8' ';
          }
          accumulated += result;
          if (!IsInline(child))
          {
            accumulated += u8' ';
          }
        }
        return before + accumulated + after;
      }

      /// @brief The text of @p element's `::before` and `::after` content (their CSS alt text where given),
      /// with a space around a block-level one.
      KRYS_NODISCARD static Pair<DOMString, DOMString> GeneratedContentText(const Element &element) noexcept
      {
        auto textOf = [](const PseudoElement *pseudo) -> DOMString
        {
          auto text = pseudo ? GeneratedTextOf(*pseudo) : DOMString {};
          if (!text.empty() && !IsRenderedInline(*pseudo))
          {
            text = u8' ' + text + u8' ';
          }
          return text;
        };
        return {textOf(element.BeforePseudoElement()), textOf(element.AfterPseudoElement())};
      }
    };
  }

  Ref<AXNodeObject> AXNodeObject::Create(AXId id, Node &node, AXObjectCache &cache) noexcept
  {
    return AdoptRef(*new AXNodeObject(id, &node, cache));
  }

  AXNodeObject::AXNodeObject(AXId id, Node *node, AXObjectCache &cache) noexcept
      : AXObject(id, cache), _node(CreateWeakPtr(node))
  {
  }

  AXNodeObject::~AXNodeObject() noexcept
  {
    krys_debug_assert(IsDetached());
  }

  void AXNodeObject::Init() noexcept
  {
    _ariaRole = DetermineAriaRoleAttribute();
    // The ARIA role must be known for IsTable().
    if (IsTable())
    {
      EnsureRareData().SetIsExposableTable(ComputeIsTableExposableThroughAccessibility());
    }
    AXObject::Init();
  }

  void AXNodeObject::DetachRemoteParts(AXDetachmentType detachmentType) noexcept
  {
    // An SVG image's root stops being this image's child.
    if (auto *root = RemoteSVGRoot(false); root && root->RemoteParent() == this)
    {
      root->SetRemoteParent(nullptr);
    }
    // AXObject clears the children.
    AXObject::DetachRemoteParts(detachmentType);
    _node = nullptr;
  }

  AXObject *AXNodeObject::ParentObject() const noexcept
  {
    auto *node = GetNode();
    auto *cache = AxObjectCache();
    if (!node || !cache)
    {
      return nullptr;
    }

    if (auto *select = SelectOfOption())
    {
      return ParentOfOption(*select);
    }

    // The web area's parent is the view it's in.
    if (Is<Document>(*node))
    {
      auto *view = IsRendered() ? DocumentFrameView() : nullptr;
      return view ? cache->GetOrCreate(*view) : nullptr;
    }
    // ::before and ::after are the first and last children of the element that generates them (see
    // AddChildren).
    if (auto *pseudoElement = DynamicDowncast<PseudoElement>(*node))
    {
      return cache->GetOrCreate(pseudoElement->HostElement());
    }

    // The composed tree's parent, skipping document fragments (shadow roots).
    Node *parent = node->ParentInComposedTree();
    if (parent && !Is<Element>(*parent) && !Is<Document>(*parent))
    {
      parent = parent->ParentInComposedTree();
    }
    if (!parent)
    {
      return nullptr;
    }

    // An area's parent is its image map's image, not the map.
    if (auto *area = DynamicDowncast<HTMLAreaElement>(*node))
    {
      auto image = area->ImageElement();
      return image ? cache->GetOrCreate(*image) : nullptr;
    }

    if (auto *owner = OwnerParentObject()) KRYS_UNLIKELY
    {
      return owner;
    }
    return cache->GetOrCreate(*parent);
  }

  AXObject *AXNodeObject::OwnerParentObject() const noexcept
  {
    auto owners = Owners();
    krys_debug_assert(owners.size() <= 1);
    return owners.empty() ? nullptr : owners[0].get();
  }

  void AXNodeObject::UpdateOwnedChildrenIfNecessary() noexcept
  {
    auto ownedObjects = OwnedObjects();
    if (ownedObjects.empty())
    {
      return;
    }
    bool didRemoveChild = false;
    for (const auto &child : ownedObjects)
    {
      // A DOM child it also owns moves to its place in aria-owns order.
      if (auto found = std::ranges::find(_children, child); found != _children.end())
      {
        _children.erase(found);
        didRemoveChild = true;
      }
      AddChild(child.get());
    }
    if (didRemoveChild)
    {
      ResetChildrenIndexInParent();
    }
  }

  AXRole AXNodeObject::DetermineAccessibilityRoleFromNode(
    TreatStyleFormatGroupAsInline treatStyleFormatGroupAsInline) const noexcept
  {
    auto *node = GetNode();
    if (!node)
    {
      return AXRole::Unknown;
    }
    if (Is<web::Text>(*node))
    {
      return AXRole::StaticText;
    }

    auto *element = DynamicDowncast<HTMLElement>(*node);
    if (!element)
    {
      return AXRole::Unknown;
    }

    if (css::IsLink(*element))
    {
      return AXRole::Link;
    }
    if (auto *select = DynamicDowncast<HTMLSelectElement>(*element))
    {
      return select->Multiple() ? AXRole::ListBox : AXRole::PopUpButton;
    }

    auto tagName = element->TagQualifiedName().TagName();
    if (tagName == TagName::img && element->HasAttribute(u8"usemap"))
    {
      return AXRole::ImageMap;
    }
    switch (tagName)
    {
      case TagName::li:     return AXRole::ListItem;
      case TagName::button: return ButtonRoleType();
      case TagName::legend: return AXRole::Legend;
      case TagName::canvas: return AXRole::Canvas;
      case TagName::td:
      case TagName::th:
        // A layout table's cells; an exposed table's take their role from it.
        return ax::LayoutTableCellRole;
      default: break;
    }

    if (auto *input = DynamicDowncast<HTMLInputElement>(*element))
    {
      return RoleFromInputElement(*input);
    }
    if (tagName == TagName::textarea || HasContentEditableAttributeSet())
    {
      return AXRole::TextArea;
    }
    if (HeadingLevel())
    {
      return AXRole::Heading;
    }

    switch (tagName)
    {
      case TagName::code:   return AXRole::Code;
      case TagName::del:
      case TagName::s:      return AXRole::Deletion;
      case TagName::ins:    return AXRole::Insertion;
      case TagName::sub:    return AXRole::Subscript;
      case TagName::sup:    return AXRole::Superscript;
      case TagName::strong: return AXRole::Strong;
      case TagName::kbd:
      case TagName::pre:
      case TagName::samp:
      case TagName::var:
      case TagName::cite:
        return treatStyleFormatGroupAsInline == TreatStyleFormatGroupAsInline::Yes ? AXRole::Inline
                                                                                   : AXRole::TextGroup;
      case TagName::dd:       return AXRole::DescriptionListDetail;
      case TagName::dt:       return AXRole::DescriptionListTerm;
      case TagName::dl:       return AXRole::DescriptionList;
      case TagName::menu:
      case TagName::ol:
      case TagName::ul:       return AXRole::List;
      case TagName::fieldset: return AXRole::Group;
      case TagName::figure:   return AXRole::Figure;
      case TagName::p:        return AXRole::Paragraph;
      case TagName::label:    return AXRole::Label;
      case TagName::dfn:
        // The dfn element represents a term being defined, the "term" role rather than "definition".
        // https://html.spec.whatwg.org/multipage/text-level-semantics.html#the-dfn-element
        return AXRole::Term;
      case TagName::div:     return AXRole::Generic;
      case TagName::form:    return AXRole::Form;
      case TagName::article: return AXRole::DocumentArticle;
      case TagName::main:    return AXRole::LandmarkMain;
      case TagName::nav:     return AXRole::LandmarkNavigation;
      case TagName::aside:
      {
        constexpr static TagName sectioningElements[] = {TagName::aside, TagName::article, TagName::section,
                                                         TagName::nav};
        if (_ariaRole == AXRole::LandmarkComplementary || !IsDescendantOfElementType(sectioningElements))
        {
          return AXRole::LandmarkComplementary;
        }
        // Complementary landmarks within sectioning content need names to be landmarks.
        // https://w3c.github.io/html-aam/#el-aside
        return HasAccNameAttribute() ? AXRole::LandmarkComplementary : AXRole::Generic;
      }
      case TagName::search: return AXRole::LandmarkSearch;
      case TagName::section:
        // A section is a region landmark only when it has a name. https://w3c.github.io/html-aam/#el-section
        return HasAccNameAttribute() ? AXRole::LandmarkRegion : AXRole::TextGroup;
      case TagName::address:    return AXRole::Group;
      case TagName::blockquote: return AXRole::Blockquote;
      case TagName::caption:
      case TagName::figcaption: return AXRole::Caption;
      case TagName::dialog:     return AXRole::ApplicationDialog;
      case TagName::mark:       return AXRole::Mark;
      case TagName::details:    return AXRole::Details;
      case TagName::summary:
        if (DynamicDowncast<HTMLSummaryElement>(*element)->IsActiveSummary())
        {
          return AXRole::Summary;
        }
        break;
      case TagName::output:
        // https://w3c.github.io/html-aam/#el-output
        return AXRole::ApplicationStatus;
      case TagName::video: return AXRole::Video;
      case TagName::audio: return AXRole::Audio;
      case TagName::html:
        // The document's web area stands for the html element.
        return AXRole::Ignored;
      case TagName::header:
      case TagName::footer:
      {
        // A header or footer is the page's banner or content info landmark when scoped to the body, and a
        // section header or footer within sectioning content.
        // https://w3c.github.io/html-aam/#el-header-ancestorbody
        constexpr static TagName sectioningElements[] = {TagName::article, TagName::aside, TagName::main,
                                                         TagName::nav, TagName::section};
        bool scopedToBody = !IsDescendantOfElementType(sectioningElements);
        if (tagName == TagName::header)
        {
          return scopedToBody ? AXRole::LandmarkBanner : AXRole::SectionHeader;
        }
        return scopedToBody ? AXRole::LandmarkContentInfo : AXRole::SectionFooter;
      }
      case TagName::time:   return AXRole::Time;
      case TagName::hr:     return AXRole::HorizontalRule;
      case TagName::em:     return AXRole::Emphasis;
      case TagName::hgroup: return AXRole::Group;
      default:              break;
    }

    // An element with no role but with ARIA attributes, or that can be focused, is exposed as a group.
    if (SupportsARIAAttributes() || CanSetFocusAttribute())
    {
      return AXRole::Group;
    }
    return AXRole::Unknown;
  }

  AXRole AXNodeObject::RoleFromInputElement(const HTMLInputElement &input) const noexcept
  {
    if (input.IsTextButton())
    {
      return ButtonRoleType();
    }
    if (input.HasAttribute(u8"switch") && input.IsCheckbox())
    {
      return AXRole::Switch;
    }
    if (input.IsCheckbox())
    {
      return AXRole::Checkbox;
    }
    if (input.IsRadioButton())
    {
      return AXRole::RadioButton;
    }
    if (input.IsTextField())
    {
      // A text field with a combobox ancestor (ARIA 1.1's pattern, since recommended against) is the
      // combobox.
      for (auto *ancestor = ParentObject(); ancestor; ancestor = ancestor->ParentObject())
      {
        if (ancestor->IsComboBox())
        {
          return AXRole::ComboBox;
        }
        if (!ancestor->IsGroup() && ancestor->Role() != AXRole::Generic)
        {
          break;
        }
      }
      return input.IsSearchField() ? AXRole::SearchField : AXRole::TextField;
    }
    if (input.IsDateField() || input.IsDateTimeLocalField() || input.IsMonthField() || input.IsTimeField()
        || input.IsWeekField())
    {
      return AXRole::DateTime;
    }
    if (input.IsFileUpload())
    {
      return AXRole::Button;
    }
    if (input.IsColorControl())
    {
      return AXRole::ColorWell;
    }
    if (input.IsInputTypeHidden())
    {
      return AXRole::Ignored;
    }
    if (input.IsRangeControl())
    {
      return AXRole::Slider;
    }
    if (input.IsImageButton())
    {
      return ButtonRoleType();
    }
    // Any other input type is a text field.
    return AXRole::TextField;
  }

  AXRole AXNodeObject::DetermineAriaRoleAttribute() const noexcept
  {
    auto ariaRole = GetAttribute(u8"role");
    if (ariaRole.empty())
    {
      return AXRole::Unknown;
    }

    auto role = AriaRoleToRole(ariaRole);

    // ARIA states if an item can get focus, it should not be presentational.
    if (role == AXRole::Presentational && CanSetFocusAttribute())
    {
      return AXRole::Unknown;
    }
    if (role == AXRole::Button)
    {
      role = ButtonRoleType();
    }

    // The textbox role is single- or multi-line, by aria-multiline or the element.
    if (role == AXRole::TextField)
    {
      auto multiline = GetAttribute(u8"aria-multiline");
      if (EqualsIgnoringCase(multiline, u8"true")
          || (!EqualsIgnoringCase(multiline, u8"false")
              && (HTMLTagNameOf(GetNode()) == TagName::textarea || HasContentEditableAttributeSet())))
      {
        role = AXRole::TextArea;
      }
    }

    role = RemapAriaRoleDueToParent(role);

    // Presentational roles are invalidated by the presence of ARIA attributes.
    if (role == AXRole::Presentational && SupportsARIAAttributes())
    {
      role = AXRole::Unknown;
    }

    // A form or region landmark with no name is an authoring error, treated as if no role had been given,
    // or as the next role listed. https://w3c.github.io/aria/#document-handling_author-errors_roles
    if ((role == AXRole::LandmarkRegion || role == AXRole::Form) && !HasAccNameAttribute())
    {
      auto skipped = role;
      auto nextRole = AriaRoleToRole(ariaRole, [skipped](AXRole candidate) { return candidate == skipped; });
      role = nextRole != role ? nextRole : AXRole::Unknown;
    }
    return role;
  }

  AXRole AXNodeObject::RemapAriaRoleDueToParent(AXRole role) const noexcept
  {
    // Some objects change their role based on their parent. Asking for the unignored parent calls
    // IsIgnored(), which can loop while the object is being created.
    if (role != AXRole::ListBoxOption && role != AXRole::MenuItem)
    {
      return role;
    }
    for (auto *parent = ParentObject(); parent && !parent->IsIgnored(); parent = parent->ParentObject())
    {
      auto parentAriaRole = parent->AriaRoleAttribute();
      // Selects and listboxes both have options as child roles, but options in a menu are menu items.
      if (role == AXRole::ListBoxOption && parentAriaRole == AXRole::Menu)
      {
        return AXRole::MenuItem;
      }
      // If the parent had a different role, then we don't need to continue searching up the chain.
      if (parentAriaRole != AXRole::Unknown)
      {
        break;
      }
    }
    return role;
  }

  bool AXNodeObject::IsDescendantOfElementType(Span<const TagName> tagNames) const noexcept
  {
    auto *node = GetNode();
    for (auto *ancestor = node ? node->ParentElement() : nullptr; ancestor;
         ancestor = ancestor->ParentElement())
    {
      auto tagName = HTMLTagNameOf(ancestor);
      for (auto candidate : tagNames)
      {
        if (tagName == candidate)
        {
          return true;
        }
      }
    }
    return false;
  }

  void AXNodeObject::UpdateChildrenIfNecessary() noexcept
  {
    if (auto *popup = ExistingMenuListPopup())
    {
      // It stays the menu list's only child: what changes is what's in it.
      if (_childrenDirty || _subtreeDirty)
      {
        popup->SetNeedsToUpdateSubtree();
      }
      _childrenDirty = false;
      _subtreeDirty = false;
      return;
    }
    if (NeedsToUpdateChildren())
    {
      ClearChildren();
    }
    AXObject::UpdateChildrenIfNecessary();
  }

  void AXNodeObject::ClearChildren() noexcept
  {
    // The objects with no node this object made for its children, such as a slider's thumb, are made again
    // with them.
    List<AXId> mockObjects;
    for (const auto &child : _children)
    {
      if (child->IsPart() && child->ParentObject() == this)
      {
        mockObjects.push_back(child->ObjectID());
      }
    }

    AXObject::ClearChildren();
    _childrenDirty = false;
    if (_rareData)
    {
      _rareData->ResetChildrenDependentTableFields();
    }
    if (auto *cache = AxObjectCache())
    {
      for (auto id : mockObjects)
      {
        cache->Remove(id);
      }
    }
  }

  bool AXNodeObject::CanHaveChildren() const noexcept
  {
    if (IsMenuList())
    {
      return true;
    }
    // When <noscript> is not being used (it isn't rendered), ignore its children.
    auto *node = GetNode();
    if (node && !IsRendered() && HTMLTagNameOf(node) == TagName::noscript)
    {
      return false;
    }

    // A native text control's text is its value: what's in its user agent shadow tree isn't in the tree,
    // except a spin button (which a part stands for).
    if (IsNativeTextControl())
    {
      auto *input = DynamicDowncast<HTMLInputElement>(node);
      return input && input->InnerSpinButtonElement();
    }

    // Elements that should not have children.
    switch (Role())
    {
      case AXRole::Button:
      case AXRole::PopUpButton:
      case AXRole::Checkbox:
      case AXRole::RadioButton:
      case AXRole::Tab:
      case AXRole::ToggleButton:
      case AXRole::StaticText:
      case AXRole::ListBoxOption:
      case AXRole::MenuListOption:
      case AXRole::ScrollBar:
      case AXRole::ProgressIndicator:
      case AXRole::Switch:
      case AXRole::MenuItemCheckbox:
      case AXRole::MenuItemRadio:
      case AXRole::Splitter:
      case AXRole::Meter:             return false;
      default:                        return true;
    }
  }

  bool AXNodeObject::IsRenderHidden() const noexcept
  {
    const auto *style = Style();
    return style
           && (style->EffectiveDisplay() == css::computed::Display::None
               || css::used::Visibility(*style) != css::computed::Visibility::Visible);
  }

  bool AXNodeObject::IsValidTree() const noexcept
  {
    // https://w3c.github.io/aria/#tree: a tree's children are tree items, or groups of them.
    auto *node = GetNode();
    if (!node)
    {
      return false;
    }
    List<Node *> queue;
    for (auto *child = node->FirstChild(); child; child = child->NextSibling())
    {
      queue.push_back(child);
    }
    for (size_t index = 0; index < queue.size(); ++index)
    {
      auto *element = DynamicDowncast<Element>(queue[index]);
      if (!element || ax::HasRole(*element, u8"treeitem"))
      {
        continue;
      }
      if (!ax::HasRole(*element, u8"group") && !ax::HasRole(*element, u8"presentation"))
      {
        return false;
      }
      for (auto *child = element->FirstChild(); child; child = child->NextSibling())
      {
        queue.push_back(child);
      }
    }
    return true;
  }

  float AXNodeObject::ValueForRange() const noexcept
  {
    if (const auto range = RangeOfNativeControl())
    {
      return range->Value;
    }
    if (!IsRangeControl())
    {
      return 0;
    }
    // In ARIA 1.1, the implicit value for aria-valuenow on a spin button is 0. For other roles, it is half
    // way between aria-valuemin and aria-valuemax.
    if (auto value = ParseFloatAttribute(GetAttributeTrimmed(u8"aria-valuenow")))
    {
      return *value;
    }
    return IsSpinButton() ? 0 : std::midpoint(MinValueForRange(), MaxValueForRange());
  }

  float AXNodeObject::MaxValueForRange() const noexcept
  {
    if (const auto range = RangeOfNativeControl())
    {
      return range->Maximum;
    }
    if (!IsRangeControl())
    {
      return 0;
    }
    if (auto value = ParseFloatAttribute(GetAttributeTrimmed(u8"aria-valuemax")))
    {
      return *value;
    }
    // A spin button has no maximum by default; the other roles' is 100.
    return IsSpinButton() ? std::numeric_limits<float>::max() : 100.0f;
  }

  float AXNodeObject::MinValueForRange() const noexcept
  {
    if (const auto range = RangeOfNativeControl())
    {
      return range->Minimum;
    }
    if (!IsRangeControl())
    {
      return 0;
    }
    if (auto value = ParseFloatAttribute(GetAttributeTrimmed(u8"aria-valuemin")))
    {
      return *value;
    }
    // A spin button has no minimum by default; the other roles' is 0.
    return IsSpinButton() ? -std::numeric_limits<float>::max() : 0.0f;
  }

  DOMString AXNodeObject::ValueDescription() const noexcept
  {
    auto description = IsRangeControl() ? GetAttribute(u8"aria-valuetext") : DOMString {};
    auto *meter = description.empty() ? DynamicDowncast<HTMLMeterElement>(GetNode()) : nullptr;
    return meter ? meter->TextContent().value_or(DOMString {}) : description;
  }

  Maybe<AXOrientation> AXNodeObject::OrientationFromARIA() const noexcept
  {
    auto orientation = GetAttribute(u8"aria-orientation");
    if (EqualsIgnoringCase(orientation, u8"horizontal"))
    {
      return AXOrientation::Horizontal;
    }
    if (EqualsIgnoringCase(orientation, u8"vertical"))
    {
      return AXOrientation::Vertical;
    }
    if (EqualsIgnoringCase(orientation, u8"undefined"))
    {
      return AXOrientation::Undefined;
    }
    return null;
  }

  bool AXNodeObject::IsAccessibilityList() const noexcept
  {
    if (!GetElement())
    {
      return false;
    }
    auto role = GetAttribute(u8"role");
    for (const auto &name : StringAlgorithms::SplitOnWhitespace(role))
    {
      if (EqualsIgnoringCase(name, u8"list") || EqualsIgnoringCase(name, u8"directory"))
      {
        return true;
      }
    }
    if (!role.empty())
    {
      return false;
    }
    auto tagName = HTMLTagNameOf(GetNode());
    return tagName == TagName::ul || tagName == TagName::ol || tagName == TagName::dl
           || tagName == TagName::menu;
  }

  bool AXNodeObject::IsDescriptionList() const noexcept
  {
    return HTMLTagNameOf(GetNode()) == TagName::dl;
  }

  bool AXNodeObject::IsUnorderedList() const noexcept
  {
    if (_ariaRole == AXRole::List)
    {
      return true;
    }
    auto tagName = HTMLTagNameOf(GetNode());
    return tagName == TagName::menu || tagName == TagName::ul;
  }

  bool AXNodeObject::IsOrderedList() const noexcept
  {
    return _ariaRole == AXRole::Directory || HTMLTagNameOf(GetNode()) == TagName::ol;
  }

  AXRole AXNodeObject::DetermineListRoleWithCleanChildren() noexcept
  {
    if (!IsAccessibilityList())
    {
      return AXRole::Unknown;
    }
    // Directory is mapped to list for now, but does not adhere to the same heuristics.
    if (_ariaRole == AXRole::Directory)
    {
      return AXRole::List;
    }

    // Heuristic to determine if an ambiguous list is relevant to convey to the accessibility tree:
    //   1. If it's an ordered list or has role="list" defined, then it's a list.
    //      1a. Unless the list has no children, then it's not a list.
    //   2. If it is contained in <nav> or <el role="navigation">, it's a list.
    //   3. If it displays visible list markers, it's a list.
    //   4. If it does not display list markers, it's not a list.
    //   5. If it has one or zero listitem children, it's not a list.
    //   6. Otherwise it's a list.
    auto role = AXRole::List;
    // The role is a list while the children are asked for (CanHaveChildren depends on it).
    SetForScope temporaryRole(_role, role);
    uint32 listItemCount = 0;
    bool hasVisibleMarkers = false;
    const auto &children = Children();

    // Description lists are always semantically description lists.
    if (IsDescriptionList() && !children.empty())
    {
      return AXRole::DescriptionList;
    }

    for (const auto &child : children)
    {
      if (child->AriaRoleAttribute() == AXRole::ListItem)
      {
        ++listItemCount;
      }
      else if (child->Role() == AXRole::ListItem)
      {
        // Rendered list items always count.
        auto *item = child->GetElement();
        if (item && IsRenderedAsListItem(*item))
        {
          if (!hasVisibleMarkers && (HasListMarker(*item) || ChildHasPseudoVisibleListItemMarkers(*item)))
          {
            hasVisibleMarkers = true;
          }
          ++listItemCount;
        }
        else if (HTMLTagNameOf(child->GetNode()) == TagName::li)
        {
          // Inline list items in a list with an explicit role count too.
          if (_ariaRole == AXRole::List)
          {
            ++listItemCount;
          }
          if (ChildHasPseudoVisibleListItemMarkers(*child->GetNode()))
          {
            hasVisibleMarkers = true;
            ++listItemCount;
          }
        }
      }
    }

    // Lists with an ARIA role only need one item; <ul> and <ol> lists need visible markers.
    if (_ariaRole != AXRole::Unknown)
    {
      if (!listItemCount)
      {
        role = AXRole::Group;
      }
    }
    else if (!hasVisibleMarkers)
    {
      // Lists inside navigation are still lists (webkit.org/b/193382).
      role = IsDescendantOfRole(AXRole::LandmarkNavigation) ? AXRole::List : AXRole::Group;
    }
    return role;
  }

  bool AXNodeObject::IsNativeTextControl() const noexcept
  {
    auto *node = GetNode();
    if (HTMLTagNameOf(node) == TagName::textarea)
    {
      return true;
    }
    auto *input = DynamicDowncast<HTMLInputElement>(node);
    return input && (input->IsTextField() || input->IsNumberField());
  }

  bool AXNodeObject::IsNonNativeTextControl() const noexcept
  {
    auto role = AriaRoleAttribute();
    bool isARIATextControl =
      role == AXRole::TextArea || role == AXRole::TextField || role == AXRole::SearchField;
    return (isARIATextControl || HasContentEditableAttributeSet()) && !IsNativeTextControl();
  }

  bool AXNodeObject::HasContentEditableAttributeSet() const noexcept
  {
    auto *element = GetElement();
    return element && ContentEditableAttributeIsEnabled(*element);
  }

  bool AXNodeObject::HasAccNameAttribute() const noexcept
  {
    return web::HasAccNameAttribute(*this);
  }

  bool AXNodeObject::HasAttributesRequiredForInclusion() const noexcept
  {
    auto *element = GetElement();
    if (!element)
    {
      return false;
    }
    if (HasAccNameAttribute())
    {
      return true;
    }
    if (Is<MathMLElement>(*element) && !GetAttribute(u8"alttext").empty())
    {
      return true;
    }
    return !GetAttribute(u8"alt").empty();
  }

  bool AXNodeObject::IsGenericFocusableElement() const noexcept
  {
    if (!CanSetFocusAttribute())
    {
      return false;
    }
    // If it's a control, it's not generic.
    if (IsControl())
    {
      return false;
    }
    auto role = Role();
    if (role == AXRole::Video || role == AXRole::Audio)
    {
      return false;
    }
    // If it has an aria role, it's not generic.
    if (_ariaRole != AXRole::Unknown)
    {
      return false;
    }
    // A contenteditable element is focusable for that, which is handled elsewhere.
    if (HasContentEditableAttributeSet())
    {
      return false;
    }
    // The web area and body element are both focusable, but handled elsewhere. An SVG root is focusable by
    // default, but probably not interactive (it can still be given an ARIA role).
    return role != AXRole::WebArea && HTMLTagNameOf(GetNode()) != TagName::body && role != AXRole::SVGRoot;
  }

  bool AXNodeObject::IsStyleFormatGroup() const noexcept
  {
    switch (HTMLTagNameOf(GetNode()))
    {
      case TagName::kbd:
      case TagName::code:
      case TagName::pre:
      case TagName::samp:
      case TagName::var:
      case TagName::cite:
      case TagName::ins:
      case TagName::del:
      case TagName::sup:
      case TagName::sub:  return true;
      default:            return false;
    }
  }

  bool AXNodeObject::IsFocused() const noexcept
  {
    auto *node = GetNode();
    if (!node)
    {
      return false;
    }
    auto *focusedElement = node->NodeDocument().FocusedElement();
    if (!focusedElement)
    {
      return false;
    }
    if (focusedElement == node)
    {
      return true;
    }
    // A web area is the document, which isn't focusable: it's focused when its selection is focused and
    // active.
    return Role() == AXRole::WebArea && node->NodeDocument().Selection().IsFocusedAndActive();
  }

  bool AXNodeObject::IsEnabled() const noexcept
  {
    if (const auto *select = SelectOfOption())
    {
      return IsOptionEnabled(*select);
    }
    if (IsImageMapLink())
    {
      return true;
    }
    // ARIA says that the disabled status applies to the current element and all descendant elements.
    for (const AXObject *object = this; object; object = object->ParentObject())
    {
      auto disabled = object->GetAttribute(u8"aria-disabled");
      if (EqualsIgnoringCase(disabled, u8"true"))
      {
        return false;
      }
      if (EqualsIgnoringCase(disabled, u8"false"))
      {
        break;
      }
    }
    if (Role() == AXRole::HorizontalRule)
    {
      return false;
    }
    auto *element = GetElement();
    return !element || !element->IsDisabledFormControl();
  }

  bool AXNodeObject::IsIndeterminate() const noexcept
  {
    // A progress bar with no value is.
    // @see https://html.spec.whatwg.org/multipage/form-elements.html#the-progress-element
    if (auto *progress = DynamicDowncast<HTMLProgressElement>(GetNode()))
    {
      return !progress->HasAttribute(u8"value");
    }
    if (auto *input = DynamicDowncast<HTMLInputElement>(GetNode()))
    {
      return (input->IsCheckbox() && input->Indeterminate()) || false;
    }
    if (IsCheckboxOrRadio() || IsSwitch() || IsToggleButton() || Role() == AXRole::MenuItemCheckbox
        || Role() == AXRole::MenuItemRadio)
    {
      return CheckboxOrRadioValue() == AXButtonState::Mixed;
    }
    // A progressbar with no aria-valuenow is indeterminate.
    if (_ariaRole == AXRole::ProgressIndicator)
    {
      return !HasAttribute(u8"aria-valuenow");
    }
    return false;
  }

  bool AXNodeObject::IsPressed() const noexcept
  {
    if (!IsButton())
    {
      return false;
    }
    // A toggle button's state is aria-pressed, rather than whether it's active.
    if (IsToggleButton())
    {
      return EqualsIgnoringCase(GetAttribute(u8"aria-pressed"), u8"true");
    }
    auto *element = GetElement();
    return element && element->Active();
  }

  bool AXNodeObject::IsChecked() const noexcept
  {
    auto *node = GetNode();
    if (!node)
    {
      return false;
    }
    // Native checkedness first.
    if (auto *input = DynamicDowncast<HTMLInputElement>(*node))
    {
      return input->MatchesCheckedPseudoClass();
    }
    // Else, if this is an ARIA checkbox or radio, respect the aria-checked attribute.
    switch (_ariaRole)
    {
      case AXRole::RadioButton:
      case AXRole::Checkbox:
      case AXRole::MenuItem:
      case AXRole::MenuItemCheckbox:
      case AXRole::MenuItemRadio:
      case AXRole::Switch:
      case AXRole::TreeItem:         return EqualsIgnoringCase(GetAttribute(u8"aria-checked"), u8"true");
      default:                       return false;
    }
  }

  bool AXNodeObject::IsSelected() const noexcept
  {
    if (auto *option = DynamicDowncast<HTMLOptionElement>(GetNode()))
    {
      return option->Selected();
    }
    if (EqualsIgnoringCase(GetAttribute(u8"aria-selected"), u8"true"))
    {
      return true;
    }
    if (IsTabItem() && IsTabItemSelected())
    {
      return true;
    }
    // Assistive technologies treat the focused or active menu item as the selected one.
    if (IsMenuItem())
    {
      if (IsFocused())
      {
        return true;
      }
      auto *parent = ParentObjectUnignored();
      return parent && parent->ActiveDescendant() == this;
    }
    return false;
  }

  bool AXNodeObject::IsRequired() const noexcept
  {
    if (auto *element = GetElement(); element && element->IsRequiredFormControl())
    {
      return true;
    }
    return EqualsIgnoringCase(GetAttribute(u8"aria-required"), u8"true");
  }

  bool AXNodeObject::IsMultiSelectable() const noexcept
  {
    // ARIA: tables don't support selection; grids and tree grids are multi-selectable unless
    // aria-multiselectable says otherwise.
    if (HasGridRole())
    {
      return !EqualsIgnoringCase(GetAttribute(u8"aria-multiselectable"), u8"false");
    }
    if (IsTable())
    {
      return false;
    }
    auto multiSelectable = GetAttribute(u8"aria-multiselectable");
    if (EqualsIgnoringCase(multiSelectable, u8"true"))
    {
      return true;
    }
    if (EqualsIgnoringCase(multiSelectable, u8"false"))
    {
      return false;
    }
    auto *select = DynamicDowncast<HTMLSelectElement>(GetNode());
    return select && select->Multiple();
  }

  namespace
  {
    /// @brief The popover @p node (a button) shows and hides, if it's one whose expanded state is the
    /// popover's: a `commandfor` popover it sends a popover command, or (without `commandfor`) its
    /// `popovertarget`. HTML-AAM maps both to `aria-expanded`.
    KRYS_NODISCARD RefPtr<Element> ExpandedStatePopover(const Node *node) noexcept
    {
      if (auto *button = DynamicDowncast<HTMLButtonElement>(node))
      {
        if (auto target = button->CommandForElement())
        {
          switch (button->GetCommandType())
          {
            case dom::CommandType::ShowPopover:
            case dom::CommandType::HidePopover:
            case dom::CommandType::TogglePopover:
              if (target->GetPopoverState() != html::PopoverState::None)
              {
                return target;
              }
              return nullptr;
            default: return nullptr;
          }
        }
      }
      if (auto *control = DynamicDowncast<HTMLFormControlElement>(node))
      {
        return control->PopoverTargetElement();
      }
      return nullptr;
    }
  }

  bool AXNodeObject::SupportsExpanded() const noexcept
  {
    if (ExpandedStatePopover(GetNode()) || HTMLTagNameOf(GetNode()) == TagName::details
        || Role() == AXRole::Summary)
    {
      return true;
    }
    // Undefined values aren't exposed, and only the roles ARIA allows aria-expanded on support it.
    auto expanded = GetAttribute(u8"aria-expanded");
    bool hasValidValue = EqualsIgnoringCase(expanded, u8"true") || EqualsIgnoringCase(expanded, u8"false");
    if (IsColumnHeader() || IsRowHeader())
    {
      return hasValidValue;
    }
    switch (Role())
    {
      case AXRole::Details:          return true;
      case AXRole::Button:
      case AXRole::Checkbox:
      case AXRole::ComboBox:
      case AXRole::GridCell:
      case AXRole::Link:
      case AXRole::MenuItem:
      case AXRole::MenuItemCheckbox:
      case AXRole::MenuItemRadio:
      case AXRole::Row:
      case AXRole::Switch:
      case AXRole::Tab:
      case AXRole::TreeItem:
      case AXRole::WebApplication:   return hasValidValue;
      default:                       return false;
    }
  }

  bool AXNodeObject::IsExpanded() const noexcept
  {
    auto *node = GetNode();
    if (HTMLTagNameOf(node) == TagName::details)
    {
      return DynamicDowncast<Element>(node)->HasAttribute(u8"open");
    }
    if (Role() == AXRole::Summary)
    {
      // A summary is expanded when its details is open.
      auto *details = node ? node->ParentElement() : nullptr;
      return details && HTMLTagNameOf(details) == TagName::details && details->HasAttribute(u8"open");
    }
    if (!SupportsExpanded())
    {
      return false;
    }
    if (auto popover = ExpandedStatePopover(node))
    {
      return popover->IsPopoverShowing();
    }
    return EqualsIgnoringCase(GetAttribute(u8"aria-expanded"), u8"true");
  }

  bool AXNodeObject::CanSetFocusAttribute() const noexcept
  {
    auto *node = GetNode();
    if (!node)
    {
      return false;
    }
    if (IsWebArea())
    {
      return true;
    }
    auto *element = DynamicDowncast<Element>(*node);
    if (IsMenuList())
    {
      return !element->IsDisabledFormControl();
    }
    return element && !element->IsDisabledFormControl() && html::FocusAlgorithms::IsFocusableArea(*element);
  }

  bool AXNodeObject::CanSetValueAttribute() const noexcept
  {
    auto *node = GetNode();
    if (!node)
    {
      return false;
    }
    // The host language's readonly beats aria-readonly.
    if (auto *textArea = DynamicDowncast<HTMLTextAreaElement>(*node))
    {
      return !textArea->ReadOnly();
    }
    if (auto *input = DynamicDowncast<HTMLInputElement>(*node); input && input->IsTextField())
    {
      return !input->ReadOnly();
    }
    auto readOnly = GetAttributeTrimmed(u8"aria-readonly");
    if (!readOnly.empty())
    {
      return !EqualsIgnoringCase(readOnly, u8"true");
    }
    if (IsNonNativeTextControl())
    {
      return true;
    }
    if (Role() == AXRole::Meter)
    {
      return false;
    }
    if (IsProgressIndicator() || IsSlider() || Role() == AXRole::ScrollBar)
    {
      return true;
    }
    if (IsWebArea())
    {
      auto *document = GetDocument();
      auto body = document ? document->Body() : nullptr;
      return document && ((body && body->HasEditableStyle()) || document->HasEditableStyle());
    }
    return node->HasEditableStyle();
  }

  namespace
  {
    /// @brief @p node, if it's a control a press acts on itself.
    KRYS_NODISCARD Element *NodeActionElement(Node &node) noexcept
    {
      if (auto *input = DynamicDowncast<HTMLInputElement>(node))
      {
        if (!input->IsDisabledFormControl()
            && (input->IsRadioButton() || input->IsCheckbox() || input->IsTextButton()
                || input->IsFileUpload() || input->IsImageButton() || input->IsTextField()
                || input->IsDateField() || input->IsDateTimeLocalField()))
        {
          return input;
        }
      }
      else if (auto tag = HTMLTagNameOf(&node); tag == TagName::button || tag == TagName::select)
      {
        return &Downcast<Element>(node);
      }
      // Editable content takes presses too.
      auto *element = DynamicDowncast<Element>(node);
      return element && ContentEditableAttributeIsEnabled(*element) ? element : nullptr;
    }

    /// @brief A control the author hid inside an ARIA control (a group with role=button around a button).
    KRYS_NODISCARD Element *NativeActionElement(Node &start) noexcept
    {
      for (auto *child = start.FirstChild(); child; child = child->NextSibling())
      {
        if (auto *element = NodeActionElement(*child))
        {
          return element;
        }
        if (auto *element = NativeActionElement(*child))
        {
          return element;
        }
      }
      return nullptr;
    }

    KRYS_NODISCARD bool IsARIAInputRole(AXRole role) noexcept
    {
      switch (role)
      {
        case AXRole::RadioButton:
        case AXRole::Checkbox:
        case AXRole::TextField:
        case AXRole::Switch:
        case AXRole::SearchField: return true;
        default:                  return false;
      }
    }

    enum class StepAction : bool
    {
      Decrement,
      Increment,
    };
  }

  Element *AXNodeObject::AnchorElement() const noexcept
  {
    auto *cache = AxObjectCache();
    for (auto *node = GetNode(); node; node = node->ParentNode())
    {
      if (Is<HTMLAnchorElement>(*node))
      {
        return &Downcast<Element>(*node);
      }
      if (cache && RenderedStyleOf(*node))
      {
        if (auto *object = cache->GetOrCreate(*node); object && object->IsLink())
        {
          return DynamicDowncast<Element>(*node);
        }
      }
    }
    return nullptr;
  }

  Element *AXNodeObject::ActionElement() const noexcept
  {
    auto *node = GetNode();
    if (!node)
    {
      return nullptr;
    }
    if (auto *element = NodeActionElement(*node))
    {
      return element;
    }
    if (IsARIAInputRole(_ariaRole))
    {
      return DynamicDowncast<Element>(*node);
    }
    switch (Role())
    {
      case AXRole::Button:
      case AXRole::PopUpButton:
      case AXRole::ToggleButton:
      case AXRole::Tab:
      case AXRole::MenuItem:
      case AXRole::MenuItemCheckbox:
      case AXRole::MenuItemRadio:
      case AXRole::ListItem:
        if (auto *element = NativeActionElement(*node))
        {
          return element;
        }
        return DynamicDowncast<Element>(*node);
      default: break;
    }
    if (auto *anchor = AnchorElement())
    {
      return anchor;
    }
    if (auto *clickable = ClickableSelfOrAncestor())
    {
      return clickable->GetElement();
    }
    return nullptr;
  }

  bool AXNodeObject::HasClickHandler() const noexcept
  {
    auto *element = GetElement();
    return element
           && (element->HasEventListener(event_names::Click)
               || element->HasEventListener(event_names::MouseDown)
               || element->HasEventListener(event_names::MouseUp));
  }

  void AXNodeObject::SetFocused(bool focused) noexcept
  {
    AXObject::SetFocused(focused);
    if (!CanSetFocusAttribute())
    {
      return;
    }
    RefPtr<Document> document = ShareRefPtr(GetDocument());
    if (!document)
    {
      return;
    }
    Ref protectedThis = ShareRef(*this);
    if (auto *window = document->Window())
    {
      window->NotifyActivated();
    }
    auto *element = DynamicDowncast<Element>(GetNode());
    auto *focusedElement = document->FocusedElement();
    // Focusing the focused element does nothing, so it's unfocused first (focus may have gone to the host's
    // UI and come back).
    if (focusedElement && (!focused || !element || focusedElement == element))
    {
      html::FocusAlgorithms::UnfocusingSteps(*focusedElement);
    }
    if (focused && element)
    {
      html::FocusAlgorithms::FocusingSteps(*element);
    }
  }

  namespace
  {
    /// @brief Simulates the arrow key that steps @p object (one whose value can't be set), for the author to
    /// handle; whether the keys were handled.
    bool PostKeyboardKeysForValueChange(AXNodeObject &object, StepAction action) noexcept
    {
      auto *node = object.GetNode();
      auto *document = object.GetDocument();
      if (!node || !document)
      {
        return false;
      }
      // A spin button steps with the up and down arrows (https://w3c.github.io/aria/#spinbutton).
      bool vertical = object.Orientation() == AXOrientation::Vertical || object.Role() == AXRole::SpinButton;
      bool increment = action == StepAction::Increment;
      KeyboardEventInit init;
      init.Key =
        vertical ? (increment ? u8"ArrowUp" : u8"ArrowDown") : (increment ? u8"ArrowRight" : u8"ArrowLeft");
      init.Code = init.Key;
      init.KeyCode = vertical ? (increment ? 38u : 40u) : (increment ? 39u : 37u);
      init.Which = init.KeyCode;
      init.View = document->Window();
      init.Bubbles = true;
      init.Cancelable = true;
      init.Composed = true;

      Ref protectedNode = ShareRef(*node);
      bool handled = !dom::EventDispatcher::FireEvent<KeyboardEvent>(u8"keydown", *node, init);
      handled |= !dom::EventDispatcher::FireEvent<KeyboardEvent>(u8"keyup", *node, init);
      return handled;
    }

    void SetNodeValue(AXNodeObject &object, StepAction action, float value) noexcept
    {
      if (object.SetValue(value))
      {
        if (auto *cache = object.AxObjectCache())
        {
          cache->PostNotification(&object, AXNotification::ValueChanged);
        }
        return;
      }
      (void)PostKeyboardKeysForValueChange(object, action);
    }

    void AlterRangeValue(AXNodeObject &object, StepAction action) noexcept
    {
      if (object.Role() != AXRole::Slider && object.Role() != AXRole::SpinButton)
      {
        return;
      }
      auto *element = object.GetElement();
      if (!element || element->IsDisabledFormControl())
      {
        return;
      }
      if (auto *document = object.GetDocument(); document && document->Window())
      {
        document->Window()->NotifyActivated();
      }

      auto value = object.ValueForRange();
      auto stepAttribute = object.GetAttributeTrimmed(u8"step");
      if (auto step = html::Numbers::ParseFloatingPoint(stepAttribute);
          !stepAttribute.empty() && step.Success())
      {
        value +=
          action == StepAction::Increment ? static_cast<float>(step.Value) : -static_cast<float>(step.Value);
      }
      else
      {
        // Five percent of the range, and at least one.
        auto change = (object.MaxValueForRange() - object.MinValueForRange()) * 0.05f;
        if (std::abs(change) < 1)
        {
          change = 1;
        }
        value += action == StepAction::Increment ? change : -change;
      }
      SetNodeValue(object, action, value);
    }
  }

  void AXNodeObject::Increment() noexcept
  {
    AlterRangeValue(*this, StepAction::Increment);
  }

  void AXNodeObject::Decrement() noexcept
  {
    AlterRangeValue(*this, StepAction::Decrement);
  }

  void AXNodeObject::SetIsExpanded(bool expanded) noexcept
  {
    if (auto *details = DynamicDowncast<HTMLDetailsElement>(GetNode());
        details && expanded != details->HasAttribute(u8"open"))
    {
      details->ToggleOpen();
    }
  }

  uint32 AXNodeObject::HeadingLevel() const noexcept
  {
    // An ARIA heading's level is aria-level, 2 by default (https://w3c.github.io/aria/#heading).
    if (_ariaRole == AXRole::Heading)
    {
      auto level = GetAttributeTrimmed(u8"aria-level");
      uint32 value = 0;
      for (auto character : level)
      {
        if (character < u8'0' || character > u8'9')
        {
          value = 0;
          break;
        }
        value = value * 10 + static_cast<uint32>(character - u8'0');
      }
      return value ? value : 2;
    }
    if (auto *heading = DynamicDowncast<HTMLHeadingElement>(GetNode()))
    {
      return heading->ComputedHeadingLevel();
    }
    return 0;
  }

  DOMString AXNodeObject::AccessibleName() const noexcept
  {
    // A web area (the document's view, which has no node) is named by the html element's aria-label, or else
    // the document's title. (WebKit's order; a frame's web area would be named by its owner element first.)
    if (auto *document = IsWebArea() ? GetDocument() : nullptr)
    {
      if (auto root = document->DocumentElement())
      {
        if (auto label = StringAlgorithms::StripAndCollapseASCIIWhitespace(
              AttributeWithDefaultARIA(*root, u8"aria-label"));
            !label.empty())
        {
          return label;
        }
      }
      return document->Title();
    }
    auto *node = GetNode();
    auto *cache = AxObjectCache();
    if (!node || !cache)
    {
      return {};
    }
    return TextAlternativeComputation(*cache, TextAlternativeComputation::Kind::Name, *node).Compute();
  }

  DOMString AXNodeObject::AccessibleDescription() const noexcept
  {
    auto *node = GetNode();
    auto *cache = AxObjectCache();
    if (!node || !cache)
    {
      return {};
    }
    // HTML-AAM's accessible description: aria-describedby, then aria-description, then the title if it isn't
    // the name.
    // https://w3c.github.io/html-aam/#accdesc-computation
    auto description =
      TextAlternativeComputation(*cache, TextAlternativeComputation::Kind::Description, *node).Compute();
    if (!description.empty())
    {
      return description;
    }
    if (auto ariaDescription =
          StringAlgorithms::StripAndCollapseASCIIWhitespace(GetAttribute(u8"aria-description"));
        !ariaDescription.empty())
    {
      return ariaDescription;
    }
    if (Is<SVGElement>(*node))
    {
      return {};
    }
    auto title = StringAlgorithms::StripAndCollapseASCIIWhitespace(GetAttribute(u8"title"));
    if (!title.empty() && title != AccessibleName())
    {
      return title;
    }
    return {};
  }

  DOMString AXNodeObject::StringValue() const noexcept
  {
    if (const auto *select = SelectOfOption())
    {
      return StringValueOfOption(*select);
    }
    auto *node = GetNode();
    if (!node)
    {
      return {};
    }
    if (auto *text = DynamicDowncast<web::Text>(*node))
    {
      // As it shows: transformed, say.
      return IsRendered() ? ShownTextOf(*text) : DOMString(text->Data());
    }
    if (auto *pseudoElement = DynamicDowncast<PseudoElement>(*node))
    {
      return GeneratedTextOf(*pseudoElement);
    }
    if (auto *input = DynamicDowncast<HTMLInputElement>(*node))
    {
      // A password's characters aren't exposed.
      if (input->IsPasswordField())
      {
        return {};
      }
      return input->Value();
    }
    if (auto *textArea = DynamicDowncast<HTMLTextAreaElement>(*node))
    {
      return textArea->Value();
    }
    if (auto *select = DynamicDowncast<HTMLSelectElement>(*node); select && !select->Multiple())
    {
      auto index = select->SelectedIndex();
      if (index >= 0 && static_cast<size_t>(index) < select->ListItems().size())
      {
        if (auto *option = DynamicDowncast<HTMLOptionElement>(select->ListItems()[index].get()))
        {
          // The option's aria-label overrides its text.
          if (auto label = AttributeWithDefaultARIA(*option, u8"aria-label"); !label.empty())
          {
            return DOMString(StringAlgorithms::StripLeadingAndTrailingWhitespace(label));
          }
          return option->Label();
        }
      }
      return {};
    }
    // An ARIA combo box's value is its list box's selected option's (its name, if it has no value: an ARIA
    // option has none, though WebKit leaves the combo box's value empty then).
    if (IsComboBox())
    {
      for (const auto &child : const_cast<AXNodeObject *>(this)->Children())
      {
        if (child->IsListBox())
        {
          if (auto selected = child->SelectedChildren(); !selected.empty())
          {
            auto value = selected.front()->StringValue();
            return value.empty() ? selected.front()->AccessibleName() : value;
          }
          break;
        }
      }
    }
    if (IsNonNativeTextControl())
    {
      return Text();
    }
    // (Range, colour and date inputs give their values above; ARIA ranges theirs through ValueForRange and
    // ValueDescription.)
    return {};
  }

  // Text ranges.

  namespace
  {
    /// @brief The text form control @p object is, if it's a native text control.
    KRYS_NODISCARD HTMLTextFormControlElement *NativeTextControl(const AXNodeObject &object) noexcept
    {
      return object.IsNativeTextControl() ? DynamicDowncast<HTMLTextFormControlElement>(object.GetNode())
                                          : nullptr;
    }

    KRYS_NODISCARD bool IsPasswordField(const AXNodeObject &object) noexcept
    {
      auto *input = DynamicDowncast<HTMLInputElement>(object.GetNode());
      return input && input->IsPasswordField();
    }
  }

  DOMString AXNodeObject::Text() const noexcept
  {
    if (IsStaticText())
    {
      return StringValue();
    }
    if (!IsTextControl())
    {
      return {};
    }
    if (IsNativeTextControl())
    {
      // A password's characters aren't exposed.
      return StringValue();
    }
    auto *element = DynamicDowncast<HTMLElement>(GetElement());
    return element ? element->InnerText() : DOMString {};
  }

  VisiblePositionRange AXNodeObject::GetVisiblePositionRange() const noexcept
  {
    auto *node = GetNode();
    if (!node)
    {
      return {};
    }
    VisiblePosition start(FirstPositionInOrBeforeNode(node));
    VisiblePosition end(LastPositionInOrAfterNode(node));
    // The positions are the same for a node like a button: the end is after it.
    if (start == end)
    {
      end = end.Next();
      if (end.IsNull())
      {
        end = start;
      }
    }
    return {start, end};
  }

  VisiblePositionRange AXNodeObject::SelectedVisiblePositionRange() const noexcept
  {
    auto *document = GetDocument();
    if (!document || !document->Frame())
    {
      return {};
    }
    const auto &selection = document->Selection().Selection();
    if (selection.IsNone())
    {
      return {};
    }
    return {selection.VisibleStart(), selection.VisibleEnd()};
  }

  void AXNodeObject::SetSelectedVisiblePositionRange(const VisiblePositionRange &range) const noexcept
  {
    auto *document = GetDocument();
    if (range.IsNull() || !document || !document->Frame())
    {
      return;
    }
    if (auto *textControl = NativeTextControl(*this))
    {
      auto start = textControl->IndexForVisiblePosition(range.Start);
      auto end = textControl->IndexForVisiblePosition(range.End);
      // A range around the whole control (rather than in its inner text) selects all of it.
      if (range.Start.DeepEquivalent().AnchorNode() == textControl
          && range.End.DeepEquivalent().AnchorNode() == textControl)
      {
        start = 0;
        end = static_cast<int32>(Text().size());
      }
      Ref protectedControl = ShareRef(*textControl);
      textControl->Focus();
      (void)textControl->SetSelectionRange(static_cast<uint32>(std::max(start, 0)),
                                           static_cast<uint32>(std::max(end, 0)));
      return;
    }
    if (!IsRendered())
    {
      return;
    }
    auto &frameSelection = document->Selection();
    if (range.Start == range.End)
    {
      // A caret outside the object goes to its start.
      auto start = range.Start;
      if (auto *node = GetNode(); node && !Contains(GetVisiblePositionRange(), start))
      {
        start = VisiblePosition(FirstPositionInOrBeforeNode(node));
      }
      frameSelection.MoveTo(start, UserTriggered::Yes);
    }
    else
    {
      frameSelection.SetSelection(VisibleSelection(range.Start, range.End),
                                  FrameSelection::DefaultSetSelectionOptions(UserTriggered::Yes));
    }
  }

  int32 AXNodeObject::IndexForVisiblePosition(const VisiblePosition &position) const noexcept
  {
    if (auto *textControl = NativeTextControl(*this))
    {
      return textControl->IndexForVisiblePosition(position);
    }
    auto *node = GetNode();
    return node ? web::IndexForVisiblePosition(*node, position, {}) : 0;
  }

  VisiblePosition AXNodeObject::VisiblePositionForIndex(int32 index) const noexcept
  {
    if (auto *textControl = NativeTextControl(*this))
    {
      return textControl->VisiblePositionForIndex(std::clamp(index, 0, static_cast<int32>(Text().size())));
    }
    auto *node = GetNode();
    return node ? VisiblePositionForIndexUsingCharacterIterator(*node, index) : VisiblePosition {};
  }

  CharacterRange AXNodeObject::SelectedTextRange() const noexcept
  {
    if (auto *textControl = NativeTextControl(*this))
    {
      auto start = textControl->SelectionStart();
      return {start, textControl->SelectionEnd() - start};
    }
    // The document's selection, as indexes in the object's text.
    auto selection = SelectedVisiblePositionRange();
    if (selection.IsNull())
    {
      return {};
    }
    auto start = std::max(IndexForVisiblePosition(selection.Start), 0);
    auto end = std::max(IndexForVisiblePosition(selection.End), start);
    return {static_cast<uint64>(start), static_cast<uint64>(end - start)};
  }

  DOMString AXNodeObject::SelectedText() const noexcept
  {
    if (!IsTextControl() || IsPasswordField(*this))
    {
      return {};
    }
    if (auto *textControl = NativeTextControl(*this))
    {
      return textControl->SelectedText();
    }
    return DoAXStringForRange(SelectedTextRange());
  }

  AXObject *AXNodeObject::ObservableObject() const noexcept
  {
    // A table tells the platform about its rows.
    if (auto *element = GetElement(); element && ax::IsTableRowElement(*element))
    {
      if (auto *table = ParentTable(); table && table->IsExposableTable())
      {
        return table;
      }
    }

    // The nearest text control, list box or editable region.
    auto *cache = AxObjectCache();
    auto *node = GetNode();
    if (!cache || !node || !RenderedStyleOf(*node))
    {
      return nullptr;
    }
    for (; node; node = node->ParentInComposedTree())
    {
      auto *element = DynamicDowncast<Element>(*node);
      if (element && RenderedStyleOf(*element)
          && (Is<HTMLTextFormControlElement>(*element) || layout::ListBoxOf(element)
              || ax::HasRole(*element, u8"listbox") || ax::HasRole(*element, u8"textbox")
              || ContentEditableAttributeIsEnabled(*element)))
      {
        return cache->GetOrCreate(*element);
      }
    }
    return nullptr;
  }

  // Tables.

  AXObjectRareData &AXNodeObject::EnsureRareData() noexcept
  {
    if (!_rareData)
    {
      _rareData = CreateUnique<AXObjectRareData>();
    }
    return *_rareData;
  }

  bool AXNodeObject::IsTable() const noexcept
  {
    if (ax::IsTableRole(_ariaRole))
    {
      return true;
    }
    if (_ariaRole != AXRole::Unknown)
    {
      // If the ARIA role is set to a non-table role, this isn't a table.
      return false;
    }
    // Some sites put display: table on tbody, thead or tfoot, making a table of it: those aren't
    // tables (they're typically in an actual table element).
    auto *node = GetNode();
    return (node && !Is<HTMLTableSectionElement>(*node) && IsRenderedAsTable(*node))
           || Is<HTMLTableElement>(node);
  }

  bool AXNodeObject::IsAriaTable() const noexcept
  {
    return ax::IsTableRole(_ariaRole);
  }

  bool AXNodeObject::IsExposableTable() const noexcept
  {
    // IsTable() is last because it's the most expensive.
    return _rareData && _rareData->IsExposableTable() && IsTable();
  }

  bool AXNodeObject::IsTableRow() const noexcept
  {
    auto *element = GetElement();
    return element && ax::IsTableRowElement(*element);
  }

  bool AXNodeObject::IsExposedTableRow() const noexcept
  {
    return ParentTableIfExposedTableRow();
  }

  bool AXNodeObject::IsARIAGridRow() const noexcept
  {
    auto *element = GetElement();
    return element && ax::HasRowRole(*element);
  }

  bool AXNodeObject::IsTableCell() const noexcept
  {
    auto *element = GetElement();
    return element && ax::IsTableCellElement(*element);
  }

  bool AXNodeObject::IsARIAGridCell() const noexcept
  {
    auto *element = GetElement();
    return element && ax::HasCellARIARole(*element);
  }

  bool AXNodeObject::IsExposedTableCell() const noexcept
  {
    // If the parent table is an accessibility table, then we are a table cell. (Checking that the unignored
    // parent is a row is much slower in nested tables.)
    if (!IsTableCell())
    {
      return false;
    }
    auto *parentTable = ParentTable();
    return parentTable && parentTable->IsExposableTable();
  }

  AXObject *AXNodeObject::ParentTableIfExposedTableRow() const noexcept
  {
    if (!IsTableRow())
    {
      return nullptr;
    }
    auto *table = ParentTable();
    return table && table->IsExposableTable() ? table : nullptr;
  }

  AXObject *AXNodeObject::ParentTable() const noexcept
  {
    auto *cache = AxObjectCache();
    if (!cache)
    {
      return nullptr;
    }

    // Grid cells may have several levels of unignored ancestors that aren't the table, including rows and
    // interactive row groups; and badly formed grids may contain elements that pass the tests for inclusion.
    if (IsARIAGridCell())
    {
      for (auto *ancestor = ParentObject(); ancestor; ancestor = ancestor->ParentObject())
      {
        if (ancestor->IsExposableTable() && !ancestor->IsIgnored())
        {
          return ancestor;
        }
      }
      return nullptr;
    }

    if (IsTableCell())
    {
      for (auto *ancestor = ParentObject(); ancestor; ancestor = ancestor->ParentObject())
      {
        if (ancestor->IsTable())
        {
          return ancestor;
        }
      }
      return nullptr;
    }

    if (IsTableRow())
    {
      // The table might not be the row's parent: ARIA says grids only have rows, but they're handled if not.
      for (auto *ancestor = ParentObject(); ancestor; ancestor = ancestor->ParentObject())
      {
        if (!ancestor->IsTable())
        {
          continue;
        }
        bool isNonGridRowOrValidAriaTable =
          !IsARIAGridRow() || ancestor->IsAriaTable() || HTMLTagNameOf(GetNode()) == TagName::tr;
        if (ancestor->IsExposableTable() && isNonGridRowOrValidAriaTable)
        {
          return ancestor;
        }
        // Stop at a table with a node that isn't exposed, so as not to take an outer table as this row's.
        // Grids can have tables between their rows and themselves, so keep going for grid rows.
        if (!IsARIAGridRow() && ancestor->GetNode())
        {
          break;
        }
      }
    }
    return nullptr;
  }

  AXNodeObject *AXNodeObject::ParentRow() const noexcept
  {
    auto *parent = IsTableCell() ? ParentObjectUnignored() : nullptr;
    return parent && parent->IsExposedTableRow() ? DynamicDowncast<AXNodeObject>(parent) : nullptr;
  }

  bool AXNodeObject::IsDataTable() const noexcept
  {
    // A heuristic for whether a table element is a data table (exposed as a table) or for layout.
    auto *cache = AxObjectCache();
    if (!cache)
    {
      return false;
    }
    if (!ax::IsTableRole(_ariaRole) && _ariaRole != AXRole::Unknown)
    {
      // Do not consider it a data table if it has a non-table ARIA role.
      return false;
    }

    // All the tables in an editable region are data tables, or users may not be able to work with rich text
    // editors' tables.
    auto *node = GetNode();
    if (node && node->HasEditableStyle())
    {
      return true;
    }

    // The rest only applies to an actual table element.
    auto *table = DynamicDowncast<HTMLTableElement>(node);
    if (!table)
    {
      return false;
    }
    if (ax::TableElementIndicatesAccessibleTable(*table))
    {
      return true;
    }

    // A valid column or row count says the author wants a data table.
    auto ariaRowOrColCountIsSet = [this](DOMStringView name)
    {
      auto count = IntegralAttribute(name);
      return count == -1 || count > 0;
    };
    if (ariaRowOrColCountIsSet(u8"aria-colcount") || ariaRowOrColCountIsSet(u8"aria-rowcount"))
    {
      return true;
    }
    return ax::IsDataTableWithTraversal(*table, *cache);
  }

  void AXNodeObject::RecomputeIsExposableIfNecessary() noexcept
  {
    if (!IsTable())
    {
      return;
    }
    // Make sure the children are up to date: if the exposed state changes, UpdateRowDescendantRoles must go
    // over them before they change.
    UpdateChildrenIfNecessary();
    auto &rareData = EnsureRareData();

    bool previouslyExposable = rareData.IsExposableTable();
    bool newIsExposable = ComputeIsTableExposableThroughAccessibility();
    rareData.SetIsExposableTable(newIsExposable);
    if (previouslyExposable != newIsExposable)
    {
      // A table's role depends on whether it's exposed.
      UpdateRole();
      // A cell's role depends on whether its table is exposed: update them before the children are reset.
      UpdateRowDescendantRoles();
      _childrenDirty = true;
    }
  }

  AXObjectRareData *AXNodeObject::RareDataWithCleanTableChildren() noexcept
  {
    if (!IsTable())
    {
      return nullptr;
    }
    UpdateChildrenIfNecessary();
    return _rareData.get();
  }

  AXObject *AXNodeObject::CellForColumnAndRow(uint32 column, uint32 row) noexcept
  {
    auto *rareData = RareDataWithCleanTableChildren();
    if (!rareData)
    {
      return nullptr;
    }
    const auto &cellSlots = rareData->CellSlots();
    if (row >= cellSlots.size() || column >= cellSlots[row].size())
    {
      return nullptr;
    }
    auto *cache = AxObjectCache();
    auto cellID = cellSlots[row][column];
    return cellID && cache ? cache->ObjectForID(*cellID) : nullptr;
  }

  AXObject::AXChildrenVector AXNodeObject::Cells() noexcept
  {
    auto *rareData = RareDataWithCleanTableChildren();
    if (!rareData)
    {
      return {};
    }
    AXChildrenVector cells;
    // Rows times columns isn't exact with row and column spans, but it's close.
    cells.reserve(rareData->RowCount() * rareData->ColumnCount());
    for (const auto &row : rareData->TableRows())
    {
      const auto &rowChildren = row->Children();
      cells.insert(cells.end(), rowChildren.begin(), rowChildren.end());
    }
    return cells;
  }

  uint32 AXNodeObject::ColumnCount() noexcept
  {
    auto *rareData = RareDataWithCleanTableChildren();
    return rareData ? rareData->ColumnCount() : 0;
  }

  uint32 AXNodeObject::RowCount() noexcept
  {
    auto *rareData = RareDataWithCleanTableChildren();
    return rareData ? rareData->RowCount() : 0;
  }

  AXObject::AXChildrenVector AXNodeObject::Rows() noexcept
  {
    auto *rareData = RareDataWithCleanTableChildren();
    return rareData ? rareData->TableRows() : AXChildrenVector {};
  }

  int32 AXNodeObject::AxRowCount() const noexcept
  {
    if (!IsTable())
    {
      return 0;
    }
    // "Authors must set the value of aria-rowcount to an integer equal to the number of rows in the full
    // table. If the total number of rows is unknown, authors must set the value of aria-rowcount to -1"
    // (https://w3c.github.io/aria/#aria-rowcount).
    auto rowCount = IntegralAttribute(u8"aria-rowcount");
    if (rowCount == -1 || rowCount >= static_cast<int32>(const_cast<AXNodeObject *>(this)->RowCount()))
    {
      return rowCount;
    }
    return 0;
  }

  int32 AXNodeObject::AxColumnCount() const noexcept
  {
    if (!IsTable())
    {
      return 0;
    }
    // As for aria-rowcount (https://w3c.github.io/aria/#aria-colcount).
    auto columnCount = IntegralAttribute(u8"aria-colcount");
    if (columnCount == -1
        || columnCount >= static_cast<int32>(const_cast<AXNodeObject *>(this)->ColumnCount()))
    {
      return columnCount;
    }
    return 0;
  }

  void AXNodeObject::UpdateRowDescendantRoles() noexcept
  {
    if (!_rareData || !IsTable())
    {
      return;
    }
    // Copied: updating a role can change the table's children.
    auto rows = _rareData->TableRows();
    for (const auto &row : rows)
    {
      row->UpdateRole();
      auto cells = row->Children();
      for (const auto &cell : cells)
      {
        cell->UpdateRole();
      }
    }
  }

  void AXNodeObject::SetCellSlotsDirty() noexcept
  {
    if (!IsTable())
    {
      return;
    }
    // The cell slots are worked out with the children, since the same things change both (a cell's column
    // span changing can widen the table, adding columns): clear the children to work them out again.
    ClearChildren();
  }

  AXObject::AXChildrenVector AXNodeObject::RowHeaders() noexcept
  {
    AXChildrenVector headers;
    if (IsTableRow() || IsTable())
    {
      for (const auto &row : Rows())
      {
        if (auto *header = row->RowHeader())
        {
          headers.emplace_back(ShareRef(*header));
        }
      }
    }
    else if (IsTableCell())
    {
      auto parent = ShareRefPtr(ParentTable());
      if (!parent)
      {
        return headers;
      }
      auto rowRange = RowIndexRange();
      auto columnRange = ColumnIndexRange();
      for (uint32 column = 0; column < columnRange.first; ++column)
      {
        auto *tableCell = parent->CellForColumnAndRow(column, rowRange.first);
        if (!tableCell || tableCell == this
            || std::ranges::any_of(headers, [&](const auto &header) { return header.get() == tableCell; }))
        {
          continue;
        }
        if ((tableCell->CellScope() == u8"rowgroup" && IsTableCellInSameRowGroup(*tableCell))
            || tableCell->IsRowHeader())
        {
          headers.emplace_back(ShareRef(*tableCell));
        }
      }
    }
    return headers;
  }

  void AXNodeObject::AddTableChildrenAndCellSlots() noexcept
  {
    // IsExposableTable() is checked before this is called.
    krys_debug_assert(IsExposableTable());
    auto *cache = AxObjectCache();
    if (!IsExposableTable() || !cache)
    {
      return;
    }
    const auto columnCount = ComputeCellSlots();
    EnsureRareData().SetColumnCount(columnCount);

    _subtreeDirty = false;
    // A cell can get the wrong role at first, made before its table works out whether it's exposed: update
    // the roles now the table knows (https://webkit.org/b/147001).
    UpdateRowDescendantRoles();
  }

  uint32 AXNodeObject::ComputeCellSlots() noexcept
  {
    if (!IsExposableTable())
    {
      return 0;
    }
    auto *cache = AxObjectCache();
    auto *tableNode = GetNode();
    if (!cache || !tableNode)
    {
      return 0;
    }
    // IsAriaTable() is true for ARIA grids, tree grids and tables.
    if (!Is<HTMLTableElement>(*tableNode) && !IsAriaTable())
    {
      return 0;
    }

    auto protectedThis = ShareRef(*this);
    auto &rareData = EnsureRareData();
    auto &cellSlots = rareData.MutableCellSlots();
    auto ensureRowAndColumn = [&](uint32 rowIndex, uint32 columnIndex)
    {
      if (cellSlots.size() < rowIndex + 1)
      {
        cellSlots.resize(rowIndex + 1);
      }
      if (cellSlots[rowIndex].size() < columnIndex + 1)
      {
        cellSlots[rowIndex].resize(columnIndex + 1);
      }
    };

    // The forming a table algorithm (https://html.spec.whatwg.org/multipage/tables.html#forming-a-table),
    // working out where each cell is and how far it spans.

    // Step 1.
    uint32 xWidth = 0;
    // Step 2.
    uint32 yHeight = 0;
    // Step 3: Let pending tfoot elements be a list of tfoot elements, initially empty.
    List<Ref<Element>> pendingTfootElements;
    // Step 10.
    uint32 yCurrent = 0;
    bool didAddCaption = false;

    struct DownwardGrowingCell
    {
      Ref<AXNodeObject> Object;
      // The column the cell starts in.
      uint32 X;
      // The number of columns the cell spans (its width).
      uint32 ColSpan;
      uint32 RemainingRowsToSpan;
    };

    List<DownwardGrowingCell> downwardGrowingCells;

    // https://html.spec.whatwg.org/multipage/tables.html#algorithm-for-growing-downward-growing-cells
    auto growDownwardsCells = [&]
    {
      // Extend each downward-growing cell so it also covers the slots (x, yCurrent), where
      // cellX <= x < cellX + width.
      for (auto &cell : downwardGrowingCells)
      {
        if (!cell.RemainingRowsToSpan)
        {
          continue;
        }
        --cell.RemainingRowsToSpan;
        cell.Object->IncrementEffectiveRowSpan();
        for (auto column = cell.X; column < cell.X + cell.ColSpan; ++column)
        {
          ensureRowAndColumn(yCurrent, column);
          cellSlots[yCurrent][column] = cell.Object->ObjectID();
        }
      }
    };

    HashSet<const AXObject *> processedRows;
    // https://html.spec.whatwg.org/multipage/tables.html#algorithm-for-processing-rows
    auto processRow = [&](AXNodeObject *row)
    {
      if (!row || processedRows.contains(row))
      {
        return;
      }
      processedRows.insert(row);

      if (row->Role() != AXRole::Unknown && row->IsIgnored())
      {
        // Skip ignored rows (not those ignored for having an unknown role, which happens when a table that
        // stopped being exposed may be exposed again). The table's rows can't be aria-hidden or
        // presentational, unlike HTML's.
        return;
      }

      // Step 1: If yheight is equal to ycurrent, then increase yheight by 1.
      if (yHeight <= yCurrent)
      {
        yHeight = yCurrent + 1;
      }
      // Step 2.
      uint32 xCurrent = 0;
      // Step 3: Run the algorithm for growing downward-growing cells.
      growDownwardsCells();

      // Step 4: If the tr element being processed has no td or th element children, then increase ycurrent
      // by 1 and return.
      auto rowChildren = row->Children();
      for (const auto &child : rowChildren)
      {
        auto *currentCell = DynamicDowncast<AXNodeObject>(child.get());
        if (!currentCell || !currentCell->IsTableCell())
        {
          continue;
        }
        // Not specified: reset the cell's effective row span, which an earlier pass may have changed.
        currentCell->ResetEffectiveRowSpan();

        // Step 6: While the slot (xcurrent, ycurrent) already has a cell assigned to it, increase xcurrent
        // by 1.
        ensureRowAndColumn(yCurrent, xCurrent);
        while (cellSlots[yCurrent][xCurrent])
        {
          ++xCurrent;
          ensureRowAndColumn(yCurrent, xCurrent);
        }
        // Step 7: If xcurrent is equal to xwidth, increase xwidth by 1.
        if (xCurrent >= xWidth)
        {
          xWidth = xCurrent + 1;
        }
        // Steps 8 and 9: the cell's colspan and rowspan.
        auto colSpan = currentCell->ColSpan();
        auto rowSpan = currentCell->RowSpan();

        // Step 10 (a zero rowspan growing downward outside quirks mode) isn't implemented: rendering doesn't
        // implement it, and this follows what's drawn.

        // Step 11: If xwidth < xcurrent+colspan, then let xwidth be xcurrent+colspan.
        if (xWidth < xCurrent + colSpan)
        {
          xWidth = xCurrent + colSpan;
        }
        // Step 12 isn't followed: a rowspan can be far larger (up to 65534) than the rows it ends up
        // spanning. Only make sure yheight isn't less than ycurrent.
        if (yHeight < yCurrent)
        {
          yHeight = yCurrent;
        }

        // Step 13: cover the slots the cell spans. Rows are covered with the downward-growing cell algorithm
        // instead, which keeps cells from extending outside their row group.
        currentCell->SetRowIndex(yCurrent);
        currentCell->SetColumnIndex(xCurrent);
        for (auto x = xCurrent; x < xCurrent + colSpan; ++x)
        {
          ensureRowAndColumn(yCurrent, x);
          cellSlots[yCurrent][x] = currentCell->ObjectID();
        }

        // Step 14: add the cell to the downward-growing cells (for every row span, not only zero).
        if (rowSpan > 1)
        {
          downwardGrowingCells.push_back({ShareRef(*currentCell), xCurrent, colSpan, rowSpan - 1});
        }
        else if (!rowSpan)
        {
          // A zero rowspan spans all the remaining rows: let the cell grow for as long as the table extends.
          downwardGrowingCells.push_back({ShareRef(*currentCell), xCurrent, colSpan, MaxRowSpan - yCurrent});
        }

        // Step 15.
        xCurrent += colSpan;
        // Steps 16 to 18 are the loop.
      }

      // Not specified: the table's own record of its rows.
      rareData.AppendRow(*row);
      row->SetRowIndex(yCurrent);
      AddChild(row);

      // Step 16: increase ycurrent by 1.
      ++yCurrent;
    };
    auto needsToDescend = [&processedRows](const AXObject &object)
    {
      return !object.IsTableRow() && !processedRows.contains(&object);
    };
    auto processRowDescendingIfNeeded = [&](this const auto &self, AXObject &object) -> void
    {
      // Descend past things that aren't rows.
      if (needsToDescend(object))
      {
        auto children = object.Children();
        for (const auto &child : children)
        {
          self(*child);
        }
      }
      else if (object.IsTableRow())
      {
        processRow(DynamicDowncast<AXNodeObject>(object));
      }
    };
    // https://html.spec.whatwg.org/multipage/tables.html#algorithm-for-ending-a-row-group
    auto endRowGroup = [&]
    {
      // Step 1: While ycurrent is less than yheight, grow the downward-growing cells and increase ycurrent.
      while (yCurrent < yHeight)
      {
        growDownwardsCells();
        ++yCurrent;
      }
      // Step 2: Empty the list of downward-growing cells.
      downwardGrowingCells.clear();
    };
    // https://html.spec.whatwg.org/multipage/tables.html#algorithm-for-processing-row-groups
    auto processRowGroup = [&](Element &sectionElement)
    {
      // Step 1 (ystart) is only needed for step 3, which isn't implemented.

      // Step 2: Process each tr element child of the row group, in tree order.
      if (auto *section = DynamicDowncast<HTMLTableSectionElement>(sectionElement))
      {
        for (auto *child = section->FirstElementChild().get(); child;
             child = child->NextElementSibling().get())
        {
          if (!Is<HTMLTableRowElement>(*child))
          {
            continue;
          }
          if (auto *row = cache->GetOrCreate(*child); row && row->IsTableRow())
          {
            processRow(DynamicDowncast<AXNodeObject>(row));
          }
        }
      }
      else if (auto *sectionObject = cache->GetOrCreate(sectionElement))
      {
        // A role=rowgroup element.
        auto children = sectionObject->Children();
        for (const auto &child : children)
        {
          processRowDescendingIfNeeded(*child);
        }
      }
      // Step 3 (making the last rows a row group of their own) isn't implemented.

      // Step 4: Run the algorithm for ending a row group.
      endRowGroup();
    };

    bool withinImplicitRowGroup = false;
    auto processTableDescendant = [&](this const auto &self, Node &node) -> void
    {
      auto *element = DynamicDowncast<Element>(node);
      // Step 8: Skip children of the table that aren't rows or row groups.
      bool descendantIsRow =
        element && (HTMLTagNameOf(element) == TagName::tr || ax::HasRole(*element, u8"row"));
      bool descendantIsRowGroup = !descendantIsRow && element && ax::IsRowGroup(*element);

      if (HTMLTagNameOf(element) == TagName::caption)
      {
        // Step 6: Associate the first caption element child of the table element with the table.
        if (!didAddCaption)
        {
          if (auto *captionObject = cache->GetOrCreate(*element))
          {
            AddChild(captionObject, DescendIfIgnored::No);
            didAddCaption = true;
          }
        }
        return;
      }

      // Not specified: ARIA tables can have implicit row groups, which the downward-growing cell algorithm
      // needs to know about.
      withinImplicitRowGroup = !descendantIsRowGroup && IsAriaTable();

      // Step 9 (column groups) isn't implemented.
      // Step 11: Let the list of downward-growing cells be an empty list.
      if (!withinImplicitRowGroup)
      {
        downwardGrowingCells.clear();
      }
      // Step 12: Skip children of the table that aren't rows or row groups.
      if (!descendantIsRow && !descendantIsRowGroup)
      {
        if (IsAriaTable())
        {
          // Not specified, but as other browsers do: build an ARIA grid from rows below elements a grid
          // shouldn't have.
          if (auto *object = cache->GetOrCreate(node); object && needsToDescend(*object))
          {
            if (auto *container = DynamicDowncast<ContainerNode>(node))
            {
              for (auto &child : dom::ComposedTreeChildren(*container))
              {
                self(child);
              }
            }
          }
        }
        return;
      }

      // Step 13: If the current element is a tr, run the algorithm for processing rows.
      if (descendantIsRow)
      {
        processRow(DynamicDowncast<AXNodeObject>(cache->GetOrCreate(*element)));
      }
      // Step 14: Run the algorithm for ending a row group.
      if (!withinImplicitRowGroup)
      {
        endRowGroup();
      }
      // Step 15: Leave a tfoot until the end.
      if (HTMLTagNameOf(element) == TagName::tfoot)
      {
        pendingTfootElements.emplace_back(ShareRef(*element));
        return;
      }
      // Step 16: Process a thead or tbody (or role=rowgroup element) as a row group.
      if (descendantIsRowGroup)
      {
        processRowGroup(*element);
      }
    };

    // Step 7: Go over the table element's children (steps 17 and 18 advance).
    for (auto *child = tableNode->FirstChild(); child; child = child->NextSibling())
    {
      processTableDescendant(*child);
    }

    // Step 19: Process each pending tfoot element, in tree order, as a row group.
    for (const auto &tfoot : pendingTfootElements)
    {
      processRowGroup(*tfoot);
    }
    return xWidth;
  }

  void AXNodeObject::SetRowIndex(uint32 rowIndex) noexcept
  {
    if (!HasCellOrRowRole())
    {
      return;
    }
    EnsureRareData().SetRowIndex(rowIndex);
  }

  void AXNodeObject::SetColumnIndex(uint32 columnIndex) noexcept
  {
    if (!IsTableCell())
    {
      return;
    }
    EnsureRareData().SetColumnIndex(columnIndex);
  }

  void AXNodeObject::IncrementEffectiveRowSpan() noexcept
  {
    if (_rareData)
    {
      _rareData->IncrementEffectiveRowSpan();
    }
  }

  void AXNodeObject::ResetEffectiveRowSpan() noexcept
  {
    if (_rareData)
    {
      _rareData->ResetEffectiveRowSpan();
    }
  }

  void AXNodeObject::SetAXColIndexFromRow(int32 index) noexcept
  {
    if (!_rareData && index == -1)
    {
      return;
    }
    EnsureRareData().SetAXColIndexFromRow(index);
  }

  Maybe<uint32> AXNodeObject::AxColumnIndex() const noexcept
  {
    if (!HasCellOrRowRole())
    {
      return null;
    }
    if (auto value = IntegralAttribute(u8"aria-colindex"); value >= 1)
    {
      return static_cast<uint32>(value);
    }
    // "If the set of columns which is present in the DOM is contiguous, and if there are no cells which span
    // more than one row or column in that set, then authors may place aria-colindex on each row, setting the
    // value to the index of the first column of the set" (https://w3c.github.io/aria/#aria-colindex): the
    // row sets its cells' indexes from it.
    if (_rareData && _rareData->AxColIndexFromRow() != -1 && ParentRow())
    {
      return static_cast<uint32>(_rareData->AxColIndexFromRow());
    }
    return null;
  }

  Maybe<uint32> AXNodeObject::AxRowIndex() const noexcept
  {
    if (!HasCellOrRowRole())
    {
      return null;
    }
    // "Authors SHOULD place aria-rowindex on each row. Authors MAY also place aria-rowindex on all of the
    // children or owned elements of each row" (https://w3c.github.io/aria/#aria-rowindex).
    if (auto value = IntegralAttribute(u8"aria-rowindex"); value >= 1)
    {
      return static_cast<uint32>(value);
    }
    if (auto *parentRow = ParentRow())
    {
      return parentRow->AxRowIndex();
    }
    return null;
  }

  DOMString AXNodeObject::AxRowIndexText() const noexcept
  {
    if (HasAttribute(u8"aria-rowindextext"))
    {
      return GetAttribute(u8"aria-rowindextext");
    }
    if (auto *parentRow = IsTableCell() ? ParentRow() : nullptr)
    {
      return parentRow->AxRowIndexText();
    }
    return {};
  }

  DOMString AXNodeObject::AxColumnIndexText() const noexcept
  {
    return GetAttribute(u8"aria-colindextext");
  }

  bool AXNodeObject::IsTableHeaderCell() const noexcept
  {
    auto *element = GetElement();
    auto tagName = HTMLTagNameOf(element);
    if (tagName == TagName::th)
    {
      return true;
    }
    if (tagName == TagName::td)
    {
      // In a well-formed table, the thead is two levels up from the td.
      auto *current = element->ParentNode();
      for (int i = 0; i < 2 && current; ++i)
      {
        if (HTMLTagNameOf(current) == TagName::thead)
        {
          return true;
        }
        current = current->ParentNode();
      }
    }
    return false;
  }

  bool AXNodeObject::IsColumnHeader() const noexcept
  {
    if (Role() == AXRole::ColumnHeader)
    {
      return true;
    }
    auto scope = GetAttribute(u8"scope");
    if (scope == u8"col" || scope == u8"colgroup")
    {
      return true;
    }
    if (scope == u8"row" || scope == u8"rowgroup" || !IsTableHeaderCell())
    {
      return false;
    }

    // HTML doesn't say which a th is without a scope: a th in a thead, or in the first row of a table or
    // tbody, is a column header.
    for (auto *ancestor = GetElement()->ParentNode(); ancestor; ancestor = ancestor->ParentNode())
    {
      auto tagName = HTMLTagNameOf(ancestor);
      if (tagName == TagName::thead)
      {
        return true;
      }
      if (tagName == TagName::tfoot)
      {
        return false;
      }
      if (tagName == TagName::table || tagName == TagName::tbody)
      {
        return !RowIndexRange().first;
      }
    }
    return false;
  }

  bool AXNodeObject::IsRowHeader() const noexcept
  {
    if (Role() == AXRole::RowHeader)
    {
      return true;
    }
    auto scope = GetAttribute(u8"scope");
    if (scope == u8"row" || scope == u8"rowgroup")
    {
      return true;
    }
    if (scope == u8"col" || scope == u8"colgroup" || !IsTableHeaderCell())
    {
      return false;
    }

    // HTML doesn't say which a th is without a scope: a th in the first column of a table, tbody or tfoot
    // (not a thead) is a row header.
    for (auto *ancestor = GetElement()->ParentNode(); ancestor; ancestor = ancestor->ParentNode())
    {
      auto tagName = HTMLTagNameOf(ancestor);
      if (tagName == TagName::tfoot || tagName == TagName::tbody || tagName == TagName::table)
      {
        return !ColumnIndexRange().first;
      }
      if (tagName == TagName::thead)
      {
        return false;
      }
    }
    return false;
  }

  Pair<uint32, uint32> AXNodeObject::RowIndexRange() const noexcept
  {
    EnsureIndexesUpToDate();
    return _rareData ? Pair<uint32, uint32> {_rareData->RowIndex(), _rareData->EffectiveRowSpan()}
                     : Pair<uint32, uint32> {0, 1};
  }

  Pair<uint32, uint32> AXNodeObject::ColumnIndexRange() const noexcept
  {
    EnsureIndexesUpToDate();
    return _rareData ? Pair<uint32, uint32> {_rareData->ColumnIndex(), ColSpan()}
                     : Pair<uint32, uint32> {0, 1};
  }

  void AXNodeObject::EnsureIndexesUpToDate() const noexcept
  {
    if (auto *parentTable = ParentTable())
    {
      parentTable->EnsureCellIndexesUpToDate();
    }
  }

  uint32 AXNodeObject::ColSpan() const noexcept
  {
    if (!IsTableCell())
    {
      return 1;
    }
    // "If colspan is greater than 1000, let it be 1000 instead"
    // (https://html.spec.whatwg.org/multipage/tables.html#attr-tdth-colspan).
    for (auto name : {u8"colspan", u8"aria-colspan"})
    {
      auto span = html::Numbers::ParseInteger(GetAttribute(name));
      if (span.Success() && span.Value >= 1)
      {
        return static_cast<uint32>(std::min<int64>(span.Value, 1'000));
      }
    }
    return 1;
  }

  uint32 AXNodeObject::RowSpan() const noexcept
  {
    if (!IsTableCell())
    {
      return 1;
    }
    // "If aria-rowspan is used on an element for which the host language provides an equivalent attribute,
    // user agents MUST ignore the value of aria-rowspan" (https://w3c.github.io/aria/#aria-rowspan).
    for (auto name : {u8"rowspan", u8"aria-rowspan"})
    {
      auto span = html::Numbers::ParseInteger(GetAttribute(name));
      if (span.Success())
      {
        return span.Value < 0 ? 1 : static_cast<uint32>(std::min<int64>(span.Value, MaxRowSpan));
      }
    }
    return 1;
  }

  LayoutRect AXNodeObject::ElementRect() const noexcept
  {
    if (auto *select = SelectOfOption())
    {
      return BoundsOfOption(*select);
    }
    if (IsRendered())
    {
      auto rect = LayoutRect(EnclosingRectI(RenderedBounds()));
      if (rect.IsEmpty() && !IsWebArea())
      {
        return NonEmptyAncestorBoundingBox();
      }
      // An SVG image's objects are where the image showing it is.
      if (auto *image = AXSVGObject::ImageShowing(*this))
      {
        rect.MoveBy(image->ElementRect().Location());
      }
      return rect;
    }
    // An area's rect is its shape's, in its image.
    if (auto *area = DynamicDowncast<HTMLAreaElement>(GetNode()))
    {
      return area->RectInDocument();
    }
    // A display: contents element covers its children.
    if (auto *element = GetElement(); element && element->HasDisplayContents())
    {
      LayoutRect contentsRect;
      for (const auto &child : const_cast<AXNodeObject *>(this)->Children())
      {
        contentsRect.Unite(child->ElementRect());
      }
      if (!contentsRect.IsEmpty())
      {
        return contentsRect;
      }
    }
    return NonEmptyAncestorBoundingBox();
  }

  RectF AXNodeObject::RenderedBounds() const noexcept
  {
    return RenderedBoundsInDocument(*GetNode());
  }

  bool AXNodeObject::IsRendered() const noexcept
  {
    auto *node = GetNode();
    return node && !SelectOfOption() && web::IsRendered(*node);
  }

  LayoutRect AXNodeObject::NonEmptyAncestorBoundingBox() const noexcept
  {
    // An object with no box of its own gets one at its nearest rendered ancestor's position, as wide as it
    // and about a line of text high, so it's clearly inside that ancestor.
    for (auto *ancestor = ParentObject(); ancestor; ancestor = ancestor->ParentObject())
    {
      if (!ancestor->IsRendered())
      {
        continue;
      }
      auto ancestorRect = ancestor->ElementRect();
      if (ancestorRect.IsEmpty())
      {
        continue;
      }
      return {ancestorRect.Location(),
              LayoutSize(ancestorRect.Width(), LayoutUnit(std::min(10.0f, ancestorRect.Height().ToFloat())))};
    }
    // A non-empty rect at the origin, failing that.
    return {0, 0, 1, 1};
  }

  void AXNodeObject::AddChildren() noexcept
  {
    // If the need to add more children in addition to existing children arises, childrenChanged should have
    // been called, leaving the object with no children.
    krys_debug_assert(!_childrenInitialized);
    _childrenInitialized = true;

    auto *cache = AxObjectCache();
    if (!cache)
    {
      return;
    }

    // An exposed table's children are its caption and rows.
    if (IsExposableTable())
    {
      AddTableChildrenAndCellSlots();
      return;
    }

    if (AddNativeControlChildren())
    {
      _subtreeDirty = false;
      return;
    }

    auto *node = DynamicDowncast<ContainerNode>(GetNode());
    auto *element = DynamicDowncast<Element>(GetNode());

    // ::before and ::after are the first and last children of the element that generates them.
    if (auto *before = element ? element->BeforePseudoElement() : nullptr)
    {
      AddPseudoElement(*before);
    }

    // A list item's marker is its first child (or second, after ::before).
    if (element && IsListItem() && !IsIgnored() && HasListMarker(*element))
    {
      AddPart(AXPartType::ListMarker);
    }

    if (node && !Is<PseudoElement>(*node))
    {
      auto *select = DynamicDowncast<HTMLSelectElement>(*node);
      if (select && Role() == AXRole::ListBox && IsRendered())
      {
        // A list box's children are its options (and option groups), wherever they are.
        for (const auto &item : select->ListItems())
        {
          if (item)
          {
            AddChild(cache->GetOrCreate(*item), DescendIfIgnored::No);
          }
        }
      }
      else
      {
        // The tree comes from the DOM: the node's children in the composed tree.
        for (auto &child : dom::ComposedTreeChildren(*node))
        {
          AddChild(cache->GetOrCreate(child));
        }
      }
    }

    if (auto *after = element ? element->AfterPseudoElement() : nullptr)
    {
      AddPseudoElement(*after);
    }

    if (IsRendered())
    {
      AddImageMapChildren();
      AddRemoteSVGChildren();
    }

    UpdateOwnedChildrenIfNecessary();
    _subtreeDirty = false;

    // A row's aria-colindex gives its cells theirs, counting on from it (whether or not they're owned).
    if (IsExposedTableRow())
    {
      if (auto columnIndex = AxColumnIndex())
      {
        int32 index = 0;
        for (const auto &child : _children)
        {
          if (auto *cell = DynamicDowncast<AXNodeObject>(child.get()); cell && cell->IsTableCell())
          {
            cell->SetAXColIndexFromRow(static_cast<int32>(*columnIndex) + index);
          }
          ++index;
        }
      }
    }

    if (IsRendered())
    {
      UpdateRoleAfterChildrenCreation();
    }
  }

  void AXNodeObject::AddPseudoElement(PseudoElement &pseudoElement) noexcept
  {
    auto *cache = AxObjectCache();
    if (auto *object = cache ? cache->GetOrCreate(pseudoElement) : nullptr)
    {
      // It goes by the content, which may be another than when it was made.
      object->UpdateRole();
      AddChild(object);
    }
  }

  void AXNodeObject::UpdateRoleAfterChildrenCreation() noexcept
  {
    auto role = _role;
    // A menu needs a menu item (or a group of them) to be exposed as a menu
    // (https://w3c.github.io/aria/#menu).
    if (role == AXRole::Menu)
    {
      bool hasMenuItemDescendant = false;
      for (const auto &child : _children)
      {
        if (child->IsMenuItem())
        {
          hasMenuItemDescendant = true;
          break;
        }
        if (child->IsGroup())
        {
          for (const auto &grandchild : child->Children())
          {
            if (grandchild->IsMenuItem())
            {
              hasMenuItemDescendant = true;
              break;
            }
          }
        }
      }
      if (!hasMenuItemDescendant)
      {
        _role = AXRole::Generic;
      }
    }
    // An SVG root with no children is an image.
    if (role == AXRole::SVGRoot && _children.empty())
    {
      _role = AXRole::Image;
    }

    if (IsAccessibilityList())
    {
      UpdateRole();
      return;
    }
    if (role != _role)
    {
      if (auto *cache = AxObjectCache())
      {
        cache->HandleRoleChanged(*this, role);
      }
    }
  }

  void AXNodeObject::AddImageMapChildren() noexcept
  {
    auto *image = DynamicDowncast<HTMLImageElement>(GetNode());
    auto *map = image ? image->AssociatedMapElement() : nullptr;
    auto *cache = AxObjectCache();
    if (!map || !cache)
    {
      return;
    }
    // The map's areas that are links.
    for (auto &node : dom::DescendantRange(*map))
    {
      if (auto *area = DynamicDowncast<HTMLAreaElement>(node); area && css::IsLink(*area))
      {
        AddChild(cache->GetOrCreate(*area));
      }
    }
  }

  AXSVGObject *AXNodeObject::RemoteSVGRoot(bool create) const noexcept
  {
    auto *node = GetNode();
    CachedImage *cachedImage = nullptr;
    if (auto *image = DynamicDowncast<HTMLImageElement>(node))
    {
      cachedImage = image->GetCachedImage();
    }
    else if (auto *input = DynamicDowncast<HTMLInputElement>(node))
    {
      auto *loader = input->ImageLoaderIfExists();
      cachedImage = loader ? loader->Image() : nullptr;
    }
    if (!cachedImage || !cachedImage->HasImage())
    {
      return nullptr;
    }
    auto *svgImage = DynamicDowncast<SVGImage>(cachedImage->GetImage());
    auto root = svgImage ? svgImage->RootElement() : nullptr;
    if (!root || !web::IsRendered(*root))
    {
      return nullptr;
    }
    // The SVG document's objects are in its own cache, as each document's are.
    auto &document = root->NodeDocument();
    auto *cache = create ? document.AxObjectCache() : document.ExistingAXObjectCache();
    if (!cache)
    {
      return nullptr;
    }
    return DynamicDowncast<AXSVGObject>(create ? cache->GetOrCreate(*root) : cache->Get(*root));
  }

  void AXNodeObject::AddRemoteSVGChildren() noexcept
  {
    auto *root = RemoteSVGRoot();
    if (!root)
    {
      return;
    }
    // An SVG image shown by more than one image is the first one's child (WebKit's rule too).
    if (auto *parent = root->RemoteParent(); parent && parent != this)
    {
      return;
    }
    root->SetRemoteParent(this);
    AddChild(root);
  }

  bool AXNodeObject::IsOffScreen() const noexcept
  {
    // An option is wherever its select has it.
    if (SelectOfOption())
    {
      return false;
    }
    auto *node = GetNode();
    auto *view = node && IsRendered() ? node->NodeDocument().View() : nullptr;
    return !view || !IsRenderedIn(*node, LayoutRect(view->VisibleContentRect()));
  }

  AXObject *AXNodeObject::AccessibilityHitTest(const PointI &point) const noexcept
  {
    // Only the page is hit tested, for what's in it.
    auto *document = IsWebArea() ? GetDocument() : nullptr;
    if (!document)
    {
      return nullptr;
    }
    Ref protectedDocument = ShareRef(*document);
    HitTestResult hitTestResult {LayoutPoint(point)};
    (void)document->HitTest(HitTestRequest({HitTestRequest::Type::ReadOnly, HitTestRequest::Type::Active,
                                            HitTestRequest::Type::AccessibilityHitTest}),
                            hitTestResult);
    Node *node = hitTestResult.InnerNode();
    if (!node)
    {
      return nullptr;
    }
    // An option is part of its list box.
    if (auto *option = DynamicDowncast<HTMLOptionElement>(*node))
    {
      node = option->OwnerSelectElement();
    }
    auto *cache = node ? node->NodeDocument().AxObjectCache() : nullptr;
    RefPtr<AXObject> result = ShareRefPtr(cache ? cache->GetOrCreate(*node) : nullptr);
    if (!result)
    {
      return nullptr;
    }
    result->UpdateChildrenIfNecessary();

    // A list box's options have no boxes of their own: the hit one is found from their rows.
    if (result->IsListBox() && layout::ListBoxOf(result->GetElement()))
    {
      for (const auto &child : result->Children())
      {
        if (child->ElementRect().Contains(LayoutPoint(point)))
        {
          return child.get();
        }
      }
      return result.get();
    }

    auto *hit = result->ElementAccessibilityHitTest(point);
    return hit && hit->IsIgnored() ? hit->ParentObjectUnignored() : hit;
  }

  AXObject *AXNodeObject::ElementAccessibilityHitTest(const PointI &point) const noexcept
  {
    // An SVG image's document has no view of its own to hit test (it's drawn at each image's size), so its
    // objects are found by their bounds, which are where the image is: the last child containing the point,
    // as it's drawn on top, then its children.
    if (auto *root = RemoteSVGRoot(); root && root->RemoteParent() == this)
    {
      AXObject *found = root;
      for (bool descended = true; descended;)
      {
        descended = false;
        const auto &children = found->Children();
        for (auto child = children.rbegin(); child != children.rend(); ++child)
        {
          if ((*child)->ElementRect().Contains(LayoutPoint(point)))
          {
            found = child->get();
            descended = true;
            break;
          }
        }
      }
      return found;
    }
    return AXObject::ElementAccessibilityHitTest(point);
  }

  bool AXNodeObject::SetValue(DOMStringView value) noexcept
  {
    RefPtr<Element> element = ShareRefPtr(GetElement());
    if (!element)
    {
      return false;
    }
    // A focused editable element is typed into, replacing what's there.
    auto &document = element->NodeDocument();
    if (document.Frame() && document.FocusedElement() == element && element->ShouldUseInputMethod())
    {
      document.Selection().SelectAll();
      (void)document.GetEditor().InsertText(value, nullptr);
      return true;
    }
    if (auto *input = DynamicDowncast<HTMLInputElement>(*element);
        input && (input->IsTextField() || IsNativeSlider()))
    {
      if (IsNativeSlider() && input->Value() == value)
      {
        return true;
      }
      (void)input->SetValue(value, html::TextFieldEventBehavior::DispatchInputAndChangeEvent);
      return true;
    }
    if (auto *textArea = DynamicDowncast<HTMLTextAreaElement>(*element))
    {
      (void)textArea->SetValue(value, html::TextFieldEventBehavior::DispatchInputAndChangeEvent);
      return true;
    }
    return false;
  }
}
