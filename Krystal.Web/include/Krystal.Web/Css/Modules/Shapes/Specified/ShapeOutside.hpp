#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/Value.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <shape-box> = <visual-box> | margin-box
  // <visual-box> = content-box | padding-box | border-box
  // https://drafts.csswg.org/css-shapes-1/#typedef-shape-box
  using ShapeBox =
    Variant<keywords::ContentBox, keywords::PaddingBox, keywords::BorderBox, keywords::MarginBox>;

  // <'shape-outside'> = none | [ <basic-shape> || <shape-box> ] | <image>
  // https://drafts.csswg.org/css-shapes-1/#propdef-shape-outside
  struct ShapeOutside
  {
    /// @brief `[ <basic-shape> || <shape-box> ]`: at least one is set. A `margin-box` beside a shape is left
    /// out, as it's the default.
    struct ShapeAndBox
    {
      Maybe<BasicShape> Shape;
      Maybe<ShapeBox> Box;

      KRYS_NODISCARD bool operator==(const ShapeAndBox &) const noexcept = default;
    };

    /// @brief An `<image>`.
    // FIXME: Hold a typed image once <image> parses into one.
    struct Image
    {
      Ref<css::Value> Value;

      KRYS_NODISCARD bool operator==(const Image &other) const noexcept
      {
        return Value->Equals(*other.Value);
      }
    };

    Variant<keywords::None, ShapeAndBox, Image> Value;

    KRYS_NODISCARD bool operator==(const ShapeOutside &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ShapeOutside::ShapeAndBox &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Shape;
    }
    else if constexpr (I == 1)
    {
      return value.Box;
    }
  }

  KRYS_DEFINE_TYPE_WRAPPER_GET(ShapeOutside, Value);
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::ShapeOutside::Image>
  {
    template <typename... Rest>
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::ShapeOutside::Image &value, Rest &&...) noexcept
    {
      builder.Append(value.Value->CssText(context));
    }
  };

  template <>
  struct ValueChildrenVisitor<specified::ShapeOutside::Image>
  {
    IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &func,
                               const specified::ShapeOutside::Image &value) noexcept
    {
      return func(*value.Value);
    }
  };

  // Instantiated in ShapeOutside.cpp, with the serialisation and visitation of the types it holds.
  extern template class TypedValue<specified::ShapeOutside>;
}

KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ShapeOutside::ShapeAndBox, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ShapeOutside);
