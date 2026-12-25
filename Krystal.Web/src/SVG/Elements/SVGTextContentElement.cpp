#include "Krystal.Web/SVG/Elements/SVGTextContentElement.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Editing/Selection/VisiblePosition.hpp"
#include "Krystal.Web/Editing/Selection/VisibleSelection.hpp"
#include "Krystal.Web/Geometry/DOMPoint.hpp"
#include "Krystal.Web/Geometry/DOMRect.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/SVGGeometry.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGText.hpp"
#include "Krystal.Web/Rendering/SVG/SVGTextQuery.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include <algorithm>

namespace krys::web
{
  SVGTextContentElement::SVGTextContentElement(Document &document,
                                               UniquePtr<svg::PropertyRegistry> &&propertyRegistry,
                                               svg::ElementInterface interface,
                                               svg::ElementFlags flags) noexcept
      : SVGGraphicsElement(document, krys::move(propertyRegistry), interface,
                           flags | svg::ElementFlag::IsSvgTextContentElement),
        _textLength(SVGAnimatedLength::Create(this, svg::LengthDirection::Unspecified)),
        _lengthAdjust(SVGAnimatedEnumeration::Create(this, svg::LengthAdjust::Spacing))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGTextContentElement::_textLength>(SVGNames::TextLengthAttr());
      PropertyRegistry::RegisterProperty<svg::LengthAdjust, &SVGTextContentElement::_lengthAdjust>(
        SVGNames::LengthAdjustAttr());
    }
  }

#pragma region SVGTextContentElement

  SVGAnimatedLength &SVGTextContentElement::TextLengthAnimated() noexcept
  {
    // The initial value of the textLength content attribute is the user agent's calculated length for the
    // element: while it's absent, the base value is the computed text length, in user units.
    if (!HasAttribute(SVGNames::TextLengthAttr().LocalName()))
    {
      _textLength->SetBaseValInternal(
        svg::Length {svg::LengthDirection::Unspecified, GetComputedTextLength()});
    }
    return *_textLength;
  }

  namespace
  {
    /// @brief The characters of @p element, which is laid out, or null if its box layout isn't in use.
    KRYS_NODISCARD Maybe<painting::SVGTextCharacters>
      CharactersOf(const SVGTextContentElement &element) noexcept
    {
      const auto *placement = painting::PlacementOf(element);
      return placement ? Maybe<painting::SVGTextCharacters>(painting::SVGFragmentOf(*placement, element))
                       : null;
    }
  }

  void SVGTextContentElement::UpdateLayoutForTextQueries() noexcept
  {
    NodeDocument().UpdateLayoutIgnorePendingStylesheets(
      {layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible,
       layout::LayoutOptions::TreatContentVisibilityAutoAsVisible},
      this);
  }

  int32 SVGTextContentElement::GetNumberOfChars() noexcept
  {
    // The addressable characters of the element's rendered text; none when it isn't rendered.
    UpdateLayoutForTextQueries();
    if (auto characters = CharactersOf(*this))
    {
      return static_cast<int32>(characters->Count());
    }
    return static_cast<int32>(SVGTextQuery(Renderer()).NumberOfCharacters());
  }

  float SVGTextContentElement::GetComputedTextLength() noexcept
  {
    // 1. Let count be the value that would be returned if the getNumberOfChars method were called on this
    //    element.
    // 2. Let length be the value that would be returned if the getSubStringLength method were called on this
    //    element, passing 0 and count as arguments.
    // 3. Return length.
    UpdateLayoutForTextQueries();
    if (auto characters = CharactersOf(*this))
    {
      return characters->LengthOf(0, characters->Count());
    }
    return SVGTextQuery(Renderer()).TextLength();
  }

  ExceptionOr<float> SVGTextContentElement::GetSubStringLength(uint32 charnum, uint32 nchars) noexcept
  {
    // 1. Assign an index to each addressable character in the DOM within this element, where the first
    //    character has index 0.
    auto numberOfChars = static_cast<uint32>(GetNumberOfChars());
    // 2. If charnum is greater than the highest index assigned to a character or if nchars is negative, then
    //    throw an IndexSizeError.
    if (charnum >= numberOfChars)
    {
      return Exception {ExceptionCode::IndexSizeError};
    }
    // 3. Let length be a length in user units, initialized to 0.
    // 4. For each addressable character in the DOM within this element that has an index such that charnum ≤
    //    index < (charnum + nchars): ...
    // 5. Return length.
    if (auto characters = CharactersOf(*this))
    {
      return characters->LengthOf(charnum, std::min(nchars, numberOfChars - charnum));
    }
    return SVGTextQuery(Renderer()).SubStringLength(charnum, std::min(nchars, numberOfChars - charnum));
  }

  ExceptionOr<Ref<DOMPoint>> SVGTextContentElement::GetStartPositionOfChar(uint32 charnum) noexcept
  {
    // 1. Let cluster be the result of finding the typographic character for the character at index charnum
    //    within the current element.
    // 2. If cluster is null, then throw an IndexSizeError.
    if (charnum >= static_cast<uint32>(GetNumberOfChars()))
    {
      return Exception {ExceptionCode::IndexSizeError};
    }
    // 3. Let p be the alignment point of the typographic character that correspond to the character at index
    //    charnum, in the coordinate system of the current element.
    // 4. Return a newly created, detached DOMPoint object representing the point p.
    if (auto characters = CharactersOf(*this))
    {
      auto start = characters->StartOf(charnum);
      return DOMPoint::Create(start.X(), start.Y());
    }
    auto point = SVGTextQuery(Renderer()).StartPositionOfCharacter(charnum);
    return DOMPoint::Create(point.X(), point.Y());
  }

  ExceptionOr<Ref<DOMPoint>> SVGTextContentElement::GetEndPositionOfChar(uint32 charnum) noexcept
  {
    // 1. Let cluster be the result of finding the typographic character for the character at index charnum
    //    within the current element.
    // 2. If cluster is null, then throw an IndexSizeError.
    if (charnum >= static_cast<uint32>(GetNumberOfChars()))
    {
      return Exception {ExceptionCode::IndexSizeError};
    }
    // 3. Let p be the alignment point of cluster that correspond to the character at index charnum, in the
    //    coordinate system of the current element.
    // 4. Let direction be a unit vector in the direction of the cluster's advance. ...
    // 5. Let advance be cluster's advance.
    // 6. Set p to p + advance · direction.
    // 7. Return a newly created, detached DOMPoint object representing the point p.
    if (auto characters = CharactersOf(*this))
    {
      auto end = characters->EndOf(charnum);
      return DOMPoint::Create(end.X(), end.Y());
    }
    auto point = SVGTextQuery(Renderer()).EndPositionOfCharacter(charnum);
    return DOMPoint::Create(point.X(), point.Y());
  }

  ExceptionOr<Ref<DOMRect>> SVGTextContentElement::GetExtentOfChar(uint32 charnum) noexcept
  {
    // 1. Let cluster be the result of finding the typographic character for the character at index charnum
    //    within the current element.
    // 2. If cluster is null, then throw an IndexSizeError.
    if (charnum >= static_cast<uint32>(GetNumberOfChars()))
    {
      return Exception {ExceptionCode::IndexSizeError};
    }
    // 3. Let quad be the potentially rotated rectangle in the current element's coordinate system that is the
    //    glyph cell for cluster.
    // 4. Let rect be the rectangle that forms the tightest bounding box around quad in the current element's
    //    coordinate system.
    // 5. Return a newly created DOMRect object representing the rectangle rect.
    if (auto characters = CharactersOf(*this))
    {
      return DOMRect::Create(characters->ExtentOf(charnum));
    }
    return DOMRect::Create(SVGTextQuery(Renderer()).ExtentOfCharacter(charnum));
  }

  ExceptionOr<float> SVGTextContentElement::GetRotationOfChar(uint32 charnum) noexcept
  {
    // 1. Let cluster be the result of finding the typographic character for the character at index charnum
    //    within the current element.
    // 2. If cluster is null, then throw an IndexSizeError.
    if (charnum >= static_cast<uint32>(GetNumberOfChars()))
    {
      return Exception {ExceptionCode::IndexSizeError};
    }
    // 3. Let direction be the angle in degrees that represents the direction of the cluster's advance. ...
    // 4. Return direction.
    if (auto characters = CharactersOf(*this))
    {
      return characters->RotationOf(charnum);
    }
    return SVGTextQuery(Renderer()).RotationOfCharacter(charnum);
  }

  int32 SVGTextContentElement::GetCharNumAtPosition(const DOMPointInit &point) noexcept
  {
    // The first character of the typographic character whose glyph cell contains point, in this element's
    // coordinate system, or -1.
    UpdateLayoutForTextQueries();
    if (auto characters = CharactersOf(*this))
    {
      auto index = characters->At(PointF(static_cast<float>(point.X), static_cast<float>(point.Y)));
      return index ? static_cast<int32>(*index) : -1;
    }
    return SVGTextQuery(Renderer())
      .CharacterNumberAtPosition(PointF(static_cast<float>(point.X), static_cast<float>(point.Y)));
  }

  ExceptionOr<void> SVGTextContentElement::SelectSubString(uint32 charnum, uint32 nchars) noexcept
  {
    // As in Chrome, nchars is clamped to the characters after charnum rather than end ≥ count throwing (see
    // DIFFERENCES.md); the selection runs over the characters as editing sees them.
    auto numberOfChars = static_cast<uint32>(GetNumberOfChars());
    if (charnum >= numberOfChars)
    {
      return Exception {ExceptionCode::IndexSizeError};
    }
    nchars = std::min(nchars, numberOfChars - charnum);

    VisiblePosition start(FirstPositionInNode(this));
    for (uint32 i = 0; i < charnum; ++i)
    {
      start = start.Next();
    }
    VisiblePosition end(start);
    for (uint32 i = 0; i < nchars; ++i)
    {
      end = end.Next();
    }
    NodeDocument().Selection().SetSelection(VisibleSelection(start, end));
    return {};
  }

#pragma endregion

  float SVGTextContentElement::DesiredTextLength() const noexcept
  {
    // While the attribute is absent, the base value may hold the computed length TextLengthAnimated()
    // reported.
    if (!_textLength->IsAnimating() && !HasAttribute(SVGNames::TextLengthAttr().LocalName()))
    {
      return 0;
    }
    return _textLength->CurrentValue().Value(svg::LengthContext(this));
  }

  Maybe<float> SVGTextContentElement::TextLength(const svg::LengthContext &lengths) const noexcept
  {
    if (!_hasTextLength && !_textLength->IsAnimating())
    {
      return null;
    }
    auto length = _textLength->CurrentValue().Value(lengths);
    return length >= 0 ? Maybe<float>(length) : null;
  }

  const SVGTextContentElement *
    SVGTextContentElement::ElementFromRenderer(const RenderObject *renderer) noexcept
  {
    if (!renderer || (!renderer->IsRenderSVGText() && !renderer->IsRenderSVGInline()))
    {
      return nullptr;
    }
    return DynamicDowncast<SVGTextContentElement>(Downcast<SVGElement>(renderer->GetNode()));
  }

  void SVGTextContentElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                               Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::LengthAdjustAttr())
    {
      // An absent or invalid value is the initial value, spacing.
      auto lengthAdjust = svg::PropertyTraits<svg::LengthAdjust>::FromString(*this, string);
      _lengthAdjust->SetBaseValInternal(
        lengthAdjust == svg::LengthAdjust::Unknown ? svg::LengthAdjust::Spacing : lengthAdjust);
    }
    else if (name == SVGNames::TextLengthAttr())
    {
      _hasTextLength = value && svg::Length::Parse(svg::LengthDirection::Unspecified, string);
      _textLength->SetBaseValInternal(
        svg::Length::FromAttribute(svg::LengthDirection::Unspecified, string, svg::NegativeLengths::Forbid));
    }
    SVGGraphicsElement::AttributeChanged(name, oldValue, value);
  }

  void SVGTextContentElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGGraphicsElement::SVGAttributeChanged(attributeName);
  }
}
