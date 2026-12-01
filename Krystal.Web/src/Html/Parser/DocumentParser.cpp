#include "Krystal.Web/Html/Parser/DocumentParser.hpp"
#include "Krystal.Web/Dom/Internals/Iterators/SubtreeRanges.hpp"
#include "Krystal.Web/Dom/Nodes/Algorithms/DocumentAlgorithms.hpp"
#include "Krystal.Web/Dom/Nodes/ElementFactory.hpp"
#include "Krystal.Web/Dom/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/Dom/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/Dom/Trees/MutationAlgorithms.hpp"
#include "Krystal.Web/Html/CustomElements/CustomElementAlgorithms.hpp"
#include "Krystal.Web/Page/Settings.hpp"

namespace krys::web::html
{
  DocumentParser::DocumentParser(HTMLDocument &document) noexcept
      : _document(document), _input(),
        _tokenizer(_input, [&]() { return _treeBuilder.IsCDATASectionAllowedInCurrentContext(); }),
        _treeBuilder(document, _tokenizer, _fragmentParsingContext)
  {
  }

  Element &DocumentParser::ParserContextElement(ContainerNode &target) noexcept
  {
    // 1. If target is an Element, then return target.
    if (auto *element = DynamicDowncast<Element>(target))
    {
      return *element;
    }

    // 2. Assert: target's host is not null.
    auto *host = Downcast<DocumentFragment>(target).Host();
    krys_assert(host);

    // 3. Return target's host.
    return *host;
  }

  Ref<DocumentParser> DocumentParser::InitializeFragmentParser(
    HTMLDocument &tempDocument, ContainerNode &target, InsertionLocation insertionLocation,
    bool allowDeclarativeShadowRoots, ParserScriptingMode scriptingMode,
    Maybe<SanitizerConfig> &&sanitizerConfig) noexcept
  {
    // 1. Let contextElement be the parser context element given target.
    auto &contextElement = ParserContextElement(target);

    // 2. Let contextDocument be contextElement's node document.
    auto &contextDocument = contextElement.NodeDocument();
    tempDocument.SetSettings(ShareRef(contextDocument.GetSettings()));

    // 3. If contextDocument is in quirks mode, then set tempDocument's mode to "quirks".
    if (contextDocument._quirksMode == dom::QuirksMode::Quirks)
    {
      tempDocument.SetQuirksMode(dom::QuirksMode::Quirks);
    }
    // 4. Otherwise, if contextDocument is in limited-quirks mode, then set tempDocument's mode to
    //    "limited-quirks".
    else if (contextDocument._quirksMode == dom::QuirksMode::LimitedQuirks)
    {
      tempDocument.SetQuirksMode(dom::QuirksMode::LimitedQuirks);
    }

    // 5. Let parser be a new HTML parser, associated with tempDocument.
    // 7. Set parser's allow declarative shadow roots to allowDeclarativeShadowRoots.
    // (The parser's allow declarative shadow roots is kept by its document.)
    if (allowDeclarativeShadowRoots)
    {
      tempDocument._allowDeclarativeShadowRoots = true;
    }
    auto parser = CreateRef<DocumentParser>(tempDocument);

    // 6. Set parser's fragment context element to contextElement.
    // (It's set with the start tag token of contextElement in step 17.)

    // 8. Set parser's parser sanitizer configuration to sanitizerConfig.
    parser->SanitizerConfiguration(krys::move(sanitizerConfig));

    // 9. Set parser's script target document to contextDocument if runScripts is true; otherwise
    //    tempDocument.
    // 10. Set parser's parser scripting disabled to true if scripting is disabled for contextDocument;
    //     otherwise false.
    // (The parser's scripting mode stands for both: Fragment if runScripts is true (scripts target
    // contextDocument), Inert if not (they target tempDocument), and Disabled if scripting is disabled.)
    parser->ScriptingMode(contextDocument.IsScriptingDisabled() ? ParserScriptingMode::Disabled
                                                                : scriptingMode);

    // 11. Set the state of parser's tokenization stage as follows, switching on contextElement:
    auto contextTagName = ParseTagName(contextElement.LocalName().View());
    auto contextNamespace = ParseNamespace(contextElement.NamespaceURI().View());
    switch (contextTagName)
    {
      // Switch the tokenizer to the RCDATA state.
      case TagName::title:
      case TagName::textarea:
      {
        if (contextNamespace == Namespace::HTML)
        {
          parser->TokenizerState(TokenizerState::RCDATA);
        }

        break;
      }
      // Switch the tokenizer to the RAWTEXT state.
      case TagName::style:
      case TagName::xmp:
      case TagName::iframe:
      case TagName::noembed:
      case TagName::noframes:
      {
        if (contextNamespace == Namespace::HTML)
        {
          parser->TokenizerState(TokenizerState::RAWTEXT);
        }

        break;
      }
      // Switch the tokenizer to the script data state.
      case TagName::script:
      {
        if (contextNamespace == Namespace::HTML)
        {
          parser->TokenizerState(TokenizerState::ScriptData);
        }

        break;
      }
      // If parser's parser scripting disabled is false, then switch the tokenizer to the RAWTEXT state.
      // Otherwise, leave the tokenizer in the data state.
      case TagName::noscript:
      {
        if (contextNamespace == Namespace::HTML && parser->ScriptingMode() != ParserScriptingMode::Disabled)
        {
          parser->TokenizerState(TokenizerState::RAWTEXT);
        }

        break;
      }
      // Switch the tokenizer to the PLAINTEXT state.
      case TagName::plaintext:
      {
        if (contextNamespace == Namespace::HTML)
        {
          parser->TokenizerState(TokenizerState::PLAINTEXT);
        }

        break;
      }
    }

    // 12. Let root be the result of creating an element given tempDocument, "html", the HTML namespace, null,
    //     null, false, and the result of looking up a custom element registry given target.
    QualifiedName name {infra::namespaces::HTML, null, u8"html", TagName::html, Namespace::HTML};
    auto root = dom::ElementFactory::Create(tempDocument, name, null, false,
                                            CustomElementAlgorithms::LookUpCustomElementRegistry(target));

    // 13. Append root to tempDocument.
    (void)dom::MutationAlgorithms::Append(*root, tempDocument);

    // 14. Set up parser's stack of open elements so that it contains just the single element root.
    parser->GetOpenElementStack().Push(StackItem(TagName::html, Namespace::HTML, *root, {}));

    // 15. Set parser's insertion target redirection map[root] to insertionLocation.
    parser->_treeBuilder.RedirectInsertions(*root, insertionLocation);

    // 16. If contextElement is a template element, then push "in template" onto parser's stack of template
    //     insertion modes so that it is the new current template insertion mode.
    if (Is<HTMLTemplateElement>(contextElement))
    {
      parser->_treeBuilder.PushTemplateInsertionMode(InsertionMode::InTemplate);
    }

    // 17. Create a start tag token whose name is the local name of contextElement and whose attributes are
    // the
    //     attributes of contextElement. Let this start tag token be the start tag token of contextElement;
    //     e.g. for the purposes of determining if it is an HTML integration point.
    ParsedAttributeList attributes;
    for (const auto &attrName : contextElement.GetAttributeNames())
    {
      ParsedAttribute attribute {};
      attribute.Name.assign(attrName.begin(), attrName.end());

      auto attrValue = contextElement.GetAttribute(DOMStringAtom(attrName));
      if (attrValue.has_value())
      {
        attribute.Value.assign(attrValue->begin(), attrValue->end());
      }
      attributes.emplace_back(krys::move(attribute));
    }
    parser->_fragmentParsingContext.emplace(contextTagName, contextNamespace, contextElement,
                                            krys::move(attributes));

    // 18. Reset parser's insertion mode appropriately.
    parser->ResetInsertionModeAppropriately();

    // 19. Set parser's form element pointer to the nearest node to contextElement that is a form element
    //     (going straight up the ancestor chain, and including the element itself, if it is a form element),
    //     if any. (If there is no such form element, the form element pointer keeps its initial value, null.)
    auto range = dom::InclusiveAncestorRange(contextElement);
    auto form = dom::FirstOfType<HTMLFormElement>(range);
    if (form != range.end())
    {
      parser->FormElement(Downcast<HTMLFormElement>(*form));
    }

    // 20. Return parser.
    return parser;
  }

  Ref<DocumentFragment> DocumentParser::ParseFragment(ContainerNode &target, utf8_string input,
                                                      bool allowDeclarativeShadowRoots,
                                                      ParserScriptingMode scriptingMode,
                                                      Maybe<SanitizerConfig> &&sanitizerConfig) noexcept
  {
    // (runScripts is scriptingMode: Fragment if true, Inert if not.)
    krys_debug_assert(scriptingMode == ParserScriptingMode::Inert
                      || scriptingMode == ParserScriptingMode::Fragment);

    // 1. Let document be a Document node whose type is "html".
    auto document = CreateRef<HTMLDocument>();

    // 2. Let fragment be the result of creating a document fragment given document if sanitizerConfig is
    //    non-null; otherwise target's node document.
    // (When sanitizing, the fragment belongs to the inert document, so that elements that the sanitizer
    // removes are never created in target's node document.)
    auto fragment =
      sanitizerConfig ? document->CreateDocumentFragment() : target.NodeDocument().CreateDocumentFragment();

    // 3. Let parser be the result of initializing an HTML fragment parser given document, target, (fragment,
    //    null), allowDeclarativeShadowRoots, runScripts, and sanitizerConfig.
    auto parser =
      InitializeFragmentParser(*document, target, {.Parent = fragment.get()}, allowDeclarativeShadowRoots,
                               scriptingMode, krys::move(sanitizerConfig));

    // 4. Place the input into the input stream for parser. The encoding confidence is irrelevant.
    parser->InputStream().Append(krys::move(input), IsEOF::Yes);

    // 5. Start parser and let it run until it has consumed all the characters just inserted into the input
    //    stream.
    parser->PumpTokenizer();

    // 6. Adopt fragment into target's node document.
    if (&fragment->NodeDocument() != &target.NodeDocument())
    {
      (void)dom::DocumentAlgorithms::AdoptNode(*fragment, target.NodeDocument());
    }

    // 7. Return fragment.
    return fragment;
  }

  void DocumentParser::StartPlainText() noexcept
  {
    // https://html.spec.whatwg.org/multipage/document-lifecycle.html#navigate-text
    // 3. ... Before any script execution occurs, the user agent must wait for scripts may run for the
    //    newly-created document to be true for the Document. When no bytes have yet been obtained, the user
    //    agent must act as if the tree builder had emitted a start tag token with tag name "pre" followed by
    //    a single U+000A LINE FEED (LF) character, and switch the HTML parser's tokenizer to the PLAINTEXT
    //    state.
    Token token;
    token.BeginStartTag(U'p');
    token.AppendToName(U'r');
    token.AppendToName(U'e');
    _treeBuilder.ProcessToken(TokenAtom(token));
    token.AppendToCharacters(U'\n');
    _treeBuilder.ProcessToken(TokenAtom(token));
    _tokenizer.State(TokenizerState::PLAINTEXT);
  }

  void DocumentParser::PumpTokenizer() noexcept
  {
    while (!IsStopped())
    {
      NextTokenPtr token = _tokenizer.NextToken();
      if (!token)
      {
        break;
      }

      TokenAtom tokenAtom(*token);
      _treeBuilder.ProcessToken(krys::move(tokenAtom));
    }

    // The text the tokens gave is inserted once they've been processed, as the parser's task (or a fragment
    // parser's run) ends with flushing pending text.
    // @see https://html.spec.whatwg.org/multipage/document-lifecycle.html#navigate-html
    _treeBuilder.FlushPendingText();
  }
}
