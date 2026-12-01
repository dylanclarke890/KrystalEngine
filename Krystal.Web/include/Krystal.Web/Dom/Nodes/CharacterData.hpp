#pragma once

#include "Krystal.Web/Dom/Nodes/Node.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"
#include "Krystal.Web/Dom/Types/NodeOrString.hpp"

namespace krys::web::html
{
  struct SetHTMLOptions;
  struct SetHTMLUnsafeOptions;
}

namespace krys::web::dom
{
  class TextAlgorithms;
}

namespace krys::web
{
  class Document;

  /// @brief A node with data: a Text, Comment or ProcessingInstruction node.
  /// @see https://dom.spec.whatwg.org/#interface-characterdata
  class CharacterData : public Node
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(CharacterData);

    friend class dom::TextAlgorithms;

  private:
    /// @see https://dom.spec.whatwg.org/#concept-cd-data
    DOMString _data;

  protected:
    CharacterData(Document &document, DOMString data, dom::NodeType type,
                  dom::NodeFlags flags = dom::NodeFlags {}) noexcept;

  public:
#pragma region CharacterData - https://dom.spec.whatwg.org/#characterdata

    /// @see https://dom.spec.whatwg.org/#dom-characterdata-data
    KRYS_NODISCARD const DOMString &Data() const noexcept
    {
      return _data;
    }

    /// @see https://dom.spec.whatwg.org/#dom-characterdata-data
    ExceptionOr<void> Data(DOMString data) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-characterdata-length
    KRYS_NODISCARD size_t Length() const noexcept
    {
      return _data.size();
    }

    /// @see https://dom.spec.whatwg.org/#dom-characterdata-substringdata
    KRYS_NODISCARD ExceptionOr<DOMString> SubstringData(size_t offset, size_t count) const noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-characterdata-appenddata
    ExceptionOr<void> AppendData(DOMString data) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-characterdata-insertdata
    ExceptionOr<void> InsertData(size_t offset, DOMString data) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-characterdata-deletedata
    ExceptionOr<void> DeleteData(size_t offset, size_t count) noexcept;

    /// @see https://dom.spec.whatwg.org/#dom-characterdata-replacedata
    ExceptionOr<void> ReplaceData(size_t offset, size_t count, DOMString data) noexcept;

#pragma endregion

#pragma region Node - https://dom.spec.whatwg.org/#node

    /// @see https://dom.spec.whatwg.org/#dom-node-nodevalue
    KRYS_NODISCARD Maybe<DOMString> NodeValue() const noexcept final
    {
      return _data;
    }

    /// @see https://dom.spec.whatwg.org/#dom-node-nodevalue
    ExceptionOr<void> NodeValue(DOMString value) noexcept final
    {
      return Data(krys::move(value));
    }

    /// @see https://dom.spec.whatwg.org/#dom-node-textcontent
    KRYS_NODISCARD Maybe<DOMString> TextContent() const noexcept final
    {
      return _data;
    }

    /// @see https://dom.spec.whatwg.org/#dom-node-textcontent
    ExceptionOr<void> TextContent(DOMString value) noexcept final
    {
      return Data(krys::move(value));
    }

#pragma endregion

#pragma region NonDocumentTypeChildNode Mixin - https://dom.spec.whatwg.org/#nondocumenttypechildnode

    /// @brief Returns the first preceding sibling that is an element; otherwise null.
    /// @see https://dom.spec.whatwg.org/#dom-nondocumenttypechildnode-previouselementsibling
    KRYS_NODISCARD RefPtr<const Element> PreviousElementSibling() const noexcept;

    /// @brief Returns the first preceding sibling that is an element; otherwise null.
    /// @see https://dom.spec.whatwg.org/#dom-nondocumenttypechildnode-previouselementsibling
    KRYS_NODISCARD RefPtr<Element> PreviousElementSibling() noexcept;

    /// @brief Returns the first following sibling that is an element; otherwise null.
    /// @see https://dom.spec.whatwg.org/#dom-nondocumenttypechildnode-nextelementsibling
    KRYS_NODISCARD RefPtr<const Element> NextElementSibling() const noexcept;

    /// @brief Returns the first following sibling that is an element; otherwise null.
    /// @see https://dom.spec.whatwg.org/#dom-nondocumenttypechildnode-nextelementsibling
    KRYS_NODISCARD RefPtr<Element> NextElementSibling() noexcept;

#pragma endregion

#pragma region NonDocumentTypeChildNode Mixin (HTML extensions) - https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#NonDocumentTypeChildNode-partial

    /// @brief Inserts before the node @p html, parsed as HTML in its parent's context, sanitized by @p
    /// options (the default configuration if it gives none) with unsafe content removed.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-nondocumenttypechildnode-beforehtml
    ExceptionOr<void> BeforeHTML(DOMStringView html, const html::SetHTMLOptions &options) noexcept;

    /// @brief The same, with default options.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-nondocumenttypechildnode-beforehtml
    ExceptionOr<void> BeforeHTML(DOMStringView html) noexcept;

    /// @brief Inserts after the node @p html, parsed as HTML in its parent's context, sanitized by @p options
    /// (the default configuration if it gives none) with unsafe content removed.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-nondocumenttypechildnode-afterhtml
    ExceptionOr<void> AfterHTML(DOMStringView html, const html::SetHTMLOptions &options) noexcept;

    /// @brief The same, with default options.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-nondocumenttypechildnode-afterhtml
    ExceptionOr<void> AfterHTML(DOMStringView html) noexcept;

    /// @brief Replaces the node with @p html, parsed as HTML in its parent's context, sanitized by @p options
    /// (the default configuration if it gives none) with unsafe content removed.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-nondocumenttypechildnode-replacewithhtml
    ExceptionOr<void> ReplaceWithHTML(DOMStringView html, const html::SetHTMLOptions &options) noexcept;

    /// @brief The same, with default options.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-nondocumenttypechildnode-replacewithhtml
    ExceptionOr<void> ReplaceWithHTML(DOMStringView html) noexcept;

    /// @brief Inserts before the node @p html, parsed as HTML in its parent's context; sanitized only if @p
    /// options gives a sanitizer.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-nondocumenttypechildnode-beforehtmlunsafe
    ExceptionOr<void> BeforeHTMLUnsafe(DOMStringView html,
                                       const html::SetHTMLUnsafeOptions &options) noexcept;

    /// @brief The same, with default options.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-nondocumenttypechildnode-beforehtmlunsafe
    ExceptionOr<void> BeforeHTMLUnsafe(DOMStringView html) noexcept;

    /// @brief Inserts after the node @p html, parsed as HTML in its parent's context; sanitized only if @p
    /// options gives a sanitizer.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-nondocumenttypechildnode-afterhtmlunsafe
    ExceptionOr<void> AfterHTMLUnsafe(DOMStringView html, const html::SetHTMLUnsafeOptions &options) noexcept;

    /// @brief The same, with default options.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-nondocumenttypechildnode-afterhtmlunsafe
    ExceptionOr<void> AfterHTMLUnsafe(DOMStringView html) noexcept;

    /// @brief Replaces the node with @p html, parsed as HTML in its parent's context; sanitized only if @p
    /// options gives a sanitizer.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-nondocumenttypechildnode-replacewithhtmlunsafe
    ExceptionOr<void> ReplaceWithHTMLUnsafe(DOMStringView html,
                                            const html::SetHTMLUnsafeOptions &options) noexcept;

    /// @brief The same, with default options.
    /// @see https://html.spec.whatwg.org/multipage/dynamic-markup-insertion.html#dom-nondocumenttypechildnode-replacewithhtmlunsafe
    ExceptionOr<void> ReplaceWithHTMLUnsafe(DOMStringView html) noexcept;

#pragma endregion

#pragma region ChildNode Mixin - https://dom.spec.whatwg.org/#childnode

    /// @brief Inserts `nodes` just before `this`, while replacing strings in `nodes` with equivalent Text
    /// nodes.
    /// @throws HierarchyRequestError if the constraints of the node tree are violated.
    /// @see https://dom.spec.whatwg.org/#dom-childnode-before
    ExceptionOr<void> Before(const List<dom::NodeOrString> &nodes) noexcept;

    /// @brief Inserts `nodes` just after `this`, while replacing strings in `nodes` with equivalent Text
    /// nodes.
    /// @throws HierarchyRequestError if the constraints of the node tree are violated.
    /// @see https://dom.spec.whatwg.org/#dom-childnode-after
    ExceptionOr<void> After(const List<dom::NodeOrString> &nodes) noexcept;

    /// @brief Replaces `this` with `nodes`, while replacing strings in `nodes` with equivalent Text nodes.
    /// @throws HierarchyRequestError if the constraints of the node tree are violated.
    /// @see https://dom.spec.whatwg.org/#dom-childnode-replacewith
    ExceptionOr<void> ReplaceWith(const List<dom::NodeOrString> &nodes) noexcept;

    /// @brief Removes `this`.
    /// @see https://dom.spec.whatwg.org/#dom-childnode-remove
    ExceptionOr<void> Remove() noexcept;

#pragma endregion

    /// @brief Whether the data is empty or only ASCII whitespace.
    KRYS_NODISCARD bool ContainsOnlyASCIIWhitespace() const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::CharacterData)
  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    return node.IsCharacterDataNode();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
