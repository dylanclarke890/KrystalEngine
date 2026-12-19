#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Resolution/ResolvedStyle.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/HTML/Parser/DocumentParser.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include <string>

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  class Element;
}

namespace krys::web::css::tests
{
  /// @brief Whether a fixture's document is shown in a frame with a view, so it has a render tree.
  enum class WithView : bool
  {
    No,
    Yes,
  };

  /// @brief Fixture for tests that resolve the styles of a parsed document's elements. The document is shown
  /// in an 800x600 view unless the test asks for none.
  struct ResolverFixture
  {
    Ref<HTMLDocument> Document;
    RefPtr<web::Frame> Frame;

    explicit ResolverFixture(utf8_string &&markup, WithView withView = WithView::Yes) noexcept
        : Document(Parse(krys::move(markup)))
    {
      Document->TreeScopeStyle().FlushPendingUpdate();
      if (withView == WithView::Yes)
      {
        Frame = web::Frame::Create();
        Frame->CreateView({800, 600});
        Frame->SetDocument(ShareRefPtr<web::Document>(Document.get()));
      }
    }

    KRYS_NODISCARD static Ref<HTMLDocument> Parse(utf8_string &&markup) noexcept
    {
      html::EventLoop::Current().RunUntilIdle();
      auto document = CreateRef<HTMLDocument>();
      auto parser = CreateRef<html::DocumentParser>(*document);
      parser->InputStream().Append(krys::move(markup), IsEOF::Yes);
      parser->PumpTokenizer();
      return document;
    }

    KRYS_NODISCARD StyleResolver &GetResolver() noexcept
    {
      return Document->TreeScopeStyle().GetResolver();
    }

    KRYS_NODISCARD Element &ById(DOMStringView id) noexcept
    {
      auto element = Document->GetElementById(id);
      krys_assert(element);
      return *element;
    }

    /// @brief The resolved style of @p element, resolving its ancestors' styles first as the tree resolver
    /// does: each element inherits from its parent's style, and root-relative units use the document
    /// element's.
    KRYS_NODISCARD ResolvedStyle
      Resolve(Element &element, RuleMatchingBehavior behavior = RuleMatchingBehavior::MatchAllRules) noexcept
    {
      auto documentElement = Document->DocumentElement();
      krys_assert(documentElement);
      if (&element == documentElement.get())
      {
        return GetResolver().StyleForElement(element, {Document->InitialContainingBlockStyle()}, behavior);
      }

      auto rootStyle = Resolve(*documentElement).Style;
      auto parent = element.ParentElement();
      krys_assert(parent);
      auto parentStyle =
        parent == documentElement.get() ? ComputedStyle::ClonePtr(*rootStyle) : Resolve(*parent).Style;
      return GetResolver().StyleForElement(
        element, {.ParentStyle = parentStyle.get(), .DocumentElementStyle = rootStyle.get()}, behavior);
    }

    /// @brief Serialises a computed value of @p style.
    template <typename T>
    KRYS_NODISCARD static std::string Serialised(const ComputedStyle &style, const T &value) noexcept
    {
      return css::tests::ToNarrow(css::Serialise(value, style));
    }
  };
}
