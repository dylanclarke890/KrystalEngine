#include "Krystal.Web/CSS/Values/Traits/CollectDependencies.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Color/Specified/Types/ChannelKeyword.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("CollectDependencies: what each value adds", "[CSS][Types]")
  {
    auto dependencies = CollectDependencies(
      SpaceSeparated<Tuple<keywords::Auto, CustomIdentifier, Maybe<css::specified::ChannelKeyword>>> {
        keywords::Auto {}, CustomIdentifier {u8"a"}, null});
    CHECK(dependencies.IsComputationallyIndependent());

    ComputedStyleDependencies withProperty;
    withProperty.Properties.push_back(PropertyId::FontSize);
    CollectDependencies(withProperty,
                        CommaSeparated<SmallList<CustomIdentifier, 0>> {CustomIdentifier {u8"a"}});
    CHECK_FALSE(withProperty.IsComputationallyIndependent());

    ComputedStyleDependencies withContainer;
    withContainer.ContainerDimensions = true;
    CHECK_FALSE(withContainer.IsComputationallyIndependent());

    ComputedStyleDependencies withViewport;
    withViewport.ViewportDimensions = true;
    CHECK(withViewport.IsComputationallyIndependent());
  }
}
