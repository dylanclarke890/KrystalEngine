#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/Matrix3DFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/MatrixFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/PerspectiveFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/Rotate3DFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/RotateFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/RotateXFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/RotateYFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/RotateZFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/Scale3DFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/ScaleFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/ScaleXFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/ScaleYFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/ScaleZFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/SkewFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/SkewXFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/SkewYFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/Translate3DFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/TranslateFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/TranslateXFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/TranslateYFunction.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/TranslateZFunction.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <transform-function>
  /// @see https://drafts.csswg.org/css-transforms-2/#typedef-transform-function
  struct TransformFunction
      : OneOf<MatrixFunction, Matrix3DFunction, TranslateFunction, Translate3DFunction, TranslateXFunction,
              TranslateYFunction, TranslateZFunction, ScaleFunction, Scale3DFunction, ScaleXFunction,
              ScaleYFunction, ScaleZFunction, RotateFunction, Rotate3DFunction, RotateXFunction,
              RotateYFunction, RotateZFunction, SkewFunction, SkewXFunction, SkewYFunction,
              PerspectiveFunction>
  {
    using OneOf::OneOf;
  };

  /// @brief The keyword @p function is named with.
  KRYS_NODISCARD inline KeywordId TransformFunctionName(const TransformFunction &function) noexcept
  {
    return krys::SwitchOn(function, [](const auto &alternative) { return alternative.Name; });
  }
}
