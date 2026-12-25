#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"

namespace krys::web
{
  class Element;
  class Path;
  class SVGElement;
}

namespace krys::web::layout
{
  struct SVGTextCharacter;
  struct SVGTextRun;
}

namespace krys::web::painting
{
  class FragmentPlacement;

  /// @brief What @p element, an SVG element, is laid out into: for an outermost `<svg>` its content, or null
  /// if it isn't rendered.
  KRYS_NODISCARD const layout::SVGFragment *SVGFragmentOf(const FragmentPlacement &placement,
                                                          const Element &element) noexcept;

  /// @brief The transform that @p fragment's transform properties and attribute give it.
  KRYS_NODISCARD AffineTransform SVGLocalTransformOf(const layout::SVGFragment &fragment) noexcept;

  /// @brief The path of @p element, a shape laid out into @p fragment, in its user space.
  KRYS_NODISCARD Path SVGShapePathOf(const layout::SVGFragment &fragment, const SVGElement &element) noexcept;

  /// @brief Whether @p point, in the user space of @p element, a shape laid out into @p fragment, is in its
  /// fill, whether or not that's painted.
  /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGeometryElement__isPointInFill
  KRYS_NODISCARD bool IsPointInSVGFill(const layout::SVGFragment &fragment, const SVGElement &element,
                                       PointF point) noexcept;

  /// @brief The same for its stroke, if it has one, or if not @p requiresPaint, as if it had.
  /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGGeometryElement__isPointInStroke
  KRYS_NODISCARD bool IsPointInSVGStroke(const layout::SVGFragment &fragment, const SVGElement &element,
                                         PointF point, bool requiresPaint = true) noexcept;

  /// @brief The addressable characters of a `<text>`, or an element in one, by their indices in it.
  /// @see https://svgwg.org/svg2-draft/text.html#InterfaceSVGTextContentElement
  class SVGTextCharacters
  {
  private:
    /// @brief A typographic character, and the index of the first of the characters it shows.
    struct Placed
    {
      const layout::SVGTextRun *Run;
      const layout::SVGTextCharacter *Character;
      uint32 Index;
    };

    const layout::SVGText *_text {nullptr};
    List<Placed> _characters;
    uint32 _count {0};

  public:
    /// @brief Those of what's laid out into @p fragment; none if that's null.
    explicit SVGTextCharacters(const layout::SVGFragment *fragment) noexcept;

    KRYS_NODISCARD uint32 Count() const noexcept
    {
      return _count;
    }

    /// @brief The advances of @p count characters from @p start, without what `textLength` stretches them by.
    KRYS_NODISCARD float LengthOf(uint32 start, uint32 count) const noexcept;

    KRYS_NODISCARD PointF StartOf(uint32 index) const noexcept;

    KRYS_NODISCARD PointF EndOf(uint32 index) const noexcept;

    KRYS_NODISCARD float RotationOf(uint32 index) const noexcept;

    KRYS_NODISCARD RectF ExtentOf(uint32 index) const noexcept;

    /// @brief The index of the first character shown by the last one drawn whose cell has @p point in it, or
    /// null if none has.
    KRYS_NODISCARD Maybe<uint32> At(PointF point) const noexcept;

  private:
    KRYS_NODISCARD const Placed &CharacterAt(uint32 index) const noexcept;
  };
}
