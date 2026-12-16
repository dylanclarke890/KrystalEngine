#include "Krystal.Web/HTML/Elements/Algorithms/ElementTextDirection.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/DOM/DOMTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleBase+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBDIElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::html::tests
{
  using web::tests::ById;

  namespace
  {
    // Hebrew and Arabic words: right-to-left strong characters.
    constexpr auto Shalom = u8"שלום";
    constexpr auto Salam = u8"سلام";

    KRYS_NODISCARD Ref<HTMLDocument> Parse(utf8_string &&markup) noexcept
    {
      return css::tests::ResolverFixture::Parse(krys::move(markup));
    }

    /// @brief @p element's directionality, checked against `:dir()`.
    KRYS_NODISCARD std::string Dir(const Element &element)
    {
      auto direction = element.EffectiveTextDirection() == text::TextDirection::LTR ? "ltr" : "rtl";
      auto matches = element.Matches(direction == std::string("ltr") ? u8":dir(ltr)" : u8":dir(rtl)");
      REQUIRE_FALSE(matches.HasException());
      CHECK(matches.Value());
      return direction;
    }

    KRYS_NODISCARD utf8_string Markup(std::initializer_list<utf8_stringview> parts)
    {
      utf8_string markup = u8"<!DOCTYPE html>";
      for (auto part : parts)
      {
        markup += part;
      }
      return markup;
    }
  }

  TEST_CASE("ElementTextDirection: the dir attribute's states",
            "[DOM][ElementTextDirection][html:attr-dir][html:attr-dir-undefined-state]")
  {
    CHECK(html::ParseTextDirectionState(u8"ltr") == html::TextDirectionState::LTR);
    CHECK(html::ParseTextDirectionState(u8"RTL") == html::TextDirectionState::RTL);
    CHECK(html::ParseTextDirectionState(u8"Auto") == html::TextDirectionState::Auto);
    CHECK(html::ParseTextDirectionState(u8"") == html::TextDirectionState::Undefined);
    CHECK(html::ParseTextDirectionState(u8"up") == html::TextDirectionState::Undefined);
    CHECK(html::ParseTextDirectionState(null) == html::TextDirectionState::Undefined);

    auto document = Parse(u8"<!DOCTYPE html><p id=p dir=auto></p><bdi id=b></bdi><bdi id=c dir=ltr></bdi>");
    CHECK(Is<HTMLBDIElement>(ById(*document, u8"b")));
    CHECK(html::ElementHasAutoTextDirectionState(ById(*document, u8"p")));
    CHECK(html::ElementHasAutoTextDirectionState(ById(*document, u8"b")));
    CHECK_FALSE(html::ElementHasAutoTextDirectionState(ById(*document, u8"c")));
    CHECK(html::ElementHasValidTextDirectionState(ById(*document, u8"c")));
    CHECK_FALSE(html::ElementHasValidTextDirectionState(ById(*document, u8"b")));
  }

  TEST_CASE("ElementTextDirection: auto directionality from text",
            "[DOM][ElementTextDirection][html:auto-directionality][html:contained-text-auto-directionality]"
            "[html:text-node-directionality]")
  {
    auto document = Parse(Markup({
      u8"<p id=rtl dir=auto>",
      Shalom,
      u8" world</p>",
      u8"<p id=ltr dir=auto>hello ",
      Shalom,
      u8"</p>",
      u8"<p id=neutral dir=auto>123 !</p>",
      u8"<p id=empty dir=auto></p>",
      u8"<div id=nested dir=auto>(<b>",
      Salam,
      u8"</b>)<span id=child></span></div>",
      u8"<div id=skips dir=auto><bdi>",
      Shalom,
      u8"</bdi><span dir=rtl>",
      Shalom,
      u8"</span>",
      u8"<input value=",
      Shalom,
      u8"><textarea>",
      Shalom,
      u8"</textarea>",
      u8"<style>",
      Shalom,
      u8"{}</style>abc</div>",
      u8"<div id=outer dir=auto><p id=inner dir=auto>abc</p>",
      Shalom,
      u8"</div>",
    }));

    CHECK(Dir(ById(*document, u8"rtl")) == "rtl");
    CHECK(Dir(ById(*document, u8"ltr")) == "ltr");
    // Text without a strong character decides nothing, and nothing is left to right.
    CHECK_FALSE(ComputeAutoDirectionality(ById(*document, u8"neutral")));
    CHECK(Dir(ById(*document, u8"neutral")) == "ltr");
    CHECK(Dir(ById(*document, u8"empty")) == "ltr");
    // Descendants' text counts, and descendants take the directionality.
    CHECK(Dir(ById(*document, u8"nested")) == "rtl");
    CHECK(Dir(ById(*document, u8"child")) == "rtl");
    // <bdi>, elements with a dir, text fields and <style> are skipped.
    CHECK(Dir(ById(*document, u8"skips")) == "ltr");
    // An element whose dir is auto is skipped by its ancestor's.
    CHECK(Dir(ById(*document, u8"outer")) == "rtl");
    CHECK(Dir(ById(*document, u8"inner")) == "ltr");
  }

  TEST_CASE("ElementTextDirection: inherited directionality",
            "[DOM][ElementTextDirection][html:the-directionality][html:parent-directionality]")
  {
    auto document = Parse(Markup({
      u8"<div id=rtl dir=rtl><p id=p></p><bdi id=bdi>abc</bdi><bdi id=bdi-rtl>",
      Shalom,
      u8"</bdi>",
      u8"<input id=tel type=tel><input id=text></div>",
      u8"<p id=other></p>",
    }));

    CHECK(Dir(ById(*document, u8"p")) == "rtl");
    CHECK(Dir(ById(*document, u8"other")) == "ltr");
    // A <bdi> without a dir is auto.
    CHECK(Dir(ById(*document, u8"bdi")) == "ltr");
    CHECK(Dir(ById(*document, u8"bdi-rtl")) == "rtl");
    // Telephone fields are left to right.
    CHECK(Dir(ById(*document, u8"tel")) == "ltr");
    CHECK(Dir(ById(*document, u8"text")) == "rtl");

    SECTION("from the document element")
    {
      auto rtlDocument = Parse(u8"<!DOCTYPE html><html dir=rtl><body><p id=p></p></body></html>");
      CHECK(Dir(ById(*rtlDocument, u8"p")) == "rtl");
      CHECK(Dir(*rtlDocument->Body()) == "rtl");
      auto p = rtlDocument->CreateElement(u8"p").ReleaseValue();
      // A detached element takes the document element's.
      CHECK(Dir(*p) == "rtl");
    }

    SECTION("an inserted element takes its parent's")
    {
      auto span = document->CreateElement(u8"span").ReleaseValue();
      REQUIRE_FALSE(ById(*document, u8"p").AppendChild(*span).HasException());
      CHECK(Dir(*span) == "rtl");
      REQUIRE_FALSE(ById(*document, u8"other").AppendChild(*span).HasException());
      CHECK(Dir(*span) == "ltr");
      REQUIRE_FALSE(span->Remove().HasException());
      CHECK(Dir(*span) == "ltr");
    }

    SECTION("dir changes")
    {
      auto &rtl = ById(*document, u8"rtl");
      REQUIRE_FALSE(rtl.SetAttribute(u8"dir", u8"ltr").HasException());
      CHECK(Dir(ById(*document, u8"p")) == "ltr");
      CHECK(Dir(ById(*document, u8"text")) == "ltr");
      // Auto: the <bdi>s and the text fields are skipped, which leaves no strong character.
      REQUIRE_FALSE(rtl.SetAttribute(u8"dir", u8"auto").HasException());
      CHECK(Dir(rtl) == "ltr");
      CHECK(Dir(ById(*document, u8"p")) == "ltr");
      REQUIRE_FALSE(ById(*document, u8"p").AppendChild(*document->CreateTextNode(Shalom)).HasException());
      CHECK(Dir(rtl) == "rtl");
      CHECK(Dir(ById(*document, u8"text")) == "rtl");
      rtl.RemoveAttribute(u8"dir");
      CHECK(Dir(rtl) == "ltr");
      CHECK(Dir(ById(*document, u8"p")) == "ltr");
    }
  }

  TEST_CASE("ElementTextDirection: changes to the text", "[DOM][ElementTextDirection]")
  {
    auto document = Parse(u8"<!DOCTYPE html><div id=d dir=auto><span id=s>abc</span><p id=p></p></div>");
    auto &d = ById(*document, u8"d");
    auto &s = ById(*document, u8"s");
    auto &p = ById(*document, u8"p");
    auto &text = Downcast<Text>(*s.FirstChild());
    CHECK(Dir(d) == "ltr");

    SECTION("changing the data")
    {
      REQUIRE_FALSE(text.Data(Shalom).HasException());
      CHECK(Dir(d) == "rtl");
      CHECK(Dir(p) == "rtl");
      REQUIRE_FALSE(text.InsertData(0, u8"x").HasException());
      CHECK(Dir(d) == "ltr");
      CHECK(Dir(p) == "ltr");
    }

    SECTION("inserting and removing text")
    {
      REQUIRE_FALSE(s.InsertBefore(*document->CreateTextNode(Salam), &text).HasException());
      CHECK(Dir(d) == "rtl");
      CHECK(Dir(s) == "rtl");
      REQUIRE_FALSE(Downcast<Text>(*s.FirstChild()).Remove().HasException());
      CHECK(Dir(d) == "ltr");
      CHECK(Dir(s) == "ltr");
    }

    SECTION("inserting an element with text")
    {
      auto b = document->CreateElement(u8"b").ReleaseValue();
      REQUIRE_FALSE(b->AppendChild(*document->CreateTextNode(Shalom)).HasException());
      REQUIRE_FALSE(d.InsertBefore(*b, &s).HasException());
      CHECK(Dir(d) == "rtl");
      CHECK(Dir(*b) == "rtl");
      // Text later added to the inserted element still counts.
      auto &bText = Downcast<Text>(*b->FirstChild());
      REQUIRE_FALSE(bText.Data(u8"abc").HasException());
      CHECK(Dir(d) == "ltr");
    }

    SECTION("replaced elements are neutral")
    {
      REQUIRE_FALSE(text.Data(u8"").HasException());
      CHECK(Dir(d) == "ltr");
      auto image = document->CreateElement(u8"img").ReleaseValue();
      REQUIRE_FALSE(image->SetAttribute(u8"alt", Shalom).HasException());
      REQUIRE_FALSE(d.InsertBefore(*image, &s).HasException());
      CHECK(Dir(d) == "ltr");
    }
  }

  TEST_CASE("ElementTextDirection: form controls",
            "[DOM][ElementTextDirection][html:auto-directionality-form-associated-elements]")
  {
    auto document = Parse(Markup({
      u8"<input id=i dir=auto value=",
      Shalom,
      u8">",
      u8"<input id=empty dir=auto>",
      u8"<input id=image type=image dir=auto value=",
      Shalom,
      u8">",
      u8"<input id=button type=button dir=auto value=",
      Shalom,
      u8">",
      u8"<textarea id=t dir=auto>abc</textarea>",
      u8"<div id=d dir=auto>",
      Shalom,
      u8"<input id=named name=n dirname=n.dir></div>",
    }));
    auto &i = Downcast<HTMLInputElement>(ById(*document, u8"i"));
    auto &t = Downcast<HTMLTextAreaElement>(ById(*document, u8"t"));

    CHECK(Dir(i) == "rtl");
    // An empty value decides nothing; a non-empty one without a strong character is ltr.
    CHECK_FALSE(ComputeAutoDirectionality(ById(*document, u8"empty")));
    // An image button's value doesn't count; a button's does.
    CHECK(Dir(ById(*document, u8"image")) == "ltr");
    CHECK(Dir(ById(*document, u8"button")) == "rtl");
    CHECK(Dir(t) == "ltr");

    SECTION("values")
    {
      REQUIRE_FALSE(i.SetValue(u8"123").HasException());
      CHECK(ComputeAutoDirectionality(i) == text::TextDirection::LTR);
      CHECK(Dir(i) == "ltr");
      REQUIRE_FALSE(t.SetValue(Salam).HasException());
      CHECK(Dir(t) == "rtl");
      // The value attribute, while the value isn't dirty.
      auto &empty = Downcast<HTMLInputElement>(ById(*document, u8"empty"));
      REQUIRE_FALSE(empty.SetAttribute(u8"value", Salam).HasException());
      CHECK(Dir(empty) == "rtl");
    }

    SECTION("type changes")
    {
      REQUIRE_FALSE(i.SetAttribute(u8"type", u8"tel").HasException());
      CHECK(Dir(i) == "rtl");
      REQUIRE_FALSE(i.SetAttribute(u8"type", u8"image").HasException());
      CHECK(Dir(i) == "ltr");
      REQUIRE_FALSE(i.SetAttribute(u8"type", u8"text").HasException());
      CHECK(Dir(i) == "rtl");
    }

    SECTION("dirname's direction")
    {
      auto &named = Downcast<HTMLInputElement>(ById(*document, u8"named"));
      CHECK(named.DirectionForFormData() == u8"rtl");
      REQUIRE_FALSE(ById(*document, u8"d").SetAttribute(u8"dir", u8"ltr").HasException());
      CHECK(named.DirectionForFormData() == u8"ltr");
      CHECK(i.DirectionForFormData() == u8"rtl");
    }
  }

  TEST_CASE("ElementTextDirection: slots", "[DOM][ElementTextDirection][html:auto-directionality]")
  {
    auto document =
      Parse(Markup({u8"<div id=host><span>", Shalom, u8"</span></div><div id=other>abc</div>"}));
    auto &host = ById(*document, u8"host");
    auto shadow = host.AttachShadow({}).ReleaseValue();
    auto slot = document->CreateElement(u8"slot").ReleaseValue();
    REQUIRE_FALSE(slot->SetAttribute(u8"dir", u8"auto").HasException());
    auto wrapper = document->CreateElement(u8"p").ReleaseValue();
    REQUIRE_FALSE(wrapper->SetAttribute(u8"dir", u8"auto").HasException());
    REQUIRE_FALSE(wrapper->AppendChild(*slot).HasException());
    REQUIRE_FALSE(shadow->AppendChild(*wrapper).HasException());

    // A slot's auto directionality is its assigned nodes'.
    CHECK(Dir(*slot) == "rtl");
    // An auto element containing a slot takes the host's directionality.
    CHECK(Dir(*wrapper) == "ltr");

    // Assigning other nodes updates it.
    REQUIRE_FALSE(Downcast<Element>(*host.FirstChild()).Remove().HasException());
    REQUIRE_FALSE(host.AppendChild(*document->CreateTextNode(u8"abc")).HasException());
    CHECK(Dir(*slot) == "ltr");
    REQUIRE_FALSE(host.SetAttribute(u8"dir", u8"rtl").HasException());
    CHECK(Dir(*wrapper) == "rtl");
  }

  TEST_CASE(
    "ElementTextDirection: a slot skips assigned elements that contained text skips",
    "[DOM][ElementTextDirection][html:auto-directionality][html:auto-directionality-can-exclude-root]")
  {
    auto document =
      Parse(Markup({u8"<div id=host><span dir=ltr>abc</span><bdi>abc</bdi><b>", Shalom, u8"</b></div>"}));
    auto &host = ById(*document, u8"host");
    auto shadow = host.AttachShadow({}).ReleaseValue();
    auto slot = document->CreateElement(u8"slot").ReleaseValue();
    REQUIRE_FALSE(slot->SetAttribute(u8"dir", u8"auto").HasException());
    REQUIRE_FALSE(shadow->AppendChild(*slot).HasException());

    // The span has a dir and the bdi is a bdi, so neither decides: the bold text does.
    CHECK(ComputeAutoDirectionality(*slot) == text::TextDirection::RTL);
    CHECK(Dir(*slot) == "rtl");
  }

  TEST_CASE("ElementTextDirection: the direction of dir=auto", "[DOM][ElementTextDirection]")
  {
    css::tests::ResolverFixture fixture {
      Markup({u8"<p id=p dir=auto>", Shalom, u8"</p><bdi id=b>abc</bdi>"})};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();
    auto &p = fixture.ById(u8"p");

    auto direction = [](const Element &element)
    {
      auto *style = element.BoxStyle();
      REQUIRE(style);
      return style->GetWritingMode().ComputedTextDirection();
    };
    CHECK(direction(p) == text::TextDirection::RTL);
    CHECK(direction(fixture.ById(u8"b")) == text::TextDirection::LTR);

    // Changing the text that decides it restyles the element.
    REQUIRE_FALSE(Downcast<Text>(*p.FirstChild()).Data(u8"abc").HasException());
    CHECK(p.NeedsStyleRecalc());
    document.UpdateStyleIfNeeded();
    CHECK(direction(p) == text::TextDirection::LTR);
  }

  TEST_CASE("ElementTextDirection: dir is styled by the user agent style sheet",
            "[DOM][ElementTextDirection][html:bidi-rendering]")
  {
    css::tests::ResolverFixture fixture {Markup({
      u8"<style>.revert { direction: revert; unicode-bidi: revert; }</style>",
      u8"<p id=rtl dir=rtl>abc</p>",
      u8"<p id=revert class=revert dir=rtl>abc</p>",
      u8"<p id=auto class=revert dir=auto>",
      Shalom,
      u8"</p>",
      u8"<pre id=pre dir=auto></pre>",
      u8"<bdo id=bdo dir=rtl></bdo>",
      u8"<p id=plain>abc</p>",
    })};
    auto &document = *fixture.Document;
    document.UpdateStyleIfNeeded();

    auto style = [&](DOMStringView id) -> const auto &
    {
      auto *style = fixture.ById(id).BoxStyle();
      REQUIRE(style);
      return *style;
    };
    auto direction = [&](DOMStringView id)
    {
      return style(id).GetWritingMode().ComputedTextDirection();
    };

    CHECK(direction(u8"rtl") == text::TextDirection::RTL);
    CHECK(style(u8"rtl").UnicodeBidi() == css::computed::UnicodeBidi::Isolate);
    CHECK(style(u8"plain").UnicodeBidi() == css::computed::UnicodeBidi::Normal);
    CHECK(style(u8"pre").UnicodeBidi() == css::computed::UnicodeBidi::Plaintext);
    CHECK(style(u8"bdo").UnicodeBidi() == css::computed::UnicodeBidi::IsolateOverride);

    // `revert` in an author style sheet rolls back to the user agent's rules, which keep dir's styles.
    CHECK(direction(u8"revert") == text::TextDirection::RTL);
    CHECK(style(u8"revert").UnicodeBidi() == css::computed::UnicodeBidi::Isolate);
    CHECK(direction(u8"auto") == text::TextDirection::RTL);

    // Changing dir restyles the element.
    auto &plain = fixture.ById(u8"plain");
    REQUIRE_FALSE(plain.SetAttribute(u8"dir", u8"rtl").HasException());
    document.UpdateStyleIfNeeded();
    CHECK(direction(u8"plain") == text::TextDirection::RTL);
    CHECK(style(u8"plain").UnicodeBidi() == css::computed::UnicodeBidi::Isolate);
    plain.RemoveAttribute(u8"dir");
    document.UpdateStyleIfNeeded();
    CHECK(direction(u8"plain") == text::TextDirection::LTR);
    CHECK(style(u8"plain").UnicodeBidi() == css::computed::UnicodeBidi::Normal);
  }
}
