#pragma once

#include "Krystal.Image.Tests/TestImages.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web.Tests/Loader/TestLoader.hpp"

namespace krys::web::tests
{
  /// @brief Serves SVG images that differ in which natural dimensions they have, as `file:///<name>.svg`:
  /// `ratio` (2:1), `both` (100x100, and a 2:1 view box), `width` (100), `height` (40), `widthRatio` (100,
  /// and 2:1), `none`, `empty` (0x40) and `views` (2:1, with the square view `v`); a 3x2 image, `image.png`;
  /// and `rotated.jpg`, 16x8 but turned to 8x16.
  inline void AddSVGImageFiles(TestLoaderStrategy &strategy) noexcept
  {
    auto add = [&](utf8_stringview name, utf8_stringview attributes, utf8_stringview content = u8"")
    {
      auto text = utf8_string(u8"<svg xmlns='http://www.w3.org/2000/svg' ");
      text += attributes;
      text += u8">";
      text += content;
      text += u8"</svg>";
      auto url = utf8_string(u8"file:///");
      url += name;
      url += u8".svg";
      strategy.AddText(url, text, u8"image/svg+xml");
    };
    add(u8"ratio", u8"viewBox='0 0 100 50'");
    add(u8"both", u8"width='100' height='100' viewBox='0 0 100 50'");
    add(u8"width", u8"width='100'");
    add(u8"height", u8"height='40'");
    add(u8"widthRatio", u8"width='100' viewBox='0 0 100 50'");
    add(u8"none", u8"");
    add(u8"empty", u8"width='0' height='40'");
    add(u8"views", u8"viewBox='0 0 100 50'", u8"<view id='v' viewBox='0 0 30 30'/>");
    strategy.Resources[u8"file:///image.png"] = img::tests::images::PNG;
    strategy.Resources[u8"file:///rotated.jpg"] = img::tests::images::RotatedJPEG;
    strategy.MimeTypes[u8"file:///rotated.jpg"] = u8"image/jpeg";
  }

  /// @brief A document showing AddSVGImageFiles()'s images, once they've loaded.
  struct SVGImagesPage
  {
    LoaderFixture Loader;
    Maybe<PageInFrameFixture> Page;

    explicit SVGImagesPage(utf8_string body) noexcept
    {
      AddSVGImageFiles(Loader.Strategy);
      Page.emplace(krys::move(body), SizeI(800, 600));
      RunNetworkingTasks();
    }
  };
}
