#include "Krystal.Web/CSS/Transforms/Computed/TransformOrigin.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/TransformOrigin.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Specified/Position.hpp"

namespace krys::web::css::traits
{
  computed::TransformOrigin
    ToComputed<computed::TransformOrigin>::operator()(const specified::TransformOrigin &value,
                                                      const ComputationContext &context) noexcept
  {
    auto xy = css::ToComputed<computed::Position>(specified::Position {value.XY()}, context);
    return {.X = krys::move(xy.X),
            .Y = krys::move(xy.Y),
            .Z = value.Z() ? css::ToComputed<computed::Length<>>(*value.Z(), context)
                           : computed::Length<> {0.0f}};
  }
}
