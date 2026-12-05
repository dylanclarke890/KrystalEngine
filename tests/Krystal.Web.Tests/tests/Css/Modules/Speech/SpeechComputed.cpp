#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Speech/Computed/SpeakAs.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style speak-as", "[Style][Values][Speech]")
  {
    CHECK(Convert<css::computed::SpeakAs>(PropertyId::SpeakAs, u8"normal").IsNormal());
    auto speakAs = Convert<css::computed::SpeakAs>(PropertyId::SpeakAs, u8"spell-out no-punctuation");
    CHECK(speakAs.ContainsOnly(
      {css::computed::SpeakAsValue::SpellOut, css::computed::SpeakAsValue::NoPunctuation}));
    CHECK(Serialised(speakAs) == "spell-out no-punctuation");
  }
}
