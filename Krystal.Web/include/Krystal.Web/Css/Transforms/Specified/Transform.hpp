#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Transforms/Specified/ScaleFactor.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  // matrix( <number>#{6} )
  struct MatrixFunction : Function<keywords::Matrix, CommaSeparated<Array<Number<>, 6>>>
  {
  };

  // matrix3d( <number>#{16} )
  struct Matrix3DFunction : Function<keywords::Matrix3d, CommaSeparated<Array<Number<>, 16>>>
  {
  };

  // translate( <length-percentage> , <length-percentage>? ), the second left out when it's known to be zero
  using TranslateFunction =
    FunctionNotation<KeywordId::Translate,
                     CommaSeparated<Tuple<LengthPercentage<>, Maybe<LengthPercentage<>>>>>;

  // translate3d( <length-percentage> , <length-percentage> , <length> )
  struct Translate3DFunction
      : Function<keywords::Translate3d,
                 CommaSeparated<Tuple<LengthPercentage<>, LengthPercentage<>, Length<>>>>
  {
  };

  // translateX( <length-percentage> )
  struct TranslateXFunction : Function<keywords::TranslateX, LengthPercentage<>>
  {
  };

  // translateY( <length-percentage> )
  struct TranslateYFunction : Function<keywords::TranslateY, LengthPercentage<>>
  {
  };

  // translateZ( <length> )
  struct TranslateZFunction : Function<keywords::TranslateZ, Length<>>
  {
  };

  // scale( [ <number> | <percentage> ]#{1,2} )
  struct ScaleFunction : Function<keywords::Scale, CommaSeparated<Tuple<ScaleFactor, Maybe<ScaleFactor>>>>
  {
  };

  // scale3d( [ <number> | <percentage> ]#{3} )
  struct Scale3DFunction : Function<keywords::Scale3d, CommaSeparated<Array<ScaleFactor, 3>>>
  {
  };

  // scaleX( [ <number> | <percentage> ] )
  struct ScaleXFunction : Function<keywords::ScaleX, ScaleFactor>
  {
  };

  // scaleY( [ <number> | <percentage> ] )
  struct ScaleYFunction : Function<keywords::ScaleY, ScaleFactor>
  {
  };

  // scaleZ( [ <number> | <percentage> ] )
  struct ScaleZFunction : Function<keywords::ScaleZ, ScaleFactor>
  {
  };

  // rotate( [ <angle> | <zero> ] )
  struct RotateFunction : Function<keywords::Rotate, Angle<>>
  {
  };

  // rotate3d( <number> , <number> , <number> , [ <angle> | <zero> ] )
  struct Rotate3DFunction
      : Function<keywords::Rotate3d, CommaSeparated<Tuple<Number<>, Number<>, Number<>, Angle<>>>>
  {
  };

  // rotateX( [ <angle> | <zero> ] )
  struct RotateXFunction : Function<keywords::RotateX, Angle<>>
  {
  };

  // rotateY( [ <angle> | <zero> ] )
  struct RotateYFunction : Function<keywords::RotateY, Angle<>>
  {
  };

  // rotateZ( [ <angle> | <zero> ] )
  struct RotateZFunction : Function<keywords::RotateZ, Angle<>>
  {
  };

  // skew( [ <angle> | <zero> ] , [ <angle> | <zero> ]? )
  struct SkewFunction : Function<keywords::Skew, CommaSeparated<Tuple<Angle<>, Maybe<Angle<>>>>>
  {
  };

  // skewX( [ <angle> | <zero> ] )
  struct SkewXFunction : Function<keywords::SkewX, Angle<>>
  {
  };

  // skewY( [ <angle> | <zero> ] )
  struct SkewYFunction : Function<keywords::SkewY, Angle<>>
  {
  };

  // perspective( [ <length [0,∞]> | none ] )
  struct PerspectiveFunction : Function<keywords::Perspective, Variant<Length<NonNegative>, keywords::None>>
  {
  };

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
  struct Transform : OneOf<keywords::None, TransformList>
  {
    using OneOf::OneOf;
  };

  KRYS_NODISCARD inline KeywordId TransformFunctionName(const TransformFunction &function) noexcept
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
