#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/FillData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/InheritedResourceData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/LayoutData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/MiscData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StopData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StrokeData.hpp"
#include "Krystal.Web/CSS/Inline/Computed/AlignmentBaseline.hpp"
#include "Krystal.Web/CSS/Inline/Computed/DominantBaseline.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskType.hpp"
#include "Krystal.Web/CSS/SVG/Computed/ColorInterpolation.hpp"
#include "Krystal.Web/CSS/SVG/Computed/ShapeRendering.hpp"
#include "Krystal.Web/CSS/SVG/Computed/TextAnchor.hpp"
#include "Krystal.Web/CSS/SVG/Computed/VectorEffect.hpp"

namespace krys::web::css::computed
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class SVGRenderStyle final : public RefCounted<SVGRenderStyle>
  {
  public:
    struct NonInheritedFlagsValues
    {
      uint8 AlignmentBaseline : EnumBitWidth<css::computed::AlignmentBaseline>;
      uint8 DominantBaseline : EnumBitWidth<css::computed::DominantBaseline>;
      uint8 MaskType : EnumBitWidth<css::computed::MaskType>;
      uint8 VectorEffect : EnumBitWidth<css::computed::VectorEffect>;

      KRYS_NODISCARD bool operator==(const NonInheritedFlagsValues &) const noexcept = default;
    };

    struct InheritedFlagsValues
    {
      uint8 ClipRule : EnumBitWidth<WindRule>;
      uint8 ColorInterpolation : EnumBitWidth<css::computed::ColorInterpolation>;
      uint8 ColorInterpolationFilters : EnumBitWidth<css::computed::ColorInterpolation>;
      uint8 FillRule : EnumBitWidth<WindRule>;
      uint8 ShapeRendering : EnumBitWidth<css::computed::ShapeRendering>;
      uint8 TextAnchor : EnumBitWidth<css::computed::TextAnchor>;

      KRYS_NODISCARD bool operator==(const InheritedFlagsValues &) const noexcept = default;
    };

    NonInheritedFlagsValues NonInheritedFlags;
    DataRef<computed::MiscData> MiscData;
    InheritedFlagsValues InheritedFlags;
    DataRef<computed::LayoutData> LayoutData;
    DataRef<computed::FillData> FillData;
    DataRef<computed::InheritedResourceData> InheritedResourceData;
    DataRef<computed::StopData> StopData;
    DataRef<computed::StrokeData> StrokeData;

    KRYS_NODISCARD static Ref<SVGRenderStyle> Create() noexcept;

    KRYS_NODISCARD Ref<SVGRenderStyle> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const SVGRenderStyle &) const noexcept;

    /// @brief Whether the inherited properties are the same.
    KRYS_NODISCARD bool InheritedEqual(const SVGRenderStyle &) const noexcept;

    /// @brief Whether the properties that aren't inherited are the same.
    KRYS_NODISCARD bool NonInheritedEqual(const SVGRenderStyle &) const noexcept;

    /// @brief Shares the inherited properties of @p other.
    void InheritFrom(const SVGRenderStyle &other) noexcept;

    /// @brief Shares the properties of @p other that aren't inherited.
    void CopyNonInheritedFrom(const SVGRenderStyle &other) noexcept;

  private:
    struct DefaultTag
    {
    };

    /// @brief The style new ones share their groups with.
    KRYS_NODISCARD static const SVGRenderStyle &Default() noexcept;

    explicit SVGRenderStyle(DefaultTag) noexcept;

    SVGRenderStyle() noexcept;

    SVGRenderStyle(const SVGRenderStyle &other) noexcept;
  };
}
