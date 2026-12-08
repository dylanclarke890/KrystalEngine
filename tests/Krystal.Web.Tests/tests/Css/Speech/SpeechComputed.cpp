#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Speech/Computed/SpeakAs.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordSerialisation.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueOrKeywordConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style speak-as", "[Style][Values][Speech]")
  {
    CHECK(Convert<css::computed::SpeakAs, PropertyId::SpeakAs>(u8"normal").IsNormal());
    auto speakAs = Convert<css::computed::SpeakAs, PropertyId::SpeakAs>(u8"spell-out no-punctuation");
    CHECK(speakAs
          == css::computed::SpeakAs {css::computed::SpeakAsValue::SpellOut,
                                     css::computed::SpeakAsValue::NoPunctuation});
    CHECK(Serialised(speakAs) == "spell-out no-punctuation");
  }
}
