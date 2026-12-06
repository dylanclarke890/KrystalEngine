#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ColorTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using TypedImage = TypedValue<css::specified::Image>;

    KRYS_NODISCARD css::specified::Url ImageTypedValueUrl(utf8_stringview url) noexcept
    {
      return *css::specified::CompleteUrl(
        CSSOMString {url}, ParserContext {ParserMode::HTMLStandard, net::Url {u8"https://example.com/"}});
    }

    KRYS_NODISCARD Ref<TypedImage> ImageTypedValueAt(utf8_stringview url,
                                                     CSSOMStringAtom initiatorType = null) noexcept
    {
      return TypedImage::Create(css::specified::Image {css::specified::ImageUrl {
        .Location = ImageTypedValueUrl(url), .InitiatorType = krys::move(initiatorType)}});
    }

    KRYS_NODISCARD Ref<TypedImage> ImageTypedValueGradient(ValueId direction, ValueId from = ValueId::Red,
                                                           ValueId to = ValueId::Blue) noexcept
    {
      using Method = css::specified::GradientColorInterpolationMethod;
      auto method =
        Method {.Method = {ColourInterpolationMethod::OKLab {}, AlphaPremultiplication::Premultiplied},
                .DefaultMethod = Method::Default::OKLab};
      css::specified::LinearGradient::GradientLineType line = css::specified::Vertical {keywords::Bottom {}};
      if (direction == ValueId::Top)
      {
        line = css::specified::Vertical {keywords::Top {}};
      }
      return TypedImage::Create(
        css::specified::Image {FunctionNotation<ValueId::LinearGradient, css::specified::LinearGradient> {
          css::specified::LinearGradient {
            .ColourInterpolationMethod = method,
            .GradientLine = krys::move(line),
            .Stops = {
              css::specified::GradientLinearColorStop {.Color = ColorKeyword(from), .Position = {}},
              css::specified::GradientLinearColorStop {.Color = ColorKeyword(to), .Position = {}}}}}});
    }
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Image>: url() images", "[CSS][Values][TypedValue]")
  {
    auto value = ImageTypedValueAt(u8"images/a.png");
    CHECK(css::specified::IsImage(*value));
    CHECK(CssText(*value) == "url(\"images/a.png\")");

    // An already-resolved URL is also its text.
    CHECK(CssText(*TypedImage::Create(css::specified::ImageAtUrl(net::Url {u8"https://example.com/a.png"})))
          == "url(\"https://example.com/a.png\")");

    // An image that can't be shown serialises as nothing.
    CHECK(CssText(*TypedImage::Create(css::specified::Image {css::specified::ImageUrl::Invalid()})).empty());

    // The initiator type isn't compared.
    CHECK(*value == *ImageTypedValueAt(u8"images/a.png", u8"body"));
    CHECK_FALSE(*value == *ImageTypedValueAt(u8"images/b.png"));
    CHECK(Children(*value).empty());
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Image>: base URL dependency", "[CSS][Values][TypedValue]")
  {
    CHECK(ImageTypedValueAt(u8"a.png")->MayDependOnBaseUrl());
    CHECK_FALSE(ImageTypedValueAt(u8"#image")->MayDependOnBaseUrl());
    CHECK_FALSE(ImageTypedValueAt(u8"data:image/png;base64,AAAA")->MayDependOnBaseUrl());
    CHECK_FALSE(
      TypedImage::Create(css::specified::Image {css::specified::ImageUrl::Invalid()})->MayDependOnBaseUrl());
    CHECK_FALSE(ImageTypedValueGradient(ValueId::Bottom)->MayDependOnBaseUrl());
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<Image>: gradients", "[CSS][Values][TypedValue]")
  {
    // The gradient serialises itself; the default direction is omitted.
    CHECK(CssText(*ImageTypedValueGradient(ValueId::Bottom)) == "linear-gradient(red, blue)");
    CHECK(CssText(*ImageTypedValueGradient(ValueId::Top)) == "linear-gradient(to top, red, blue)");

    auto a = ImageTypedValueGradient(ValueId::Top);
    CHECK(*a == *ImageTypedValueGradient(ValueId::Top));
    CHECK_FALSE(*a == *ImageTypedValueGradient(ValueId::Bottom));
    CHECK_FALSE(*a == *ImageTypedValueGradient(ValueId::Top, ValueId::Red, ValueId::Green));
    CHECK(Children(*a).empty());
  }
}
