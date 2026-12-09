#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Transforms/Specified/ScaleFactor.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include <tuple>

namespace krys::web::css::specified
{
  // matrix( <number>#{6} )
  using MatrixFunction = FunctionNotation<ValueId::Matrix, CommaSeparated<Array<Number<>, 6>>>;

  // matrix3d( <number>#{16} )
  using Matrix3DFunction = FunctionNotation<ValueId::Matrix3d, CommaSeparated<Array<Number<>, 16>>>;

  // translate( <length-percentage> , <length-percentage>? ), the second left out when it's known to be zero
  using TranslateFunction =
    FunctionNotation<ValueId::Translate,
                     CommaSeparated<std::tuple<LengthPercentage<>, Maybe<LengthPercentage<>>>>>;

  // translate3d( <length-percentage> , <length-percentage> , <length> )
  using Translate3DFunction =
    FunctionNotation<ValueId::Translate3d,
                     CommaSeparated<std::tuple<LengthPercentage<>, LengthPercentage<>, Length<>>>>;

  // translateX( <length-percentage> )
  using TranslateXFunction = FunctionNotation<ValueId::TranslateX, LengthPercentage<>>;

  // translateY( <length-percentage> )
  using TranslateYFunction = FunctionNotation<ValueId::TranslateY, LengthPercentage<>>;

  // translateZ( <length> )
  using TranslateZFunction = FunctionNotation<ValueId::TranslateZ, Length<>>;

  // scale( [ <number> | <percentage> ]#{1,2} )
  using ScaleFunction =
    FunctionNotation<ValueId::Scale, CommaSeparated<std::tuple<ScaleFactor, Maybe<ScaleFactor>>>>;

  // scale3d( [ <number> | <percentage> ]#{3} )
  using Scale3DFunction = FunctionNotation<ValueId::Scale3d, CommaSeparated<Array<ScaleFactor, 3>>>;

  // scaleX( [ <number> | <percentage> ] )
  using ScaleXFunction = FunctionNotation<ValueId::ScaleX, ScaleFactor>;

  // scaleY( [ <number> | <percentage> ] )
  using ScaleYFunction = FunctionNotation<ValueId::ScaleY, ScaleFactor>;

  // scaleZ( [ <number> | <percentage> ] )
  using ScaleZFunction = FunctionNotation<ValueId::ScaleZ, ScaleFactor>;

  // rotate( [ <angle> | <zero> ] )
  using RotateFunction = FunctionNotation<ValueId::Rotate, Angle<>>;

  // rotate3d( <number> , <number> , <number> , [ <angle> | <zero> ] )
  using Rotate3DFunction =
    FunctionNotation<ValueId::Rotate3d, CommaSeparated<std::tuple<Number<>, Number<>, Number<>, Angle<>>>>;

  // rotateX( [ <angle> | <zero> ] )
  using RotateXFunction = FunctionNotation<ValueId::RotateX, Angle<>>;

  // rotateY( [ <angle> | <zero> ] )
  using RotateYFunction = FunctionNotation<ValueId::RotateY, Angle<>>;

  // rotateZ( [ <angle> | <zero> ] )
  using RotateZFunction = FunctionNotation<ValueId::RotateZ, Angle<>>;

  // skew( [ <angle> | <zero> ] , [ <angle> | <zero> ]? )
  using SkewFunction = FunctionNotation<ValueId::Skew, CommaSeparated<std::tuple<Angle<>, Maybe<Angle<>>>>>;

  // skewX( [ <angle> | <zero> ] )
  using SkewXFunction = FunctionNotation<ValueId::SkewX, Angle<>>;

  // skewY( [ <angle> | <zero> ] )
  using SkewYFunction = FunctionNotation<ValueId::SkewY, Angle<>>;

  // perspective( [ <length [0,∞]> | none ] )
  using PerspectiveFunction =
    FunctionNotation<ValueId::Perspective, Variant<Length<NonNegative>, keywords::None>>;

  // https://drafts.csswg.org/css-transforms-2/#typedef-transform-function
  using TransformFunction =
    Variant<MatrixFunction, Matrix3DFunction, TranslateFunction, Translate3DFunction, TranslateXFunction,
            TranslateYFunction, TranslateZFunction, ScaleFunction, Scale3DFunction, ScaleXFunction,
            ScaleYFunction, ScaleZFunction, RotateFunction, Rotate3DFunction, RotateXFunction,
            RotateYFunction, RotateZFunction, SkewFunction, SkewXFunction, SkewYFunction,
            PerspectiveFunction>;

  // <transform-list> = <transform-function>+
  // https://drafts.csswg.org/css-transforms-1/#typedef-transform-list
  using TransformList = SpaceSeparated<SmallList<TransformFunction, 0>>;

  // <'transform'> = none | <transform-list>
  // https://drafts.csswg.org/css-transforms-1/#propdef-transform
  struct Transform
  {
    Variant<keywords::None, TransformList> Value;

    KRYS_FORWARD_VARIANT_FUNCTIONS(Transform, Value)

    KRYS_NODISCARD bool operator==(const Transform &) const noexcept = default;
  };

  KRYS_NODISCARD inline ValueId TransformFunctionName(const TransformFunction &function) noexcept
  {
    return krys::SwitchOn(function, [](const auto &alternative) { return alternative.Name; });
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TranslateFunction>
  {
    KRYS_NODISCARD Maybe<specified::TranslateFunction> operator()(TokenRange &, PropertyParserState &,
                                                                  const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::Transform>
  {
    KRYS_NODISCARD Maybe<specified::Transform> operator()(TokenRange &, PropertyParserState &,
                                                          const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::Transform)
