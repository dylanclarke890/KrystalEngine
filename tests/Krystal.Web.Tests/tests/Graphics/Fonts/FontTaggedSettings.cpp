#include "Krystal.Web/Graphics/Fonts/FontTaggedSettings.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::tests
{
  TEST_CASE("FontTaggedSetting", "[Graphics][FontTaggedSettings]")
  {
    FontFeature on {text::ToFontTag("liga"), 1};
    FontFeature off {text::ToFontTag("liga"), 0};

    CHECK(on.Tag() == text::ToFontTag("liga"));
    CHECK(on.Value() == 1);
    CHECK(on.Enabled());
    CHECK_FALSE(off.Enabled());
    CHECK(on == FontFeature {text::ToFontTag("liga"), 1});
    CHECK_FALSE(on == off);

    CHECK(FontTaggedSetting<float> {text::ToFontTag("wght"), 0.5f}.Enabled());
    CHECK_FALSE(FontTaggedSetting<float> {text::ToFontTag("wght"), 0.0f}.Enabled());
  }

  TEST_CASE("FontTaggedSettings(insert)", "[Graphics][FontTaggedSettings]")
  {
    FontFeatureSettings settings;
    CHECK(settings.empty());

    SECTION("keeps settings sorted by tag")
    {
      settings.insert({text::ToFontTag("smcp"), 1});
      settings.insert({text::ToFontTag("kern"), 1});
      settings.insert({text::ToFontTag("liga"), 0});

      REQUIRE(settings.size() == 3);
      CHECK(settings[0].Tag() == text::ToFontTag("kern"));
      CHECK(settings[1].Tag() == text::ToFontTag("liga"));
      CHECK(settings.at(2).Tag() == text::ToFontTag("smcp"));
    }

    SECTION("replaces a setting with the same tag")
    {
      settings.insert({text::ToFontTag("kern"), 1});
      settings.insert({text::ToFontTag("liga"), 1});
      settings.insert({text::ToFontTag("smcp"), 1});
      settings.insert({text::ToFontTag("liga"), 0});

      REQUIRE(settings.size() == 3);
      CHECK(settings[0] == FontFeature {text::ToFontTag("kern"), 1});
      CHECK(settings[1] == FontFeature {text::ToFontTag("liga"), 0});
      CHECK(settings[2] == FontFeature {text::ToFontTag("smcp"), 1});
    }

    SECTION("iterates in order")
    {
      settings.insert({text::ToFontTag("liga"), 1});
      settings.insert({text::ToFontTag("kern"), 2});

      int sum = 0;
      for (const auto &setting : settings)
      {
        sum = sum * 10 + setting.Value();
      }
      CHECK(sum == 21);
    }
  }

  TEST_CASE("FontTaggedSettings(equality)", "[Graphics][FontTaggedSettings]")
  {
    FontVariationSettings a;
    a.insert({text::ToFontTag("wght"), 700.0f});
    a.insert({text::ToFontTag("wdth"), 75.0f});

    FontVariationSettings b;
    b.insert({text::ToFontTag("wdth"), 75.0f});
    b.insert({text::ToFontTag("wght"), 700.0f});

    CHECK(a == b);
    b.insert({text::ToFontTag("wght"), 400.0f});
    CHECK_FALSE(a == b);
  }

  TEST_CASE("FontTaggedSetting(hash)", "[Graphics][FontTaggedSettings]")
  {
    FastHash<FontFeature> settingHash;
    CHECK(settingHash({text::ToFontTag("liga"), 1}) == settingHash({text::ToFontTag("liga"), 1}));
    CHECK(settingHash({text::ToFontTag("liga"), 1}) != settingHash({text::ToFontTag("liga"), 0}));
  }
}
