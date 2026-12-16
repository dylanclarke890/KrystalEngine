#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/SVGRenderStyle.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  const SVGRenderStyle &SVGRenderStyle::Default() noexcept
  {
    static NeverDestroyed<DataRef<SVGRenderStyle>> style {AdoptRef(*new SVGRenderStyle(DefaultTag {}))};
    return **style;
  }

  SVGRenderStyle::SVGRenderStyle(DefaultTag) noexcept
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

  SVGRenderStyle::SVGRenderStyle() noexcept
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

  SVGRenderStyle::SVGRenderStyle(const SVGRenderStyle &other) noexcept
      : RefCounted(), NonInheritedFlags(other.NonInheritedFlags), MiscData(other.MiscData),
        InheritedFlags(other.InheritedFlags), LayoutData(other.LayoutData), FillData(other.FillData),
        InheritedResourceData(other.InheritedResourceData), StopData(other.StopData),
        StrokeData(other.StrokeData)
  {
  }

  Ref<SVGRenderStyle> SVGRenderStyle::Create() noexcept
  {
    return AdoptRef(*new SVGRenderStyle);
  }

  Ref<SVGRenderStyle> SVGRenderStyle::Copy() const noexcept
  {
    return AdoptRef(*new SVGRenderStyle(*this));
  }

  bool SVGRenderStyle::operator==(const SVGRenderStyle &other) const noexcept
  {
    return NonInheritedFlags == other.NonInheritedFlags && MiscData == other.MiscData
           && InheritedFlags == other.InheritedFlags && LayoutData == other.LayoutData
           && FillData == other.FillData && InheritedResourceData == other.InheritedResourceData
           && StopData == other.StopData && StrokeData == other.StrokeData;
  }

  bool SVGRenderStyle::InheritedEqual(const SVGRenderStyle &other) const noexcept
  {
    return InheritedFlags == other.InheritedFlags && FillData == other.FillData
           && InheritedResourceData == other.InheritedResourceData && StrokeData == other.StrokeData;
  }

  bool SVGRenderStyle::NonInheritedEqual(const SVGRenderStyle &other) const noexcept
  {
    return NonInheritedFlags == other.NonInheritedFlags && MiscData == other.MiscData
           && LayoutData == other.LayoutData && StopData == other.StopData;
  }

  void SVGRenderStyle::InheritFrom(const SVGRenderStyle &other) noexcept
  {
    InheritedFlags = other.InheritedFlags;
    FillData = other.FillData;
    InheritedResourceData = other.InheritedResourceData;
    StrokeData = other.StrokeData;
  }

  void SVGRenderStyle::CopyNonInheritedFrom(const SVGRenderStyle &other) noexcept
  {
    NonInheritedFlags = other.NonInheritedFlags;
    MiscData = other.MiscData;
    LayoutData = other.LayoutData;
    StopData = other.StopData;
  }
}
