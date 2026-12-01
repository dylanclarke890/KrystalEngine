/*
 * Copyright (C) 2010-2016 Google, Inc. All rights reserved.
 * Copyright (C) 2011-2023 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY GOOGLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL GOOGLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Html/Parser/TreeBuilder.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Dom/Nodes/Algorithms/DocumentAlgorithms.hpp"
#include "Krystal.Web/Dom/Nodes/Algorithms/ElementAlgorithms.hpp"
#include "Krystal.Web/Dom/Nodes/Comment.hpp"
#include "Krystal.Web/Dom/Nodes/DocumentType.hpp"
#include "Krystal.Web/Dom/Nodes/ElementFactory.hpp"
#include "Krystal.Web/Dom/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/Dom/Nodes/ProcessingInstruction.hpp"
#include "Krystal.Web/Dom/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/Dom/Nodes/Text.hpp"
#include "Krystal.Web/Dom/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Dom/Trees/MutationAlgorithms.hpp"
#include "Krystal.Web/Dom/Trees/TreeQueries.hpp"
#include "Krystal.Web/Html/CustomElements/CustomElementAlgorithms.hpp"
#include "Krystal.Web/Html/CustomElements/CustomElementReactionQueue.hpp"
#include "Krystal.Web/Html/CustomElements/CustomElementRegistry.hpp"
#include "Krystal.Web/Html/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLHtmlElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLMaybeFormAssociatedCustomElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLScriptElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLTableCellElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLTableElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLTableRowElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLTableSectionElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLTemplateElement.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Html/Parser/Token.hpp"
#include "Krystal.Web/Html/Parser/Tokenizer.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Svg/Elements/SVGScriptElement.hpp"

namespace krys::web::html
{
  TreeBuilder::TreeBuilder(Document &document, Tokenizer &tokenizer, Maybe<StackItem> &context) noexcept
      : _document(document), _tokenizer(tokenizer), _context(context)
  {
  }

  void TreeBuilder::ProcessToken(TokenAtom token) noexcept
  {
    // https://html.spec.whatwg.org/multipage/parsing.html#tree-construction-dispatcher
    // As each token is emitted from the tokenizer, the user agent must first flush pending text if the token
    // is not a character token, and then follow the appropriate steps [...].
    if (token.Type() != TokenType::Character)
    {
      FlushPendingText();
    }

    if (_ignoreNextNewline)
    {
      _ignoreNextNewline = false;
      if (token.Type() == TokenType::Character && !token.Characters().empty()
          && token.Characters().front() == u8'\n')
      {
        token._data = token._data.substr(1uz);
        if (token.Characters().empty())
        {
          return;
        }
      }
    }

    if (ShouldProcessAccordingToRulesForHTMLContent(token))
    {
      ProcessAccordingToRulesForHTMLContent(krys::move(token));
    }
    else
    {
      ProcessAccordingToRulesForForeignContent(krys::move(token));
    }
  }

  void TreeBuilder::PushTemplateInsertionMode(InsertionMode mode) noexcept
  {
    _templateInsertionModes.push_back(mode);
  }

  bool TreeBuilder::ShouldProcessAccordingToRulesForHTMLContent(const TokenAtom &token) noexcept
  {
    if (_openElementStack.IsEmpty())
    {
      return true;
    }

    auto &adjustedCurrentNode = AdjustedCurrentNode();
    if (adjustedCurrentNode.NamespaceURI() == infra::namespaces::HTML)
    {
      return true;
    }

    if (IsMathMLTextIntegrationPoint(adjustedCurrentNode))
    {
      if (token.Type() == TokenType::StartTag)
      {
        auto tagName = token.Name();
        if (tagName != u8"mglyph" && tagName != u8"malignmark")
        {
          return true;
        }
      }
      else if (token.Type() == TokenType::Character)
      {
        return true;
      }
    }

    if (adjustedCurrentNode.NamespaceURI() == infra::namespaces::MathML
        && adjustedCurrentNode.LocalName() == u8"annotation-xml" && token.Type() == TokenType::StartTag
        && token.Name() == u8"svg")
    {
      return true;
    }

    if (IsHTMLIntegrationPoint(adjustedCurrentNode)
        && (token.Type() == TokenType::StartTag || token.Type() == TokenType::Character))
    {
      return true;
    }

    if (token.Type() == TokenType::EndOfFile)
    {
      return true;
    }

    return false;
  }

  void TreeBuilder::ProcessAccordingToRulesForHTMLContent(TokenAtom token) noexcept
  {
    switch (_insertionMode)
    {
      case InsertionMode::Initial:            InitialMode(krys::move(token)); break;
      case InsertionMode::BeforeHTML:         BeforeHTMLMode(krys::move(token)); break;
      case InsertionMode::BeforeHead:         BeforeHeadMode(krys::move(token)); break;
      case InsertionMode::InHead:             InHeadMode(krys::move(token)); break;
      case InsertionMode::InHeadNoscript:     InHeadNoscriptMode(krys::move(token)); break;
      case InsertionMode::AfterHead:          AfterHeadMode(krys::move(token)); break;
      case InsertionMode::InBody:             InBodyMode(krys::move(token)); break;
      case InsertionMode::Text:               TextMode(krys::move(token)); break;
      case InsertionMode::InTable:            InTableMode(krys::move(token)); break;
      case InsertionMode::InTableText:        InTableTextMode(krys::move(token)); break;
      case InsertionMode::InCaption:          InCaptionMode(krys::move(token)); break;
      case InsertionMode::InColumnGroup:      InColumnGroupMode(krys::move(token)); break;
      case InsertionMode::InTableBody:        InTableBodyMode(krys::move(token)); break;
      case InsertionMode::InRow:              InRowMode(krys::move(token)); break;
      case InsertionMode::InCell:             InCellMode(krys::move(token)); break;
      case InsertionMode::InTemplate:         InTemplateMode(krys::move(token)); break;
      case InsertionMode::AfterBody:          AfterBodyMode(krys::move(token)); break;
      case InsertionMode::InFrameset:         InFramesetMode(krys::move(token)); break;
      case InsertionMode::AfterFrameset:      AfterFramesetMode(krys::move(token)); break;
      case InsertionMode::AfterAfterBody:     AfterAfterBodyMode(krys::move(token)); break;
      case InsertionMode::AfterAfterFrameset: AfterAfterFramesetMode(krys::move(token)); break;
    }
  }

  void TreeBuilder::ProcessAccordingToRulesForForeignContent(TokenAtom token) noexcept
  {
    auto InvalidTag = [&]()
    {
      ParseError(token);

      while (true)
      {
        auto &currentNode = CurrentNode();
        if (!Is<Element>(currentNode))
        {
          _openElementStack.Pop();
          continue;
        }

        if (!IsMathMLTextIntegrationPoint(currentNode) && !IsHTMLIntegrationPoint(currentNode)
            && currentNode.NamespaceURI() != infra::namespaces::HTML)
        {
          _openElementStack.Pop();
          continue;
        }

        break;
      }

      ProcessAccordingToRulesForHTMLContent(krys::move(token));
    };

    auto ScriptTag = [&]()
    {
      // Pop the current node off the stack of open elements.
      _openElementStack.Pop();

      // (Skipped: there's no scripting, so there's no insertion point, script nesting level or parser pause
      // flag, and the SVG script element isn't processed.)
    };

    switch (token.Type())
    {
      case TokenType::Character:
      {
        if (!InsertLeadingWhitespaceAndNulls(token))
        {
          return;
        }

        InsertCharacters(token.ReleaseCharacters());
        _framesetOk = false;

        return;
      }
      case TokenType::Comment:
      {
        InsertComment(token.Comment());
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token);
        return;
      }
      case TokenType::DOCTYPE:
      {
        ParseError(token);
        return; // ignore the token
      }
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::b:
          case TagName::big:
          case TagName::blockquote:
          case TagName::body:
          case TagName::br:
          case TagName::center:
          case TagName::code:
          case TagName::dd:
          case TagName::div:
          case TagName::dl:
          case TagName::dt:
          case TagName::em:
          case TagName::embed:
          case TagName::h1:
          case TagName::h2:
          case TagName::h3:
          case TagName::h4:
          case TagName::h5:
          case TagName::h6:
          case TagName::head:
          case TagName::hr:
          case TagName::i:
          case TagName::img:
          case TagName::li:
          case TagName::listing:
          case TagName::menu:
          case TagName::meta:
          case TagName::nobr:
          case TagName::ol:
          case TagName::p:
          case TagName::pre:
          case TagName::ruby:
          case TagName::s:
          case TagName::small:
          case TagName::span:
          case TagName::strong:
          case TagName::strike:
          case TagName::sub:
          case TagName::sup:
          case TagName::table:
          case TagName::tt:
          case TagName::u:
          case TagName::ul:
          case TagName::var:
          {
            InvalidTag();
            return;
          }
          case TagName::font:
          {
            if (std::ranges::any_of(token.Attributes(),
                                    [](const auto &attr)
                                    {
                                      return attr.NameView() == u8"color" || attr.NameView() == u8"face"
                                             || attr.NameView() == u8"size";
                                    }))
            {
              InvalidTag();
              return;
            }

            break;
          }
        }

        auto &adjustedCurrentNode = AdjustedCurrentNode();
        if (adjustedCurrentNode.NamespaceURI() == infra::namespaces::MathML)
        {
          AdjustMathMLAttributes(token);
        }
        else if (adjustedCurrentNode.NamespaceURI() == infra::namespaces::SVG)
        {
          constexpr static Array<Array<DOMStringView, 2uz>, 37uz> svgTagNameAdjustments = {
            Array<DOMStringView, 2uz> {u8"altglyph", u8"altGlyph"},
            Array<DOMStringView, 2uz> {u8"altglyphdef", u8"altGlyphDef"},
            Array<DOMStringView, 2uz> {u8"altglyphitem", u8"altGlyphItem"},
            Array<DOMStringView, 2uz> {u8"animatecolor", u8"animateColor"},
            Array<DOMStringView, 2uz> {u8"animatemotion", u8"animateMotion"},
            Array<DOMStringView, 2uz> {u8"animatetransform", u8"animateTransform"},
            Array<DOMStringView, 2uz> {u8"clippath", u8"clipPath"},
            Array<DOMStringView, 2uz> {u8"feblend", u8"feBlend"},
            Array<DOMStringView, 2uz> {u8"fecolormatrix", u8"feColorMatrix"},
            Array<DOMStringView, 2uz> {u8"fecomponenttransfer", u8"feComponentTransfer"},
            Array<DOMStringView, 2uz> {u8"fecomposite", u8"feComposite"},
            Array<DOMStringView, 2uz> {u8"feconvolvematrix", u8"feConvolveMatrix"},
            Array<DOMStringView, 2uz> {u8"fediffuselighting", u8"feDiffuseLighting"},
            Array<DOMStringView, 2uz> {u8"fedisplacementmap", u8"feDisplacementMap"},
            Array<DOMStringView, 2uz> {u8"fedistantlight", u8"feDistantLight"},
            Array<DOMStringView, 2uz> {u8"fedropshadow", u8"feDropShadow"},
            Array<DOMStringView, 2uz> {u8"feflood", u8"feFlood"},
            Array<DOMStringView, 2uz> {u8"fefunca", u8"feFuncA"},
            Array<DOMStringView, 2uz> {u8"fefuncb", u8"feFuncB"},
            Array<DOMStringView, 2uz> {u8"fefuncg", u8"feFuncG"},
            Array<DOMStringView, 2uz> {u8"fefuncr", u8"feFuncR"},
            Array<DOMStringView, 2uz> {u8"fegaussianblur", u8"feGaussianBlur"},
            Array<DOMStringView, 2uz> {u8"feimage", u8"feImage"},
            Array<DOMStringView, 2uz> {u8"femerge", u8"feMerge"},
            Array<DOMStringView, 2uz> {u8"femergenode", u8"feMergeNode"},
            Array<DOMStringView, 2uz> {u8"femorphology", u8"feMorphology"},
            Array<DOMStringView, 2uz> {u8"feoffset", u8"feOffset"},
            Array<DOMStringView, 2uz> {u8"fepointlight", u8"fePointLight"},
            Array<DOMStringView, 2uz> {u8"fespecularlighting", u8"feSpecularLighting"},
            Array<DOMStringView, 2uz> {u8"fespotlight", u8"feSpotLight"},
            Array<DOMStringView, 2uz> {u8"fetile", u8"feTile"},
            Array<DOMStringView, 2uz> {u8"feturbulence", u8"feTurbulence"},
            Array<DOMStringView, 2uz> {u8"foreignobject", u8"foreignObject"},
            Array<DOMStringView, 2uz> {u8"glyphref", u8"glyphRef"},
            Array<DOMStringView, 2uz> {u8"lineargradient", u8"linearGradient"},
            Array<DOMStringView, 2uz> {u8"radialgradient", u8"radialGradient"},
            Array<DOMStringView, 2uz> {u8"textpath", u8"textPath"},
          };

          auto adjustedNameIt =
            std::find_if(svgTagNameAdjustments.begin(), svgTagNameAdjustments.end(),
                         [&](const auto &pair) { return pair[0] == token.Name().View(); });
          if (adjustedNameIt != svgTagNameAdjustments.end())
          {
            token._name = DOMStringAtom((*adjustedNameIt)[1]);
          }

          AdjustSVGAttributes(token);
        }

        AdjustForeignAttributes(token);
        InsertForeignElement(token, adjustedCurrentNode.NamespaceURI(), false);

        if (token.IsSelfClosing())
        {
          auto &newCurrentNode = _openElementStack.Bottom();
          if (newCurrentNode.TagName() == TagName::script && newCurrentNode.Namespace() == Namespace::SVG)
          {
            token.AcknowledgeSelfClosingTag();
            ScriptTag();
            return;
          }

          _openElementStack.Pop();
          token.AcknowledgeSelfClosingTag();
          return;
        }

        break;
      }
      case TokenType::EndTag:
      {
        if (token.Name() == u8"br" || token.Name() == u8"p")
        {
          InvalidTag();
          return;
        }

        if (token.Name() == u8"script" && Is<SVGScriptElement>(CurrentNode()))
        {
          ScriptTag();
          return;
        }

        // Any other end tag:
        // 1. Initialize node to be the current node (the bottommost node of the stack).
        auto nodeIt = _openElementStack.rbegin();

        // 2. If node's tag name, converted to ASCII lowercase, is not the same as the tag name of the token,
        //    then this is a parse error.
        if (!infra::StringAlgorithms::ASCIICaseInsensitiveMatch(nodeIt->Element().LocalName().View(),
                                                                token.Name().View()))
        {
          ParseError(token);
        }

        while (true)
        {
          // 3. Loop: If node is the topmost element in the stack of open elements, then return.
          if (&nodeIt->Element() == &_openElementStack.Top().Element())
          {
            return;
          }

          // 4. If node's tag name, converted to ASCII lowercase, is the same as the tag name of the token,
          //    repeatedly pop the current node off the stack of open elements until node has been popped, and
          //    then return.
          if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(nodeIt->Element().LocalName().View(),
                                                                 token.Name().View()))
          {
            _openElementStack.PopUntilPopped(nodeIt->Element());
            return;
          }

          // 5. Set node to the previous entry in the stack of open elements.
          ++nodeIt;

          // 6. If node is not an element in the HTML namespace, return to the step labeled loop.
          if (nodeIt->Element().NamespaceURI() != infra::namespaces::HTML)
          {
            continue;
          }

          // 7. Otherwise, process the token according to the rules given in the section corresponding to the
          //    current insertion mode in HTML content.
          ProcessAccordingToRulesForHTMLContent(krys::move(token));
          return;
        }
      }
    }
  }

  Element &TreeBuilder::CurrentNode() noexcept
  {
    return _openElementStack.Bottom().Element();
  }

  Element &TreeBuilder::AdjustedCurrentNode() noexcept
  {
    if (_context.has_value() && _openElementStack.Size() == 1uz)
    {
      return _context->Element();
    }

    return CurrentNode();
  }

  void TreeBuilder::ParseError(const TokenAtom &token) noexcept
  {
    // Parse errors aren't reported (see DIFFERENCES.md).
    (void)token;
  }

#pragma region InsertionMode Algorithms

  void TreeBuilder::ResetInsertionModeAppropriately() noexcept
  {
    // 1. Let last be false.
    bool last = false;

    // 2. Let node be the last node in the stack of open elements.
    auto *stackElement = &_openElementStack.Bottom();
    auto *node = &stackElement->Element();

    while (true)
    {
      // 3. Loop: If node is the first node in the stack of open elements, then set last to true, and, if the
      //    parser's fragment context element is non-null, then set node to that element.
      if (node == &_openElementStack.Top().Element())
      {
        last = true;

        if (_context.has_value())
        {
          stackElement = &*_context;
          node = &_context->Element();
        }
      }

      if (stackElement->Namespace() == Namespace::HTML)
      {
        switch (stackElement->TagName())
        {
          // 4. If node is a td or th element and last is false, then switch the insertion mode to "in cell"
          //    and return.
          case TagName::td:
          case TagName::th:
          {
            if (!last)
            {
              _insertionMode = InsertionMode::InCell;
              return;
            }

            break;
          }
          // 5. If node is a tr element, then switch the insertion mode to "in row" and return.
          case TagName::tr:
          {
            _insertionMode = InsertionMode::InRow;
            return;
          }
          // 6. If node is a tbody, thead, or tfoot element, then switch the insertion mode to "in table body"
          //    and return.
          case TagName::tbody:
          case TagName::thead:
          case TagName::tfoot:
          {
            _insertionMode = InsertionMode::InTableBody;
            return;
          }
          // 7. If node is a caption element, then switch the insertion mode to "in caption" and return.
          case TagName::caption:
          {
            _insertionMode = InsertionMode::InCaption;
            return;
          }
          // 8. If node is a colgroup element, then switch the insertion mode to "in column group" and return.
          case TagName::colgroup:
          {
            _insertionMode = InsertionMode::InColumnGroup;
            return;
          }
          // 9. If node is a table element, then switch the insertion mode to "in table" and return.
          case TagName::table:
          {
            _insertionMode = InsertionMode::InTable;
            return;
          }
          // 10. If node is a template element, then switch the insertion mode to the current template
          //     insertion mode and return.
          case TagName::template_:
          {
            _insertionMode = CurrentTemplateInsertionMode();
            return;
          }
          // 11. If node is a head element and last is false, then switch the insertion mode to "in head" and
          //     return.
          case TagName::head:
          {
            if (!last)
            {
              _insertionMode = InsertionMode::InHead;
              return;
            }

            break;
          }
          // 12. If node is a body element, then switch the insertion mode to "in body" and return.
          case TagName::body:
          {
            _insertionMode = InsertionMode::InBody;
            return;
          }
          // 13. If node is a frameset element, then switch the insertion mode to "in frameset" and return.
          case TagName::frameset:
          {
            _insertionMode = InsertionMode::InFrameset;
            return;
          }
          // 14. If node is an html element, run these substeps:
          case TagName::html:
          {
            // 14a. If the head element pointer is null, switch the insertion mode to "before head" and
            // return.
            if (_head == nullptr)
            {
              _insertionMode = InsertionMode::BeforeHead;
            }
            // 14b. Otherwise, the head element pointer is not null, switch the insertion mode to "after head"
            //      and return.
            else
            {
              _insertionMode = InsertionMode::AfterHead;
            }
            return;
          }
        }
      }

      // 15. If last is true, then switch the insertion mode to "in body" and return.
      if (last)
      {
        _insertionMode = InsertionMode::InBody;
        return;
      }

      // 16. Let node now be the node before node in the stack of open elements.
      // 17. Return to the step labeled loop.
      stackElement = _openElementStack.EntryBefore(*node);
      krys_debug_assert(stackElement != nullptr);

      node = &stackElement->Element();
    }
  }

  InsertionMode TreeBuilder::CurrentTemplateInsertionMode() const noexcept
  {
    krys_debug_assert(!_templateInsertionModes.empty());
    return _templateInsertionModes.back();
  }

  void TreeBuilder::InitialMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Character:
      {
        if (SkipLeadingWhitespace(token))
        {
          break; // Reprocess remaining characters in the BeforeHTML insertion mode.
        }

        return;
      }
      case TokenType::Comment:
      {
        AppendCommentToDocument(token.Comment());
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token, InsertionLocation {&_document, nullptr});
        return;
      }
      case TokenType::DOCTYPE:
      {
        auto &docTypeData = *token.DOCTYPEData();

        auto name = token.Name().ToString();
        if (name != u8"html")
        {
          ParseError(token);
        }

        auto publicIdentifier =
          DOMString(docTypeData.PublicIdentifier.begin(), docTypeData.PublicIdentifier.end());
        if (docTypeData.HasPublicIdentifier && !publicIdentifier.empty())
        {
          ParseError(token);
        }

        auto systemIdentifier =
          DOMString(docTypeData.SystemIdentifier.begin(), docTypeData.SystemIdentifier.end());
        if (docTypeData.HasSystemIdentifier && !systemIdentifier.empty()
            && systemIdentifier != u8"about:legacy-compat")
        {
          ParseError(token);
        }

        auto doctype =
          _document.Implementation().CreateDocumentType(name, publicIdentifier, systemIdentifier);
        if (!doctype.HasException())
        {
          _document.AppendChild(**doctype);
        }

        if (!dom::DocumentAlgorithms::IsIFrameSrcdocDocument(_document)
            && !_document._parserCannotChangeTheMode)
        {
          if (IsQuirksModeDOCTYPE(token))
          {
            _document.SetQuirksMode(dom::QuirksMode::Quirks);
          }
          else if (IsLimitedQuirksModeDOCTYPE(token))
          {
            _document.SetQuirksMode(dom::QuirksMode::LimitedQuirks);
          }
        }

        _insertionMode = InsertionMode::BeforeHTML;
        return;
      }
    }

    if (!dom::DocumentAlgorithms::IsIFrameSrcdocDocument(_document))
    {
      ParseError(token);
    }

    if (!_document._parserCannotChangeTheMode)
    {
      _document.SetQuirksMode(dom::QuirksMode::Quirks);
    }

    _insertionMode = InsertionMode::BeforeHTML;
    BeforeHTMLMode(krys::move(token));
  }

  void TreeBuilder::BeforeHTMLMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::DOCTYPE:
      {
        ParseError(token);
        return; // ignore the token
      }
      case TokenType::Comment:
      {
        AppendCommentToDocument(token.Comment());
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token, InsertionLocation {&_document, nullptr});
        return;
      }
      case TokenType::Character:
      {
        if (SkipLeadingWhitespace(token))
        {
          break; // Reprocess remaining characters in the BeforeHead insertion mode.
        }

        return;
      }
      case TokenType::StartTag:
      {
        if (token.Name() == u8"html")
        {
          auto html = CreateElement(token.Name(), infra::namespaces::HTML, token.Attributes(), _document);
          _document.AppendChild(*html);
          _openElementStack.Push({TagName::html, Namespace::HTML, *html, krys::move(token.Attributes())});

          _insertionMode = InsertionMode::BeforeHead;
          return;
        }

        break;
      }
      case TokenType::EndTag:
      {
        if (token.Name() == u8"head" || token.Name() == u8"body" || token.Name() == u8"html"
            || token.Name() == u8"br")
        {
          break;
        }

        ParseError(token);
        return; // ignore the token
      }
    }

    auto html = dom::ElementFactory::Create(
      _document, QualifiedName(infra::namespaces::HTML, null, u8"html", TagName::html, Namespace::HTML));
    _document.AppendChild(*html);
    _openElementStack.Push({TagName::html, Namespace::HTML, *html, {}});

    _insertionMode = InsertionMode::BeforeHead;
    BeforeHeadMode(krys::move(token));
  }

  void TreeBuilder::BeforeHeadMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Character:
      {
        if (SkipLeadingWhitespace(token))
        {
          break; // Reprocess remaining characters in the InHead insertion mode.
        }

        return;
      }
      case TokenType::Comment:
      {
        InsertComment(token.Comment());
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token);
        return;
      }
      case TokenType::DOCTYPE:
      {
        ParseError(token);
        return; // ignore the token
      }
      case TokenType::StartTag:
      {
        if (token.Name() == u8"html")
        {
          // Process the token using the rules for the "in body" insertion mode.
          InBodyMode(krys::move(token));
          return;
        }

        if (token.Name() == u8"head")
        {
          _head = Downcast<HTMLHeadElement>(InsertHTMLElement(token));
          _insertionMode = InsertionMode::InHead;
          return;
        }

        break;
      }
      case TokenType::EndTag:
      {
        if (token.Name() == u8"head" || token.Name() == u8"body" || token.Name() == u8"html"
            || token.Name() == u8"br")
        {
          break;
        }

        ParseError(token);
        return; // ignore the token
      }
    }

    _head = Downcast<HTMLHeadElement>(dom::ElementFactory::Create(
      _document, QualifiedName(infra::namespaces::HTML, null, u8"head", TagName::head, Namespace::HTML)));
    InsertElementAtAdjustedInsertionLocation(*_head);
    _openElementStack.Push({TagName::head, Namespace::HTML, *_head, {}});

    _insertionMode = InsertionMode::InHead;
    InHeadMode(krys::move(token));
  }

  void TreeBuilder::InHeadMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Character:
      {
        if (InsertLeadingWhitespace(token))
        {
          break; // Reprocess remaining characters in the AfterHead insertion mode.
        }

        return;
      }
      case TokenType::Comment:
      {
        InsertComment(token.Comment());
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token);
        return;
      }
      case TokenType::DOCTYPE:
      {
        ParseError(token);
        return; // ignore the token
      }
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::html:
          {
            InBodyMode(krys::move(token));
            return;
          }
          // NOLINTBEGIN(bugprone-branch-clone): meta has its own (skipped) steps.
          case TagName::base:
          case TagName::basefont:
          case TagName::bgsound:
          case TagName::link:
          {
            InsertHTMLElement(token);
            _openElementStack.Pop();
            token.AcknowledgeSelfClosingTag();
            return;
          }
          case TagName::meta:
          {
            InsertHTMLElement(token);
            _openElementStack.Pop();
            token.AcknowledgeSelfClosingTag();

            // If the active speculative HTML parser is null:
            // If the element has a charset attribute, and getting an encoding from its value results in an
            // encoding, and the confidence is currently tentative, then change the encoding to the resulting
            // encoding.
            // Otherwise, if the element has an http-equiv attribute whose value is an ASCII case-insensitive
            // match for "Content-Type", and the element has a content attribute, and applying the algorithm
            // for extracting a character encoding from a meta element to that attribute's value returns an
            // encoding, and the confidence is currently tentative, then change the encoding to the extracted
            // encoding.
            // (Skipped: documents are UTF-8 only; see DIFFERENCES.md.)

            return;
          }
          // NOLINTEND(bugprone-branch-clone)
          case TagName::title:
          {
            ParseGenericRCDATATextElement(krys::move(token));
            return;
          }
          case TagName::noscript:
          {
            if (_scriptingMode == ParserScriptingMode::Disabled)
            {
              InsertHTMLElement(token);
              _insertionMode = InsertionMode::InHeadNoscript;
            }
            else
            {
              ParseGenericRawTextElement(krys::move(token));
            }
            return;
          }
          case TagName::noframes:
          case TagName::style:
          {
            ParseGenericRawTextElement(krys::move(token));
            return;
          }
          case TagName::script:
          {
            // 1. Create an element for the token in the HTML namespace, with the intended parent being the
            //    target parent of the appropriate place for inserting a node.
            auto adjustedInsertionLocation = AppropriatePlaceToInsertNode();

            auto element = CreateElement(token.Name(), infra::namespaces::HTML, token.Attributes(),
                                         *adjustedInsertionLocation.Parent);
            auto &script = Downcast<HTMLScriptElement>(*element);

            // 2. Set the element's parser document to the Document.
            script._parserDocument = &_document;

            // 3. Set the element's intended document to the parser's script target document if it is
            //    non-null; otherwise the Document.
            // (Skipped: scripts don't run, so they have no intended document.)

            // 4. Set the element's force async to false.
            script._forceAsync = false;

            // 5. If the parser's script target document is the Document, then set the element's already
            //    started to true. (fragment case)
            // (A fragment parser whose scripts don't run (Inert) targets its own Document.)
            if (_scriptingMode == ParserScriptingMode::Inert)
            {
              script._alreadyStarted = true;
            }

            // 6. If the parser was invoked via the document.write() or document.writeln() methods, then
            //    optionally set the script element's already started to true.
            // (Skipped: there's no document.write().)

            // 7. Insert an element at the adjusted insertion location with the newly created element.
            InsertElementAtAdjustedInsertionLocation(script, adjustedInsertionLocation);

            // 8. Push the newly created element onto the stack of open elements so that it is the new
            //    current node.
            _openElementStack.Push(
              {TagName::script, Namespace::HTML, script, krys::move(token.Attributes())});

            // 9. Switch the tokenizer to the script data state.
            _tokenizer.State(TokenizerState::ScriptData);

            // 10. Set the original insertion mode to the current insertion mode.
            _originalInsertionMode = _insertionMode;

            // 11. Switch the insertion mode to "text".
            _insertionMode = InsertionMode::Text;
            return;
          }
          case TagName::template_:
          {
            InsertTemplateElement(token);
            return;
          }
          case TagName::head:
          {
            ParseError(token);
            return; // ignore the token
          }
        }

        break;
      }
      case TokenType::EndTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::head:
          {
            _openElementStack.Pop();
            _insertionMode = InsertionMode::AfterHead;
            return;
          }
          case TagName::body:
          case TagName::html:
          case TagName::br:
          {
            break; // treat as "anything else"
          }
          case TagName::template_:
          {
            if (!_openElementStack.ContainsTemplateElement())
            {
              ParseError(token);
              return; // ignore the token
            }

            // 1. Generate all implied end tags thoroughly.
            _openElementStack.GenerateImpliedEndTagsThoroughly();

            // 2. If the current node is not a template element, then this is a parse error.
            auto &currentNode = _openElementStack.Bottom();
            if (!(currentNode.Namespace() == Namespace::HTML && currentNode.TagName() == TagName::template_))
            {
              ParseError(token);
            }

            // 3. Let template be the last template element in the stack of open elements.
            // 4. If template's insertion target is not null and the parser's fragment parser abort requested
            //    is false:
            // (There's no fragment parser abort requested, as HTML isn't streamed.)
            auto templateIt = std::ranges::find_if(_openElementStack.rbegin(), _openElementStack.rend(),
                                                   [](const StackItem &item)
                                                   { return Is<HTMLTemplateElement>(item.Element()); });
            krys_debug_assert(templateIt != _openElementStack.rend());
            auto &templateElement = Downcast<HTMLTemplateElement>(templateIt->Element());
            if (templateElement.InsertionTarget())
            {
              // 4a. Let start be template's insertion start marker.
              // 4b. Let end be template's insertion end marker.
              // 4c. Assert: start is not null.
              Ref<Node> start = ShareRef(*templateElement.InsertionStartMarker());
              RefPtr<Node> end = ShareRefPtr(templateElement.InsertionEndMarker());

              // 4d. If start's parent is not null, then remove start.
              if (start->ParentNode())
              {
                (void)dom::MutationAlgorithms::Remove(*start);
              }

              // 4e. If end is not null and end's parent is not null, then remove end.
              if (end && end->ParentNode())
              {
                (void)dom::MutationAlgorithms::Remove(*end);
              }

              // 4f. Set template's insertion target to null.
              // 4g. Set template's insertion start marker to null.
              // 4h. Set template's insertion end marker to null.
              templateElement.ClearInsertionTarget();
            }

            // 5. Repeatedly pop the current node off the stack of open elements until a template element has
            //    been popped.
            _openElementStack.PopUntilPopped(TagName::template_, Namespace::HTML);

            // 6. Clear the list of active formatting elements up to the last marker.
            _activeFormattingElements.ClearUpToLastMarker();

            // 7. Pop the current template insertion mode off the stack of template insertion modes.
            _templateInsertionModes.pop_back();

            // 8. Reset the insertion mode appropriately.
            ResetInsertionModeAppropriately();

            return;
          }
          default:
          {
            ParseError(token);
            return; // ignore the token
          }
        }
      }
    }

    _openElementStack.Pop();
    _insertionMode = InsertionMode::AfterHead;
    AfterHeadMode(krys::move(token));
  }

  void TreeBuilder::InHeadNoscriptMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::DOCTYPE:
      {
        ParseError(token);
        return; // ignore the token
      }
      case TokenType::Character:
      {
        if (InsertLeadingWhitespace(token))
        {
          break; // Reprocess remaining characters in the InHead insertion mode.
        }

        return;
      }
      case TokenType::Comment:
      case TokenType::ProcessingInstruction:
      {
        InHeadMode(krys::move(token));
        return;
      }
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::html:
          {
            InBodyMode(krys::move(token));
            return;
          }
          case TagName::basefont:
          case TagName::bgsound:
          case TagName::link:
          case TagName::meta:
          case TagName::noframes:
          case TagName::style:
          {
            InHeadMode(krys::move(token));
            return;
          }
          case TagName::head:
          case TagName::noscript:
          {
            ParseError(token);
            return; // ignore the token
          }
        }

        break;
      }
      case TokenType::EndTag:
      {
        if (token.Name() == u8"noscript")
        {
          _openElementStack.Pop();
          _insertionMode = InsertionMode::InHead;
          return;
        }

        if (token.Name() == u8"br")
        {
          break;
        }

        ParseError(token);
        return; // ignore the token
      }
    }

    ParseError(token);
    _openElementStack.Pop();
    _insertionMode = InsertionMode::InHead;
    InHeadMode(krys::move(token));
  }

  void TreeBuilder::AfterHeadMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Character:
      {
        if (InsertLeadingWhitespace(token))
        {
          break; // Reprocess remaining characters in the InBody insertion mode.
        }

        return;
      }
      case TokenType::Comment:
      {
        InsertComment(token.Comment());
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token);
        return;
      }
      case TokenType::DOCTYPE:
      {
        ParseError(token);
        return; // ignore the token
      }
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::html:
          {
            InBodyMode(krys::move(token));
            return;
          }
          case TagName::body:
          {
            InsertHTMLElement(token);
            _framesetOk = false;

            _insertionMode = InsertionMode::InBody;
            return;
          }
          case TagName::frameset:
          {
            InsertHTMLElement(token);

            _insertionMode = InsertionMode::InFrameset;
            return;
          }
          case TagName::base:
          case TagName::basefont:
          case TagName::bgsound:
          case TagName::link:
          case TagName::meta:
          case TagName::noframes:
          case TagName::script:
          case TagName::style:
          case TagName::template_:
          case TagName::title:
          {
            // 1. Parse error.
            ParseError(token);

            // 2. Push the node pointed to by the head element pointer onto the stack of open elements.
            _openElementStack.Push({TagName::head, Namespace::HTML, *_head, {}});

            // 3. Process the token using the rules for the "in head" insertion mode.
            InHeadMode(krys::move(token));

            // 4. Remove the node pointed to by the head element pointer from the stack of open elements. (It
            //    might not be the current node at this point.)
            _openElementStack.Remove(*_head);

            return;
          }
          case TagName::head:
          {
            ParseError(token);
            return; // ignore the token
          }
        }
        break;
      }
      case TokenType::EndTag:
      {
        if (token.Name() == u8"template")
        {
          InHeadMode(krys::move(token));
          return;
        }

        if (token.Name() == u8"body" || token.Name() == u8"html" || token.Name() == u8"br")
        {
          break;
        }

        ParseError(token);
        return; // ignore the token
      }
    }

    auto body = dom::ElementFactory::Create(
      _document, QualifiedName(infra::namespaces::HTML, null, u8"body", TagName::body, Namespace::HTML));
    InsertElementAtAdjustedInsertionLocation(*body);
    _openElementStack.Push({TagName::body, Namespace::HTML, *body, {}});

    _framesetOk = true;
    _insertionMode = InsertionMode::InBody;
    InBodyMode(krys::move(token));
  }

  void TreeBuilder::InBodyMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Character:
      {
        if (!RemoveNulls(token))
        {
          return;
        }

        ReconstructActiveFormattingElements();

        if (!InsertLeadingWhitespace(token))
        {
          return;
        }

        InsertCharacters(token.ReleaseCharacters());
        _framesetOk = false;

        return;
      }
      case TokenType::Comment:
      {
        InsertComment(token.Comment());
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token);
        return;
      }
      case TokenType::DOCTYPE:
      {
        ParseError(token);
        return; // ignore the token
      }
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::html:
          {
            ParseError(token);

            if (_openElementStack.ContainsTemplateElement())
            {
              return; // ignore the token
            }

            // 1. Let htmlElement be the top element of the stack of open elements.
            // 2. For each attribute on the token: [...] if htmlElement does not have an attribute whose name
            //    is attribute's name, then add attribute's name and its corresponding value to htmlElement.
            krys_debug_assert(Is<HTMLHtmlElement>(_openElementStack.Top().Element()));
            MergeAttributes(_openElementStack.Top().Element(), token.Attributes());
            return;
          }
          case TagName::base:
          case TagName::basefont:
          case TagName::bgsound:
          case TagName::link:
          case TagName::meta:
          case TagName::noframes:
          case TagName::script:
          case TagName::style:
          case TagName::template_:
          case TagName::title:
          {
            InHeadMode(krys::move(token));
            return;
          }
          case TagName::body:
          {
            ParseError(token);

            if (_openElementStack.Size() <= 1 || _openElementStack[1].TagName() != TagName::body
                || _openElementStack.ContainsTemplateElement())
            {
              return; // ignore the token
            }

            // 1. Set the frameset-ok flag to "not ok".
            _framesetOk = false;

            // 2. Let bodyElement be the body element (the second element) on the stack of open elements.
            // 3. For each attribute on the token: [...] if bodyElement does not have an attribute whose name
            //    is attribute's name, then add attribute's name and its corresponding value to bodyElement.
            krys_debug_assert(Is<HTMLBodyElement>(_openElementStack[1].Element()));
            MergeAttributes(_openElementStack[1].Element(), token.Attributes());
            return;
          }
          case TagName::frameset:
          {
            ParseError(token);

            if (_openElementStack.Size() <= 1 || _openElementStack[1].TagName() != TagName::body
                || _openElementStack.ContainsTemplateElement())
            {
              return; // ignore the token
            }

            if (!_framesetOk)
            {
              return; // ignore the token
            }

            auto &bodyElement = Downcast<HTMLBodyElement>(_openElementStack[1].Element());
            (void)dom::MutationAlgorithms::Remove(bodyElement);
            _openElementStack.PopUntil(_openElementStack.Top().Element());
            InsertHTMLElement(token);

            _insertionMode = InsertionMode::InFrameset;
            return;
          }
          case TagName::address:
          case TagName::article:
          case TagName::aside:
          case TagName::blockquote:
          case TagName::center:
          case TagName::details:
          case TagName::dialog:
          case TagName::dir:
          case TagName::div:
          case TagName::dl:
          case TagName::fieldset:
          case TagName::figcaption:
          case TagName::figure:
          case TagName::footer:
          case TagName::header:
          case TagName::hgroup:
          case TagName::main:
          case TagName::menu:
          case TagName::nav:
          case TagName::ol:
          case TagName::p:
          case TagName::search:
          case TagName::section:
          case TagName::summary:
          case TagName::ul:
          {
            if (_openElementStack.HasElementInButtonScope(TagName::p))
            {
              ClosePElement(token);
            }

            InsertHTMLElement(token);
            return;
          }
          case TagName::h1:
          case TagName::h2:
          case TagName::h3:
          case TagName::h4:
          case TagName::h5:
          case TagName::h6:
          {
            if (_openElementStack.HasElementInButtonScope(TagName::p))
            {
              ClosePElement(token);
            }

            auto &currentNode = _openElementStack.Bottom();
            switch (currentNode.TagName())
            {
              case TagName::h1:
              case TagName::h2:
              case TagName::h3:
              case TagName::h4:
              case TagName::h5:
              case TagName::h6:
              {
                ParseError(token);
                _openElementStack.Pop();
                break;
              }
            }

            InsertHTMLElement(token);
            return;
          }
          case TagName::pre:
          case TagName::listing:
          {
            if (_openElementStack.HasElementInButtonScope(TagName::p))
            {
              ClosePElement(token);
            }

            InsertHTMLElement(token);

            _ignoreNextNewline = true;
            _framesetOk = false;
            return;
          }
          case TagName::form:
          {
            auto containsTemplateElement = _openElementStack.ContainsTemplateElement();
            if (_form != nullptr && !containsTemplateElement)
            {
              ParseError(token);
              return; // ignore the token
            }

            if (_openElementStack.HasElementInButtonScope(TagName::p))
            {
              ClosePElement(token);
            }

            auto element = InsertHTMLElement(token);
            if (!containsTemplateElement)
            {
              _form = Downcast<HTMLFormElement>(krys::move(element));
            }

            return;
          }
          case TagName::li:
          {
            _framesetOk = false;

            for (auto nodeIt = _openElementStack.rbegin(); nodeIt != _openElementStack.rend(); ++nodeIt)
            {
              auto &node = *nodeIt;

              if (node.TagName() == TagName::li)
              {
                _openElementStack.GenerateImpliedEndTags(TagName::li);

                if (_openElementStack.Bottom().TagName() != TagName::li)
                {
                  ParseError(token);
                }

                _openElementStack.PopUntilPopped(TagName::li, Namespace::HTML);
                break;
              }

              if (IsSpecialElement(node.TagName(), node.Namespace()) && node.TagName() != TagName::address
                  && node.TagName() != TagName::div && node.TagName() != TagName::p)
              {
                break;
              }
            }

            if (_openElementStack.HasElementInButtonScope(TagName::p))
            {
              ClosePElement(token);
            }

            InsertHTMLElement(token);
            return;
          }
          case TagName::dd:
          case TagName::dt:
          {
            _framesetOk = false;

            for (auto nodeIt = _openElementStack.rbegin(); nodeIt != _openElementStack.rend(); ++nodeIt)
            {
              auto &node = *nodeIt;

              if (node.TagName() == TagName::dd)
              {
                _openElementStack.GenerateImpliedEndTags(TagName::dd);

                if (_openElementStack.Bottom().TagName() != TagName::dd)
                {
                  ParseError(token);
                }

                _openElementStack.PopUntilPopped(TagName::dd, Namespace::HTML);
                break;
              }

              if (node.TagName() == TagName::dt)
              {
                _openElementStack.GenerateImpliedEndTags(TagName::dt);

                if (_openElementStack.Bottom().TagName() != TagName::dt)
                {
                  ParseError(token);
                }

                _openElementStack.PopUntilPopped(TagName::dt, Namespace::HTML);
                break;
              }

              if (IsSpecialElement(node.TagName(), node.Namespace()) && node.TagName() != TagName::address
                  && node.TagName() != TagName::div && node.TagName() != TagName::p)
              {
                break;
              }
            }

            if (_openElementStack.HasElementInButtonScope(TagName::p))
            {
              ClosePElement(token);
            }

            InsertHTMLElement(token);
            return;
          }
          case TagName::plaintext:
          {
            if (_openElementStack.HasElementInButtonScope(TagName::p))
            {
              ClosePElement(token);
            }

            InsertHTMLElement(token);

            _tokenizer.State(TokenizerState::PLAINTEXT);
            return;
          }
          case TagName::button:
          {
            if (_openElementStack.HasElementInButtonScope(TagName::button))
            {
              ParseError(token);
              _openElementStack.GenerateImpliedEndTags();
              _openElementStack.PopUntilPopped(TagName::button, Namespace::HTML);
            }

            ReconstructActiveFormattingElements();
            InsertHTMLElement(token);

            _framesetOk = false;

            return;
          }
          case TagName::a:
          {
            // If an a element is in the formatting list between the end and the last marker, this is a
            // parse error; run the adoption agency algorithm, then remove that element from the list and
            // stack of open elements if the adoption agency algorithm didn't already remove it.
            if (auto *existing = _activeFormattingElements.FindFromLastMarker(TagName::a, Namespace::HTML))
            {
              ParseError(token);

              // Stack item might be removed by AAA so we need to keep a reference to the node here.
              auto &existingNode = existing->Element();

              RunAdoptionAgency(token);

              _activeFormattingElements.Remove(existingNode);
              _openElementStack.Remove(existingNode);
            }

            ReconstructActiveFormattingElements();
            InsertHTMLElement(token);

            auto &a = _openElementStack.Bottom();
            _activeFormattingElements.PushElement(
              StackItem(a.TagName(), a.Namespace(), a.Element(), a.Attributes()));

            return;
          }
          case TagName::b:
          case TagName::big:
          case TagName::code:
          case TagName::em:
          case TagName::font:
          case TagName::i:
          case TagName::s:
          case TagName::small:
          case TagName::strike:
          case TagName::strong:
          case TagName::tt:
          case TagName::u:
          {
            ReconstructActiveFormattingElements();
            InsertHTMLElement(token);

            auto &fmtOpenItem = _openElementStack.Bottom();
            ParsedAttributeList fmtAttrsCopy = fmtOpenItem.Attributes();
            _activeFormattingElements.PushElement(StackItem(fmtOpenItem.TagName(), fmtOpenItem.Namespace(),
                                                            fmtOpenItem.Element(), krys::move(fmtAttrsCopy)));

            return;
          }
          case TagName::nobr:
          {
            ReconstructActiveFormattingElements();

            if (_openElementStack.HasElementInScope(TagName::nobr))
            {
              ParseError(token);
              RunAdoptionAgency(token);
              ReconstructActiveFormattingElements();
            }

            InsertHTMLElement(token);

            auto &nobrOpenItem = _openElementStack.Bottom();
            ParsedAttributeList nobrAttrsCopy = nobrOpenItem.Attributes();
            _activeFormattingElements.PushElement(StackItem(nobrOpenItem.TagName(), nobrOpenItem.Namespace(),
                                                            nobrOpenItem.Element(),
                                                            krys::move(nobrAttrsCopy)));

            return;
          }
          case TagName::applet:
          case TagName::marquee:
          case TagName::object:
          {
            ReconstructActiveFormattingElements();
            InsertHTMLElement(token);
            _activeFormattingElements.PushMarker();
            _framesetOk = false;

            return;
          }
          case TagName::table:
          {
            if (_document._quirksMode != dom::QuirksMode::Quirks
                && _openElementStack.HasElementInButtonScope(TagName::p))
            {
              ClosePElement(token);
            }

            InsertHTMLElement(token);
            _framesetOk = false;

            _insertionMode = InsertionMode::InTable;
            return;
          }
          case TagName::area:
          case TagName::br:
          case TagName::embed:
          case TagName::img:
          case TagName::keygen:
          case TagName::wbr:
          {
            ReconstructActiveFormattingElements();
            InsertHTMLElement(token);
            _openElementStack.Pop();
            token.AcknowledgeSelfClosingTag();
            _framesetOk = false;

            return;
          }
          case TagName::input:
          {
            // If the parser's fragment context element is a select element (fragment case): parse error;
            // ignore the token.
            if (_context.has_value() && Is<HTMLSelectElement>(_context->Element()))
            {
              ParseError(token);
              return; // ignore the token
            }

            if (_openElementStack.HasElementInScope(TagName::select))
            {
              ParseError(token);
              _openElementStack.PopUntilPopped(TagName::select, Namespace::HTML);
            }

            bool hasHiddenType = false;
            for (const auto &attr : token.Attributes())
            {
              if (attr.NameView() == u8"type")
              {
                hasHiddenType =
                  infra::StringAlgorithms::ASCIICaseInsensitiveMatch(attr.ValueView(), u8"hidden");
                break;
              }
            }

            ReconstructActiveFormattingElements();
            InsertHTMLElement(token);
            _openElementStack.Pop();
            token.AcknowledgeSelfClosingTag();

            if (!hasHiddenType)
            {
              _framesetOk = false;
            }

            return;
          }
          case TagName::param:
          case TagName::source:
          case TagName::track:
          {
            InsertHTMLElement(token);
            _openElementStack.Pop();
            token.AcknowledgeSelfClosingTag();

            return;
          }
          case TagName::hr:
          {
            if (_openElementStack.HasElementInButtonScope(TagName::p))
            {
              ClosePElement(token);
            }

            if (_openElementStack.HasElementInScope(TagName::select))
            {
              _openElementStack.GenerateImpliedEndTags();
              if (_openElementStack.HasElementInScope(TagName::option)
                  || _openElementStack.HasElementInScope(TagName::optgroup))
              {
                ParseError(token);
              }
            }

            InsertHTMLElement(token);
            _openElementStack.Pop();
            token.AcknowledgeSelfClosingTag();
            _framesetOk = false;

            return;
          }
          case TagName::image:
          {
            ParseError(token);
            token._name = u8"img"; // reprocess the token as an img tag.

            InBodyMode(krys::move(token));
            return;
          }
          case TagName::textarea:
          {
            InsertHTMLElement(token);

            _ignoreNextNewline = true;
            _tokenizer.State(TokenizerState::RCDATA);
            _originalInsertionMode = _insertionMode;
            _framesetOk = false;

            _insertionMode = InsertionMode::Text;
            return;
          }
          case TagName::xmp:
          {
            if (_openElementStack.HasElementInButtonScope(TagName::p))
            {
              ClosePElement(token);
            }

            ReconstructActiveFormattingElements();
            _framesetOk = false;

            ParseGenericRawTextElement(krys::move(token));
            return;
          }
          case TagName::iframe:
          {
            _framesetOk = false;

            ParseGenericRawTextElement(krys::move(token));
            return;
          }
          case TagName::noembed:
          {
            ParseGenericRawTextElement(krys::move(token));
            return;
          }
          case TagName::noscript:
          {
            if (_scriptingMode != ParserScriptingMode::Disabled)
            {
              ParseGenericRawTextElement(krys::move(token));
              return;
            }

            // Scripting is disabled: treat as 'any other start tag'.
            ReconstructActiveFormattingElements();
            InsertHTMLElement(token);
            return;
          }
          case TagName::select:
          {
            // If the parser's fragment context element is a select element (fragment case): parse error;
            // ignore the token.
            if (_context.has_value() && Is<HTMLSelectElement>(_context->Element()))
            {
              ParseError(token);
              return; // ignore the token
            }

            if (_openElementStack.HasElementInScope(TagName::select))
            {
              ParseError(token);
              _openElementStack.PopUntilPopped(TagName::select, Namespace::HTML);
              return; // ignore the token
            }

            ReconstructActiveFormattingElements();
            InsertHTMLElement(token);
            _framesetOk = false;

            return;
          }
          case TagName::option:
          {
            if (_openElementStack.HasElementInScope(TagName::select))
            {
              _openElementStack.GenerateImpliedEndTags(TagName::optgroup);
              if (_openElementStack.HasElementInScope(TagName::option))
              {
                ParseError(token);
              }
            }
            else
            {
              if (_openElementStack.Bottom().TagName() == TagName::option)
              {
                _openElementStack.Pop();
              }
            }

            ReconstructActiveFormattingElements();
            InsertHTMLElement(token);

            return;
          }
          case TagName::optgroup:
          {
            if (_openElementStack.HasElementInScope(TagName::select))
            {
              _openElementStack.GenerateImpliedEndTags();
              if (_openElementStack.HasElementInScope(TagName::option)
                  || _openElementStack.HasElementInScope(TagName::optgroup))
              {
                ParseError(token);
              }
            }
            else
            {
              if (_openElementStack.Bottom().TagName() == TagName::option)
              {
                _openElementStack.Pop();
              }
            }

            ReconstructActiveFormattingElements();
            InsertHTMLElement(token);

            return;
          }
          case TagName::rb:
          case TagName::rtc:
          {
            if (_openElementStack.HasElementInScope(TagName::ruby))
            {
              _openElementStack.GenerateImpliedEndTags();
              if (_openElementStack.Bottom().TagName() != TagName::ruby)
              {
                ParseError(token);
              }
            }

            InsertHTMLElement(token);
            return;
          }
          case TagName::rp:
          case TagName::rt:
          {
            if (_openElementStack.HasElementInScope(TagName::ruby))
            {
              _openElementStack.GenerateImpliedEndTags(TagName::rtc);

              auto &rtCurrentNode = _openElementStack.Bottom();
              if (rtCurrentNode.TagName() != TagName::rtc && rtCurrentNode.TagName() != TagName::ruby)
              {
                ParseError(token);
              }
            }

            InsertHTMLElement(token);
            return;
          }
          case TagName::math:
          {
            ReconstructActiveFormattingElements();
            AdjustMathMLAttributes(token);
            AdjustForeignAttributes(token);
            InsertForeignElement(token, infra::namespaces::MathML, false);

            if (token.IsSelfClosing())
            {
              _openElementStack.Pop();
              token.AcknowledgeSelfClosingTag();
            }

            return;
          }
          case TagName::svg:
          {
            ReconstructActiveFormattingElements();
            AdjustSVGAttributes(token);
            AdjustForeignAttributes(token);
            InsertForeignElement(token, infra::namespaces::SVG, false);

            if (token.IsSelfClosing())
            {
              _openElementStack.Pop();
              token.AcknowledgeSelfClosingTag();
            }

            return;
          }
          case TagName::caption:
          case TagName::col:
          case TagName::colgroup:
          case TagName::frame:
          case TagName::head:
          case TagName::tbody:
          case TagName::td:
          case TagName::tfoot:
          case TagName::th:
          case TagName::thead:
          case TagName::tr:
          {
            ParseError(token);
            return; // ignore the token
          }
          default:
          {
            ReconstructActiveFormattingElements();
            InsertHTMLElement(token);

            return;
          }
        }
      }
      case TokenType::EndTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::template_:
          {
            InHeadMode(krys::move(token));
            return;
          }
          case TagName::body:
          {
            if (!_openElementStack.HasElementInScope(TagName::body))
            {
              ParseError(token);
              return; // ignore the token
            }

            if (_openElementStack.ContainsInvalidUnclosedElements())
            {
              ParseError(token);
            }

            _insertionMode = InsertionMode::AfterBody;
            return;
          }
          case TagName::html:
          {
            if (!_openElementStack.HasElementInScope(TagName::body))
            {
              ParseError(token);
              return; // ignore the token
            }

            if (_openElementStack.ContainsInvalidUnclosedElements())
            {
              ParseError(token);
            }

            _insertionMode = InsertionMode::AfterBody;
            AfterBodyMode(krys::move(token)); // reprocess the token.

            return;
          }
          case TagName::address:
          case TagName::article:
          case TagName::aside:
          case TagName::blockquote:
          case TagName::button:
          case TagName::center:
          case TagName::details:
          case TagName::dialog:
          case TagName::dir:
          case TagName::div:
          case TagName::dl:
          case TagName::fieldset:
          case TagName::figcaption:
          case TagName::figure:
          case TagName::footer:
          case TagName::header:
          case TagName::hgroup:
          case TagName::listing:
          case TagName::main:
          case TagName::menu:
          case TagName::nav:
          case TagName::ol:
          case TagName::pre:
          case TagName::search:
          case TagName::section:
          case TagName::select:
          case TagName::summary:
          case TagName::ul:
          {
            if (!_openElementStack.HasElementInScope(tagName))
            {
              return; // ignore the token
            }

            _openElementStack.GenerateImpliedEndTags();

            if (_openElementStack.Bottom().TagName() != tagName)
            {
              ParseError(token);
            }

            _openElementStack.PopUntilPopped(tagName, Namespace::HTML);
            return;
          }
          case TagName::form:
          {
            if (!_openElementStack.ContainsTemplateElement())
            {
              RefPtr<HTMLFormElement> form = krys::move(_form);
              _form = nullptr;

              if (form == nullptr || !_openElementStack.HasElementInScope(*form))
              {
                ParseError(token);
                return; // ignore the token
              }

              _openElementStack.GenerateImpliedEndTags();

              if (&CurrentNode() != form.get())
              {
                ParseError(token);
              }

              _openElementStack.Remove(*form);
            }
            else
            {
              if (!_openElementStack.HasElementInScope(TagName::form))
              {
                ParseError(token);
                return; // ignore the token
              }

              _openElementStack.GenerateImpliedEndTags();

              if (_openElementStack.Bottom().TagName() != TagName::form)
              {
                ParseError(token);
              }

              _openElementStack.PopUntilPopped(TagName::form, Namespace::HTML);
            }

            return;
          }
          case TagName::p:
          {
            if (!_openElementStack.HasElementInButtonScope(TagName::p))
            {
              ParseError(token);
              auto pElement = dom::ElementFactory::Create(
                _document, QualifiedName(infra::namespaces::HTML, null, u8"p", TagName::p, Namespace::HTML));
              InsertElementAtAdjustedInsertionLocation(*pElement);
              _openElementStack.Push({TagName::p, Namespace::HTML, *pElement, {}});
            }

            ClosePElement(token);
            return;
          }
          case TagName::li:
          {
            if (!_openElementStack.HasElementInListItemScope(TagName::li))
            {
              ParseError(token);
              return; // ignore the token
            }

            _openElementStack.GenerateImpliedEndTags(TagName::li);

            if (_openElementStack.Bottom().TagName() != TagName::li)
            {
              ParseError(token);
            }

            _openElementStack.PopUntilPopped(TagName::li, Namespace::HTML);
            return;
          }
          case TagName::dd:
          case TagName::dt:
          {
            if (!_openElementStack.HasElementInScope(tagName))
            {
              ParseError(token);
              return; // ignore the token
            }

            _openElementStack.GenerateImpliedEndTags(tagName);

            auto &currentNode = _openElementStack.Bottom();
            if (currentNode.Namespace() != Namespace::HTML || currentNode.TagName() != tagName)
            {
              ParseError(token);
            }

            _openElementStack.PopUntilPopped(tagName, Namespace::HTML);
            return;
          }
          case TagName::h1:
          case TagName::h2:
          case TagName::h3:
          case TagName::h4:
          case TagName::h5:
          case TagName::h6:
          {
            if (!_openElementStack.HasElementInScope(TagName::h1)
                && !_openElementStack.HasElementInScope(TagName::h2)
                && !_openElementStack.HasElementInScope(TagName::h3)
                && !_openElementStack.HasElementInScope(TagName::h4)
                && !_openElementStack.HasElementInScope(TagName::h5)
                && !_openElementStack.HasElementInScope(TagName::h6))
            {
              ParseError(token);
              return; // ignore the token
            }

            _openElementStack.GenerateImpliedEndTags();

            auto &currentNode = _openElementStack.Bottom();
            if (currentNode.Namespace() != Namespace::HTML || currentNode.TagName() != tagName)
            {
              ParseError(token);
            }

            while (true)
            {
              auto tag = _openElementStack.Bottom().TagName();
              auto ns = _openElementStack.Bottom().Namespace();

              _openElementStack.Pop();

              if (ns == Namespace::HTML
                  && (tag == TagName::h1 || tag == TagName::h2 || tag == TagName::h3 || tag == TagName::h4
                      || tag == TagName::h5 || tag == TagName::h6))
              {
                break;
              }
            }

            return;
          }
          case TagName::a:
          case TagName::b:
          case TagName::big:
          case TagName::code:
          case TagName::em:
          case TagName::font:
          case TagName::i:
          case TagName::nobr:
          case TagName::s:
          case TagName::small:
          case TagName::strike:
          case TagName::strong:
          case TagName::tt:
          case TagName::u:
          {
            RunAdoptionAgency(token);
            return;
          }
          case TagName::br:
          {
            ParseError(token);

            // Act as if this were a "br" start tag with no attributes.
            token._attributes.clear();
            ReconstructActiveFormattingElements();
            InsertHTMLElement(token);
            _openElementStack.Pop();

            _framesetOk = false;
            return;
          }
          case TagName::applet:
          case TagName::marquee:
          case TagName::object:
          {
            if (!_openElementStack.HasElementInScope(tagName))
            {
              ParseError(token);
              return; // ignore the token
            }

            _openElementStack.GenerateImpliedEndTags();

            auto &bottom = _openElementStack.Bottom();
            if (bottom.Namespace() != Namespace::HTML || bottom.TagName() != tagName)
            {
              ParseError(token);
            }

            _openElementStack.PopUntilPopped(tagName, Namespace::HTML);
            _activeFormattingElements.ClearUpToLastMarker();

            return;
          }
          default:
          {
            InBodyGenericEndTag(token, tagName);
            return;
          }
        }
      }
      case TokenType::EndOfFile:
      {
        if (!_templateInsertionModes.empty())
        {
          InTemplateMode(krys::move(token));
          return;
        }

        if (_openElementStack.ContainsInvalidUnclosedElements())
        {
          ParseError(token);
        }

        StopParsing();
        return;
      }
    }
  }

  void TreeBuilder::TextMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Character:
      {
        InsertCharacters(token.ReleaseCharacters());
        return;
      }
      case TokenType::EndOfFile:
      {
        ParseError(token);

        if (_openElementStack.Bottom().TagName() == TagName::script)
        {
          Downcast<HTMLScriptElement>(_openElementStack.Bottom().Element())._alreadyStarted = true;
        }

        _openElementStack.Pop();

        _insertionMode = _originalInsertionMode;
        ProcessToken(krys::move(token));

        return;
      }
      case TokenType::EndTag:
      {
        // An end tag whose tag name is "script":
        // (Skipped: there's no scripting, so there's no microtask checkpoint, insertion point or script
        // nesting level, the script isn't prepared and there's never a pending parsing-blocking script. It's
        // popped like any other end tag.)
        _openElementStack.Pop();

        _insertionMode = _originalInsertionMode;
        return;
      }
    }
  }

  void TreeBuilder::InTableMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Character:
      {
        switch (_openElementStack.Bottom().TagName())
        {
          case TagName::table:
          case TagName::tbody:
          case TagName::template_:
          case TagName::tfoot:
          case TagName::thead:
          case TagName::tr:
          {
            _pendingTableCharacterTokens.clear();
            _originalInsertionMode = _insertionMode;

            _insertionMode = InsertionMode::InTableText;
            InTableTextMode(krys::move(token));

            return;
          }
        }

        break; // fall through to "anything else"
      }
      case TokenType::Comment:
      {
        InsertComment(token.Comment());
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token);
        return;
      }
      case TokenType::DOCTYPE:
      {
        ParseError(token);
        return; // ignore the token
      }
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::caption:
          {
            _openElementStack.PopUntilTableContext();
            _activeFormattingElements.PushMarker();
            InsertHTMLElement(token);

            _insertionMode = InsertionMode::InCaption;
            return;
          }
          case TagName::colgroup:
          {
            _openElementStack.PopUntilTableContext();
            InsertHTMLElement(token);

            _insertionMode = InsertionMode::InColumnGroup;
            return;
          }
          case TagName::col:
          {
            _openElementStack.PopUntilTableContext();

            auto colgroup = dom::ElementFactory::Create(
              _document,
              QualifiedName(infra::namespaces::HTML, null, u8"colgroup", TagName::colgroup, Namespace::HTML));
            InsertElementAtAdjustedInsertionLocation(*colgroup);
            _openElementStack.Push({TagName::colgroup, Namespace::HTML, *colgroup, {}});

            _insertionMode = InsertionMode::InColumnGroup;
            ProcessToken(krys::move(token));

            return;
          }
          case TagName::tbody:
          case TagName::tfoot:
          case TagName::thead:
          {
            _openElementStack.PopUntilTableContext();
            InsertHTMLElement(token);

            _insertionMode = InsertionMode::InTableBody;
            return;
          }
          case TagName::td:
          case TagName::th:
          case TagName::tr:
          {
            _openElementStack.PopUntilTableContext();

            auto tbody =
              dom::ElementFactory::Create(_document, QualifiedName(infra::namespaces::HTML, null, u8"tbody",
                                                                   TagName::tbody, Namespace::HTML));
            InsertElementAtAdjustedInsertionLocation(*tbody);
            _openElementStack.Push({TagName::tbody, Namespace::HTML, *tbody, {}});

            _insertionMode = InsertionMode::InTableBody;
            ProcessToken(krys::move(token));

            return;
          }
          case TagName::table:
          {
            ParseError(token);

            if (!_openElementStack.HasElementInTableScope(TagName::table))
            {
              return; // ignore the token
            }

            _openElementStack.PopUntilPopped(TagName::table, Namespace::HTML);
            ResetInsertionModeAppropriately();

            ProcessToken(krys::move(token));
            return;
          }
          case TagName::style:
          case TagName::script:
          case TagName::template_:
          {
            InHeadMode(krys::move(token));
            return;
          }
          case TagName::input:
          {
            auto typeIt = std::ranges::find_if(token.Attributes(),
                                               [](const ParsedAttribute &attr)
                                               {
                                                 return attr.NameView() == u8"type"
                                                        && infra::StringAlgorithms::ASCIICaseInsensitiveMatch(
                                                          attr.ValueView(), u8"hidden");
                                               });

            if (typeIt == token.Attributes().end())
            {
              break; // fall through to "anything else"
            }

            ParseError(token);

            InsertHTMLElement(token);
            _openElementStack.Pop();
            token.AcknowledgeSelfClosingTag();

            return;
          }
          case TagName::form:
          {
            // Parse error.
            ParseError(token);

            // If the form element pointer is not null, and the parser is not parsing template contents, then
            // ignore the token.
            auto containsTemplateElement = _openElementStack.ContainsTemplateElement();
            if (_form != nullptr && !containsTemplateElement)
            {
              return; // ignore the token
            }

            // Otherwise: Insert an HTML element for the token, and, if the parser is not parsing template
            // contents, set the form element pointer to point to the element created.
            auto element = InsertHTMLElement(token);
            if (!containsTemplateElement)
            {
              _form = Downcast<HTMLFormElement>(krys::move(element));
            }

            // Pop that form element off the stack of open elements.
            _openElementStack.Pop();

            return;
          }
        }
        break; // fall through to "anything else"
      }
      case TokenType::EndTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::table:
          {
            if (!_openElementStack.HasElementInTableScope(TagName::table))
            {
              ParseError(token);
              return; // ignore the token
            }

            _openElementStack.PopUntilPopped(TagName::table, Namespace::HTML);
            ResetInsertionModeAppropriately();

            return;
          }
          case TagName::body:
          case TagName::caption:
          case TagName::col:
          case TagName::colgroup:
          case TagName::html:
          case TagName::tbody:
          case TagName::td:
          case TagName::tfoot:
          case TagName::th:
          case TagName::thead:
          case TagName::tr:
          {
            ParseError(token);
            return; // ignore the token
          }
          case TagName::template_:
          {
            InHeadMode(krys::move(token));
            return;
          }
        }
        break; // fall through to "anything else"
      }
      case TokenType::EndOfFile:
      {
        InBodyMode(krys::move(token));
        return;
      }
    }

    ParseError(token);

    _fosterParenting = true;
    InBodyMode(krys::move(token));
    _fosterParenting = false;
  }

  void TreeBuilder::InTableTextMode(TokenAtom token) noexcept
  {
    if (token.Type() == TokenType::Character)
    {
      if (!RemoveNulls(token))
      {
        return; // ignore the token
      }

      _pendingTableCharacterTokens.emplace_back(token.ReleaseCharacters());
      return;
    }

    // Anything else: check if any pending token contains non-ASCII-whitespace.
    bool hasNonWhitespace = false;
    for (const auto &chars : _pendingTableCharacterTokens)
    {
      hasNonWhitespace =
        std::ranges::any_of(chars, [](char8 ch) { return !infra::StringAlgorithms::IsASCIIWhitespace(ch); });
      if (hasNonWhitespace)
      {
        break;
      }
    }

    if (hasNonWhitespace)
    {
      ParseError(token);

      _fosterParenting = true;
      {
        for (auto &chars : _pendingTableCharacterTokens)
        {
          ReconstructActiveFormattingElements();
          InsertCharacters(krys::move(chars));
        }
      }
      _fosterParenting = false;

      _framesetOk = false;
    }
    else
    {
      for (auto &chars : _pendingTableCharacterTokens)
      {
        InsertCharacters(krys::move(chars));
      }
    }
    _pendingTableCharacterTokens.clear();

    _insertionMode = _originalInsertionMode;
    ProcessToken(krys::move(token));
  }

  void TreeBuilder::InCaptionMode(TokenAtom token) noexcept
  {
    auto CloseCaption = [&]() -> bool
    {
      if (!_openElementStack.HasElementInTableScope(TagName::caption))
      {
        ParseError(token);
        return false; // fragment case — ignore
      }

      _openElementStack.GenerateImpliedEndTags();
      if (_openElementStack.Bottom().TagName() != TagName::caption)
      {
        ParseError(token);
      }

      _openElementStack.PopUntilPopped(TagName::caption, Namespace::HTML);
      _activeFormattingElements.ClearUpToLastMarker();

      _insertionMode = InsertionMode::InTable;
      return true;
    };

    switch (token.Type())
    {
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::caption:
          case TagName::col:
          case TagName::colgroup:
          case TagName::tbody:
          case TagName::td:
          case TagName::tfoot:
          case TagName::th:
          case TagName::thead:
          case TagName::tr:
          {
            if (CloseCaption())
            {
              ProcessToken(krys::move(token));
            }
            return;
          }
        }

        break;
      }
      case TokenType::EndTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::caption:
          {
            CloseCaption();
            return;
          }
          case TagName::table:
          {
            if (CloseCaption())
            {
              ProcessToken(krys::move(token));
            }
            return;
          }
          case TagName::body:
          case TagName::col:
          case TagName::colgroup:
          case TagName::html:
          case TagName::tbody:
          case TagName::td:
          case TagName::tfoot:
          case TagName::th:
          case TagName::thead:
          case TagName::tr:
          {
            ParseError(token);
            return; // ignore the token
          }
        }

        break;
      }
    }

    InBodyMode(krys::move(token));
  }

  void TreeBuilder::InColumnGroupMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Character:
      {
        if (InsertLeadingWhitespace(token))
        {
          break;
        }

        return;
      }
      case TokenType::Comment:
      {
        InsertComment(token.Comment());
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token);
        return;
      }
      case TokenType::DOCTYPE:
      {
        ParseError(token);
        return; // ignore the token
      }
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::html:
          {
            InBodyMode(krys::move(token));
            return;
          }
          case TagName::col:
          {
            InsertHTMLElement(token);
            _openElementStack.Pop();
            token.AcknowledgeSelfClosingTag();
            return;
          }
          case TagName::template_:
          {
            InHeadMode(krys::move(token));
            return;
          }
        }
        break;
      }
      case TokenType::EndTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::colgroup:
          {
            if (_openElementStack.Bottom().TagName() != TagName::colgroup)
            {
              ParseError(token);
              return; // ignore the token
            }

            _openElementStack.Pop();

            _insertionMode = InsertionMode::InTable;
            return;
          }
          case TagName::col:
          {
            ParseError(token);
            return; // ignore the token
          }
          case TagName::template_:
          {
            InHeadMode(krys::move(token));
            return;
          }
        }
        break;
      }
      case TokenType::EndOfFile:
      {
        InBodyMode(krys::move(token));
        return;
      }
    }

    if (_openElementStack.Bottom().TagName() != TagName::colgroup)
    {
      ParseError(token);
      return; // ignore the token
    }

    _openElementStack.Pop();

    _insertionMode = InsertionMode::InTable;
    InTableMode(krys::move(token));
  }

  void TreeBuilder::InTableBodyMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::tr:
          {
            _openElementStack.PopUntilTableBodyContext();
            InsertHTMLElement(token);

            _insertionMode = InsertionMode::InRow;
            return;
          }
          case TagName::th:
          case TagName::td:
          {
            ParseError(token);

            _openElementStack.PopUntilTableBodyContext();

            auto tr = dom::ElementFactory::Create(
              _document, QualifiedName(infra::namespaces::HTML, null, u8"tr", TagName::tr, Namespace::HTML));
            InsertElementAtAdjustedInsertionLocation(*tr);
            _openElementStack.Push({TagName::tr, Namespace::HTML, *tr, {}});

            _insertionMode = InsertionMode::InRow;
            ProcessToken(krys::move(token));

            return;
          }
          case TagName::caption:
          case TagName::col:
          case TagName::colgroup:
          case TagName::tbody:
          case TagName::tfoot:
          case TagName::thead:
          {
            if (!_openElementStack.HasElementInTableScope(TagName::tbody)
                && !_openElementStack.HasElementInTableScope(TagName::thead)
                && !_openElementStack.HasElementInTableScope(TagName::tfoot))
            {
              ParseError(token);
              return; // ignore the token
            }

            _openElementStack.PopUntilTableBodyContext();
            _openElementStack.Pop();

            _insertionMode = InsertionMode::InTable;
            ProcessToken(krys::move(token));

            return;
          }
        }
        break;
      }
      case TokenType::EndTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::tbody:
          case TagName::tfoot:
          case TagName::thead:
          {
            if (!_openElementStack.HasElementInTableScope(tagName))
            {
              ParseError(token);
              return; // ignore the token
            }

            _openElementStack.PopUntilTableBodyContext();
            _openElementStack.Pop();

            _insertionMode = InsertionMode::InTable;
            return;
          }
          case TagName::table:
          {
            if (!_openElementStack.HasElementInTableScope(TagName::tbody)
                && !_openElementStack.HasElementInTableScope(TagName::thead)
                && !_openElementStack.HasElementInTableScope(TagName::tfoot))
            {
              ParseError(token);
              return; // ignore the token
            }

            _openElementStack.PopUntilTableBodyContext();
            _openElementStack.Pop();

            _insertionMode = InsertionMode::InTable;
            ProcessToken(krys::move(token));

            return;
          }
          case TagName::body:
          case TagName::caption:
          case TagName::col:
          case TagName::colgroup:
          case TagName::html:
          case TagName::td:
          case TagName::th:
          case TagName::tr:
          {
            ParseError(token);
            return; // ignore the token
          }
        }
        break;
      }
    }

    InTableMode(krys::move(token));
  }

  void TreeBuilder::InRowMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::th:
          case TagName::td:
          {
            _openElementStack.PopUntilTableRowContext();

            InsertHTMLElement(token);
            _insertionMode = InsertionMode::InCell;

            _activeFormattingElements.PushMarker();

            return;
          }
          case TagName::caption:
          case TagName::col:
          case TagName::colgroup:
          case TagName::tbody:
          case TagName::tfoot:
          case TagName::thead:
          case TagName::tr:
          {
            if (!_openElementStack.HasElementInTableScope(TagName::tr))
            {
              ParseError(token);
              return; // ignore the token
            }

            _openElementStack.PopUntilTableRowContext();
            _openElementStack.Pop();

            _insertionMode = InsertionMode::InTableBody;
            InTableBodyMode(krys::move(token));

            return;
          }
        }
        break;
      }
      case TokenType::EndTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::tr:
          {
            if (!_openElementStack.HasElementInTableScope(TagName::tr))
            {
              ParseError(token);
              return; // ignore the token
            }

            _openElementStack.PopUntilTableRowContext();
            _openElementStack.Pop();

            _insertionMode = InsertionMode::InTableBody;
            return;
          }
          case TagName::table:
          {
            if (!_openElementStack.HasElementInTableScope(TagName::tr))
            {
              ParseError(token);
              return; // ignore the token
            }

            _openElementStack.PopUntilTableRowContext();
            _openElementStack.Pop();

            _insertionMode = InsertionMode::InTableBody;
            ProcessToken(krys::move(token));

            return;
          }
          case TagName::tbody:
          case TagName::tfoot:
          case TagName::thead:
          {
            if (!_openElementStack.HasElementInTableScope(tagName))
            {
              ParseError(token);
              return; // ignore the token
            }

            if (!_openElementStack.HasElementInTableScope(TagName::tr))
            {
              return; // ignore the token
            }

            _openElementStack.PopUntilTableRowContext();
            _openElementStack.Pop();

            _insertionMode = InsertionMode::InTableBody;
            InTableBodyMode(krys::move(token));

            return;
          }
          case TagName::body:
          case TagName::caption:
          case TagName::col:
          case TagName::colgroup:
          case TagName::html:
          case TagName::td:
          case TagName::th:
          {
            ParseError(token);
            return; // ignore the token
          }
        }
        break;
      }
    }

    InTableMode(krys::move(token));
  }

  void TreeBuilder::InCellMode(TokenAtom token) noexcept
  {
    auto CloseTheCell = [&]()
    {
      _openElementStack.GenerateImpliedEndTags();

      auto &current = _openElementStack.Bottom();

      if (current.TagName() != TagName::td && current.TagName() != TagName::th)
      {
        ParseError(token);
      }

      while (_openElementStack.Bottom().TagName() != TagName::td
             && _openElementStack.Bottom().TagName() != TagName::th)
      {
        _openElementStack.Pop();
      }

      _openElementStack.Pop();
      _activeFormattingElements.ClearUpToLastMarker();
      _insertionMode = InsertionMode::InRow;
    };

    switch (token.Type())
    {
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::caption:
          case TagName::col:
          case TagName::colgroup:
          case TagName::tbody:
          case TagName::td:
          case TagName::tfoot:
          case TagName::th:
          case TagName::thead:
          case TagName::tr:
          {
            krys_debug_assert(_openElementStack.HasElementInTableScope(TagName::td)
                              || _openElementStack.HasElementInTableScope(TagName::th));
            CloseTheCell();
            ProcessToken(krys::move(token));
            return;
          }
        }
        break;
      }
      case TokenType::EndTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::td:
          case TagName::th:
          {
            if (!_openElementStack.HasElementInTableScope(tagName))
            {
              ParseError(token);
              return; // ignore the token
            }

            _openElementStack.GenerateImpliedEndTags();

            if (_openElementStack.Bottom().TagName() != tagName)
            {
              ParseError(token);
            }

            _openElementStack.PopUntilPopped(tagName, Namespace::HTML);
            _activeFormattingElements.ClearUpToLastMarker();

            _insertionMode = InsertionMode::InRow;
            return;
          }
          case TagName::body:
          case TagName::caption:
          case TagName::col:
          case TagName::colgroup:
          case TagName::html:
          {
            ParseError(token);
            return; // ignore the token
          }
          case TagName::table:
          case TagName::tbody:
          case TagName::tfoot:
          case TagName::thead:
          case TagName::tr:
          {
            if (!_openElementStack.HasElementInTableScope(tagName))
            {
              ParseError(token);
              return; // ignore the token
            }

            CloseTheCell();
            ProcessToken(krys::move(token));

            return;
          }
        }
        break;
      }
    }

    InBodyMode(krys::move(token));
  }

  void TreeBuilder::InTemplateMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Character:
      case TokenType::Comment:
      case TokenType::ProcessingInstruction:
      case TokenType::DOCTYPE:
      {
        InBodyMode(krys::move(token));
        return;
      }
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::base:
          case TagName::basefont:
          case TagName::bgsound:
          case TagName::link:
          case TagName::meta:
          case TagName::noframes:
          case TagName::script:
          case TagName::style:
          case TagName::template_:
          case TagName::title:
          {
            InHeadMode(krys::move(token));
            return;
          }
          case TagName::caption:
          case TagName::colgroup:
          case TagName::tbody:
          case TagName::tfoot:
          case TagName::thead:
          {
            _templateInsertionModes.pop_back();
            _templateInsertionModes.push_back(InsertionMode::InTable);

            _insertionMode = InsertionMode::InTable;
            ProcessToken(krys::move(token));

            return;
          }
          case TagName::col:
          {
            _templateInsertionModes.pop_back();
            _templateInsertionModes.push_back(InsertionMode::InColumnGroup);

            _insertionMode = InsertionMode::InColumnGroup;
            ProcessToken(krys::move(token));

            return;
          }
          case TagName::tr:
          {
            _templateInsertionModes.pop_back();
            _templateInsertionModes.push_back(InsertionMode::InTableBody);

            _insertionMode = InsertionMode::InTableBody;
            ProcessToken(krys::move(token));

            return;
          }
          case TagName::td:
          case TagName::th:
          {
            _templateInsertionModes.pop_back();
            _templateInsertionModes.push_back(InsertionMode::InRow);

            _insertionMode = InsertionMode::InRow;
            ProcessToken(krys::move(token));

            return;
          }
          default:
          {
            _templateInsertionModes.pop_back();
            _templateInsertionModes.push_back(InsertionMode::InBody);

            _insertionMode = InsertionMode::InBody;
            ProcessToken(krys::move(token));

            return;
          }
        }
      }
      case TokenType::EndTag:
      {
        if (token.Name() == u8"template")
        {
          InHeadMode(krys::move(token));
          return;
        }

        ParseError(token);
        return; // ignore the token
      }
      case TokenType::EndOfFile:
      {
        if (!_openElementStack.ContainsTemplateElement())
        {
          StopParsing();
          return;
        }

        ParseError(token);

        _openElementStack.PopUntilPopped(TagName::template_, Namespace::HTML);
        _activeFormattingElements.ClearUpToLastMarker();

        _templateInsertionModes.pop_back();
        ResetInsertionModeAppropriately();

        ProcessToken(krys::move(token));
        return;
      }
    }
  }

  void TreeBuilder::AfterBodyMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Character:
      {
        ReconstructActiveFormattingElements();

        if (InsertLeadingWhitespace(token))
        {
          break;
        }

        return;
      }
      case TokenType::Comment:
      {
        InsertComment(token.Comment(), InsertionLocation {&_openElementStack.Top().Element(), nullptr});
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token, InsertionLocation {&_openElementStack.Top().Element(), nullptr});
        return;
      }
      case TokenType::DOCTYPE:
      {
        ParseError(token);
        return; // ignore the token
      }
      case TokenType::StartTag:
      {
        if (token.Name() == u8"html")
        {
          InBodyMode(krys::move(token));
          return;
        }
        break;
      }
      case TokenType::EndTag:
      {
        if (token.Name() == u8"html")
        {
          if (_context.has_value())
          {
            ParseError(token); // fragment case, ignore
            return;
          }

          _insertionMode = InsertionMode::AfterAfterBody;
          return;
        }
        break;
      }
      case TokenType::EndOfFile:
      {
        StopParsing();
        return;
      }
    }

    ParseError(token);

    _insertionMode = InsertionMode::InBody;
    ProcessToken(krys::move(token));
  }

  void TreeBuilder::InFramesetMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Character:
      {
        if (!RemoveNonWhitespace(token))
        {
          return;
        }

        InsertLeadingWhitespace(token);
        krys_debug_assert(token._data.empty()); // should have been removed or inserted already

        return;
      }
      case TokenType::Comment:
      {
        InsertComment(token.Comment());
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token);
        return;
      }
      case TokenType::DOCTYPE:
      {
        ParseError(token);
        return; // ignore the token
      }
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::html:
          {
            InBodyMode(krys::move(token));
            return;
          }
          case TagName::frameset:
          {
            InsertHTMLElement(token);
            return;
          }
          case TagName::frame:
          {
            InsertHTMLElement(token);
            _openElementStack.Pop();
            token.AcknowledgeSelfClosingTag();
            return;
          }
          case TagName::noframes:
          {
            InHeadMode(krys::move(token));
            return;
          }
        }

        break;
      }
      case TokenType::EndTag:
      {
        if (token.Name() == u8"frameset")
        {
          if (&_openElementStack.Bottom() == &_openElementStack.Top())
          {
            ParseError(token);
            return; // fragment case, ignore
          }

          _openElementStack.Pop();

          if (!_context.has_value() && _openElementStack.Bottom().TagName() != TagName::frameset)
          {
            _insertionMode = InsertionMode::AfterFrameset;
          }

          return;
        }

        break;
      }
      case TokenType::EndOfFile:
      {
        if (&_openElementStack.Bottom() != &_openElementStack.Top())
        {
          ParseError(token);
        }

        StopParsing();
        return;
      }
    }

    ParseError(token);
  }

  void TreeBuilder::AfterFramesetMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Character:
      {
        if (!RemoveNonWhitespace(token))
        {
          return;
        }

        InsertLeadingWhitespace(token);
        krys_debug_assert(token._data.empty()); // should have been removed or inserted already

        return;
      }
      case TokenType::Comment:
      {
        InsertComment(token.Comment());
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token);
        return;
      }
      case TokenType::DOCTYPE:
      {
        ParseError(token);
        return; // ignore the token
      }
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::html:
          {
            InBodyMode(krys::move(token));
            return;
          }
          case TagName::noframes:
          {
            InHeadMode(krys::move(token));
            return;
          }
        }
        break;
      }
      case TokenType::EndTag:
      {
        if (token.Name() == u8"html")
        {
          _insertionMode = InsertionMode::AfterAfterFrameset;
          return;
        }

        break;
      }
      case TokenType::EndOfFile:
      {
        StopParsing();
        return;
      }
    }

    ParseError(token);
  }

  void TreeBuilder::AfterAfterBodyMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Comment:
      {
        AppendCommentToDocument(token.Comment());
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token, InsertionLocation {&_document, nullptr});
        return;
      }
      case TokenType::DOCTYPE:
      {
        InBodyMode(krys::move(token));
        return;
      }
      case TokenType::Character:
      {
        ReconstructActiveFormattingElements();

        if (InsertLeadingWhitespace(token))
        {
          break;
        }

        return;
      }
      case TokenType::StartTag:
      {
        if (token.Name() == u8"html")
        {
          InBodyMode(krys::move(token));
          return;
        }

        break;
      }
      case TokenType::EndOfFile:
      {
        StopParsing();
        return;
      }
    }

    ParseError(token);

    _insertionMode = InsertionMode::InBody;
    InBodyMode(krys::move(token));
  }

  void TreeBuilder::AfterAfterFramesetMode(TokenAtom token) noexcept
  {
    switch (token.Type())
    {
      case TokenType::Comment:
      {
        AppendCommentToDocument(token.Comment());
        return;
      }
      case TokenType::ProcessingInstruction:
      {
        InsertProcessingInstruction(token, InsertionLocation {&_document, nullptr});
        return;
      }
      case TokenType::DOCTYPE:
      {
        InBodyMode(krys::move(token));
        return;
      }
      case TokenType::Character:
      {
        ReconstructActiveFormattingElements();
        if (InsertLeadingWhitespace(token))
        {
          break;
        }

        return;
      }
      case TokenType::StartTag:
      {
        auto tagName = ParseTagName(token.Name().View());
        switch (tagName)
        {
          case TagName::html:
          {
            InBodyMode(krys::move(token));
            return;
          }
          case TagName::noframes:
          {
            InHeadMode(krys::move(token));
            return;
          }
        }
        break;
      }
      case TokenType::EndOfFile:
      {
        StopParsing();
        return;
      }
    }

    ParseError(token);
  }

  void TreeBuilder::InBodyGenericEndTag(const TokenAtom &token, TagName tagName)
  {
    // 1. Initialize node to be the current node (the bottommost node of the stack).
    for (auto nodeIt = _openElementStack.rbegin(); nodeIt != _openElementStack.rend(); ++nodeIt)
    {
      auto &nodeEntry = *nodeIt;
      // 2. Loop: If node is an HTML element with the same tag name as the token, then:
      // (The local name is compared rather than the parsed tag name, which is the same for every unknown
      // element.)
      if (nodeEntry.Namespace() == Namespace::HTML && nodeEntry.Element().LocalName() == token.Name())
      {
        // 2a. Generate implied end tags, except for HTML elements with the same tag name as the token.
        _openElementStack.GenerateImpliedEndTags(tagName);

        // 2b. If node is not the current node, then this is a parse error.
        if (&nodeEntry != &_openElementStack.Bottom())
        {
          ParseError(token);
        }

        // 2c. Repeatedly pop the current node off the stack of open elements until node has been popped, then
        //     stop these steps.
        _openElementStack.PopUntilPopped(nodeEntry.Element());
        return;
      }

      // 3. Otherwise, if node is in the special category, then this is a parse error; ignore the token, and
      //    return.
      if (IsSpecialElement(nodeEntry.TagName(), nodeEntry.Namespace()))
      {
        ParseError(token);
        return; // ignore the token
      }

      // 4. Set node to the previous entry in the stack of open elements.
      // 5. Return to the step labeled loop.
    }
  }

  void TreeBuilder::StopParsing() noexcept
  {
    // https://html.spec.whatwg.org/multipage/parsing.html#stop-parsing
    // 1. If the active speculative HTML parser is not null, then stop the speculative HTML parser and return.
    // (Skipped: there's no speculative HTML parser.)
    // 2. If the parser's fragment parser abort requested is true, then return.
    // (There's no fragment parser abort requested, as HTML isn't streamed.)
    // 3. Set the insertion point to undefined.
    // (Skipped: there's no insertion point.)

    // 4. Update the current document readiness to "interactive".
    dom::DocumentAlgorithms::UpdateCurrentDocumentReadiness(_document, DocumentReadyState::Interactive);

    // 5. Repeatedly pop the current node off the stack of open elements until it is empty.
    _openElementStack.PopAll();

    // 6. If the parser's fragment context element is non-null (fragment case):
    // 6a. If the parser's fragment parser close promise is non-null, then resolve the parser's fragment
    // parser
    //     close promise with undefined and set the parser's fragment parser close promise to null.
    // (There's no fragment parser close promise, as HTML isn't streamed.)
    // 6b. If the parser's Document's list of scripts that will execute when the document has finished parsing
    //     is not empty, then queue a global task [...] to execute the deferred scripts given the parser's
    //     Document.
    // (Skipped: scripts don't run.)
    // 6c. Return.
    if (_context.has_value())
    {
      return;
    }

    // 7.-13. The document finishes parsing: it fires DOMContentLoaded and goes on to its load event.
    _document.FinishedParsing();
  }

#pragma endregion

#pragma region Character Insertion

  // https://html.spec.whatwg.org/multipage/parsing.html#insert-a-character
  void TreeBuilder::InsertCharacters(DOMString data) noexcept
  {
    // 1. Let data be the characters passed to the algorithm, or, if no characters were explicitly specified,
    //    the character of the character token being processed.
    // 2. If data is the empty string, then return.
    if (data.empty())
    {
      return;
    }

    // 3. Let insertionLocation be the adjusted insertion location.
    auto insertionLocation = AdjustedInsertionLocation();

    // 4. If the parser's pending text is non-null and its insertion location is not insertionLocation, then
    //    flush pending text.
    if (_pendingText
        && (_pendingText->Parent.get() != insertionLocation.Parent
            || _pendingText->BeforeSibling.get() != insertionLocation.BeforeSibling))
    {
      FlushPendingText();
    }

    // 5. Let (targetParent, referenceChild) be insertionLocation.
    auto [targetParent, referenceChild] = insertionLocation;

    // 6. If targetParent is a Document node, then return.
    if (Is<Document>(targetParent))
    {
      return;
    }

    // 7. If the parser's fragment parser abort requested is true, or if referenceChild is non-null and
    //    referenceChild's parent is not targetParent, then return.
    // (There's no fragment parser abort requested, as HTML isn't streamed.)
    if (referenceChild && referenceChild->ParentNode() != targetParent)
    {
      return;
    }

    // 8. If the parser's pending text is null, then set the parser's pending text to (insertionLocation,
    //    data).
    if (!_pendingText)
    {
      _pendingText.emplace(ShareRef(*targetParent), ShareRefPtr(referenceChild), krys::move(data));
    }
    // 9. Otherwise, append data to the parser's pending text's data.
    else
    {
      _pendingText->Data.append(data);
    }
  }

  // https://html.spec.whatwg.org/multipage/parsing.html#flush-pending-text
  void TreeBuilder::FlushPendingText() noexcept
  {
    // 1. If the parser's pending text is null, then return.
    if (!_pendingText)
    {
      return;
    }

    // 2. Let (insertionLocation, data) be the parser's pending text.
    // 3. Set the parser's pending text to null.
    auto pendingText = krys::move(*_pendingText);
    _pendingText.reset();

    // 4. Let (targetParent, referenceChild) be insertionLocation.
    auto &targetParent = *pendingText.Parent;
    auto *referenceChild = pendingText.BeforeSibling.get();

    // 5. Let previousSibling be referenceChild's previous sibling if referenceChild is non-null; otherwise
    //    targetParent's last child.
    auto *previousSibling = referenceChild ? referenceChild->PreviousSibling() : targetParent.LastChild();

    // 6. If previousSibling is a Text node, then replace data of previousSibling with previousSibling's
    // data's
    //    length, 0, and data. Otherwise, let text be the result of creating a text node given targetParent's
    //    node document and data, and insert text into targetParent before referenceChild.
    if (auto *text = DynamicDowncast<Text>(previousSibling))
    {
      text->AppendData(krys::move(pendingText.Data));
    }
    else
    {
      auto textNode = CreateRef<Text>(targetParent.NodeDocument(), krys::move(pendingText.Data));
      // We purposely ignore the error here if it happens.
      (void)dom::MutationAlgorithms::Insert(*textNode, targetParent, referenceChild);
    }
  }

  bool TreeBuilder::RemoveNulls(TokenAtom &token) noexcept
  {
    krys_debug_assert(token.Type() == TokenType::Character);

    auto removed = std::erase_if(token._data, [](char8 ch) { return ch == '\0'; });
    if (removed > 0uz)
    {
      ParseError(token);
    }

    return !token.Characters().empty();
  }

  bool TreeBuilder::RemoveNonWhitespace(TokenAtom &token) noexcept
  {
    krys_debug_assert(token.Type() == TokenType::Character);

    auto removed =
      std::erase_if(token._data, [](char8 ch) { return !infra::StringAlgorithms::IsASCIIWhitespace(ch); });
    if (removed > 0uz)
    {
      ParseError(token);
    }

    return !token.Characters().empty();
  }

  bool TreeBuilder::SkipLeadingWhitespace(TokenAtom &token) noexcept
  {
    krys_debug_assert(token.Type() == TokenType::Character);

    auto begin = token.Characters().begin();
    auto position = begin;
    infra::StringAlgorithms::SkipWhitespace(token.Characters(), position);

    token._data.erase(0uz, std::distance(begin, position));
    return !token.Characters().empty();
  }

  bool TreeBuilder::InsertLeadingWhitespace(TokenAtom &token) noexcept
  {
    krys_debug_assert(token.Type() == TokenType::Character);

    auto begin = token.Characters().begin();
    auto position = begin;
    infra::StringAlgorithms::SkipWhitespace(token.Characters(), position);

    if (position != begin)
    {
      InsertCharacters(DOMString(begin, position));
      token._data.erase(0uz, std::distance(begin, position));
    }

    return !token.Characters().empty();
  }

  bool TreeBuilder::InsertLeadingWhitespaceAndNulls(TokenAtom &token) noexcept
  {
    krys_debug_assert(token.Type() == TokenType::Character);

    constexpr static DOMStringView Replacement = u8"\uFFFD";

    auto ReplaceNulls = [&](DOMString &str)
    {
      auto pos = str.find(u8'\0');
      while (pos != DOMString::npos)
      {
        ParseError(token);
        str.replace(pos, 1uz, Replacement);
        pos = str.find(u8'\0', pos + Replacement.length());
      }
    };

    auto begin = token.Characters().begin();
    auto position = begin;
    infra::StringAlgorithms::AdvancePositionWhile(
      token.Characters(), position,
      [](char8 ch) { return ch == '\0' || infra::StringAlgorithms::IsASCIIWhitespace(ch); });

    if (position != begin)
    {
      auto leadingData = DOMString(begin, position);
      ReplaceNulls(leadingData);
      InsertCharacters(krys::move(leadingData));
      token._data.erase(0uz, std::distance(begin, position));
    }

    if (token.Characters().empty())
    {
      return false;
    }

    ReplaceNulls(token._data);
    return true;
  }

#pragma endregion

#pragma region Insertion Algorithms

  namespace
  {
    // https://html.spec.whatwg.org/multipage/parsing.html#appropriate-place-for-inserting-a-node (steps 5 to 8, where targetParent
    // is a template element)
    KRYS_NODISCARD InsertionLocation
      InsertionLocationInTemplate(const HTMLTemplateElement &targetParent) noexcept
    {
      // 5. Let patchInsertionTarget be targetParent's insertion target.
      auto *patchInsertionTarget = targetParent.InsertionTarget();

      // 6. If patchInsertionTarget is null, then return (targetParent's template contents, null).
      if (!patchInsertionTarget)
      {
        return {.Parent = &targetParent.TemplateContents(), .BeforeSibling = nullptr};
      }

      // 7. If targetParent's insertion end marker is not null and its parent is patchInsertionTarget, then
      //    return (patchInsertionTarget, targetParent's insertion end marker).
      auto *endMarker = targetParent.InsertionEndMarker();
      if (endMarker && endMarker->ParentNode() == patchInsertionTarget)
      {
        return {.Parent = patchInsertionTarget, .BeforeSibling = endMarker};
      }

      // 8. Return (patchInsertionTarget, null).
      return {.Parent = patchInsertionTarget, .BeforeSibling = nullptr};
    }
  }

  // https://html.spec.whatwg.org/multipage/parsing.html#appropriate-place-for-inserting-a-node
  InsertionLocation TreeBuilder::AppropriatePlaceToInsertNode(ContainerNode *targetOverride) noexcept
  {
    // 1. Let targetParent be overrideTarget if it is not null; otherwise the current node.
    auto &target = targetOverride ? *targetOverride : CurrentNode();

    // 2. Let referenceChild be null.
    // (The steps below only apply to HTML elements, so other targets are returned as they are.)
    if (!Is<HTMLElement>(target))
    {
      return {.Parent = &target, .BeforeSibling = nullptr};
    }

    auto &htmlTarget = Downcast<HTMLElement>(target);
    auto tagName = htmlTarget.TagQualifiedName().TagName();

    InsertionLocation adjustedInsertionLocation;

    // 3. If foster parenting is enabled and targetParent is a table, tbody, tfoot, thead, or tr element:
    if (_fosterParenting
        && (tagName == TagName::table || tagName == TagName::tbody || tagName == TagName::tfoot
            || tagName == TagName::thead || tagName == TagName::tr))
    {
      // 3a. Let lastTemplateOrTable be the last template or table element in the stack of open elements if
      //     there is one; otherwise null.
      // (The last template and the last table are found, and the later of the two is lastTemplateOrTable.)
      auto lastTemplateIt = _openElementStack.rend();
      auto HasTemplate = [&]()
      {
        return lastTemplateIt != _openElementStack.rend();
      };

      auto lastTableIt = _openElementStack.rend();
      auto HasTable = [&]()
      {
        return lastTableIt != _openElementStack.rend();
      };

      for (auto it = _openElementStack.rbegin(); it != _openElementStack.rend(); ++it)
      {
        if (!Is<HTMLElement>(it->Element()))
        {
          continue;
        }

        auto &element = Downcast<HTMLElement>(it->Element());

        if (!HasTemplate() && Is<HTMLTemplateElement>(element))
        {
          lastTemplateIt = it;
        }

        if (!HasTable() && Is<HTMLTableElement>(element))
        {
          lastTableIt = it;
        }

        if (HasTable() && HasTemplate())
        {
          break;
        }
      }

      // 3c. If lastTemplateOrTable is a template element, then set targetParent to lastTemplateOrTable.
      // (Steps 4 to 8 then give the place in the template.)
      if (HasTemplate() && (!HasTable() || lastTemplateIt < lastTableIt))
      {
        return InsertionLocationInTemplate(Downcast<HTMLTemplateElement>(lastTemplateIt->Element()));
      }

      // 3b. If lastTemplateOrTable is null, then return (the first element in the stack of open elements (the
      //     html element), null).
      if (!HasTable())
      {
        return {.Parent = &_openElementStack.Top().Element()};
      }

      // 3d. Otherwise, if lastTemplateOrTable's parent is not null, then set targetParent to
      //     lastTemplateOrTable's parent and set referenceChild to lastTemplateOrTable.
      // (Its parent isn't a template element, as a template's children go in its template contents.)
      if (lastTableIt->Element().ParentNode() != nullptr)
      {
        return {.Parent = lastTableIt->Element().ParentNode(), .BeforeSibling = &lastTableIt->Element()};
      }

      // 3e. Otherwise, set targetParent to the element immediately above lastTemplateOrTable in the stack of
      //     open elements.
      auto previousElement = std::next(lastTableIt);
      krys_debug_assert(previousElement != _openElementStack.rend());

      adjustedInsertionLocation =
        InsertionLocation {.Parent = &previousElement->Element(), .BeforeSibling = nullptr};
    }
    else
    {
      adjustedInsertionLocation = {.Parent = &target, .BeforeSibling = nullptr};
    }

    // 4. If targetParent is not a template element, then return (targetParent, referenceChild).
    // 5.-8. (InsertionLocationInTemplate.)
    if (auto *templateElement = DynamicDowncast<HTMLTemplateElement>(adjustedInsertionLocation.Parent))
    {
      adjustedInsertionLocation = InsertionLocationInTemplate(*templateElement);
    }

    return adjustedInsertionLocation;
  }

  // https://html.spec.whatwg.org/multipage/parsing.html#adjusted-insertion-location
  InsertionLocation
    TreeBuilder::AdjustedInsertionLocation(Maybe<InsertionLocation> insertionLocation) noexcept
  {
    // 1. Let location be insertionLocation if insertionLocation is non-null; otherwise the appropriate
    //    place for inserting a node.
    auto location = insertionLocation ? *insertionLocation : AppropriatePlaceToInsertNode();

    // 2. Let (targetParent, refChild) be location.
    // 3. If the parser's insertion target redirection map[targetParent] does not exist, then return
    //    location.
    auto redirect = _insertionTargetRedirectionMap.find(location.Parent);
    if (redirect == _insertionTargetRedirectionMap.end())
    {
      return location;
    }

    // 4. Assert: refChild is null.
    krys_debug_assert(!location.BeforeSibling);

    // 5. Let (redirectedParent, redirectedReferenceChild) be the parser's insertion target redirection
    //    map[targetParent].
    // 6. If redirectedReferenceChild is non-null, redirectedReferenceChild's parent is not redirectedParent,
    //    and the parser's invalid reference child steps are non-null, then run the parser's invalid reference
    //    child steps given redirectedReferenceChild.
    // (There are no invalid reference child steps, as HTML isn't streamed.)
    // 7. Return (redirectedParent, redirectedReferenceChild).
    return redirect->second;
  }

  void TreeBuilder::RedirectInsertions(Element &element, InsertionLocation location) noexcept
  {
    if (_insertionTargetRedirectionMap.insert_or_assign(&element, location).second)
    {
      _redirectedElements.push_back(ShareRef(element));
    }
  }

  // https://html.spec.whatwg.org/multipage/parsing.html#insert-an-element-at-the-adjusted-insertion-location
  void TreeBuilder::InsertElementAtAdjustedInsertionLocation(Element &element,
                                                             Maybe<InsertionLocation> location,
                                                             bool alreadySanitized) noexcept
  {
    // 1. Let (targetParent, referenceChild) be the adjusted insertion location given overrideLocation.
    auto [parent, beforeSibling] = AdjustedInsertionLocation(location);

    // 2. If any of the following are true: element's parent is non-null; element is a host-including
    //    inclusive ancestor of targetParent; or targetParent is a Document node that already has an element
    //    child, then return.
    if (element.ParentNode() || dom::TreeQueries::IsHostIncludingInclusiveAncestorOf(element, *parent)
        || (Is<Document>(*parent) && dom::TreeTraversal::FirstElementChild(*parent)))
    {
      return;
    }

    // 3. If alreadySanitized is false and the parser's parser sanitizer configuration is not null:
    if (!alreadySanitized && _sanitizerConfig)
    {
      // 3a. Let action be the result of getting the sanitizer action for an element name given
      //     element's local name, element's namespace, and the parser's parser sanitizer configuration.
      auto action = SanitizerActionFor(element.LocalName().View(), element.NamespaceURI());

      // 3b. For each attribute of element's attribute list: assert: the result of checking if a
      //     sanitizer config allows an attribute [...] is true.
      //     (Attributes are sanitized when the element is created from the token.)

      // 3c. Assert: if targetParent is a Document, then action is not "Replace with children".
      krys_debug_assert(!Is<Document>(*parent) || action != SanitizerAction::ReplaceWithChildren);

      // 3d. Switch on action:
      switch (action)
      {
        // "Replace with children": set the parser's insertion target redirection map[element] to
        // (targetParent, referenceChild), and return.
        case SanitizerAction::ReplaceWithChildren:
        {
          RedirectInsertions(element, {.Parent = parent, .BeforeSibling = beforeSibling});
          return;
        }
        // "Remove": return.
        case SanitizerAction::Remove:
        {
          return;
        }
        // "Keep": do nothing.
        case SanitizerAction::Keep:
        {
          break;
        }
      }
    }

    // 4. If the parser's fragment parser abort requested is true, or if referenceChild is non-null and
    //    referenceChild's parent is not targetParent, then return.
    // (There's no fragment parser abort requested, as HTML isn't streamed.)
    if (beforeSibling && beforeSibling->ParentNode() != parent)
    {
      return;
    }

    // 5. Assert: ensure pre-insert validity given element, targetParent, referenceChild, and « » does not
    //    throw.
    // (Hosts can move nodes so that this would throw; insertion is skipped then.)
    if (auto result = dom::MutationAlgorithms::EnsurePreInsertValidity(element, *parent, beforeSibling);
        result.HasException())
    {
      return;
    }

    // 6. Push a new element queue onto element's relevant agent's custom element reactions stack.
    Maybe<CustomElementReactionStack> reactionStack;
    reactionStack.emplace();

    // 7. Insert element into targetParent before referenceChild.
    (void)dom::MutationAlgorithms::Insert(element, *parent, beforeSibling);

    // 8. Pop the element queue from element's relevant agent's custom element reactions stack, and invoke
    //    custom element reactions in that queue.
    reactionStack.reset();
  }

  namespace
  {
    // The state of a template's shadowrootmode attribute, null for its None state.
    KRYS_NODISCARD Maybe<dom::ShadowRootMode>
      DeclarativeShadowRootMode(const HTMLTemplateElement &element) noexcept
    {
      auto value = element.GetAttribute(u8"shadowrootmode");
      if (!value)
      {
        return null;
      }
      if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(*value, u8"open"))
      {
        return dom::ShadowRootMode::Open;
      }
      if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(*value, u8"closed"))
      {
        return dom::ShadowRootMode::Closed;
      }
      return null;
    }
  }

  // https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inhead (a start tag whose tag name is "template")
  void TreeBuilder::InsertTemplateElement(TokenAtom &token) noexcept
  {
    // 1. Let templateStartTag be the start tag.
    auto &templateStartTag = token;

    // 2. Insert a marker at the end of the list of active formatting elements.
    _activeFormattingElements.PushMarker();

    // 3. Set the frameset-ok flag to "not ok".
    _framesetOk = false;

    // 4. Switch the insertion mode to "in template".
    _insertionMode = InsertionMode::InTemplate;

    // 5. Push "in template" onto the stack of template insertion modes so that it is the new current
    //    template insertion mode.
    _templateInsertionModes.push_back(InsertionMode::InTemplate);

    // 6. Let declarativeShadowHostElement be the current node.
    //    (This is not the adjusted current node, so that in the fragment case a top-level template element
    //    never attaches a shadow root to the parser's fragment context element.)
    Ref<Element> declarativeShadowHostElement = ShareRef(CurrentNode());

    // 7. Let hostIsRoot be true if declarativeShadowHostElement is the topmost element in the stack of
    //    open elements; otherwise false.
    bool hostIsRoot = declarativeShadowHostElement.get() == &_openElementStack.Top().Element();

    // 8. Let template be the result of creating an element for the token given templateStartTag, the HTML
    //    namespace, and the target parent of the appropriate place for inserting a node.
    auto element = CreateElement(templateStartTag.Name(), infra::namespaces::HTML,
                                 templateStartTag.Attributes(), *AppropriatePlaceToInsertNode().Parent);
    auto &templateElement = Downcast<HTMLTemplateElement>(*element);

    // 9. Let insertionLocation be the appropriate place for inserting a node.
    //    (This is computed after template is created, since creating a customized built-in element can run
    //    code that changes the DOM, and before template is pushed onto the stack of open elements, since
    //    afterwards the appropriate place for inserting a node would be inside template's template contents.)
    auto insertionLocation = AppropriatePlaceToInsertNode();

    // 10. Push template onto the stack of open elements so that it is the new current node.
    element->BeginParsingChildren();
    _openElementStack.Push(
      StackItem(TagName::template_, Namespace::HTML, *element, krys::move(templateStartTag.Attributes())));

    // 11. If the parser's fragment parser abort requested is true, then return.
    // (There's no fragment parser abort requested, as HTML isn't streamed.)
    // 12. Let sanitizerAction be "Keep".
    // 13. If the parser's parser sanitizer configuration is not null, then set sanitizerAction to the result
    //     of getting the sanitizer action for an element name given template's local name, template's
    //     namespace, and the parser's parser sanitizer configuration.
    // 14. Switch on sanitizerAction: "Remove", "Replace with children": return.
    //     (A template element has no children (its parsed contents are placed in its template contents
    //     DocumentFragment), so replacing it with its children has the same effect as removing it.)
    if (SanitizerActionFor(templateElement.LocalName().View(), templateElement.NamespaceURI())
        != SanitizerAction::Keep)
    {
      return;
    }

    // "Keep":
    // 14a. If template's shadowrootmode attribute is not in the None state:
    auto mode = DeclarativeShadowRootMode(templateElement);
    if (!mode)
    {
      // 14b. Otherwise, if template has a for attribute:
      if (templateElement.HasAttribute(u8"for"))
      {
        // 14b.i. Let (scope, referenceChild) be the adjusted insertion location given insertionLocation.
        auto [scopeParent, referenceChild] = AdjustedInsertionLocation(insertionLocation);
        Ref<ContainerNode> scope = ShareRef(*scopeParent);

        // 14b.ii. If referenceChild is non-null and referenceChild's parent is not scope, then return.
        if (referenceChild && referenceChild->ParentNode() != scope.get())
        {
          return;
        }

        // 14b.iii. If scope is the body element of its node document and scope is in the stack of open
        //          elements, then set scope to its parent.
        if (auto *body = scope->NodeDocument().BodyOrFrameset();
            body == scope.get() && body->ParentNode() && _openElementStack.Contains(*body))
        {
          scope = ShareRef(*body->ParentNode());
        }

        // 14b.iv. Let success be the result of preparing content patching given scope and template.
        // 14b.v. If success is false, then insert an element at the adjusted insertion location with
        // template,
        //        insertionLocation, and true.
        if (!templateElement.PrepareContentPatching(*scope))
        {
          InsertElementAtAdjustedInsertionLocation(templateElement, insertionLocation, true);
        }
        return;
      }

      // 14c. Otherwise, insert an element at the adjusted insertion location with template,
      //      insertionLocation, and true.
      InsertElementAtAdjustedInsertionLocation(templateElement, insertionLocation, true);
      return;
    }

    // 14a.i. If any of the following are true: the parser's allow declarative shadow roots is false;
    //        hostIsRoot is true; or the parser's insertion target redirection
    //        map[declarativeShadowHostElement] exists, then insert an element at the adjusted insertion
    //        location with template, insertionLocation, and true, and return. (The last condition applies
    //        when declarativeShadowHostElement is replaced with its children as part of sanitization. Since
    //        that element is never inserted, a shadow root attached to it would be lost. Instead, template is
    //        inserted as a regular template element, where the replaced element's children are inserted.)
    if (!_document._allowDeclarativeShadowRoots || hostIsRoot
        || _insertionTargetRedirectionMap.contains(declarativeShadowHostElement.get()))
    {
      InsertElementAtAdjustedInsertionLocation(templateElement, insertionLocation, true);
      return;
    }

    // 14a.ii. Let mode be template's shadowrootmode attribute's value.
    // 14a.iii. Let delegatesFocus be true if template has a shadowrootdelegatesfocus attribute; otherwise
    // false.
    auto delegatesFocus = templateElement.HasAttribute(u8"shadowrootdelegatesfocus")
                            ? dom::DelegatesFocus::Yes
                            : dom::DelegatesFocus::No;

    // 14a.iv. Let serializable be true if template has a shadowrootserializable attribute; otherwise false.
    auto serializable = templateElement.HasAttribute(u8"shadowrootserializable") ? dom::Serialisable::Yes
                                                                                 : dom::Serialisable::No;

    // 14a.v. Let slotAssignment be "named".
    // 14a.vi. If template's shadowrootslotassignment attribute is in the Manual state, then set
    //         slotAssignment to "manual".
    auto slotAssignment = dom::SlotAssignmentMode::Named;
    if (auto value = templateElement.GetAttribute(u8"shadowrootslotassignment");
        value && infra::StringAlgorithms::ASCIICaseInsensitiveMatch(*value, u8"manual"))
    {
      slotAssignment = dom::SlotAssignmentMode::Manual;
    }

    // 14a.vii. Let clonable be true if template has a shadowrootclonable attribute; otherwise false.
    auto clonable =
      templateElement.HasAttribute(u8"shadowrootclonable") ? dom::Clonable::Yes : dom::Clonable::No;

    // (The reference target proposal's referenceTarget, which the specification doesn't have.)
    auto referenceTarget = templateElement.GetAttribute(u8"shadowrootreferencetarget");

    // 14a.viii. If declarativeShadowHostElement is a shadow host, then insert an element at the adjusted
    //           insertion location with template, insertionLocation, and true.
    if (dom::TreeQueries::IsShadowHost(*declarativeShadowHostElement))
    {
      InsertElementAtAdjustedInsertionLocation(templateElement, insertionLocation, true);
      return;
    }

    // 14a.ix. Otherwise:
    // 14a.ix.A. Let registry be null if template has a shadowrootcustomelementregistry attribute; otherwise
    //           declarativeShadowHostElement's node document's custom element registry.
    bool keepRegistryNull = templateElement.HasAttribute(u8"shadowrootcustomelementregistry");
    CustomElementRegistry *registry =
      keepRegistryNull ? nullptr : declarativeShadowHostElement->NodeDocument().CustomElementRegistry();

    // 14a.ix.B. Attach a shadow root with declarativeShadowHostElement, mode, delegatesFocus, serializable,
    //           slotAssignment, clonable, and registry. If an exception is thrown, then catch it and:
    // 14a.ix.B.1. Insert an element at the adjusted insertion location with template, insertionLocation, and
    //             true.
    // 14a.ix.B.2. The user agent may report an error to the developer console.
    // 14a.ix.B.3. Return.
    if (auto result = dom::ElementAlgorithms::AttachShadowRoot(*declarativeShadowHostElement, *mode, clonable,
                                                               serializable, delegatesFocus, slotAssignment,
                                                               krys::move(referenceTarget), registry);
        result.HasException())
    {
      InsertElementAtAdjustedInsertionLocation(templateElement, insertionLocation, true);
      return;
    }

    // 14a.ix.C. Let shadow be declarativeShadowHostElement's shadow root.
    auto *shadow = dom::TreeTraversal::GetShadowRoot(*declarativeShadowHostElement);

    // 14a.ix.D. Set shadow's available to element internals to true.
    shadow->_availableToElementInternals = true;

    // 14a.ix.E. Set shadow's declarative to true.
    shadow->_declarative = true;

    // 14a.ix.F. Set template's template contents to shadow.
    templateElement.SetTemplateContents(*shadow);

    // 14a.ix.G. If template has a shadowrootcustomelementregistry attribute, then set shadow's keep custom
    //           element registry null to true.
    //           (Attributes on template were sanitized when the element was created from the token.)
    if (keepRegistryNull)
    {
      shadow->_keepCustomElementRegistryNull = true;
    }
  }

  SanitizerAction TreeBuilder::SanitizerActionFor(DOMStringView localName,
                                                  DOMStringAtom namespaceURI) const noexcept
  {
    return _sanitizerConfig ? SanitizerAlgorithms::ActionForElementName(localName, krys::move(namespaceURI),
                                                                        *_sanitizerConfig)
                            : SanitizerAction::Keep;
  }

  void TreeBuilder::MergeAttributes(Element &element, const ParsedAttributeList &attributes) noexcept
  {
    // For each attribute on the token:
    for (auto &attr : attributes)
    {
      // If the parser's parser sanitizer configuration is not null and the result of checking if a
      // sanitizer config allows an attribute given attribute's name, null, attribute's value, element's local
      // name, element's namespace, and the parser's parser sanitizer configuration is false, then continue.
      if (_sanitizerConfig
          && !SanitizerAlgorithms::AllowsAttribute(attr.NameView(), null, attr.ValueView(),
                                                   element.LocalName().View(), element.NamespaceURI(),
                                                   *_sanitizerConfig))
      {
        continue;
      }

      // If element does not have an attribute whose name is attribute's name, then add attribute's name and
      // its corresponding value to element.
      if (DOMStringAtom name {attr.NameView()}; !element.HasAttribute(name))
      {
        element.SetAttribute(name, DOMString(attr.ValueView()));
      }
    }
  }

  Ref<Element> TreeBuilder::InsertForeignElement(TokenAtom &token, const DOMStringAtom &namespaceURI,
                                                 bool onlyAddToElementStack) noexcept
  {
    // 1. Flush pending text.
    FlushPendingText();

    // 2. Let element be the result of creating an element for the token given token, namespace, and the
    //    target parent of the appropriate place for inserting a node.
    auto [parent, beforeSibling] = AppropriatePlaceToInsertNode();
    auto element = CreateElement(token.Name(), namespaceURI, token.Attributes(), *parent);

    // The element is about to be pushed onto the stack of open elements, which begins parsing its
    // children; begin before inserting it, so that its insertion steps see that its children are still to
    // come.
    element->BeginParsingChildren();

    // 3. Insert an element at the adjusted insertion location with element.
    // (Unless onlyAddToElementStack, for a form element's parent's children in a template.)
    if (!onlyAddToElementStack)
    {
      InsertElementAtAdjustedInsertionLocation(*element);
    }

    // 4. Push element onto the stack of open elements so that it is the new current node.
    auto tagName = ParseTagName(token.Name().View());
    auto tagNamespace = ParseNamespace(namespaceURI.View());
    StackItem stackItem(tagName, tagNamespace, *element, krys::move(token.Attributes()));

    _openElementStack.Push(krys::move(stackItem));

    // 5. Return element.
    return element;
  }

  Ref<Element> TreeBuilder::InsertHTMLElement(TokenAtom &token) noexcept
  {
    return InsertForeignElement(token, infra::namespaces::HTML, false);
  }

  void TreeBuilder::InsertComment(DOMStringView data, Maybe<InsertionLocation> position) noexcept
  {
    // 1. If the parser's parser sanitizer configuration is non-null and the parser's parser sanitizer
    //    configuration does not allow comments, then return.
    if (_sanitizerConfig && !SanitizerAlgorithms::AllowsComments(*_sanitizerConfig))
    {
      return;
    }

    // 2. Let data be the data given in the comment token being processed.
    // 3. Let (targetParent, referenceChild) be the adjusted insertion location given insertionLocation.
    auto [parent, beforeSibling] = AdjustedInsertionLocation(position);

    // 4. If the parser's fragment parser abort requested is true, or if referenceChild is non-null and
    //    referenceChild's parent is not targetParent, then return.
    // (There's no fragment parser abort requested, as HTML isn't streamed.)
    if (beforeSibling && beforeSibling->ParentNode() != parent)
    {
      return;
    }

    // 5. Let comment be the result of creating a comment node given targetParent's node document and data.
    auto commentNode = CreateRef<Comment>(parent->NodeDocument(), DOMString(data));

    // 6. Insert comment into targetParent before referenceChild.
    // We purposely ignore the error here if it happens.
    (void)dom::MutationAlgorithms::Insert(*commentNode, *parent, beforeSibling);
  }

  // https://html.spec.whatwg.org/multipage/parsing.html#insert-a-processing-instruction
  void TreeBuilder::InsertProcessingInstruction(const TokenAtom &token,
                                                Maybe<InsertionLocation> position) noexcept
  {
    // 1. Let piTarget be the target given in the processing instruction token being processed.
    auto piTarget = token.ProcessingInstructionTarget();

    // 2. If the parser's parser sanitizer configuration is non-null and the parser's parser sanitizer
    //    configuration does not allow processing instruction target piTarget, then return.
    if (_sanitizerConfig
        && !SanitizerAlgorithms::AllowsProcessingInstructionTarget(piTarget.View(), *_sanitizerConfig))
    {
      return;
    }

    // 3. Let data be the data given in the processing instruction token being processed.
    // 4. Let (targetParent, referenceChild) be the adjusted insertion location given insertionLocation.
    auto [parent, beforeSibling] = AdjustedInsertionLocation(position);

    // 5. If the parser's fragment parser abort requested is true, or if referenceChild is non-null and
    //    referenceChild's parent is not targetParent, then return.
    // (There's no fragment parser abort requested, as HTML isn't streamed.)
    if (beforeSibling && beforeSibling->ParentNode() != parent)
    {
      return;
    }

    // 6. Let pi be the result of creating a processing instruction node given targetParent's node document,
    //    piTarget, and data.
    // (The tokenizer only makes targets that are XML names, and data without "?>", so this can't throw.)
    auto pi = ProcessingInstruction::Create(parent->NodeDocument(), piTarget.ToString(),
                                            DOMString(token.ProcessingInstructionData()))
                .ReleaseValue();

    // 7. Insert pi into targetParent before referenceChild.
    (void)dom::MutationAlgorithms::Insert(*pi, *parent, beforeSibling);
  }

  void TreeBuilder::AppendCommentToDocument(DOMStringView data) noexcept
  {
    InsertComment(data, InsertionLocation {&_document, nullptr});
  }

  void TreeBuilder::ParseGenericRawTextElement(TokenAtom token) noexcept
  {
    // 1. Insert an HTML element for the token.
    InsertHTMLElement(token);

    // 2. If the algorithm that was invoked is the generic raw text element parsing algorithm, switch the
    //    tokenizer to the RAWTEXT state; otherwise the algorithm invoked was the generic RCDATA element
    //    parsing algorithm, switch the tokenizer to the RCDATA state.
    _tokenizer.State(TokenizerState::RAWTEXT);

    // 3. Set the original insertion mode to the current insertion mode.
    _originalInsertionMode = _insertionMode;

    // 4. Then, switch the insertion mode to "text".
    _insertionMode = InsertionMode::Text;
  }

  void TreeBuilder::ParseGenericRCDATATextElement(TokenAtom token) noexcept
  {
    // 1. Insert an HTML element for the token.
    InsertHTMLElement(token);

    // 2. If the algorithm that was invoked is the generic raw text element parsing algorithm, switch the
    //    tokenizer to the RAWTEXT state; otherwise the algorithm invoked was the generic RCDATA element
    //    parsing algorithm, switch the tokenizer to the RCDATA state.
    _tokenizer.State(TokenizerState::RCDATA);

    // 3. Set the original insertion mode to the current insertion mode.
    _originalInsertionMode = _insertionMode;

    // 4. Then, switch the insertion mode to "text".
    _insertionMode = InsertionMode::Text;
  }

  namespace
  {
    /// @brief A parsed attribute's local name, namespace and prefix, as the tree builder adjusted it.
    struct ParsedAttributeQualifiedName
    {
      DOMStringView LocalName;
      DOMStringAtom Namespace {null};
      DOMStringAtom Prefix {null};
    };

    KRYS_NODISCARD ParsedAttributeQualifiedName QualifyParsedAttribute(const ParsedAttribute &attr) noexcept
    {
      if (attr.Flags == ParsedAttributeFlags {})
      {
        return {.LocalName = attr.NameView()};
      }

      ParsedAttributeQualifiedName qualified;
      size_t prefixLength = 0uz;
      if (attr.Flags.contains(ParsedAttributeFlag::IsXML))
      {
        qualified.Namespace = infra::namespaces::XML;
        qualified.Prefix = infra::namespace_prefixes::XML;
        prefixLength = 4uz; // xml + :
      }

      if (attr.Flags.contains(ParsedAttributeFlag::IsXLink))
      {
        qualified.Namespace = infra::namespaces::XLink;
        qualified.Prefix = infra::namespace_prefixes::XLink;
        prefixLength = 6uz; // xlink + :
      }

      if (attr.Flags.contains(ParsedAttributeFlag::IsXMLNS))
      {
        qualified.Namespace = infra::namespaces::XMLNS;

        // xmlns:xlink has the xmlns prefix; xmlns has none.
        if (attr.Flags.contains(ParsedAttributeFlag::HasPrefix))
        {
          qualified.Prefix = infra::namespace_prefixes::XMLNS;
          prefixLength = 6uz; // xmlns + :
        }
      }

      qualified.LocalName = attr.NameView().substr(prefixLength);
      return qualified;
    }
  }

  Ref<Element> TreeBuilder::CreateElement(const DOMStringAtom &name, const DOMStringAtom &namespaceURI,
                                          const ParsedAttributeList &attributes,
                                          ContainerNode &intendedParent) noexcept
  {
    // https://html.spec.whatwg.org/multipage/parsing.html#create-an-element-for-the-token
    // 1. If the active speculative HTML parser is not null, then return the result of creating a speculative
    //    mock element given namespace, token's tag name, token's attributes, and the parser's Document (not
    //    the isomorphic representation of it that the active speculative HTML parser parses into).
    // (Skipped: there's no speculative HTML parser.)

    // 2. Let (targetParent, referenceChild) be the adjusted insertion location given (intendedParent, null).
    auto [targetParent, referenceChild] =
      AdjustedInsertionLocation(InsertionLocation {.Parent = &intendedParent});

    // 3. Let isDropped be true if the parser's fragment parser abort requested is true, or if referenceChild
    // is
    //    non-null and referenceChild's parent is not targetParent; otherwise false.
    // (There's no fragment parser abort requested, as HTML isn't streamed.)
    bool isDropped = referenceChild && referenceChild->ParentNode() != targetParent;

    // 4. Let sanitizerConfig be the parser's parser sanitizer configuration.
    // 5. Let registry be null if isDropped is true; otherwise the result of looking up a custom element
    //    registry given targetParent if targetParent is not intendedParent and targetParent is an Element or
    //    a ShadowRoot; otherwise given intendedParent.
    RefPtr<CustomElementRegistry> registry;
    if (!isDropped)
    {
      auto &registryNode =
        targetParent != &intendedParent && (Is<Element>(*targetParent) || Is<web::ShadowRoot>(*targetParent))
          ? *targetParent
          : intendedParent;
      registry = ShareRefPtr(CustomElementAlgorithms::LookUpCustomElementRegistry(registryNode));
    }

    // 6. Let document be targetParent's node document.
    auto &document = targetParent->NodeDocument();

    // 7. Let localName be token's tag name.
    // 8. Let sanitizerAction be "Keep".
    // 9. If sanitizerConfig is not null, then set sanitizerAction to the result of getting the sanitizer
    //    action for an element name given localName, namespace, and sanitizerConfig.
    auto sanitizerAction = SanitizerActionFor(name.View(), namespaceURI);

    // 10. If sanitizerAction is not "Keep" or isDropped is true, then set document to document's appropriate
    //     template contents owner document.
    // (Skipped: there's no inert template contents owner document; see HTMLTemplateElement.)

    // 11. Let attributes be a new list.
    SmallList<const ParsedAttribute *, 10u> keptAttributes;

    // 12. For each attribute of token's attributes:
    for (auto &attr : attributes)
    {
      // 12a. If sanitizerConfig is not null:
      // 12a.i. Let attrLocalName be attribute's local name if attribute is a namespaced attribute; otherwise
      //        attribute's name.
      // 12a.ii. Let attrNamespace be attribute's namespace if attribute is a namespaced attribute; otherwise
      //         null.
      // 12a.iii. If the result of checking if a sanitizer config allows an attribute given attrLocalName,
      //          attrNamespace, attribute's value, localName, namespace, and sanitizerConfig is false, then
      //          continue.
      if (_sanitizerConfig)
      {
        auto qualified = QualifyParsedAttribute(attr);
        if (!SanitizerAlgorithms::AllowsAttribute(qualified.LocalName, qualified.Namespace, attr.ValueView(),
                                                  name.View(), namespaceURI, *_sanitizerConfig))
        {
          continue;
        }
      }

      // 12b. Append attribute to attributes.
      keptAttributes.push_back(&attr);
    }

    // 13. If document's browsing context is non-null, then optionally create a speculative mock element given
    //     namespace, localName, attributes, and document.
    // (Skipped: there are no speculative fetches.)

    auto findAttribute = [&](DOMStringView attributeName) -> const ParsedAttribute *
    {
      auto it = std::ranges::find_if(
        keptAttributes, [&](const ParsedAttribute *attr)
        { return attr->Flags == ParsedAttributeFlags {} && attr->NameView() == attributeName; });
      return it != keptAttributes.end() ? *it : nullptr;
    };

    // 14. Let is be the value of the "is" attribute in attributes, if such an attribute exists; otherwise
    // null.
    auto *isAttribute = findAttribute(u8"is");
    DOMStringAtom is = isAttribute ? DOMStringAtom(isAttribute->ValueView()) : null;

    // 15. Let keepRegistryNull be true if namespace is the HTML namespace and a customelementregistry
    // attribute
    //     exists in attributes; otherwise false.
    bool keepRegistryNull =
      namespaceURI == infra::namespaces::HTML && findAttribute(u8"customelementregistry");

    // 16. If keepRegistryNull is true, then set registry to null.
    if (keepRegistryNull)
    {
      registry = nullptr;
    }

    // 17. Let creationRegistry be registry if sanitizerAction is "Keep"; otherwise null.
    // (Elements that the sanitizer will remove or replace with their children are created with a null custom
    // element registry, so creating an element finds no custom element definition and no custom element
    // constructor runs for them.)
    auto *creationRegistry = sanitizerAction == SanitizerAction::Keep ? registry.get() : nullptr;

    // 18. Let definition be null if creationRegistry is null; otherwise the result of looking up a custom
    //     element definition given creationRegistry, namespace, localName, and is.
    // (Customized built-in elements aren't supported, so is isn't used.)
    auto *definition =
      creationRegistry
        ? CustomElementAlgorithms::LookupCustomElementDefinition(creationRegistry, namespaceURI, name)
        : nullptr;

    // 19. Let willExecuteScript be true if definition is non-null and the parser's fragment context element
    //     is null; otherwise false.
    bool willExecuteScript = definition != nullptr && !_context.has_value();

    Maybe<CustomElementReactionStack> reactionStack;
    // 20. If willExecuteScript is true:
    if (willExecuteScript)
    {
      // 20a. Increment document's throw-on-dynamic-markup-insertion counter.
      // 20b. If the JavaScript execution context stack is empty, then perform a microtask checkpoint.
      EventLoop::Current().PerformMicrotaskCheckpoint();
      // 20c. Push a new element queue onto document's relevant agent's custom element reactions stack.
      reactionStack.emplace();
    }

    // 21. Let element be the result of creating an element given document, localName, namespace, prefix, is,
    //     willExecuteScript, and creationRegistry.
    auto element = dom::ElementFactory::Create(document, {namespaceURI, null, name}, is, willExecuteScript,
                                               creationRegistry);

    // 22. If sanitizerAction is "Replace with children", then set element's custom element registry to
    //     registry.
    if (sanitizerAction == SanitizerAction::ReplaceWithChildren)
    {
      element->SetCustomElementRegistry(krys::move(registry));
    }

    // 23. If keepRegistryNull is true, then set element's keep custom element registry null to true.
    if (keepRegistryNull)
    {
      element->SetKeepCustomElementRegistryNull(true);
    }

    // 24. For each attribute of attributes, append attribute to element.
    for (auto *attr : keptAttributes)
    {
      auto qualified = QualifyParsedAttribute(*attr);
      if (attr->Flags == ParsedAttributeFlags {})
      {
        dom::ElementAlgorithms::SetAttributeValue(*element, DOMStringAtom(qualified.LocalName),
                                                  DOMString(attr->ValueView()));
      }
      else
      {
        dom::ElementAlgorithms::SetAttributeValue(*element, DOMStringAtom(qualified.LocalName),
                                                  DOMString(attr->ValueView()), qualified.Prefix,
                                                  qualified.Namespace);
      }
    }

    // 25. If willExecuteScript is true:
    // 25a. Let queue be the result of popping from document's relevant agent's custom element reactions
    // stack.
    //      (This will be the same element queue as was pushed above.)
    // 25b. Invoke custom element reactions in queue.
    // 25c. Decrement document's throw-on-dynamic-markup-insertion counter.
    reactionStack.reset();

    // 26. If element has an xmlns attribute in the XMLNS namespace whose value is not exactly the same as the
    //     element's namespace, that is a parse error. Similarly, if element has an xmlns:xlink attribute in
    //     the XMLNS namespace whose value is not the XLink Namespace, that is a parse error.
    // (Skipped: parse errors aren't reported.)

    // 27. If element is a resettable element and not a form-associated custom element, then invoke its reset
    //     algorithm.
    // (Setting the attributes in step 24 has already put a resettable element in its reset state; resetting
    // it again here would also undo what its creation set up, such as a text field's selection.)

    // 28. If element is a form-associated element and not a form-associated custom element, the form element
    //     pointer is not null, the parser is not parsing template contents, the parser's fragment context
    //     element is null, element is either not listed or doesn't have a form attribute, the intendedParent
    //     is in the same tree as the element pointed to by the form element pointer, and the parser's
    //     insertion target redirection map[the element pointed to by the form element pointer] does not
    //     exist, then associate element with the form element pointed to by the form element pointer and set
    //     element's parser inserted flag.
    // (The element joins the form when it's inserted, instead of resetting its form owner:
    // SetFormSetByParser. There's no fragment context element here, so a template on the stack of open
    // elements is what makes the parser parse template contents.)
    auto *htmlElement = DynamicDowncast<HTMLElement>(*element);
    auto *formAssociated = htmlElement && !Is<HTMLMaybeFormAssociatedCustomElement>(*htmlElement)
                             ? htmlElement->AsFormAssociatedElement()
                             : nullptr;
    if (formAssociated && _form && !_openElementStack.ContainsTemplateElement() && !_context
        && (!formAssociated->IsFormListedElement() || !htmlElement->HasAttribute(u8"form"))
        && &dom::TreeQueries::Root(intendedParent) == &dom::TreeQueries::Root(*_form)
        && !_insertionTargetRedirectionMap.contains(_form.get()))
    {
      formAssociated->SetFormSetByParser(_form.get());
    }

    // 29. Return element.
    return element;
  }

  Ref<Element> TreeBuilder::CreateElement(const StackItem &item, ContainerNode *intendedParent) noexcept
  {
    auto &node = item.Element();
    auto &parent = intendedParent != nullptr ? *intendedParent : *node.ParentNode();
    return CreateElement(node.LocalName(), node.NamespaceURI(), item.Attributes(), parent);
  }

  void TreeBuilder::ReconstructActiveFormattingElements() noexcept
  {
    // 1. If there are no entries in the list of active formatting elements, then there is nothing to
    //    reconstruct; stop this algorithm.
    if (_activeFormattingElements.IsEmpty())
    {
      return;
    }

    // 2. If the last (most recently added) entry in the list of active formatting elements is a marker,
    //    or if it is an element that is in the stack of open elements, then there is nothing to reconstruct;
    //    stop this algorithm.
    auto last = _activeFormattingElements.Last();
    if (last->IsMarker() || _openElementStack.Contains(last->Item().Element()))
    {
      return;
    }

    // 3. Let entry be the last (most recently added) element in the list of active formatting elements.
    decltype(last) entry = last;

    // Only follows the Create steps of the initial Advance loop if true.
    bool skipInitialAdvance = false;

    // Rewind
    while (true)
    {
      // 4. Rewind: If there are no entries before entry in the list of active formatting elements, then
      //    jump to the step labeled create.
      if (entry == _activeFormattingElements.begin())
      {
        skipInitialAdvance = true;
        break;
      }

      // 5. Let entry be the entry one earlier than entry in the list of active formatting elements.
      entry = std::prev(entry);

      // 6. If entry is neither a marker nor an element that is also in the stack of open elements, go
      //    to the step labeled rewind.
      if (!entry->IsMarker() && !_openElementStack.Contains(entry->Item().Element()))
      {
        continue;
      }

      break;
    }

    // Advance
    while (true)
    {
      // 7. Advance: Let entry be the element one later than entry in the list of active formatting
      //    elements.
      if (!skipInitialAdvance || entry->IsMarker())
      {
        entry = std::next(entry);
      }
      skipInitialAdvance = false;

      // 8. Create: Insert an HTML element for the token for which the element entry was created, to
      //    obtain new element.
      auto &item = entry->Item();
      auto newElement = CreateElement(item);
      InsertElementAtAdjustedInsertionLocation(*newElement);
      _openElementStack.Push({item.TagName(), item.Namespace(), *newElement, item.Attributes()});

      // 9. Replace the entry for entry in the list with an entry for new element.
      entry->ReplaceItem(_openElementStack.Bottom());

      // 10. If the entry for new element in the list of active formatting elements is not the last
      //     entry in the list, return to the step labeled advance.
      if (entry != last)
      {
        continue;
      }

      break;
    }
  }

  void TreeBuilder::ClosePElement(const TokenAtom &token) noexcept
  {
    // 1. Generate implied end tags, except for p elements.
    _openElementStack.GenerateImpliedEndTags(TagName::p);

    // 2. If the current node is not a p element, then this is a parse error.
    if (_openElementStack.Bottom().TagName() != TagName::p)
    {
      ParseError(token);
    }

    // 3. Repeatedly pop the current node off the stack of open elements until a p element has been popped.
    _openElementStack.PopUntilPopped(TagName::p, Namespace::HTML);
  }

#pragma endregion

#pragma region Adjust Attribute Algorithms

  void TreeBuilder::AdjustForeignAttributes(TokenAtom &token) noexcept
  {
    constexpr static Array<Pair<DOMStringView, ParsedAttributeFlags>, 11uz> attributesToAdjust = {
      Pair {u8"xlink:actuate",
            ParsedAttributeFlags {ParsedAttributeFlag::HasPrefix, ParsedAttributeFlag::IsXLink}},
      Pair {u8"xlink:arcrole",
            ParsedAttributeFlags {ParsedAttributeFlag::HasPrefix, ParsedAttributeFlag::IsXLink}},
      Pair {u8"xlink:href",
            ParsedAttributeFlags {ParsedAttributeFlag::HasPrefix, ParsedAttributeFlag::IsXLink}},
      Pair {u8"xlink:role",
            ParsedAttributeFlags {ParsedAttributeFlag::HasPrefix, ParsedAttributeFlag::IsXLink}},
      Pair {u8"xlink:show",
            ParsedAttributeFlags {ParsedAttributeFlag::HasPrefix, ParsedAttributeFlag::IsXLink}},
      Pair {u8"xlink:title",
            ParsedAttributeFlags {ParsedAttributeFlag::HasPrefix, ParsedAttributeFlag::IsXLink}},
      Pair {u8"xlink:type",
            ParsedAttributeFlags {ParsedAttributeFlag::HasPrefix, ParsedAttributeFlag::IsXLink}},
      Pair {u8"xml:lang", ParsedAttributeFlags {ParsedAttributeFlag::HasPrefix, ParsedAttributeFlag::IsXML}},
      Pair {u8"xml:space", ParsedAttributeFlags {ParsedAttributeFlag::HasPrefix, ParsedAttributeFlag::IsXML}},
      Pair {u8"xmlns", ParsedAttributeFlag::IsXMLNS},
      Pair {u8"xmlns:xlink",
            ParsedAttributeFlags {ParsedAttributeFlag::HasPrefix, ParsedAttributeFlag::IsXMLNS}},
    };

    for (auto &attr : token.Attributes())
    {
      for (auto &[name, flags] : attributesToAdjust)
      {
        if (attr.NameView() == name)
        {
          attr.Flags = flags;
          break;
        }
      }
    }
  }

  void TreeBuilder::AdjustSVGAttributes(TokenAtom &token) noexcept
  {
    constexpr static Array<Array<DOMStringView, 2uz>, 58uz> attributesToAdjust = {
      Array<DOMStringView, 2> {u8"attributename", u8"attributeName"},
      Array<DOMStringView, 2> {u8"attributetype", u8"attributeType"},
      Array<DOMStringView, 2> {u8"basefrequency", u8"baseFrequency"},
      Array<DOMStringView, 2> {u8"baseprofile", u8"baseProfile"},
      Array<DOMStringView, 2> {u8"calcmode", u8"calcMode"},
      Array<DOMStringView, 2> {u8"clippathunits", u8"clipPathUnits"},
      Array<DOMStringView, 2> {u8"diffuseconstant", u8"diffuseConstant"},
      Array<DOMStringView, 2> {u8"edgemode", u8"edgeMode"},
      Array<DOMStringView, 2> {u8"filterunits", u8"filterUnits"},
      Array<DOMStringView, 2> {u8"glyphref", u8"glyphRef"},
      Array<DOMStringView, 2> {u8"gradienttransform", u8"gradientTransform"},
      Array<DOMStringView, 2> {u8"gradientunits", u8"gradientUnits"},
      Array<DOMStringView, 2> {u8"kernelmatrix", u8"kernelMatrix"},
      Array<DOMStringView, 2> {u8"kernelunitlength", u8"kernelUnitLength"},
      Array<DOMStringView, 2> {u8"keypoints", u8"keyPoints"},
      Array<DOMStringView, 2> {u8"keysplines", u8"keySplines"},
      Array<DOMStringView, 2> {u8"keytimes", u8"keyTimes"},
      Array<DOMStringView, 2> {u8"lengthadjust", u8"lengthAdjust"},
      Array<DOMStringView, 2> {u8"limitingconeangle", u8"limitingConeAngle"},
      Array<DOMStringView, 2> {u8"markerheight", u8"markerHeight"},
      Array<DOMStringView, 2> {u8"markerunits", u8"markerUnits"},
      Array<DOMStringView, 2> {u8"markerwidth", u8"markerWidth"},
      Array<DOMStringView, 2> {u8"maskcontentunits", u8"maskContentUnits"},
      Array<DOMStringView, 2> {u8"maskunits", u8"maskUnits"},
      Array<DOMStringView, 2> {u8"numoctaves", u8"numOctaves"},
      Array<DOMStringView, 2> {u8"pathlength", u8"pathLength"},
      Array<DOMStringView, 2> {u8"patterncontentunits", u8"patternContentUnits"},
      Array<DOMStringView, 2> {u8"patterntransform", u8"patternTransform"},
      Array<DOMStringView, 2> {u8"patternunits", u8"patternUnits"},
      Array<DOMStringView, 2> {u8"pointsatx", u8"pointsAtX"},
      Array<DOMStringView, 2> {u8"pointsaty", u8"pointsAtY"},
      Array<DOMStringView, 2> {u8"pointsatz", u8"pointsAtZ"},
      Array<DOMStringView, 2> {u8"preservealpha", u8"preserveAlpha"},
      Array<DOMStringView, 2> {u8"preserveaspectratio", u8"preserveAspectRatio"},
      Array<DOMStringView, 2> {u8"primitiveunits", u8"primitiveUnits"},
      Array<DOMStringView, 2> {u8"refx", u8"refX"},
      Array<DOMStringView, 2> {u8"refy", u8"refY"},
      Array<DOMStringView, 2> {u8"repeatcount", u8"repeatCount"},
      Array<DOMStringView, 2> {u8"repeatdur", u8"repeatDur"},
      Array<DOMStringView, 2> {u8"requiredextensions", u8"requiredExtensions"},
      Array<DOMStringView, 2> {u8"requiredfeatures", u8"requiredFeatures"},
      Array<DOMStringView, 2> {u8"specularconstant", u8"specularConstant"},
      Array<DOMStringView, 2> {u8"specularexponent", u8"specularExponent"},
      Array<DOMStringView, 2> {u8"spreadmethod", u8"spreadMethod"},
      Array<DOMStringView, 2> {u8"startoffset", u8"startOffset"},
      Array<DOMStringView, 2> {u8"stddeviation", u8"stdDeviation"},
      Array<DOMStringView, 2> {u8"stitchtiles", u8"stitchTiles"},
      Array<DOMStringView, 2> {u8"surfacescale", u8"surfaceScale"},
      Array<DOMStringView, 2> {u8"systemlanguage", u8"systemLanguage"},
      Array<DOMStringView, 2> {u8"tablevalues", u8"tableValues"},
      Array<DOMStringView, 2> {u8"targetx", u8"targetX"},
      Array<DOMStringView, 2> {u8"targety", u8"targetY"},
      Array<DOMStringView, 2> {u8"textlength", u8"textLength"},
      Array<DOMStringView, 2> {u8"viewbox", u8"viewBox"},
      Array<DOMStringView, 2> {u8"viewtarget", u8"viewTarget"},
      Array<DOMStringView, 2> {u8"xchannelselector", u8"xChannelSelector"},
      Array<DOMStringView, 2> {u8"ychannelselector", u8"yChannelSelector"},
      Array<DOMStringView, 2> {u8"zoomandpan", u8"zoomAndPan"},
    };

    for (auto &attr : token.Attributes())
    {
      for (auto &[name, adjustedName] : attributesToAdjust)
      {
        if (attr.NameView() == name)
        {
          attr.SetName(adjustedName);
          break;
        }
      }
    }
  }

  void TreeBuilder::AdjustMathMLAttributes(TokenAtom &token) noexcept
  {
    auto &attributes = token.Attributes();

    auto attrIt =
      std::ranges::find_if(attributes, [](const auto &attr) { return attr.NameView() == u8"definitionurl"; });

    if (attrIt != attributes.end())
    {
      attrIt->SetName(u8"definitionURL");
    }
  }

#pragma endregion

#pragma region Quirks Mode Algorithms

  bool TreeBuilder::IsQuirksModeDOCTYPE(const TokenAtom &token) noexcept
  {
    krys_debug_assert(token.Type() == TokenType::DOCTYPE);

    if (token.IsForceQuirks() || token.Name() != u8"html")
    {
      return true;
    }

    auto &data = *token.DOCTYPEData();

    if (data.HasSystemIdentifier)
    {
      auto systemIdentifier = DOMStringView(data.SystemIdentifier.begin(), data.SystemIdentifier.end());
      if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(
            systemIdentifier, u8"http://www.ibm.com/data/dtd/v11/ibmxhtml1-transitional.dtd"))
      {
        return true;
      }
    }

    if (data.HasPublicIdentifier)
    {
      auto publicIdentifier = DOMStringView(data.PublicIdentifier.begin(), data.PublicIdentifier.end());

      auto Matches = [publicIdentifier](DOMStringView identifier)
      {
        return infra::StringAlgorithms::ASCIICaseInsensitiveMatch(publicIdentifier, identifier);
      };

      auto StartsWith = [publicIdentifier](DOMStringView identifier)
      {
        if (publicIdentifier.size() < identifier.size())
        {
          return false;
        }

        auto publicIdentifierPrefix = publicIdentifier.substr(0uz, identifier.size());
        return infra::StringAlgorithms::ASCIICaseInsensitiveMatch(publicIdentifierPrefix, identifier);
      };

      if (Matches(u8"-//W3O//DTD W3 HTML Strict 3.0//EN//") || Matches(u8"-/W3C/DTD HTML 4.0 Transitional/EN")
          || Matches(u8"HTML"))
      {
        return true;
      }

      if (StartsWith(u8"+//Silmaril//dtd html Pro v0r11 19970101//")
          || StartsWith(u8"-//AS//DTD HTML 3.0 asWedit + extensions//")
          || StartsWith(u8"-//AdvaSoft Ltd//DTD HTML 3.0 asWedit + extensions//")
          || StartsWith(u8"-//IETF//DTD HTML 2.0 Level 1//")
          || StartsWith(u8"-//IETF//DTD HTML 2.0 Level 2//")
          || StartsWith(u8"-//IETF//DTD HTML 2.0 Strict Level 1//")
          || StartsWith(u8"-//IETF//DTD HTML 2.0 Strict Level 2//")
          || StartsWith(u8"-//IETF//DTD HTML 2.0 Strict//") || StartsWith(u8"-//IETF//DTD HTML 2.0//")
          || StartsWith(u8"-//IETF//DTD HTML 2.1E//") || StartsWith(u8"-//IETF//DTD HTML 3.0//")
          || StartsWith(u8"-//IETF//DTD HTML 3.2 Final//") || StartsWith(u8"-//IETF//DTD HTML 3.2//")
          || StartsWith(u8"-//IETF//DTD HTML 3//") || StartsWith(u8"-//IETF//DTD HTML Level 0//")
          || StartsWith(u8"-//IETF//DTD HTML Level 1//") || StartsWith(u8"-//IETF//DTD HTML Level 2//")
          || StartsWith(u8"-//IETF//DTD HTML Level 3//") || StartsWith(u8"-//IETF//DTD HTML Strict Level 0//")
          || StartsWith(u8"-//IETF//DTD HTML Strict Level 1//")
          || StartsWith(u8"-//IETF//DTD HTML Strict Level 2//")
          || StartsWith(u8"-//IETF//DTD HTML Strict Level 3//") || StartsWith(u8"-//IETF//DTD HTML Strict//")
          || StartsWith(u8"-//IETF//DTD HTML//") || StartsWith(u8"-//Metrius//DTD Metrius Presentational//")
          || StartsWith(u8"-//Microsoft//DTD Internet Explorer 2.0 HTML Strict//")
          || StartsWith(u8"-//Microsoft//DTD Internet Explorer 2.0 HTML//")
          || StartsWith(u8"-//Microsoft//DTD Internet Explorer 2.0 Tables//")
          || StartsWith(u8"-//Microsoft//DTD Internet Explorer 3.0 HTML Strict//")
          || StartsWith(u8"-//Microsoft//DTD Internet Explorer 3.0 HTML//")
          || StartsWith(u8"-//Microsoft//DTD Internet Explorer 3.0 Tables//")
          || StartsWith(u8"-//Netscape Comm. Corp.//DTD HTML//")
          || StartsWith(u8"-//Netscape Comm. Corp.//DTD Strict HTML//")
          || StartsWith(u8"-//O'Reilly and Associates//DTD HTML 2.0//")
          || StartsWith(u8"-//O'Reilly and Associates//DTD HTML Extended 1.0//")
          || StartsWith(u8"-//O'Reilly and Associates//DTD HTML Extended Relaxed 1.0//")
          || StartsWith(u8"-//SQ//DTD HTML 2.0 HoTMetaL + extensions//")
          || StartsWith(u8"-//SoftQuad Software//DTD HoTMetaL PRO 6.0::19990601::extensions to HTML 4.0//")
          || StartsWith(u8"-//SoftQuad//DTD HoTMetaL PRO 4.0::19971010::extensions to HTML 4.0//")
          || StartsWith(u8"-//Spyglass//DTD HTML 2.0 Extended//")
          || StartsWith(u8"-//Sun Microsystems Corp.//DTD HotJava HTML//")
          || StartsWith(u8"-//Sun Microsystems Corp.//DTD HotJava Strict HTML//")
          || StartsWith(u8"-//W3C//DTD HTML 3 1995-03-24//") || StartsWith(u8"-//W3C//DTD HTML 3.2 Draft//")
          || StartsWith(u8"-//W3C//DTD HTML 3.2 Final//") || StartsWith(u8"-//W3C//DTD HTML 3.2//")
          || StartsWith(u8"-//W3C//DTD HTML 3.2S Draft//") || StartsWith(u8"-//W3C//DTD HTML 4.0 Frameset//")
          || StartsWith(u8"-//W3C//DTD HTML 4.0 Transitional//")
          || StartsWith(u8"-//W3C//DTD HTML Experimental 19960712//")
          || StartsWith(u8"-//W3C//DTD HTML Experimental 970421//") || StartsWith(u8"-//W3C//DTD W3 HTML//")
          || StartsWith(u8"-//W3O//DTD W3 HTML 3.0//") || StartsWith(u8"-//WebTechs//DTD Mozilla HTML 2.0//")
          || StartsWith(u8"-//WebTechs//DTD Mozilla HTML//"))
      {
        return true;
      }

      if (!data.HasSystemIdentifier || data.SystemIdentifier.empty())
      {
        if (StartsWith(u8"-//W3C//DTD HTML 4.01 Frameset//EN")
            || StartsWith(u8"-//W3C//DTD HTML 4.01 Transitional//EN"))
        {
          return true;
        }
      }
    }

    return false;
  }

  bool TreeBuilder::IsLimitedQuirksModeDOCTYPE(const TokenAtom &token) noexcept
  {
    krys_debug_assert(token.Type() == TokenType::DOCTYPE);

    auto &data = *token.DOCTYPEData();

    if (data.HasPublicIdentifier)
    {
      auto publicIdentifier = DOMStringView(data.PublicIdentifier.begin(), data.PublicIdentifier.end());

      auto StartsWith = [publicIdentifier](DOMStringView identifier)
      {
        if (publicIdentifier.size() < identifier.size())
        {
          return false;
        }

        auto publicIdentifierPrefix = publicIdentifier.substr(0uz, identifier.size());
        return infra::StringAlgorithms::ASCIICaseInsensitiveMatch(publicIdentifierPrefix, identifier);
      };

      if (StartsWith(u8"-//W3C//DTD XHTML 1.0 Frameset//")
          || StartsWith(u8"-//W3C//DTD XHTML 1.0 Transitional//"))
      {
        return true;
      }

      if (data.HasSystemIdentifier && !data.SystemIdentifier.empty())
      {
        if (StartsWith(u8"-//W3C//DTD HTML 4.01 Frameset//")
            || StartsWith(u8"-//W3C//DTD HTML 4.01 Transitional//"))
        {
          return true;
        }
      }
    }

    return false;
  }

#pragma endregion

#pragma region Adoption Agency Algorithms

  void TreeBuilder::RunAdoptionAgency(TokenAtom &token) noexcept
  {
    // 1. Let subject be token's tag name.
    auto subject = ParseTagName(token.Name().View());

    // 2. If the current node is an HTML element whose tag name is subject, and the current node is not
    //    in the list of active formatting elements, then pop the current node off the stack of open elements
    //    and return.
    auto &currentNode = _openElementStack.Bottom();
    if (currentNode.Namespace() == Namespace::HTML && currentNode.TagName() == subject
        && !_activeFormattingElements.Contains(currentNode.Element()))
    {
      _openElementStack.Pop();
      return;
    }

    // 3. Let outerLoopCounter be 0.
    size_t outerLoopCounter = 0uz;

    // 4. While true:
    while (true)
    {
      // 4a. If outerLoopCounter is greater than or equal to 8, then return.
      if (outerLoopCounter >= 8uz)
      {
        return;
      }

      // 4b. Increment outerLoopCounter by 1.
      outerLoopCounter++;

      // 4c. Let formattingElement be the last element in the list of active formatting elements that:
      //     - is between the end of the list and the last marker in the list, if any, or the start of the
      //     list otherwise
      //     - has the tag name subject.
      //     If there is no such element, then act as described in the "any other end tag" entry above and
      //     return.
      StackItem *formattingElement = _activeFormattingElements.FindFromLastMarker(subject, Namespace::HTML);

      if (formattingElement == nullptr)
      {
        InBodyGenericEndTag(token, subject);
        return;
      }

      // This is just for convenience; the stack item will only be destroyed right before the function
      // returns so the reference will remain valid regardless.
      auto &formattingElementNode = formattingElement->Element();

      // 4d. If formattingElement is not in the stack of open elements, then this is a parse error;
      //     remove the element from the list, and return.
      if (!_openElementStack.Contains(formattingElementNode))
      {
        ParseError(token);
        _activeFormattingElements.Remove(formattingElementNode);
        return;
      }

      // 4e. If formattingElement is in the stack of open elements, but the element is not in scope,
      //     then this is a parse error; return.
      if (!_openElementStack.HasElementInScope(formattingElementNode))
      {
        ParseError(token);
        return;
      }

      // 4f. If formattingElement is not the current node, this is a parse error. (But do not return.)
      if (&_openElementStack.Bottom().Element() != &formattingElementNode)
      {
        ParseError(token);
      }

      // 4g. Let furthestBlock be the topmost node in the stack of open elements that is lower in the
      //     stack than formattingElement, and is an element in the special category. There might not be one.
      StackItem *furthestBlock = FurthestSpecialElementBlock(formattingElementNode);

      // 4h. If there is no furthestBlock, then the UA must first repeatedly pop the current node off the
      // stack
      //     of open elements until formattingElement has been popped, then remove formattingElement from the
      //     list of active formatting elements, and finally return.
      if (furthestBlock == nullptr)
      {
        _openElementStack.PopUntilPopped(formattingElementNode);
        _activeFormattingElements.Remove(formattingElementNode);
        return;
      }

      // Save a reference to the node now in case the stack item gets destroyed. The node will still be
      // alive.
      auto &furthestBlockNode = furthestBlock->Element();

      // 4i. Let commonAncestor be the element immediately above formattingElement in the stack of open
      //     elements.
      StackItem *commonAncestor = _openElementStack.EntryBefore(formattingElementNode);

      // 4j. Let a bookmark note the position of formattingElement in the list of active formatting
      //     elements relative to the elements on either side of it in the list.
      auto bookmark = _activeFormattingElements.BookmarkFor(formattingElementNode);

      // 4k. Let node and lastNode be furthestBlock.
      Element *node = &furthestBlockNode;
      Element *lastNode = node;

      // 4l. Let pendingRedirects be an empty list.
      // (An element that is replaced with its children is not itself in the tree, so its insertion target
      // redirection map entry has to be updated when this algorithm changes where it would have been
      // inserted. The new location is only known once a later element is not itself replaced with its
      // children, so such elements are collected in pendingRedirects until then.)
      List<Ref<Element>> pendingRedirects;

      // 4m. If the parser's parser sanitizer configuration is not null: let action be the result of getting
      //     the sanitizer action for an element name given lastNode's local name, lastNode's namespace, and
      //     the parser's parser sanitizer configuration. If action is not "Keep", then set lastNode to null.
      //     If action is "Replace with children", then append furthestBlock to pendingRedirects.
      auto furthestBlockAction =
        SanitizerActionFor(furthestBlockNode.LocalName().View(), furthestBlockNode.NamespaceURI());
      if (furthestBlockAction != SanitizerAction::Keep)
      {
        lastNode = nullptr;
      }
      if (furthestBlockAction == SanitizerAction::ReplaceWithChildren)
      {
        pendingRedirects.push_back(ShareRef(furthestBlockNode));
      }

      // 4n. Let (initialTarget, initialRefNode) be the adjusted insertion location given the appropriate
      //     place for inserting a node given commonAncestor.
      auto [initialTarget, initialRefNode] =
        AdjustedInsertionLocation(AppropriatePlaceToInsertNode(&commonAncestor->Element()));

      // 4o. If the parser's fragment parser abort requested is true, or if initialRefNode is non-null and
      //     initialRefNode's parent is not initialTarget, then set lastNode to null.
      // (There's no fragment parser abort requested, as HTML isn't streamed.)
      if (initialRefNode && initialRefNode->ParentNode() != initialTarget)
      {
        lastNode = nullptr;
      }

      // 4p. Let innerLoopCounter be 0.
      size_t innerLoopCounter = 0uz;

      // 4q. Let bookmarkMoved be false.
      bool bookmarkMoved = false;

      auto ElementAbove = [&](Element &node) -> Element *
      {
        StackItem *entry = _openElementStack.EntryBefore(node);
        return entry != nullptr ? &entry->Element() : nullptr;
      };
      Element *immediatelyAbove = ElementAbove(*node);

      // 4r. While true:
      while (true)
      {
        // 4r.i. Increment innerLoopCounter by 1.
        ++innerLoopCounter;

        // 4r.ii. Let node be the element immediately above node in the stack of open elements, or if
        //        node is no longer in the stack of open elements (e.g. because it got removed by this
        //        algorithm), the element that was immediately above node in the stack of open elements before
        //        node was removed.
        node = immediatelyAbove;
        krys_debug_assert(node != nullptr);

        // Fetch the next node now in case the stack item gets destroyed.
        immediatelyAbove = ElementAbove(*node);

        // 4r.iii. If node is formattingElement, then break.
        if (node == &formattingElementNode)
        {
          break;
        }

        // 4r.iv. If innerLoopCounter is greater than 3 and node is in the list of active formatting
        //        elements, then remove node from the list of active formatting elements.
        if (innerLoopCounter > 3uz && _activeFormattingElements.Contains(*node))
        {
          _activeFormattingElements.RemoveAndUpdateBookmark(*node, bookmark);
        }

        // 4r.v. If node is not in the list of active formatting elements, then remove an element from the
        //       stack of open elements given node and continue.
        // We retrieve the entry for node here in case the previous step removes it.
        FormattingListEntry *nodeFormattingEntry = _activeFormattingElements.Find(*node);
        if (nodeFormattingEntry == nullptr)
        {
          _openElementStack.Remove(*node);
          continue;
        }

        // 4r.vi. Create an element for the token for which the element node was created, in the HTML
        //        namespace, with commonAncestor as the intended parent; replace the entry for node in the
        //        list of active formatting elements with an entry for the new element, replace the entry for
        //        node in the stack of open elements with an entry for the new element, finish parsing the
        //        children of node, and set node to the new element.
        auto newElement = CreateElement(nodeFormattingEntry->Item(), &commonAncestor->Element());
        nodeFormattingEntry->Item().UpdateElement(*newElement);
        _openElementStack.Find(*node)->UpdateElement(*newElement);
        OpenElementStack::FinishParsingChildren(*node);
        node = newElement.get();

        // 4r.vii. If bookmarkMoved is false, then move the aforementioned bookmark to be immediately after
        //         the new node in the list of active formatting elements, and set bookmarkMoved to true.
        if (!bookmarkMoved)
        {
          _activeFormattingElements.MoveBookmarkAfter(bookmark, *nodeFormattingEntry);
          bookmarkMoved = true;
        }

        // 4r.viii.-4r.ix. Let nodeAction be "Keep". If the parser's parser sanitizer configuration is not
        //                 null, then set nodeAction to the result of getting the sanitizer action for an
        //                 element name given node's local name, node's namespace, and the parser's parser
        //                 sanitizer configuration.
        auto nodeAction = SanitizerActionFor(node->LocalName().View(), node->NamespaceURI());

        // 4r.x. If nodeAction is not "Replace with children": for each replacedElement of pendingRedirects:
        //       set the parser's insertion target redirection map[replacedElement] to (node, null); empty
        //       pendingRedirects.
        if (nodeAction != SanitizerAction::ReplaceWithChildren)
        {
          for (auto &replacedElement : pendingRedirects)
          {
            RedirectInsertions(*replacedElement, {.Parent = node});
          }
          pendingRedirects.clear();
        }

        // 4r.xi. Switch on nodeAction:
        switch (nodeAction)
        {
          // "Keep": if lastNode is non-null, then append lastNode to node. Set lastNode to node.
          case SanitizerAction::Keep:
          {
            if (lastNode)
            {
              (void)dom::MutationAlgorithms::Append(*lastNode, *node);
            }
            lastNode = node;
            break;
          }
          // "Remove": if lastNode is non-null and lastNode's parent is non-null, then remove lastNode.
          // Set lastNode to null.
          case SanitizerAction::Remove:
          {
            if (lastNode && lastNode->ParentNode())
            {
              (void)dom::MutationAlgorithms::Remove(*lastNode);
            }
            lastNode = nullptr;
            break;
          }
          // "Replace with children": append node to pendingRedirects.
          case SanitizerAction::ReplaceWithChildren:
          {
            pendingRedirects.push_back(ShareRef(*node));
            break;
          }
        }
      }

      // 4s. Let insertionLocation be the appropriate place for inserting a node given commonAncestor.
      auto insertionLocation = AppropriatePlaceToInsertNode(&commonAncestor->Element());

      // 4t. Let (target, refNode) be the adjusted insertion location given insertionLocation.
      auto [target, refNode] = AdjustedInsertionLocation(insertionLocation);

      // 4u. For each replacedElement of pendingRedirects: set the parser's insertion target redirection
      //     map[replacedElement] to (target, refNode).
      for (auto &replacedElement : pendingRedirects)
      {
        RedirectInsertions(*replacedElement, {.Parent = target, .BeforeSibling = refNode});
      }

      // 4v. If lastNode is non-null, lastNode's parent is non-null, the parser's fragment parser abort
      //     requested is false, and refNode is null or its parent is target, then remove lastNode.
      // (There's no fragment parser abort requested, as HTML isn't streamed.)
      if (lastNode && lastNode->ParentNode() && (!refNode || refNode->ParentNode() == target))
      {
        (void)dom::MutationAlgorithms::Remove(*lastNode);
      }

      // 4w. If all of the following are true: lastNode is non-null; lastNode's parent is null; the parser's
      //     fragment parser abort requested is false; lastNode is not a host-including inclusive ancestor of
      //     target; target is not a Document node, or it does not have an element child; and refNode is null
      //     or its parent is target, then:
      // 4w.i. Assert: ensure pre-insert validity given lastNode, target, refNode, and « » does not throw.
      // 4w.ii. Insert lastNode into target before refNode.
      if (lastNode && !lastNode->ParentNode()
          && !dom::TreeQueries::IsHostIncludingInclusiveAncestorOf(*lastNode, *target)
          && (!Is<Document>(*target) || !dom::TreeTraversal::FirstElementChild(*target))
          && (!refNode || refNode->ParentNode() == target))
      {
        (void)dom::MutationAlgorithms::Insert(*lastNode, *target, refNode);
      }

      // 4x. Let newElement be the result of creating an element for the token for which formattingElement
      //     was created, in the HTML namespace, with furthestBlock as the intended parent.
      auto newElement = CreateElement(*formattingElement, &furthestBlockNode);

      auto newTagName = formattingElement->TagName();
      auto newTagNamespace = formattingElement->Namespace();
      auto newTagAttributes = ParsedAttributeList(formattingElement->Attributes());
      auto newFormattingElementItem = StackItem(newTagName, newTagNamespace, *newElement, newTagAttributes);
      auto newStackItem = StackItem(newTagName, newTagNamespace, *newElement, krys::move(newTagAttributes));

      // 4y. Remove formattingElement from the list of active formatting elements, and insert newElement
      //     into the list of active formatting elements at the position of the aforementioned bookmark.
      _activeFormattingElements.RemoveAndUpdateBookmark(formattingElementNode, bookmark);
      _activeFormattingElements.InsertAtBookmark(krys::move(newFormattingElementItem), bookmark);

      // 4z. Remove an element from the stack of open elements given formattingElement, and insert newElement
      //     into the stack of open elements immediately below the position of furthestBlock in that stack.
      _openElementStack.Remove(formattingElementNode);
      _openElementStack.InsertBelow(krys::move(newStackItem), furthestBlockNode);

      // 4aa. Let sanitizerAction be "Keep".
      // 4ab. If the parser's parser sanitizer configuration is not null, then set sanitizerAction to the
      //      result of getting the sanitizer action for an element name given newElement's local name,
      //      newElement's namespace, and the parser's parser sanitizer configuration.
      auto sanitizerAction = SanitizerActionFor(newElement->LocalName().View(), newElement->NamespaceURI());

      // 4ac. Let (newElementParent, newElementRefNode) be the adjusted insertion location given
      //      (furthestBlock, null).
      auto [newElementParent, newElementRefNode] =
        AdjustedInsertionLocation(InsertionLocation {.Parent = &furthestBlockNode});

      // 4ad. Switch on sanitizerAction:
      switch (sanitizerAction)
      {
        // "Replace with children": set the parser's insertion target redirection map[newElement] to
        // (newElementParent, newElementRefNode).
        case SanitizerAction::ReplaceWithChildren:
        {
          RedirectInsertions(*newElement, {.Parent = newElementParent, .BeforeSibling = newElementRefNode});
          break;
        }
        // "Remove": if the parser's fragment parser abort requested is false, then take all of the child
        // nodes of furthestBlock and append them to newElement. (There's no fragment parser abort requested,
        // as HTML isn't streamed.)
        case SanitizerAction::Remove:
        {
          while (auto *child = furthestBlockNode.FirstChild())
          {
            (void)dom::MutationAlgorithms::Append(*child, *newElement);
          }
          break;
        }
        // "Keep": if the parser's fragment parser abort requested is false, newElementRefNode is null or its
        // parent is newElementParent, and newElementParent is not a Document node or it does not have an
        // element child:
        // (There's no fragment parser abort requested, as HTML isn't streamed.)
        case SanitizerAction::Keep:
        {
          if ((newElementRefNode && newElementRefNode->ParentNode() != newElementParent)
              || (Is<Document>(*newElementParent)
                  && dom::TreeTraversal::FirstElementChild(*newElementParent)))
          {
            break;
          }

          // 4ad.i. Take all of the child nodes of furthestBlock and append them to newElement.
          while (auto *child = furthestBlockNode.FirstChild())
          {
            (void)dom::MutationAlgorithms::Append(*child, *newElement);
          }

          // 4ad.ii. Assert: ensure pre-insert validity given newElement, newElementParent, newElementRefNode,
          //         and « » does not throw.
          // 4ad.iii. Insert newElement into newElementParent before newElementRefNode.
          (void)dom::MutationAlgorithms::Insert(*newElement, *newElementParent, newElementRefNode);
          break;
        }
      }

      // 4ae. Let belowNode be the element immediately below newElement in the stack of open elements, if
      //      any; otherwise null.
      // 4af. While belowNode is non-null and the parser's insertion target redirection map[belowNode] exists:
      // 4af.i. Set the parser's insertion target redirection map[belowNode] to the adjusted insertion
      // location
      //        given (newElement, null).
      // 4af.ii. Set belowNode to the element immediately below belowNode in the stack of open elements, if
      //         any; otherwise null.
      // (Elements below furthestBlock in the stack that were replaced with their children now have newElement
      // between them and furthestBlock.)
      for (auto *below = _openElementStack.EntryAfter(*newElement);
           below && _insertionTargetRedirectionMap.contains(&below->Element());
           below = _openElementStack.EntryAfter(below->Element()))
      {
        RedirectInsertions(below->Element(),
                           AdjustedInsertionLocation(InsertionLocation {.Parent = newElement.get()}));
      }
    }
  }

  StackItem *TreeBuilder::FurthestSpecialElementBlock(const Element &formattingElement) noexcept
  {
    // Get the index of the formatting element in the open element stack.
    size_t formattingIndex = std::distance(
      _openElementStack.begin(), std::ranges::find_if(_openElementStack, [&](const auto &item)
                                                      { return &item.Element() == &formattingElement; }));

    // Look for the topmost special element in the stack of open elements that is below the formatting
    // element.
    for (size_t i = formattingIndex + 1uz; i < _openElementStack.Size(); ++i)
    {
      auto &item = _openElementStack[i];
      if (IsSpecialElement(item.TagName(), item.Namespace()))
      {
        return &item;
      }
    }

    return nullptr;
  }

#pragma endregion

#pragma region IntegrationPoint Algorithms

  bool TreeBuilder::IsMathMLTextIntegrationPoint(const Element &element) noexcept
  {
    if (element.NamespaceURI() == infra::namespaces::MathML)
    {
      auto name = ParseTagName(element.LocalName().View());
      switch (name)
      {
        case TagName::mi:
        case TagName::mo:
        case TagName::mn:
        case TagName::ms:
        case TagName::mtext:
        {
          return true;
        }
      }
    }

    return false;
  }

  bool TreeBuilder::IsHTMLIntegrationPoint(const Element &element) noexcept
  {
    if (element.NamespaceURI() == infra::namespaces::MathML)
    {
      if (element.LocalName() == u8"annotation-xml")
      {
        auto attr = element.GetAttribute(u8"encoding");
        if (attr.has_value())
        {
          auto &encoding = attr.value();
          if (infra::StringAlgorithms::ASCIICaseInsensitiveMatch(encoding, u8"text/html")
              || infra::StringAlgorithms::ASCIICaseInsensitiveMatch(encoding, u8"application/xhtml+xml"))
          {
            return true;
          }
        }

        return false;
      }
    }
    else if (element.NamespaceURI() == infra::namespaces::SVG)
    {
      auto name = ParseTagName(element.LocalName().View());
      switch (name)
      {
        case TagName::desc:
        case TagName::title:
        case TagName::foreignObject:
        {
          return true;
        }
      }
    }

    return false;
  }

#pragma endregion
}
