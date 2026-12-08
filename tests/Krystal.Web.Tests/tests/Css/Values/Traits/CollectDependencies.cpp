#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Color/Specified/ChannelKeyword.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"
#include "Krystal.Web/Css/Values/Generic/SpaceSeparatedTuple.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("CollectDependencies: what each value adds", "[CSS][Types]")
  {
    auto dependencies = CollectDependencies(
      SpaceSeparatedTuple<keywords::Auto, CustomIdentifier, Maybe<css::specified::ChannelKeyword>> {
        keywords::Auto {}, CustomIdentifier {u8"a"}, null});
    CHECK(dependencies.IsComputationallyIndependent());

    ComputedStyleDependencies withProperty;
    withProperty.Properties.push_back(PropertyId::FontSize);
    CollectDependencies(withProperty, CommaSeparatedList<CustomIdentifier> {CustomIdentifier {u8"a"}});
    CHECK_FALSE(withProperty.IsComputationallyIndependent());

    ComputedStyleDependencies withContainer;
    withContainer.ContainerDimensions = true;
    CHECK_FALSE(withContainer.IsComputationallyIndependent());

    ComputedStyleDependencies withViewport;
    withViewport.ViewportDimensions = true;
    CHECK(withViewport.IsComputationallyIndependent());
  }
}
