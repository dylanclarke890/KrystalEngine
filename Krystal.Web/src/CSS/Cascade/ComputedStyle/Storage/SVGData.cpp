#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/SVGData.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  const SVGData &SVGData::Default() noexcept
  {
    static NeverDestroyed<DataRef<SVGData>> style {AdoptRef(*new SVGData(DefaultTag {}))};
    return **style;
  }

  SVGData::SVGData(DefaultTag) noexcept
      : NonInheritedFlags(NonInheritedFlagsValues {
          .AlignmentBaseline = ToUnderlying(css::computed::InitialAlignmentBaseline()),
          .DominantBaseline = ToUnderlying(css::computed::InitialDominantBaseline()),
          .MaskType = ToUnderlying(css::computed::InitialMaskType()),
          .VectorEffect = ToUnderlying(css::computed::InitialVectorEffect())}),
        MiscData(computed::MiscData::Create()),
        InheritedFlags(InheritedFlagsValues {
          .ClipRule = ToUnderlying(css::computed::InitialClipRule()),
          .ColorInterpolation = ToUnderlying(css::computed::InitialColorInterpolation()),
          .ColorInterpolationFilters = ToUnderlying(css::computed::InitialColorInterpolationFilters()),
          .FillRule = ToUnderlying(css::computed::InitialFillRule()),
          .ShapeRendering = ToUnderlying(css::computed::InitialShapeRendering()),
          .TextAnchor = ToUnderlying(css::computed::InitialTextAnchor())}),
        LayoutData(computed::LayoutData::Create()), FillData(computed::FillData::Create()),
        InheritedResourceData(computed::InheritedResourceData::Create()),
        StopData(computed::StopData::Create()), StrokeData(computed::StrokeData::Create())
  {
  }

  SVGData::SVGData() noexcept
      : NonInheritedFlags(NonInheritedFlagsValues {
          .AlignmentBaseline = ToUnderlying(css::computed::InitialAlignmentBaseline()),
          .DominantBaseline = ToUnderlying(css::computed::InitialDominantBaseline()),
          .MaskType = ToUnderlying(css::computed::InitialMaskType()),
          .VectorEffect = ToUnderlying(css::computed::InitialVectorEffect())}),
        MiscData(Default().MiscData),
        InheritedFlags(InheritedFlagsValues {
          .ClipRule = ToUnderlying(css::computed::InitialClipRule()),
          .ColorInterpolation = ToUnderlying(css::computed::InitialColorInterpolation()),
          .ColorInterpolationFilters = ToUnderlying(css::computed::InitialColorInterpolationFilters()),
          .FillRule = ToUnderlying(css::computed::InitialFillRule()),
          .ShapeRendering = ToUnderlying(css::computed::InitialShapeRendering()),
          .TextAnchor = ToUnderlying(css::computed::InitialTextAnchor())}),
        LayoutData(Default().LayoutData), FillData(Default().FillData),
        InheritedResourceData(Default().InheritedResourceData), StopData(Default().StopData),
        StrokeData(Default().StrokeData)
  {
  }

  SVGData::SVGData(const SVGData &other) noexcept
      : RefCounted(), NonInheritedFlags(other.NonInheritedFlags), MiscData(other.MiscData),
        InheritedFlags(other.InheritedFlags), LayoutData(other.LayoutData), FillData(other.FillData),
        InheritedResourceData(other.InheritedResourceData), StopData(other.StopData),
        StrokeData(other.StrokeData)
  {
  }

  Ref<SVGData> SVGData::Create() noexcept
  {
    return AdoptRef(*new SVGData);
  }

  Ref<SVGData> SVGData::Copy() const noexcept
  {
    return AdoptRef(*new SVGData(*this));
  }

  bool SVGData::operator==(const SVGData &other) const noexcept
  {
    return NonInheritedFlags == other.NonInheritedFlags && MiscData == other.MiscData
           && InheritedFlags == other.InheritedFlags && LayoutData == other.LayoutData
           && FillData == other.FillData && InheritedResourceData == other.InheritedResourceData
           && StopData == other.StopData && StrokeData == other.StrokeData;
  }

  bool SVGData::InheritedEqual(const SVGData &other) const noexcept
  {
    return InheritedFlags == other.InheritedFlags && FillData == other.FillData
           && InheritedResourceData == other.InheritedResourceData && StrokeData == other.StrokeData;
  }

  bool SVGData::NonInheritedEqual(const SVGData &other) const noexcept
  {
    return NonInheritedFlags == other.NonInheritedFlags && MiscData == other.MiscData
           && LayoutData == other.LayoutData && StopData == other.StopData;
  }

  void SVGData::InheritFrom(const SVGData &other) noexcept
  {
    InheritedFlags = other.InheritedFlags;
    FillData = other.FillData;
    InheritedResourceData = other.InheritedResourceData;
    StrokeData = other.StrokeData;
  }

  void SVGData::CopyNonInheritedFrom(const SVGData &other) noexcept
  {
    NonInheritedFlags = other.NonInheritedFlags;
    MiscData = other.MiscData;
    LayoutData = other.LayoutData;
    StopData = other.StopData;
  }
}
