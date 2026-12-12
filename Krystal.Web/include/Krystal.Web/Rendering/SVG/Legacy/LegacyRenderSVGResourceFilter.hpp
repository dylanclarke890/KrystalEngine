#pragma once

#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceContainer.hpp"
#include "Krystal.Web/Svg/SVGUnitTypes.hpp"

namespace krys::web
{
  class GraphicsContext;
  class SVGFilterElement;

  /// @brief The renderer of a `<filter>`. Each client is drawn into a source image the filter is applied to,
  /// and the source is kept until the client or the filter changes, so later paints only apply the filter.
  class LegacyRenderSVGResourceFilter final : public LegacyRenderSVGResourceContainer
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(LegacyRenderSVGResourceFilter);

    struct ClientFilter;

  private:
    HashMap<const RenderObject *, UniquePtr<ClientFilter>> _clients;

  public:
    LegacyRenderSVGResourceFilter(SVGFilterElement &element, css::ComputedStyle &&style) noexcept;

    ~LegacyRenderSVGResourceFilter() noexcept override;

    KRYS_NODISCARD SVGFilterElement &FilterElement() const noexcept;

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType FilterUnits() const noexcept;

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType PrimitiveUnits() const noexcept;

    /// @brief Whether the filter leaves what it filters as it is, so needn't be applied.
    KRYS_NODISCARD bool IsIdentity() const noexcept;

    KRYS_NODISCARD RenderSVGResourceType ResourceType() const noexcept override
    {
      return RenderSVGResourceType::FilterResourceType;
    }

    /// @brief Begins drawing @p client through the filter, switching @p context to where its source is drawn.
    /// @return Whether the client's content should be drawn: not when its kept source is still current, nor
    /// when the filter is applied to the client within its own drawing (an `feImage` showing it).
    EnumSet<ApplyResult> ApplyResource(RenderElement &client, const css::ComputedStyle &style,
                                       GraphicsContext *&context,
                                       EnumSet<RenderSVGResourceMode> mode) noexcept override;

    /// @brief Ends drawing @p client: restores @p context and draws the filtered source into it.
    void PostApplyResource(RenderElement &client, GraphicsContext *&context,
                           EnumSet<RenderSVGResourceMode> mode, const Path *path,
                           const RenderElement *shape) noexcept override;

    /// @brief The filter region for @p object.
    KRYS_NODISCARD RectF ResourceBoundingBox(const RenderObject &object,
                                             RepaintRectCalculation calculation) noexcept override;

    /// @brief The part of @p client its source image holds, which is all drawn, since it's kept between
    /// paints; empty when it has none.
    KRYS_NODISCARD RectF DrawingRegion(RenderObject &client) const noexcept;

    void RemoveAllClientsFromCache() noexcept override;

    void RemoveClientFromCache(RenderElement &client) noexcept override;

    /// @brief Drops every client's kept source and filter, and repaints them.
    void MarkFilterForRebuild() noexcept;

    void GetElement() const = delete;

  private:
    KRYS_NODISCARD utf8_stringview RenderName() const noexcept override
    {
      return u8"RenderSVGResourceFilter";
    }

    /// @brief Sets up @p client's source and filter in @p clientFilter.
    /// @return False when there's nothing to filter.
    KRYS_NODISCARD bool BuildClientFilter(ClientFilter &clientFilter, RenderElement &client,
                                          GraphicsContext &context) const noexcept;

    /// @brief Drops @p client's kept filter, or, while it's being drawn, once its drawing ends.
    void DiscardClient(HashMap<const RenderObject *, UniquePtr<ClientFilter>>::iterator client) noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::LegacyRenderSVGResourceFilter)
  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsLegacyRenderSVGResourceFilter();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
