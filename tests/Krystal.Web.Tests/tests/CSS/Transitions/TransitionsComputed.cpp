#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Transitions/Computed/Transitions.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style Transition", "[Style][Values][Transitions]")
  {
    CHECK(ConvertFirstItem<css::computed::SingleTransitionProperty, PropertyId::TransitionProperty>(u8"all")
            .IsAll());
    CHECK(ConvertFirstItem<css::computed::SingleTransitionProperty, PropertyId::TransitionProperty>(u8"none")
            .IsNone());

    auto opacity =
      ConvertFirstItem<css::computed::SingleTransitionProperty, PropertyId::TransitionProperty>(u8"opacity");
    CHECK(opacity.IsSingleProperty());
    CHECK(Serialised(opacity) == "opacity");
    auto custom = ConvertFirstItem<css::computed::SingleTransitionProperty, PropertyId::TransitionProperty>(
      u8"--my-prop");
    CHECK(custom.IsSingleProperty());
    CHECK(Serialised(custom) == "--my-prop");
    auto unknown = ConvertFirstItem<css::computed::SingleTransitionProperty, PropertyId::TransitionProperty>(
      u8"not-a-property");
    CHECK(unknown.IsUnknownProperty());
    CHECK(Serialised(unknown) == "not-a-property");

    css::computed::Transition transition;
    CHECK(transition.IsInitial());
    CHECK(transition.GetBehavior() == css::computed::SingleTransitionBehavior::Normal);
    css::computed::Transition width {css::computed::SingleTransitionProperty {PropertyId::Width}};
    CHECK_FALSE(width.IsInitial());
    width.SetDuration(css::computed::SingleTransitionDuration {0.5});
    width.SetBehavior(css::computed::SingleTransitionBehavior::AllowDiscrete);
    CHECK(width.IsDurationSet());
    CHECK(width.GetBehavior() == css::computed::SingleTransitionBehavior::AllowDiscrete);
    auto clone = css::computed::Transition::Clone(width);
    CHECK(clone == width);
    clone.ClearDuration();
    CHECK(clone.IsDurationUnset());
    CHECK_FALSE(clone == width);

    css::computed::Transitions list {css::computed::Transition {}};
    CHECK(list.ComputedLength() == 1);
    CHECK(list.IsInitial());
  }
}
