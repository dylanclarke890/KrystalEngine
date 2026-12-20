#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInitialContainingBlock.hpp"

namespace krys::web::layout
{
  namespace
  {
    /// @brief Whether the element generates a box this tree supports: an in-flow block box.
    KRYS_NODISCARD bool GeneratesSupportedBlockBox(const css::ComputedStyle &style) noexcept
    {
      using css::computed::Display;
      using css::computed::PositionType;
      auto display = style.Display();
      if (display != Display::Block && display != Display::FlowRoot)
      {
        return false;
      }
      if (style.Floating() != css::computed::Float::None)
      {
        return false;
      }
      auto position = style.Position();
      return position == PositionType::Static || position == PositionType::Relative;
    }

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
      return Box::NodeType::GenericElement;
    }

    struct BoxTreeBuilder
    {
      const Document &Document;
      HashMap<const Box *, Ref<Element>> &Elements;

      void AppendChildren(ElementBox &parentBox, const Element &parent) noexcept
      {
        for (auto child = parent.FirstElementChild(); child; child = child->NextElementSibling())
        {
          if (auto box = CreateBox(*child))
          {
            parentBox.AppendChild(krys::move(box));
          }
        }
      }

      KRYS_NODISCARD UniquePtr<Box> CreateBox(const Element &element) noexcept
      {
        auto *style = element.ExistingComputedStyle();
        if (!style || !GeneratesSupportedBlockBox(*style))
        {
          return nullptr;
        }
        auto box = CreateUnique<ElementBox>(
          Box::ElementAttributes {BoxTreeNodeType(Document, element), Box::AnonymousBox::No},
          css::ComputedStyle::Clone(*style));
        AppendChildren(*box, element);
        Elements.insert_or_assign(box.get(), ShareRef(const_cast<Element &>(element)));
        return box;
      }
    };
  }

  BoxTree::BoxTree(UniquePtr<InitialContainingBlock> root) noexcept : _root(krys::move(root))
  {
  }

  BoxTree::BoxTree(BoxTree &&) noexcept = default;

  BoxTree &BoxTree::operator=(BoxTree &&) noexcept = default;

  BoxTree::~BoxTree() noexcept = default;

  BoxTree BoxTree::Build(const Document &document) noexcept
  {
    auto tree = BoxTree(CreateUnique<InitialContainingBlock>(css::ComputedStyle::Create()));
    if (auto documentElement = document.DocumentElement())
    {
      auto builder = BoxTreeBuilder {document, tree._elements};
      if (auto box = builder.CreateBox(*documentElement))
      {
        tree._root->AppendChild(krys::move(box));
      }
    }
    return tree;
  }

  const Element *BoxTree::GeneratingElement(const Box &box) const noexcept
  {
    auto it = _elements.find(&box);
    return it != _elements.end() ? it->second.get() : nullptr;
  }
}
