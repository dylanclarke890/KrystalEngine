#include "Krystal.Web/SVG/PresentationAttributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"

namespace krys::web::svg
{
  namespace
  {
    using css::PropertyId;

    // The presentation attributes, each named as its property (`font-stretch` is `font-width`'s old name).
    KRYS_NODISCARD const HashMap<DOMStringView, PropertyId> &PresentationAttributeProperties() noexcept
    {
      static const NeverDestroyed<HashMap<DOMStringView, PropertyId>> properties {
        HashMap<DOMStringView, PropertyId> {
          // The geometry properties.
          {u8"cx", PropertyId::Cx},
          {u8"cy", PropertyId::Cy},
          {u8"d", PropertyId::D},
          {u8"height", PropertyId::Height},
          {u8"r", PropertyId::R},
          {u8"rx", PropertyId::Rx},
          {u8"ry", PropertyId::Ry},
          {u8"width", PropertyId::Width},
          {u8"x", PropertyId::X},
          {u8"y", PropertyId::Y},
          // The rest.
          {u8"alignment-baseline", PropertyId::AlignmentBaseline},
          {u8"baseline-shift", PropertyId::BaselineShift},
          {u8"clip-path", PropertyId::ClipPath},
          {u8"clip-rule", PropertyId::ClipRule},
          {u8"color", PropertyId::Color},
          {u8"color-interpolation", PropertyId::ColorInterpolation},
          {u8"color-interpolation-filters", PropertyId::ColorInterpolationFilters},
          {u8"cursor", PropertyId::Cursor},
          {u8"direction", PropertyId::Direction},
          {u8"display", PropertyId::Display},
          {u8"dominant-baseline", PropertyId::DominantBaseline},
          {u8"fill", PropertyId::Fill},
          {u8"fill-opacity", PropertyId::FillOpacity},
          {u8"fill-rule", PropertyId::FillRule},
          {u8"filter", PropertyId::Filter},
          {u8"flood-color", PropertyId::FloodColor},
          {u8"flood-opacity", PropertyId::FloodOpacity},
          {u8"font-family", PropertyId::FontFamily},
          {u8"font-size", PropertyId::FontSize},
          {u8"font-size-adjust", PropertyId::FontSizeAdjust},
          {u8"font-stretch", PropertyId::FontWidth},
          {u8"font-style", PropertyId::FontStyle},
          {u8"font-variant", PropertyId::FontVariant},
          {u8"font-weight", PropertyId::FontWeight},
          {u8"glyph-orientation-vertical", PropertyId::GlyphOrientationVertical},
          {u8"image-rendering", PropertyId::ImageRendering},
          {u8"letter-spacing", PropertyId::LetterSpacing},
          {u8"lighting-color", PropertyId::LightingColor},
          {u8"marker-end", PropertyId::MarkerEnd},
          {u8"marker-mid", PropertyId::MarkerMid},
          {u8"marker-start", PropertyId::MarkerStart},
          {u8"mask", PropertyId::Mask},
          {u8"mask-type", PropertyId::MaskType},
          {u8"opacity", PropertyId::Opacity},
          {u8"overflow", PropertyId::Overflow},
          {u8"paint-order", PropertyId::PaintOrder},
          {u8"pointer-events", PropertyId::PointerEvents},
          {u8"shape-rendering", PropertyId::ShapeRendering},
          {u8"stop-color", PropertyId::StopColor},
          {u8"stop-opacity", PropertyId::StopOpacity},
          {u8"stroke", PropertyId::Stroke},
          {u8"stroke-dasharray", PropertyId::StrokeDasharray},
          {u8"stroke-dashoffset", PropertyId::StrokeDashoffset},
          {u8"stroke-linecap", PropertyId::StrokeLinecap},
          {u8"stroke-linejoin", PropertyId::StrokeLinejoin},
          {u8"stroke-miterlimit", PropertyId::StrokeMiterlimit},
          {u8"stroke-opacity", PropertyId::StrokeOpacity},
          {u8"stroke-width", PropertyId::StrokeWidth},
          {u8"text-anchor", PropertyId::TextAnchor},
          {u8"text-decoration", PropertyId::TextDecoration},
          {u8"text-overflow", PropertyId::TextOverflow},
          {u8"text-rendering", PropertyId::TextRendering},
          {u8"transform-origin", PropertyId::TransformOrigin},
          {u8"unicode-bidi", PropertyId::UnicodeBidi},
          {u8"vector-effect", PropertyId::VectorEffect},
          {u8"visibility", PropertyId::Visibility},
          {u8"white-space", PropertyId::WhiteSpace},
          {u8"word-spacing", PropertyId::WordSpacing},
          {u8"writing-mode", PropertyId::WritingMode},
        }};
      return properties;
    }

    // Whether @p tagName's element has the presentation attribute for @p property: the geometry properties'
    // only on the elements they size or place, and `fill` not on the animation elements, whose `fill` says
    // what an animation leaves behind when it ends.
    KRYS_NODISCARD bool ElementHasPresentationAttribute(TagName tagName, PropertyId property) noexcept
    {
      switch (property)
      {
        case PropertyId::Cx:
        case PropertyId::Cy:
        {
          return tagName == TagName::circle || tagName == TagName::ellipse;
        }
        case PropertyId::Height:
        case PropertyId::Width:
        case PropertyId::X:
        case PropertyId::Y:
        {
          return tagName == TagName::foreignObject || tagName == TagName::image || tagName == TagName::rect
                 || tagName == TagName::svg || tagName == TagName::symbol || tagName == TagName::use;
        }
        case PropertyId::R:
        {
          return tagName == TagName::circle;
        }
        case PropertyId::Rx:
        case PropertyId::Ry:
        {
          return tagName == TagName::ellipse || tagName == TagName::rect;
        }
        case PropertyId::D:
        {
          return tagName == TagName::path;
        }
        case PropertyId::Fill:
        {
          return tagName != TagName::animate && tagName != TagName::animateMotion
                 && tagName != TagName::animateTransform && tagName != TagName::set;
        }
        default:
        {
          return true;
        }
      }
    }
  }

  PropertyId PresentationAttributeProperty(const SVGElement &element, const DOMStringAtom &localName,
                                           const DOMStringAtom &namespaceURI) noexcept
  {
    if (namespaceURI != null)
    {
      return PropertyId::Invalid;
    }
    const auto &properties = PresentationAttributeProperties();
    auto iterator = properties.find(localName.View());
    if (iterator == properties.end()
        || !ElementHasPresentationAttribute(element.TagQualifiedName().TagName(), iterator->second))
    {
      return PropertyId::Invalid;
    }
    return iterator->second;
  }
}
