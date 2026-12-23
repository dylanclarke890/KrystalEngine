#pragma once

#include "Krystal.Web/SVG/Elements/SVGTextContentElement.hpp"
#include "Krystal.Web/SVG/PathData.hpp"
#include "Krystal.Web/SVG/SVGURIReference.hpp"

namespace krys::web::svg
{
  /// @brief A `<textPath>`'s `method`: how typographic characters follow the path.
  /// @see https://svgwg.org/svg2-draft/text.html#TextPathElementMethodAttribute
  enum class TextPathMethod : uint8
  {
    /// @brief An invalid value, which the attribute's initial value stands in for.
    Unknown,
    /// @brief Each is rotated and moved onto the path, without warping.
    Align,
    /// @brief Each is warped along the path.
    Stretch,
  };

  consteval TextPathMethod MaxEnumValue(TextPathMethod) noexcept
  {
    return TextPathMethod::Stretch;
  }

  /// @brief A `<textPath>`'s `spacing`: how typographic characters are spaced along the path.
  /// @see https://svgwg.org/svg2-draft/text.html#TextPathElementSpacingAttribute
  enum class TextPathSpacing : uint8
  {
    /// @brief An invalid value, which the attribute's initial value stands in for.
    Unknown,
    /// @brief Adjusted by the user agent to look good.
    Auto,
    /// @brief Exactly as the text on a path layout rules place them.
    Exact,
  };

  consteval TextPathSpacing MaxEnumValue(TextPathSpacing) noexcept
  {
    return TextPathSpacing::Exact;
  }

  /// @brief A `<textPath>`'s `side`: which side of the path its text is on, going along it. On its right, the
  /// text goes the other way.
  /// @see https://svgwg.org/svg2-draft/text.html#TextPathElementSideAttribute
  enum class TextPathSide : uint8
  {
    Left,
    Right,
  };

  consteval TextPathSide MaxEnumValue(TextPathSide) noexcept
  {
    return TextPathSide::Right;
  }

  template <>
  struct PropertyTraits<TextPathSide>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(TextPathSide::Right);
    }

    KRYS_NODISCARD static DOMString ToString(TextPathSide value) noexcept
    {
      return value == TextPathSide::Right ? u8"right" : u8"left";
    }

    KRYS_NODISCARD static TextPathSide FromString(SVGElement &, DOMStringView value) noexcept
    {
      return value == u8"right" ? TextPathSide::Right : TextPathSide::Left;
    }
  };

  template <>
  struct PropertyTraits<TextPathMethod>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(TextPathMethod::Stretch);
    }

    KRYS_NODISCARD static DOMString ToString(TextPathMethod value) noexcept
    {
      switch (value)
      {
        case TextPathMethod::Unknown: return {};
        case TextPathMethod::Align:   return u8"align";
        case TextPathMethod::Stretch: return u8"stretch";
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static TextPathMethod FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"align")
      {
        return TextPathMethod::Align;
      }
      if (value == u8"stretch")
      {
        return TextPathMethod::Stretch;
      }
      return TextPathMethod::Unknown;
    }
  };

  template <>
  struct PropertyTraits<TextPathSpacing>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(TextPathSpacing::Exact);
    }

    KRYS_NODISCARD static DOMString ToString(TextPathSpacing value) noexcept
    {
      switch (value)
      {
        case TextPathSpacing::Unknown: return {};
        case TextPathSpacing::Auto:    return u8"auto";
        case TextPathSpacing::Exact:   return u8"exact";
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static TextPathSpacing FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"auto")
      {
        return TextPathSpacing::Auto;
      }
      if (value == u8"exact")
      {
        return TextPathSpacing::Exact;
      }
      return TextPathSpacing::Unknown;
    }
  };
}

namespace krys::web
{
  /// @brief The `<textPath>` element: text laid out along a path, given by its `path` attribute or else the
  /// `<path>` or basic shape its `href` references.
  /// @note FIXME: `method="stretch"` and `spacing="auto"` aren't supported, and the `path` attribute isn't
  /// animatable. The render tree ignores `side`.
  /// @see https://svgwg.org/svg2-draft/text.html#InterfaceSVGTextPathElement
  class SVGTextPathElement final : public SVGTextContentElement, public SVGURIReference
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGTextPathElement);

  private:
    Ref<SVGAnimatedLength> _startOffset;
    Ref<SVGAnimatedEnumeration> _method;
    Ref<SVGAnimatedEnumeration> _spacing;
    Ref<SVGAnimatedEnumeration> _side;
    Maybe<svg::PathData> _path;

  public:
    enum : uint16
    {
      TEXTPATH_METHODTYPE_UNKNOWN = ToUnderlying(svg::TextPathMethod::Unknown),
      TEXTPATH_METHODTYPE_ALIGN = ToUnderlying(svg::TextPathMethod::Align),
      TEXTPATH_METHODTYPE_STRETCH = ToUnderlying(svg::TextPathMethod::Stretch),
      TEXTPATH_SPACINGTYPE_UNKNOWN = ToUnderlying(svg::TextPathSpacing::Unknown),
      TEXTPATH_SPACINGTYPE_AUTO = ToUnderlying(svg::TextPathSpacing::Auto),
      TEXTPATH_SPACINGTYPE_EXACT = ToUnderlying(svg::TextPathSpacing::Exact),
    };

    explicit SVGTextPathElement(Document &document) noexcept;

    ~SVGTextPathElement() noexcept override;

#pragma region SVGTextPathElement

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextPathElement__startOffset
    KRYS_NODISCARD SVGAnimatedLength &StartOffsetAnimated() noexcept
    {
      return *_startOffset;
    }

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextPathElement__method
    KRYS_NODISCARD SVGAnimatedEnumeration &MethodAnimated() noexcept
    {
      return *_method;
    }

    /// @see https://svgwg.org/svg2-draft/text.html#__svg__SVGTextPathElement__spacing
    KRYS_NODISCARD SVGAnimatedEnumeration &SpacingAnimated() noexcept
    {
      return *_spacing;
    }

#pragma endregion

    KRYS_NODISCARD const svg::Length &StartOffset() const noexcept
    {
      return _startOffset->CurrentValue();
    }

    KRYS_NODISCARD svg::TextPathMethod Method() const noexcept
    {
      return _method->CurrentValue<svg::TextPathMethod>();
    }

    KRYS_NODISCARD svg::TextPathSpacing Spacing() const noexcept
    {
      return _spacing->CurrentValue<svg::TextPathSpacing>();
    }

    KRYS_NODISCARD svg::TextPathSide Side() const noexcept
    {
      return _side->CurrentValue<svg::TextPathSide>();
    }

    /// @brief The `path` attribute's path data, if it's present and has no error: it's used rather than
    /// `href`'s, and when empty, the text isn't rendered.
    /// @see https://svgwg.org/svg2-draft/text.html#TextPathElementPathAttribute
    KRYS_NODISCARD const svg::PathData *PathAttribute() const noexcept
    {
      return _path ? &*_path : nullptr;
    }

    using PropertyRegistry =
      svg::PropertyOwnerRegistry<SVGTextPathElement, SVGTextContentElement, SVGURIReference>;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept final;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept final;

    void OnPostConnection() noexcept final;

    void OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept final;

    void BuildPendingResource() noexcept final;

    KRYS_NODISCARD bool RendererIsNeeded(const css::ComputedStyle &style) noexcept final;

    KRYS_NODISCARD RenderPtr<RenderElement> CreateElementRenderer(css::ComputedStyle &&style) noexcept final;

    KRYS_NODISCARD bool ChildShouldCreateRenderer(const Node &child) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGTextPathElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &target) noexcept
  {
    return target.IsSVGTextPathElement();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
