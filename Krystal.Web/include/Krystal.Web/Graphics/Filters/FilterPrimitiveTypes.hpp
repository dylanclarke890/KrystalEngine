#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys
{
  enum class FilterEdgeMode : uint8;
}

namespace krys::web
{
  /// @brief `feColorMatrix`'s `type`, with the values of the SVG DOM's constants.
  enum class ColorMatrixType : uint8
  {
    FECOLORMATRIX_TYPE_UNKNOWN = 0,
    FECOLORMATRIX_TYPE_MATRIX = 1,
    FECOLORMATRIX_TYPE_SATURATE = 2,
    FECOLORMATRIX_TYPE_HUEROTATE = 3,
    FECOLORMATRIX_TYPE_LUMINANCETOALPHA = 4,
  };

  /// @brief A transfer function element's `type`, with the values of the SVG DOM's constants.
  enum class ComponentTransferType : uint8
  {
    FECOMPONENTTRANSFER_TYPE_UNKNOWN = 0,
    FECOMPONENTTRANSFER_TYPE_IDENTITY = 1,
    FECOMPONENTTRANSFER_TYPE_TABLE = 2,
    FECOMPONENTTRANSFER_TYPE_DISCRETE = 3,
    FECOMPONENTTRANSFER_TYPE_LINEAR = 4,
    FECOMPONENTTRANSFER_TYPE_GAMMA = 5,
  };

  /// @brief How `feComponentTransfer` maps one channel.
  struct ComponentTransferFunction
  {
    ComponentTransferType Type {ComponentTransferType::FECOMPONENTTRANSFER_TYPE_UNKNOWN};
    float Slope {1};
    float Intercept {0};
    float Amplitude {1};
    float Exponent {1};
    float Offset {0};
    List<float> TableValues;

    KRYS_NODISCARD bool operator==(const ComponentTransferFunction &) const noexcept = default;
  };

  /// @brief The channel a transfer function element maps.
  enum class ComponentTransferChannel : uint8
  {
    Red,
    Green,
    Blue,
    Alpha,
  };

  /// @brief The functions of the red, green, blue and alpha channels.
  using ComponentTransferFunctions = Array<ComponentTransferFunction, 4>;

  /// @brief `feComposite`'s `operator`, with the values of the SVG DOM's constants.
  enum class CompositeOperationType : uint8
  {
    FECOMPOSITE_OPERATOR_UNKNOWN = 0,
    FECOMPOSITE_OPERATOR_OVER = 1,
    FECOMPOSITE_OPERATOR_IN = 2,
    FECOMPOSITE_OPERATOR_OUT = 3,
    FECOMPOSITE_OPERATOR_ATOP = 4,
    FECOMPOSITE_OPERATOR_XOR = 5,
    FECOMPOSITE_OPERATOR_ARITHMETIC = 6,
    FECOMPOSITE_OPERATOR_LIGHTER = 7,
  };

  /// @brief How a filter primitive reads past its input's edges.
  enum class EdgeModeType : uint8
  {
    Unknown,
    Duplicate,
    Wrap,
    None,
  };

  /// @brief The edge mode as a filter graph node reads past its region; none for an unknown one.
  KRYS_NODISCARD FilterEdgeMode ToFilterEdgeMode(EdgeModeType edgeMode) noexcept;

  /// @brief `feDisplacementMap`'s channel selectors, with the values of the SVG DOM's constants.
  enum class ChannelSelectorType : uint8
  {
    CHANNEL_UNKNOWN = 0,
    CHANNEL_R = 1,
    CHANNEL_G = 2,
    CHANNEL_B = 3,
    CHANNEL_A = 4,
  };

  /// @brief `feMorphology`'s `operator`.
  enum class MorphologyOperatorType : uint8
  {
    Unknown,
    Erode,
    Dilate,
  };

  /// @brief `feTurbulence`'s `type`.
  enum class TurbulenceType : uint8
  {
    Unknown,
    FractalNoise,
    Turbulence,
  };

  /// @brief `feTurbulence`'s `stitchTiles`.
  enum class StitchType : uint8
  {
    Unknown,
    Stitch,
    NoStitch,
  };
}
