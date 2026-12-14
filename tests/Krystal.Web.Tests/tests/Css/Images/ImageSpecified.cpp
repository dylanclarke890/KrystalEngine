#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ColorTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    KRYS_NODISCARD css::specified::Url SpecifiedImageUrl(utf8_stringview url) noexcept
    {
      return *css::specified::CompleteUrl(
        CSSOMString {url}, ParserContext {ParserMode::HTMLStandard, net::Url {u8"https://example.com/"}});
    }

    KRYS_NODISCARD css::specified::Image SpecifiedImageAt(utf8_stringview url,
                                                          CSSOMStringAtom initiatorType = null) noexcept
    {
      return css::specified::Image {css::specified::ImageUrl {.Location = SpecifiedImageUrl(url),
                                                              .InitiatorType = krys::move(initiatorType)}};
    }

    KRYS_NODISCARD css::specified::Image SpecifiedImageGradient(KeywordId direction,
                                                                KeywordId from = KeywordId::Red,
                                                                KeywordId to = KeywordId::Blue) noexcept
    {
      using Method = css::specified::GradientColorInterpolationMethod;
      auto method =
        Method {.Method = {ColourInterpolationMethod::OKLab {}, AlphaPremultiplication::Premultiplied},
                .DefaultMethod = Method::Default::OKLab};
      css::specified::LinearGradient::GradientLineType line = css::specified::VerticalSide::Bottom;
      if (direction == KeywordId::Top)
      {
        line = css::specified::VerticalSide::Top;
      }
      return css::specified::Image {
        css::specified::Function<keywords::LinearGradient, css::specified::LinearGradient> {
          css::specified::LinearGradient {
            .ColourInterpolationMethod = method,
            .GradientLine = krys::move(line),
            .Stops = {css::specified::GradientLinearColorStop {.Color = ColorKeyword(from), .Position = {}},
                      css::specified::GradientLinearColorStop {.Color = ColorKeyword(to), .Position = {}}}}}};
    }
  }

  TEST_CASE("Image: url() images", "[CSS][Images][Image]")
  {
    auto value = SpecifiedImageAt(u8"images/a.png");
    CHECK(SerialiseForTest(value) == u8"url(\"images/a.png\")");

    // An already-resolved URL is also its text.
    CHECK(SerialiseForTest((css::specified::ImageAtUrl(net::Url {u8"https://example.com/a.png"})))
          == u8"url(\"https://example.com/a.png\")");

    // An image that can't be shown serialises as nothing.
    CHECK(SerialiseForTest((css::specified::Image {css::specified::ImageUrl::Invalid()})).empty());

    // The initiator type isn't compared.
    CHECK(value == SpecifiedImageAt(u8"images/a.png", u8"body"));
    CHECK_FALSE(value == SpecifiedImageAt(u8"images/b.png"));
  }

  TEST_CASE("Image: base URL dependency", "[CSS][Images][Image]")
  {
    CHECK(MayDependOnBaseUrlIn(SpecifiedImageAt(u8"a.png")));
    CHECK_FALSE(MayDependOnBaseUrlIn(SpecifiedImageAt(u8"#image")));
    CHECK_FALSE(MayDependOnBaseUrlIn(SpecifiedImageAt(u8"data:image/png;base64,AAAA")));
    CHECK_FALSE(MayDependOnBaseUrlIn(css::specified::Image {css::specified::ImageUrl::Invalid()}));
    CHECK_FALSE(MayDependOnBaseUrlIn(SpecifiedImageGradient(KeywordId::Bottom)));
  }

  TEST_CASE("Image: gradients", "[CSS][Images][Image]")
  {
    // The gradient serialises itself; the default direction is omitted.
    CHECK(SerialiseForTest(SpecifiedImageGradient(KeywordId::Bottom)) == u8"linear-gradient(red, blue)");
    CHECK(SerialiseForTest(SpecifiedImageGradient(KeywordId::Top)) == u8"linear-gradient(to top, red, blue)");

    auto a = SpecifiedImageGradient(KeywordId::Top);
    CHECK(a == SpecifiedImageGradient(KeywordId::Top));
    CHECK_FALSE(a == SpecifiedImageGradient(KeywordId::Bottom));
    CHECK_FALSE(a == SpecifiedImageGradient(KeywordId::Top, KeywordId::Red, KeywordId::Green));
  }
}
