#pragma once

#include "Krystal.Core/Macros.hpp"
#include "Krystal.Web/Dom/Nodes/DocumentFragment.hpp"
#include "Krystal.Web/Html/Parser/InputStream.hpp"
#include "Krystal.Web/Html/Parser/OpenElementStack.hpp"
#include "Krystal.Web/Html/Parser/Tokenizer.hpp"
#include "Krystal.Web/Html/Parser/TreeBuilder.hpp"

namespace krys::web
{
  class HTMLDocument;
}

namespace krys::web::html
{
  class DocumentParser : public RefCounted<DocumentParser>
  {
    HTMLDocument &_document;
    InputStream _input;
    Tokenizer _tokenizer;
    TreeBuilder _treeBuilder;
    Maybe<StackItem> _fragmentParsingContext;

    /// @see https://html.spec.whatwg.org/multipage/parsing.html#script-nesting-level
    uint32 _scriptNestingLevel {0u};

    /// @see https://html.spec.whatwg.org/multipage/parsing.html#parser-pause-flag
    bool _paused {false};

  public:
    DocumentParser(HTMLDocument &document) noexcept;

    /// @brief Parses @p input as the children of @p target, an element or a shadow root (whose host is then
    /// the context).
    /// @param scriptingMode The parse's runScripts: `Fragment` if true, `Inert` if not.
    /// @see https://html.spec.whatwg.org/multipage/parsing.html#html-fragment-parsing-algorithm
    KRYS_NODISCARD static Ref<DocumentFragment>
      ParseFragment(ContainerNode &target, utf8_string input, bool allowDeclarativeShadowRoots = false,
                    ParserScriptingMode scriptingMode = ParserScriptingMode::Inert,
                    Maybe<SanitizerConfig> &&sanitizerConfig = null) noexcept;

    /// @brief The element whose children @p target's are parsed as: @p target, or a shadow root's host.
    /// @see https://html.spec.whatwg.org/multipage/parsing.html#determine-the-parser-context-element
    KRYS_NODISCARD static Element &ParserContextElement(ContainerNode &target) noexcept;

    /// @brief A parser for @p target's children, parsing into @p tempDocument and inserting at
    /// @p insertionLocation.
    /// @param scriptingMode The parse's runScripts: `Fragment` if true, `Inert` if not.
    /// @see https://html.spec.whatwg.org/multipage/parsing.html#initialize-an-html-fragment-parser
    KRYS_NODISCARD static Ref<DocumentParser>
      InitializeFragmentParser(HTMLDocument &tempDocument, ContainerNode &target,
                               InsertionLocation insertionLocation, bool allowDeclarativeShadowRoots,
                               ParserScriptingMode scriptingMode,
                               Maybe<SanitizerConfig> &&sanitizerConfig) noexcept;

    /// @brief Sets the parser sanitizer configuration; null for none.
    /// @see https://html.spec.whatwg.org/multipage/parsing.html#parser-sanitizer-configuration
    void SanitizerConfiguration(Maybe<SanitizerConfig> &&configuration) noexcept
    {
      _treeBuilder.SanitizerConfiguration(krys::move(configuration));
    }

    void PumpTokenizer() noexcept;

    /// @brief Makes the parser take all its input as text, in a `pre` element: a text document's parser.
    /// @see https://html.spec.whatwg.org/multipage/document-lifecycle.html#navigate-text
    void StartPlainText() noexcept;

    KRYS_NODISCARD InputStream &InputStream() noexcept
    {
      return _input;
    }

    KRYS_NODISCARD bool IsStopped() const noexcept
    {
      return _paused;
    }

    void ScriptingMode(ParserScriptingMode scriptingMode) noexcept
    {
      _treeBuilder.ScriptingMode(scriptingMode);
    }

    ParserScriptingMode ScriptingMode() const noexcept
    {
      return _treeBuilder.ScriptingMode();
    }

    void TokenizerState(TokenizerState state) noexcept
    {
      _tokenizer.State(state);
    }

    void FormElement(HTMLFormElement &form) noexcept
    {
      _treeBuilder.FormElement(form);
    }

    KRYS_NODISCARD OpenElementStack &GetOpenElementStack() noexcept
    {
      return _treeBuilder.GetOpenElementStack();
    }

    void ResetInsertionModeAppropriately() noexcept
    {
      _treeBuilder.ResetInsertionModeAppropriately();
    }
  };
}
