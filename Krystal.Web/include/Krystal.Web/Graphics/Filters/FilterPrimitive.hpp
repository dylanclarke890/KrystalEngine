#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Colour/DestinationColourSpace.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Point3.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Paint/BlendMode.hpp"
#include "Krystal.Web/Graphics/Filters/FilterEffectGeometry.hpp"
#include "Krystal.Web/Graphics/Filters/FilterGeometry.hpp"
#include "Krystal.Web/Graphics/Filters/FilterPrimitiveTypes.hpp"
#include "Krystal.Web/Graphics/Images/SourceImage.hpp"
#include "Krystal.Web/SVG/PreserveAspectRatio.hpp"
#include "Krystal.Web/SVG/SVGUnitTypes.hpp"

namespace krys::web
{
  /// @brief `feDistantLight`: light from a direction, in degrees.
  struct DistantLight
  {
    float Azimuth {0};
    float Elevation {0};
  };

  /// @brief `fePointLight`: light from a point.
  struct PointLight
  {
    Point3F Position;
  };

  /// @brief `feSpotLight`: light from a point towards another, within a cone.
  struct SpotLight
  {
    Point3F Position;
    Point3F PointsAt;
    float SpecularExponent {1};
    /// @brief The cone's half angle in degrees; 0 for no cone.
    float LimitingConeAngle {0};
  };

  /// @brief The light a lighting primitive is lit by.
  using FilterLightSource = Variant<DistantLight, PointLight, SpotLight>;

  /// @brief What a filter primitive reads: one of the filter's sources or an earlier primitive's result.
  struct FilterPrimitiveInput
  {
    enum class Kind : uint8
    {
      SourceGraphic,
      SourceAlpha,
      Primitive,
    };

    Kind Type {Kind::SourceGraphic};
    /// @brief The primitive's index in its graph, for a primitive's result.
    uint32 Index {0};

    KRYS_NODISCARD bool operator==(const FilterPrimitiveInput &) const noexcept = default;
  };

  /// @brief One filter primitive (an SVG `fe*` element, or the primitive a CSS filter function is) as its
  /// attributes and style give it, in the units of its filter's `primitiveUnits`.
  /// @see https://drafts.csswg.org/filter-effects-1/#FilterPrimitivesOverview
  struct FilterPrimitive
  {
    struct Blend
    {
      BlendMode Mode {BlendMode::Normal};
    };

    struct ColourMatrix
    {
      ColorMatrixType Type {ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX};
      /// @brief `values`: twenty for a matrix, one for a saturation or a hue rotation.
      List<float> Values;
    };

    struct ComponentTransfer
    {
      ComponentTransferFunctions Functions;
    };

    struct Composite
    {
      CompositeOperationType Operator {CompositeOperationType::FECOMPOSITE_OPERATOR_OVER};
      float K1 {0};
      float K2 {0};
      float K3 {0};
      float K4 {0};
    };

    struct ConvolveMatrix
    {
      SizeI Order;
      List<float> Kernel;
      float Divisor {1};
      float Bias {0};
      PointI Target;
      EdgeModeType EdgeMode {EdgeModeType::Duplicate};
      bool PreserveAlpha {false};
      /// @brief The kernel's cell size (which the GPU's kernel doesn't follow; one pixel).
      SizeF KernelUnitLength {1, 1};
    };

    struct DisplacementMap
    {
      ChannelSelectorType XChannel {ChannelSelectorType::CHANNEL_A};
      ChannelSelectorType YChannel {ChannelSelectorType::CHANNEL_A};
      float Scale {0};
    };

    struct DropShadow
    {
      SizeF StandardDeviation;
      SizeF Offset;
      Colour ShadowColour;
      float ShadowOpacity {1};
    };

    struct Flood
    {
      Colour FloodColour;
      float FloodOpacity {1};
    };

    struct GaussianBlur
    {
      SizeF StandardDeviation;
      EdgeModeType EdgeMode {EdgeModeType::None};
    };

    /// @brief `feImage`: an image, or what an element draws, captured when the graph was built.
    struct Image
    {
      /// @brief None if there's nothing to draw, so it's transparent black.
      Maybe<SourceImage> Source;
      /// @brief The part of the image drawn, or where the captured element's buffer is.
      RectF SourceRect;
      svg::PreserveAspectRatio PreserveAspectRatio;
    };

    /// @brief `feDiffuseLighting` and `feSpecularLighting`.
    /// @brief Transparent black without a light source.
    struct Lighting
    {
      bool Specular {false};
      Colour LightingColour;
      float SurfaceScale {1};
      float DiffuseConstant {1};
      float SpecularConstant {1};
      float SpecularExponent {1};
      /// @brief The surface's cell size (which the GPU's lighting doesn't follow; one pixel).
      SizeF KernelUnitLength;
      Maybe<FilterLightSource> Light;
    };

    /// @brief `feMerge`: its inputs drawn over one another, the first lowest.
    struct Merge
    {
    };

    struct Morphology
    {
      MorphologyOperatorType Operator {MorphologyOperatorType::Erode};
      SizeF Radius;
    };

    struct Offset
    {
      SizeF Delta;
    };

    struct Tile
    {
    };

    struct Turbulence
    {
      TurbulenceType Type {TurbulenceType::Turbulence};
      SizeF BaseFrequency;
      int32 Octaves {1};
      float Seed {0};
      bool StitchTiles {false};
    };

    using Effect =
      Variant<Blend, ColourMatrix, ComponentTransfer, Composite, ConvolveMatrix, DisplacementMap, DropShadow,
              Flood, GaussianBlur, Image, Lighting, Merge, Morphology, Offset, Tile, Turbulence>;

    Effect Value;
    List<FilterPrimitiveInput> Inputs;
    /// @brief The colour space it works in (`color-interpolation-filters`).
    DestinationColourSpace ColourSpace {DestinationColourSpace::SRGB};
    /// @brief The parts of its subregion its `x`, `y`, `width` and `height` give, in user space.
    Maybe<FilterEffectGeometry> Subregion;
  };

  /// @brief An SVG `filter` element's primitives, each reading only the sources and earlier primitives.
  struct FilterPrimitiveGraph
  {
    List<FilterPrimitive> Primitives;
    /// @brief The primitive whose result is the filter's.
    uint32 Result {0};
    SVGUnitTypes::SVGUnitType PrimitiveUnits {SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE};
    /// @brief The filter region, in user space.
    RectF FilterRegion;
  };

  /// @brief A whole filter, ready to resolve: CSS filter functions (each as its primitive, reading the one
  /// before) and SVG filters, applied one after another to the source graphic.
  struct FilterChain
  {
    using Step = Variant<FilterPrimitive, FilterPrimitiveGraph>;

    List<Step> Steps;
    FilterGeometry Geometry;
    /// @brief Whether the source is copied into the filter region before the steps, as a CSS filter's is.
    bool CopiesSource {false};
  };
}
