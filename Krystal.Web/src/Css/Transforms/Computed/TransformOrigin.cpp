#include "Krystal.Web/Css/Transforms/Computed/TransformOrigin.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Transforms/Specified/TransformOrigin.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"

namespace krys::web::css::traits
{
  computed::TransformOrigin
    ToComputed<computed::TransformOrigin>::operator()(const specified::TransformOrigin &value,
                                                      const StyleBuilderState &state) noexcept
  {
    auto xy = css::ToComputed<computed::Position>(specified::Position {value.XY()}, state);
    return {.X = krys::move(xy.X),
            .Y = krys::move(xy.Y),
            .Z =
              value.Z() ? css::ToComputed<computed::Length<>>(*value.Z(), state) : computed::Length<> {0.0f}};
  }
}
