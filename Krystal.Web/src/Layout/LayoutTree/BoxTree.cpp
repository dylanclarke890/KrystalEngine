#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeCharacters.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBRElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/Text/TextUtil.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Rendering/AnonymousStyle.hpp"
#include <algorithm>

namespace krys::web::layout
{
  namespace
  {
    KRYS_NODISCARD Box::NodeType BoxTreeNodeType(const Document &document, const Element &element) noexcept
    {
      if (&element == document.DocumentElement().get())
      {
        return Box::NodeType::DocumentElement;
      }
      if (&element == document.Body().get())
      {
        return Box::NodeType::Body;
      }
      if (auto *htmlElement = DynamicDowncast<HTMLElement>(element);
          htmlElement && Is<HTMLBRElement>(*htmlElement))
      {
        return Box::NodeType::LineBreak;
      }
      return Box::NodeType::GenericElement;
    }

    /// @brief Whether @p text is all white space that @p style collapses away next to block-level boxes.
    KRYS_NODISCARD bool IsCollapsibleWhiteSpace(utf8_stringview text,
                                                const css::ComputedStyle &style) noexcept
    {
      return css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse())
             && std::ranges::all_of(text,
                                    [](char8_t character)
                                    {
                                      return character == u8' ' || character == u8'\t' || character == u8'\n'
                                             || character == u8'\r' || character == u8'\f';
                                    });
    }

    KRYS_NODISCARD EnumSet<InlineTextBox::ContentCharacteristic>
      TextContentCharacteristics(utf8_stringview text, const css::ComputedStyle &style) noexcept
    {
      using ContentCharacteristic = InlineTextBox::ContentCharacteristic;
      auto characteristics = EnumSet<ContentCharacteristic> {};
      auto codePath = CharacterRangeCodePath(text);
      auto canUseSimpleFontCodePath = codePath == TextCodePath::Simple;
      if (canUseSimpleFontCodePath)
      {
        characteristics.Add(ContentCharacteristic::CanUseSimpleFontCodepath);
      }
      if (codePath == TextCodePath::SimpleWithGlyphOverflow)
      {
        characteristics.Add(ContentCharacteristic::ShouldUseSimpleGlyphOverflowCodePath);
      }
      if (canUseSimpleFontCodePath
          && TextUtil::CanUseSimplifiedTextMeasuring(
            text, style.GetFontCascade(), css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()),
            nullptr))
      {
        characteristics.Add(ContentCharacteristic::CanUseSimplifiedContentMeasuring);
      }
      if (TextUtil::HasPositionDependentContentWidth(text))
      {
        characteristics.Add(ContentCharacteristic::HasPositionDependentContentWidth);
      }
      if (TextUtil::ContainsStrongDirectionalityText(text))
      {
        characteristics.Add(ContentCharacteristic::HasStrongDirectionalityContent);
      }
      return characteristics;
    }

    struct BoxTreeBuilder
    {
      Document &Document;
      HashMap<const Box *, Ref<Node>> &Nodes;

      KRYS_NODISCARD UniquePtr<Box> CreateBox(Node &node, const css::ComputedStyle &parentStyle) noexcept
      {
        if (auto *text = DynamicDowncast<web::Text>(node))
        {
          return CreateTextBox(*text, parentStyle);
        }
        auto *element = DynamicDowncast<Element>(node);
        auto *style = element ? element->ExistingComputedStyle() : nullptr;
        if (!style)
        {
          return nullptr;
        }

        if (auto *htmlElement = DynamicDowncast<HTMLElement>(*element);
            htmlElement && Is<HTMLImageElement>(*htmlElement))
        {
          return CreateImageBox(Downcast<HTMLImageElement>(*htmlElement), *style);
        }

        // A float's or an absolutely positioned box's display is blockified.
        auto display = style->Display();
        auto isBlock = display == css::computed::Display::Block || display == css::computed::Display::FlowRoot
                       || display == css::computed::Display::InlineBlock;
        if (!isBlock && display != css::computed::Display::Inline)
        {
          return nullptr;
        }
        auto box = CreateUnique<ElementBox>(
          Box::ElementAttributes {BoxTreeNodeType(Document, *element), Box::AnonymousBox::No},
          css::ComputedStyle::Clone(*style));
        if (isBlock)
        {
          AppendBlockContainerChildren(*box, *element);
        }
        else
        {
          AppendInlineBoxChildren(*box, *element);
        }
        Nodes.insert_or_assign(box.get(), ShareRef(static_cast<Node &>(*element)));
        return box;
      }

      /// @brief A replaced box showing @p image's image, sized by it once it has loaded.
      KRYS_NODISCARD UniquePtr<Box> CreateImageBox(HTMLImageElement &image,
                                                   const css::ComputedStyle &style) noexcept
      {
        auto display = style.Display();
        if (display != css::computed::Display::Inline && display != css::computed::Display::Block
            && display != css::computed::Display::InlineBlock)
        {
          return nullptr;
        }
        // FIXME: The broken image icon and the alt text of images that haven't loaded or failed to.
        auto attributes = ElementBox::ReplacedAttributes {};
        if (auto *cachedImage = image.GetCachedImage(); cachedImage && cachedImage->HasImage())
        {
          // FIXME: The density of images chosen from a srcset.
          attributes.IntrinsicSize =
            cachedImage->ImageSizeForRenderer(nullptr, style.UsedZoom(), CachedImage::IntrinsicSize);
          attributes.Image = ShareRefPtr(cachedImage->GetImage());
        }
        auto box =
          CreateUnique<ElementBox>(Box::ElementAttributes {Box::NodeType::Image, Box::AnonymousBox::No},
                                   krys::move(attributes), css::ComputedStyle::Clone(style));
        Nodes.insert_or_assign(box.get(), ShareRef(static_cast<Node &>(image)));
        return box;
      }

      KRYS_NODISCARD UniquePtr<Box> CreateTextBox(web::Text &text,
                                                  const css::ComputedStyle &parentStyle) noexcept
      {
        const auto &content = text.Data();
        if (content.empty())
        {
          return nullptr;
        }
        auto style = CreateAnonymousStyleWithDisplay(parentStyle, css::computed::Display::Inline);
        auto characteristics = TextContentCharacteristics(content, style);
        auto box = CreateUnique<InlineTextBox>(content, false, characteristics, krys::move(style));
        Nodes.insert_or_assign(box.get(), ShareRef(static_cast<Node &>(text)));
        return box;
      }

      /// @brief Appends the boxes @p parent's children generate. A block container holds either block-level
      /// boxes or inline-level content, so if there are both, each run of inline-level content is wrapped in
      /// an anonymous block box, and runs of collapsible white space are dropped.
      /// @see https://www.w3.org/TR/CSS2/visuren.html#anonymous-block-level
      void AppendBlockContainerChildren(ElementBox &parentBox, Element &parent) noexcept
      {
        List<UniquePtr<Box>> children;
        for (auto *child = parent.FirstChild(); child; child = child->NextSibling())
        {
          if (auto box = CreateBox(*child, parentBox.Style()))
          {
            children.push_back(krys::move(box));
          }
        }
        auto hasBlockLevelBox = std::ranges::any_of(children, [](const auto &box)
                                                    { return box->IsBlockLevelBox() && box->IsInFlow(); });
        auto hasInlineLevelBox =
          std::ranges::any_of(children, [](const auto &box) { return !box->IsBlockLevelBox(); });
        if (!hasBlockLevelBox || !hasInlineLevelBox)
        {
          for (auto &box : children)
          {
            parentBox.AppendChild(krys::move(box));
          }
          return;
        }

        // Floats and absolutely positioned boxes aren't in flow: one next to inline-level content (other than
        // collapsible white space) goes in its anonymous block, and otherwise it stays a sibling of the
        // block-level boxes.
        auto nextInFlowIsInlineLevel = [&](size_t index)
        {
          for (; index < children.size(); ++index)
          {
            const auto &box = *children[index];
            auto *text = DynamicDowncast<InlineTextBox>(box);
            if (box.IsInFlow() && !(text && IsCollapsibleWhiteSpace(text->Content(), text->Style())))
            {
              return !box.IsBlockLevelBox();
            }
          }
          return false;
        };
        UniquePtr<ElementBox> anonymousBlock;
        auto anonymousBlockHasContent = false;
        auto appendAnonymousBlock = [&]
        {
          if (anonymousBlock && anonymousBlockHasContent)
          {
            parentBox.AppendChild(krys::move(anonymousBlock));
          }
          anonymousBlock = nullptr;
          anonymousBlockHasContent = false;
        };
        for (size_t index = 0; index < children.size(); ++index)
        {
          auto &box = children[index];
          auto isOutOfFlow = !box->IsInFlow();
          if ((box->IsBlockLevelBox() && !isOutOfFlow)
              || (isOutOfFlow && !(anonymousBlock && anonymousBlockHasContent)
                  && !nextInFlowIsInlineLevel(index + 1)))
          {
            appendAnonymousBlock();
            parentBox.AppendChild(krys::move(box));
            continue;
          }
          if (!anonymousBlock)
          {
            anonymousBlock = CreateUnique<ElementBox>(
              Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes},
              CreateAnonymousStyleWithDisplay(parentBox.Style(), css::computed::Display::Block));
          }
          auto *text = DynamicDowncast<InlineTextBox>(*box);
          anonymousBlockHasContent |= !text || !IsCollapsibleWhiteSpace(text->Content(), text->Style());
          anonymousBlock->AppendChild(krys::move(box));
        }
        appendAnonymousBlock();
      }

      /// @brief Appends the inline-level boxes, floats and absolutely positioned boxes @p parent's children
      /// generate.
      void AppendInlineBoxChildren(ElementBox &parentBox, Element &parent) noexcept
      {
        for (auto *child = parent.FirstChild(); child; child = child->NextSibling())
        {
          if (auto box = CreateBox(*child, parentBox.Style());
              box && (!box->IsBlockLevelBox() || !box->IsInFlow()))
          {
            parentBox.AppendChild(krys::move(box));
          }
        }
      }
    };
  }

  BoxTree::BoxTree(Document &document, UniquePtr<InitialContainingBlock> root) noexcept
      : _document(ShareRef(document)), _root(krys::move(root))
  {
  }

  BoxTree::BoxTree(BoxTree &&) noexcept = default;

  BoxTree &BoxTree::operator=(BoxTree &&) noexcept = default;

  BoxTree::~BoxTree() noexcept = default;

  BoxTree BoxTree::Build(Document &document) noexcept
  {
    auto tree = BoxTree(document, CreateUnique<InitialContainingBlock>(css::ComputedStyle::Create()));
    if (auto documentElement = document.DocumentElement())
    {
      auto builder = BoxTreeBuilder {document, tree._nodes};
      if (auto box = builder.CreateBox(*documentElement, tree._root->Style()); box && box->IsBlockLevelBox())
      {
        tree._root->AppendChild(krys::move(box));
      }
    }
    return tree;
  }

  Document &BoxTree::GetDocument() const noexcept
  {
    return *_document;
  }

  Node *BoxTree::GeneratingNode(const Box &box) const noexcept
  {
    auto it = _nodes.find(&box);
    return it != _nodes.end() ? it->second.get() : nullptr;
  }

  Element *BoxTree::GeneratingElement(const Box &box) const noexcept
  {
    return DynamicDowncast<Element>(GeneratingNode(box));
  }
}
