#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include "Krystal.Web/SVG/SVGTests.hpp"
#include "Krystal.Web/SVG/SVGUnitTypes.hpp"
#include "Krystal.Web/SVG/SVGURIReference.hpp"

namespace krys::web::svg::tests
{
  /// @brief The name of a test attribute in the null namespace.
  KRYS_NODISCARD inline QualifiedName TestAttributeName(DOMStringAtom localName) noexcept
  {
    return QualifiedName {null, null, krys::move(localName)};
  }

  /// @brief An SVG element with a property of every kind the registry reaches, standing in for the elements
  /// that aren't ported yet. It reflects some of them from attributes, and records the attributes it's told
  /// about.
  class TestSVGElement final : public SVGElement, public SVGTests, public SVGURIReference
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(TestSVGElement);

  public:
    using PropertyRegistry =
      svg::PropertyOwnerRegistry<TestSVGElement, SVGElement, SVGTests, SVGURIReference>;

    Ref<SVGAnimatedLength> X;
    Ref<SVGAnimatedLength> Dx;
    Ref<SVGAnimatedBoolean> Boolean;
    Ref<SVGAnimatedInteger> Integer;
    Ref<SVGAnimatedInteger> OrderX;
    Ref<SVGAnimatedInteger> OrderY;
    Ref<SVGAnimatedNumber> Number;
    Ref<SVGAnimatedNumber> StdDeviationX;
    Ref<SVGAnimatedNumber> StdDeviationY;
    Ref<SVGAnimatedEnumeration> Units;
    Ref<SVGAnimatedAngle> OrientAngle;
    Ref<svg::AnimatedOrientType> OrientType;
    Ref<SVGAnimatedLengthList> Lengths;
    Ref<SVGAnimatedNumberList> Numbers;
    Ref<SVGAnimatedPointList> Points;
    Ref<SVGAnimatedPreserveAspectRatio> PreserveAspectRatio;
    Ref<SVGAnimatedRect> ViewBox;
    Ref<SVGAnimatedString> String;
    Ref<SVGAnimatedTransformList> Transform;
    Ref<SVGTransformList> ViewTransform;

    List<QualifiedName> ChangedAttributes;
    bool SelfRelative {false};
    uint32 ClearedTargets {0};

    explicit TestSVGElement(Document &document, bool selfRelative = false) noexcept
        : SVGElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::None),
          SVGTests(this), SVGURIReference(this),
          X(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
          Dx(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
          Boolean(SVGAnimatedBoolean::Create(this)), Integer(SVGAnimatedInteger::Create(this, 7)),
          OrderX(SVGAnimatedInteger::Create(this, 1)), OrderY(SVGAnimatedInteger::Create(this, 1)),
          Number(SVGAnimatedNumber::Create(this, 1.5f)), StdDeviationX(SVGAnimatedNumber::Create(this)),
          StdDeviationY(SVGAnimatedNumber::Create(this)),
          Units(SVGAnimatedEnumeration::Create(this, SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE)),
          OrientAngle(SVGAnimatedAngle::Create(this)),
          OrientType(svg::AnimatedOrientType::Create(this, svg::MarkerOrient::Angle)),
          Lengths(SVGAnimatedLengthList::Create(this, svg::LengthDirection::Vertical)),
          Numbers(SVGAnimatedNumberList::Create(this)), Points(SVGAnimatedPointList::Create(this)),
          PreserveAspectRatio(SVGAnimatedPreserveAspectRatio::Create(this)),
          ViewBox(SVGAnimatedRect::Create(this)), String(SVGAnimatedString::Create(this)),
          Transform(SVGAnimatedTransformList::Create(this)),
          ViewTransform(SVGTransformList::Create(this, svg::PropertyAccess::ReadWrite)),
          SelfRelative(selfRelative)
    {
      static bool didRegistration = false;
      if (!didRegistration)
      {
        didRegistration = true;
        PropertyRegistry::RegisterProperty<&TestSVGElement::X>(SVGNames::XAttr());
        PropertyRegistry::RegisterProperty<&TestSVGElement::Dx>(TestAttributeName(u8"dx"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::Boolean>(TestAttributeName(u8"preserveAlpha"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::Integer>(TestAttributeName(u8"numOctaves"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::OrderX, &TestSVGElement::OrderY>(
          TestAttributeName(u8"order"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::Number>(TestAttributeName(u8"k1"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::StdDeviationX, &TestSVGElement::StdDeviationY>(
          TestAttributeName(u8"stdDeviation"));
        PropertyRegistry::RegisterProperty<SVGUnitTypes::SVGUnitType, &TestSVGElement::Units>(
          TestAttributeName(u8"filterUnits"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::OrientAngle, &TestSVGElement::OrientType>(
          TestAttributeName(u8"orient"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::Lengths>(TestAttributeName(u8"lengths"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::Numbers>(TestAttributeName(u8"values"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::Points>(TestAttributeName(u8"points"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::PreserveAspectRatio>(
          TestAttributeName(u8"preserveAspectRatio"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::ViewBox>(TestAttributeName(u8"viewBox"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::String>(TestAttributeName(u8"result"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::Transform>(TestAttributeName(u8"transform"));
        PropertyRegistry::RegisterProperty<&TestSVGElement::ViewTransform>(
          TestAttributeName(u8"viewTransform"));
      }
    }

    KRYS_NODISCARD bool IsValid() const noexcept override
    {
      return SVGTests::IsValid();
    }

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override
    {
      ChangedAttributes.push_back(attributeName);
      SVGTests::SVGAttributeChanged(attributeName);
      SVGElement::SVGAttributeChanged(attributeName);
    }

    using SVGElement::DetachAllProperties;
    using SVGElement::UpdateRelativeLengthsInformation;
    using SVGURIReference::Href;

  private:
    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override
    {
      auto string = value.value_or(DOMStringView {});
      if (name == SVGNames::XAttr())
      {
        X->SetBaseValInternal(svg::Length(svg::LengthDirection::Horizontal, string));
      }
      else if (name == TestAttributeName(u8"dx"))
      {
        Dx->SetBaseValInternal(svg::Length(svg::LengthDirection::Horizontal, string));
      }
      else if (name == TestAttributeName(u8"result"))
      {
        String->SetBaseValInternal(DOMString {string});
      }
      else if (name == TestAttributeName(u8"transform"))
      {
        Transform->BaseVal()->Parse(string);
      }

      SVGTests::ParseAttribute(name, value);
      SVGURIReference::ParseAttribute(name, value);
      SVGElement::AttributeChanged(name, oldValue, value);
    }

    KRYS_NODISCARD bool SelfHasRelativeLengths() const noexcept override
    {
      return SelfRelative;
    }

    void ClearTarget() noexcept override
    {
      ++ClearedTargets;
    }
  };

  /// @brief A test element, created in @p document.
  KRYS_NODISCARD inline Ref<TestSVGElement> CreateTestSVGElement(Document &document,
                                                                 bool selfRelative = false) noexcept
  {
    return AdoptRef(*new TestSVGElement(document, selfRelative));
  }
}
