#include "Krystal.Web/SVG/ViewSpecification.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/SVGFitToViewBox.hpp"
#include "Krystal.Web/SVG/Transform.hpp"

namespace krys::web::svg
{
  namespace
  {
    /// @brief Skips @p prefix, then whitespace, if @p buffer starts with it.
    KRYS_NODISCARD bool SkipViewSpecificationToken(DOMStringView &buffer, DOMStringView prefix) noexcept
    {
      if (!buffer.starts_with(prefix))
      {
        return false;
      }
      buffer.remove_prefix(prefix.size());
      (void)SkipWhitespace(buffer);
      return true;
    }

    /// @brief The parameters of a view specification attribute up to its `)`, which is skipped.
    KRYS_NODISCARD Maybe<DOMStringView> ViewSpecificationParameters(DOMStringView &buffer) noexcept
    {
      auto end = buffer.find(u8')');
      if (end == DOMStringView::npos)
      {
        return null;
      }
      auto parameters = buffer.substr(0, end);
      buffer.remove_prefix(end + 1);
      (void)SkipWhitespace(buffer);
      return parameters;
    }
  }

  Maybe<ViewSpecification> ViewSpecification::Parse(DOMStringView fragment) noexcept
  {
    auto buffer = fragment;
    if (!SkipViewSpecificationToken(buffer, u8"svgView("))
    {
      return null;
    }

    ViewSpecification view;
    bool zoomAndPan = false;
    while (true)
    {
      if (SkipViewSpecificationToken(buffer, u8"viewBox("))
      {
        auto parameters = ViewSpecificationParameters(buffer);
        auto viewBox = parameters ? SVGFitToViewBox::ParseViewBox(*parameters) : Maybe<RectF> {};
        if (!viewBox || view.ViewBox)
        {
          return null;
        }
        view.ViewBox = *viewBox;
      }
      else if (SkipViewSpecificationToken(buffer, u8"preserveAspectRatio("))
      {
        auto parameters = ViewSpecificationParameters(buffer);
        auto preserveAspectRatio =
          parameters ? svg::PreserveAspectRatio::Parse(*parameters) : Maybe<svg::PreserveAspectRatio> {};
        if (!preserveAspectRatio || view.PreserveAspectRatio)
        {
          return null;
        }
        view.PreserveAspectRatio = *preserveAspectRatio;
      }
      else if (SkipViewSpecificationToken(buffer, u8"transform("))
      {
        auto transforms = ParseTransforms(buffer);
        if (!transforms || view.Transform || !SkipViewSpecificationToken(buffer, u8")"))
        {
          return null;
        }
        AffineTransform transform;
        for (const auto &function : *transforms)
        {
          transform *= function.Matrix().Value();
        }
        view.Transform = transform;
      }
      else if (SkipViewSpecificationToken(buffer, u8"zoomAndPan("))
      {
        auto parameters = ViewSpecificationParameters(buffer);
        if (!parameters || zoomAndPan || (*parameters != u8"disable" && *parameters != u8"magnify"))
        {
          return null;
        }
        zoomAndPan = true;
      }
      else
      {
        return null;
      }

      if (!SkipViewSpecificationToken(buffer, u8";"))
      {
        break;
      }
    }

    if (!SkipViewSpecificationToken(buffer, u8")") || !buffer.empty())
    {
      return null;
    }
    return view;
  }

  Maybe<ViewSpecification> ViewSpecification::ParseSpaceSegment(DOMStringView fragment, SizeF size) noexcept
  {
    auto buffer = fragment;
    if (!SkipViewSpecificationToken(buffer, u8"xywh="))
    {
      return null;
    }
    auto isPercent = SkipViewSpecificationToken(buffer, u8"percent:");
    if (!isPercent)
    {
      (void)SkipViewSpecificationToken(buffer, u8"pixel:");
    }
    auto rect = SVGFitToViewBox::ParseViewBox(buffer);
    if (!rect || rect->IsEmpty())
    {
      return null;
    }
    if (isPercent)
    {
      rect->Scale(size.Width() / 100, size.Height() / 100);
    }
    return ViewSpecification {.ViewBox = *rect};
  }
}
