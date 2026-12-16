#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/BackfaceVisibility.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Perspective.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/PerspectiveOrigin.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Rotate.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Scale.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Transform.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformBox.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformOrigin.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformStyle.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Translate.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Transforms' properties, none of which are inherited.
  struct TransformsNonInheritedData
  {
    computed::Transform Transform {InitialTransform()};
    computed::TransformBox TransformBox {InitialTransformBox()};
    computed::TransformOrigin TransformOrigin {InitialTransformOrigin()};
    TransformStyle TransformStyle3D {InitialTransformStyle3D()};
    computed::Translate Translate {InitialTranslate()};
    computed::Rotate Rotate {InitialRotate()};
    computed::Scale Scale {InitialScale()};
    computed::Perspective Perspective {InitialPerspective()};
    computed::PerspectiveOrigin PerspectiveOrigin {InitialPerspectiveOrigin()};
    computed::BackfaceVisibility BackfaceVisibility {InitialBackfaceVisibility()};

    KRYS_NODISCARD bool operator==(const TransformsNonInheritedData &) const noexcept = default;
  };
}
