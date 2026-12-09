#include "Krystal.Web/Css/CSSOM/PropertyValueStorage.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Properties/PropertySpecified.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("PropertyValueStorage: the common values are held in place", "[CSS][CSSOM]")
  {
    STATIC_CHECK(PropertyValueStorage::IsInline<specified::Color>);
    STATIC_CHECK(PropertyValueStorage::IsInline<specified::OpacityValue>);
    STATIC_CHECK(PropertyValueStorage::IsInline<specified::StrokeWidth>);
    STATIC_CHECK(PropertyValueStorage::IsInline<specified::StrokeDashoffset>);
    STATIC_CHECK(PropertyValueStorage::IsInline<specified::FontSize>);
    STATIC_CHECK(PropertyValueStorage::IsInline<specified::FontWeight>);
    STATIC_CHECK(PropertyValueStorage::IsInline<specified::FontWidth>);
    STATIC_CHECK(PropertyValueStorage::IsInline<specified::LineHeight>);
    STATIC_CHECK(PropertyValueStorage::IsInline<specified::TabSize>);
    STATIC_CHECK(PropertyValueStorage::IsInline<specified::Zoom>);
  }
}
