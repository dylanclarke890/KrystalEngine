#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEBlendElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEColorMatrixElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFECompositeElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEConvolveMatrixElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEDisplacementMapElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEDropShadowElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEGaussianBlurElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEImageElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFEMorphologyElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFESpecularLightingElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFESpotLightElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGFETurbulenceElement.hpp"

namespace krys::web::tests
{
  using css::tests::ResolverFixture;

  namespace
  {
    /// @brief A document with an SVG holding a filter of @p primitives, laid out.
    struct PrimitiveFixture : ResolverFixture
    {
      explicit PrimitiveFixture(utf8_stringview primitives) noexcept
          : ResolverFixture(u8"<!DOCTYPE html><svg width=200 height=100><filter id=f>"
                            + utf8_string(primitives)
                            + u8"</filter><rect width=10 height=10 filter=url(#f) /></svg>")
      {
        (void)Document->UpdateLayout();
      }

      template <typename T = SVGFilterPrimitiveStandardAttributes>
      KRYS_NODISCARD T &Primitive(DOMStringView id) noexcept
      {
        return Downcast<T>(Downcast<SVGElement>(ById(id)));
      }

      /// @brief What the primitive `#id` does, which has to be a @p T.
      template <typename T>
      KRYS_NODISCARD T EffectAs(DOMStringView id) noexcept
      {
        auto effect = Primitive(id).CreateFilterPrimitive();
        REQUIRE(std::holds_alternative<T>(effect));
        return std::get<T>(effect);
      }

      /// @brief Whether the primitive `#id` passes its input through as it is.
      KRYS_NODISCARD bool PassesThrough(DOMStringView id) noexcept
      {
        return EffectAs<FilterPrimitive::Offset>(id).Delta.IsZero();
      }

      void Set(DOMStringView id, DOMStringView name, DOMStringView value) noexcept
      {
        (void)ById(id).SetAttribute(DOMStringAtom(name), DOMString(value));
        (void)Document->UpdateLayout();
      }
    };

    KRYS_NODISCARD List<utf8_string> Names(const List<DOMStringAtom> &atoms) noexcept
    {
      List<utf8_string> names;
      for (const auto &atom : atoms)
      {
        names.emplace_back(atom.View());
      }
      return names;
    }
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: the subregion and the result",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(u8"<feOffset id=a x=5 width=50% result=moved /><feOffset id=b />");

    auto &a = fixture.Primitive(u8"a");
    CHECK(a.X().ToString() == u8"5");
    CHECK(a.Width().ToString() == u8"50%");
    CHECK(a.Result() == u8"moved");
    CHECK(a.EffectGeometryFlags()
          == EnumSet<FilterEffectGeometry::Flags> {FilterEffectGeometry::Flags::HasX,
                                                   FilterEffectGeometry::Flags::HasWidth});

    // Without the attributes, the subregion is the filter region ("0%" and "100%"), and none are given.
    auto &b = fixture.Primitive(u8"b");
    CHECK(b.Y().ToString() == u8"0%");
    CHECK(b.Height().ToString() == u8"100%");
    CHECK(b.EffectGeometryFlags().empty());
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: inputs are named by in and in2",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(
      u8"<feBlend id=blend in=SourceAlpha in2=other />"
      u8"<feMerge id=merge><feMergeNode in=a /><feMergeNode /><feMergeNode in=b /></feMerge>"
      u8"<feTurbulence id=turbulence />");

    CHECK(Names(fixture.Primitive(u8"blend").FilterEffectInputsNames())
          == List<utf8_string> {u8"SourceAlpha", u8"other"});
    CHECK(Names(fixture.Primitive(u8"merge").FilterEffectInputsNames())
          == List<utf8_string> {u8"a", u8"", u8"b"});
    CHECK(fixture.Primitive(u8"turbulence").FilterEffectInputsNames().empty());
    (void)fixture.EffectAs<FilterPrimitive::Merge>(u8"merge");
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: feBlend and feComposite",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(u8"<feBlend id=multiply mode=multiply /><feBlend id=bad mode=plus-lighter-ish />"
                             u8"<feComposite id=arithmetic operator=arithmetic k1=1 k2=.5 k3=-2 k4=x />"
                             u8"<feComposite id=default operator=nope />");

    CHECK(fixture.EffectAs<FilterPrimitive::Blend>(u8"multiply").Mode == BlendMode::Multiply);
    CHECK(fixture.EffectAs<FilterPrimitive::Blend>(u8"bad").Mode == BlendMode::Normal);

    auto arithmetic = fixture.EffectAs<FilterPrimitive::Composite>(u8"arithmetic");
    CHECK(arithmetic.Operator == CompositeOperationType::FECOMPOSITE_OPERATOR_ARITHMETIC);
    CHECK(arithmetic.K1 == 1.f);
    CHECK(arithmetic.K2 == .5f);
    CHECK(arithmetic.K3 == -2.f);
    CHECK(arithmetic.K4 == 0.f);
    CHECK(fixture.EffectAs<FilterPrimitive::Composite>(u8"default").Operator
          == CompositeOperationType::FECOMPOSITE_OPERATOR_OVER);
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: feGaussianBlur",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(u8"<feGaussianBlur id=pair stdDeviation='2 3' edgeMode=wrap />"
                             u8"<feGaussianBlur id=one stdDeviation=4 edgeMode=sideways />"
                             u8"<feGaussianBlur id=zero /><feGaussianBlur id=negative stdDeviation='-2 3' />"
                             u8"<feDropShadow id=shadow stdDeviation='2 -3' />");

    auto &pair = fixture.Primitive<SVGFEGaussianBlurElement>(u8"pair");
    CHECK(pair.StdDeviationX() == 2.f);
    CHECK(pair.StdDeviationY() == 3.f);
    CHECK(pair.EdgeMode() == EdgeModeType::Wrap);

    auto &one = fixture.Primitive<SVGFEGaussianBlurElement>(u8"one");
    CHECK(one.StdDeviationX() == 4.f);
    CHECK(one.StdDeviationY() == 4.f);
    CHECK(one.EdgeMode() == EdgeModeType::None);

    CHECK(fixture.Primitive(u8"zero").IsIdentity());
    CHECK_FALSE(fixture.Primitive(u8"one").IsIdentity());

    // A negative deviation doesn't blur.
    CHECK(fixture.EffectAs<FilterPrimitive::GaussianBlur>(u8"negative").StandardDeviation == SizeF(0, 3));
    CHECK(fixture.EffectAs<FilterPrimitive::DropShadow>(u8"shadow").StandardDeviation == SizeF(2, 0));
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: feColorMatrix",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(u8"<feColorMatrix id=identity /><feColorMatrix id=saturate type=saturate />"
                             u8"<feColorMatrix id=rotate type=hueRotate values=90 />"
                             u8"<feColorMatrix id=short values='1 2 3' />");

    // Without values, a matrix is the identity, and a saturation leaves the colours as they are.
    auto identity = fixture.EffectAs<FilterPrimitive::ColourMatrix>(u8"identity");
    CHECK(identity.Type == ColorMatrixType::FECOLORMATRIX_TYPE_MATRIX);
    REQUIRE(identity.Values.size() == 20);
    CHECK(identity.Values[0] == 1.f);
    CHECK(identity.Values[1] == 0.f);
    CHECK(identity.Values[6] == 1.f);
    CHECK(identity.Values[18] == 1.f);
    CHECK(fixture.EffectAs<FilterPrimitive::ColourMatrix>(u8"saturate").Values == List<float> {1});

    auto rotate = fixture.EffectAs<FilterPrimitive::ColourMatrix>(u8"rotate");
    CHECK(rotate.Type == ColorMatrixType::FECOLORMATRIX_TYPE_HUEROTATE);
    CHECK(rotate.Values == List<float> {90});

    // A matrix needs 20 values.
    CHECK(fixture.PassesThrough(u8"short"));
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: feConvolveMatrix",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(
      u8"<feConvolveMatrix id=sum kernelMatrix='1 2 1 2 4 2 1 2 1' bias=.5 preserveAlpha=true />"
      u8"<feConvolveMatrix id=sized order='2 1' kernelMatrix='1 -1' divisor=2 targetX=1 edgeMode=none />"
      u8"<feConvolveMatrix id=mismatch kernelMatrix='1 2 3' />"
      u8"<feConvolveMatrix id=empty order=0 kernelMatrix='' />"
      u8"<feConvolveMatrix id=target kernelMatrix='1 2 1 2 4 2 1 2 1' targetX=2 targetY=3 />"
      u8"<feConvolveMatrix id=negative kernelMatrix='1 2 1 2 4 2 1 2 1' targetX=-1 divisor=0 />"
      u8"<feConvolveMatrix id=edge kernelMatrix='-1 -1 -1 -1 8 -1 -1 -1 -1' divisor=0 />");

    // The divisor defaults to the kernel's sum and the target to its centre.
    auto sum = fixture.EffectAs<FilterPrimitive::ConvolveMatrix>(u8"sum");
    CHECK(sum.Order == SizeI {3, 3});
    CHECK(sum.Divisor == 16.f);
    CHECK(sum.Bias == .5f);
    CHECK(sum.Target == PointI {1, 1});
    CHECK(sum.EdgeMode == EdgeModeType::Duplicate);
    CHECK(sum.KernelUnitLength == SizeF {1, 1});
    CHECK(sum.PreserveAlpha);

    auto sized = fixture.EffectAs<FilterPrimitive::ConvolveMatrix>(u8"sized");
    CHECK(sized.Order == SizeI {2, 1});
    CHECK(sized.Divisor == 2.f);
    CHECK(sized.Target == PointI {1, 0});
    CHECK(sized.EdgeMode == EdgeModeType::None);
    CHECK(sized.Kernel == List<float> {1, -1});

    // The kernel must fill the order.
    CHECK(fixture.PassesThrough(u8"mismatch"));
    CHECK(fixture.PassesThrough(u8"empty"));
    // A target outside it is as if it weren't given, as is a divisor of 0; the kernel's sum may be 0 too.
    CHECK(fixture.EffectAs<FilterPrimitive::ConvolveMatrix>(u8"target").Target == PointI(2, 1));
    auto negative = fixture.EffectAs<FilterPrimitive::ConvolveMatrix>(u8"negative");
    CHECK(negative.Target == PointI(1, 1));
    CHECK(negative.Divisor == 16.f);
    CHECK(fixture.EffectAs<FilterPrimitive::ConvolveMatrix>(u8"edge").Divisor == 1.f);
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: feComponentTransfer",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(
      u8"<feComponentTransfer id=transfer><feFuncR type=linear slope=2 intercept=.25 />"
      u8"<feFuncA type=table tableValues='0 .5 1' /><feFuncG type=bogus />"
      u8"<feFuncR type=gamma amplitude=3 exponent=2 offset=.1 /></feComponentTransfer>");

    // The last function for a channel wins; a channel without one, or with an unknown type, is the identity.
    auto transfer = fixture.EffectAs<FilterPrimitive::ComponentTransfer>(u8"transfer");
    const auto &red = transfer.Functions[0];
    CHECK(red.Type == ComponentTransferType::FECOMPONENTTRANSFER_TYPE_GAMMA);
    CHECK(red.Amplitude == 3.f);
    CHECK(red.Exponent == 2.f);
    CHECK(red.Offset == .1f);
    CHECK(transfer.Functions[3].Type == ComponentTransferType::FECOMPONENTTRANSFER_TYPE_TABLE);
    CHECK(transfer.Functions[3].TableValues == List<float> {0, .5f, 1});
    CHECK(transfer.Functions[1].Type == ComponentTransferType::FECOMPONENTTRANSFER_TYPE_IDENTITY);
    CHECK(transfer.Functions[2].Type == ComponentTransferType::FECOMPONENTTRANSFER_TYPE_UNKNOWN);
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: feMorphology, feDisplacementMap and feTurbulence",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(
      u8"<feMorphology id=dilate operator=dilate radius='1 2' /><feMorphology id=none radius=-1 />"
      u8"<feDisplacementMap id=map xChannelSelector=R yChannelSelector=Q scale=10 />"
      u8"<feTurbulence id=noise type=fractalNoise baseFrequency='.1 .2' numOctaves=3 seed=4 "
      u8"stitchTiles=stitch />"
      u8"<feTurbulence id=bad numOctaves=x baseFrequency='-1 1' />"
      u8"<feTurbulence id=negative numOctaves=-2 baseFrequency=1 />");

    auto dilate = fixture.EffectAs<FilterPrimitive::Morphology>(u8"dilate");
    CHECK(dilate.Operator == MorphologyOperatorType::Dilate);
    CHECK(dilate.Radius == SizeF {1, 2});
    CHECK(fixture.Primitive(u8"none").IsIdentity());
    CHECK_FALSE(fixture.Primitive(u8"dilate").IsIdentity());

    auto map = fixture.EffectAs<FilterPrimitive::DisplacementMap>(u8"map");
    CHECK(map.XChannel == ChannelSelectorType::CHANNEL_R);
    CHECK(map.YChannel == ChannelSelectorType::CHANNEL_A);
    CHECK(map.Scale == 10.f);

    auto noise = fixture.EffectAs<FilterPrimitive::Turbulence>(u8"noise");
    CHECK(noise.Type == TurbulenceType::FractalNoise);
    CHECK(noise.BaseFrequency == SizeF {.1f, .2f});
    CHECK(noise.Octaves == 3);
    CHECK(noise.Seed == 4.f);
    CHECK(noise.StitchTiles);

    // Negative base frequencies and octave counts are as if they weren't given, as are ones that aren't
    // numbers.
    auto bad = fixture.EffectAs<FilterPrimitive::Turbulence>(u8"bad");
    CHECK(bad.Octaves == 1);
    CHECK(bad.BaseFrequency == SizeF());
    CHECK(fixture.EffectAs<FilterPrimitive::Turbulence>(u8"negative").Octaves == 1);
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: feFlood and lighting take their colours from style",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(
      u8"<feFlood id=flood flood-color=blue flood-opacity=.5 />"
      u8"<feDiffuseLighting id=lit lighting-color=red diffuseConstant=2 surfaceScale=3>"
      u8"<feSpotLight id=light x=1 y=2 z=3 pointsAtX=4 limitingConeAngle=30 /></feDiffuseLighting>"
      u8"<feDiffuseLighting id=dark />");

    auto flood = fixture.EffectAs<FilterPrimitive::Flood>(u8"flood");
    CHECK(flood.FloodColour == Colour {SRGBA<uint8> {0, 0, 255}});
    CHECK(flood.FloodOpacity == .5f);

    auto lit = fixture.EffectAs<FilterPrimitive::Lighting>(u8"lit");
    CHECK_FALSE(lit.Specular);
    CHECK(lit.LightingColour == Colour {SRGBA<uint8> {255, 0, 0}});
    CHECK(lit.DiffuseConstant == 2.f);
    CHECK(lit.SurfaceScale == 3.f);
    REQUIRE((lit.Light && std::holds_alternative<SpotLight>(*lit.Light)));
    const auto &spot = std::get<SpotLight>(*lit.Light);
    CHECK(spot.Position == Point3F {1, 2, 3});
    CHECK(spot.PointsAt == Point3F {4, 0, 0});
    CHECK(spot.LimitingConeAngle == 30.f);

    CHECK_FALSE(fixture.EffectAs<FilterPrimitive::Lighting>(u8"dark").Light);
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: a changed attribute changes the primitive",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(u8"<feOffset id=offset dx=1 /><feTurbulence id=noise stitchTiles=stitch />"
                             u8"<feDiffuseLighting id=lit><fePointLight id=light x=1 /></feDiffuseLighting>");

    fixture.Set(u8"offset", u8"dx", u8"5");
    CHECK(fixture.EffectAs<FilterPrimitive::Offset>(u8"offset").Delta == SizeF {5, 0});

    // Stitching is turned off by noStitch.
    REQUIRE(fixture.EffectAs<FilterPrimitive::Turbulence>(u8"noise").StitchTiles);
    fixture.Set(u8"noise", u8"stitchTiles", u8"noStitch");
    CHECK_FALSE(fixture.EffectAs<FilterPrimitive::Turbulence>(u8"noise").StitchTiles);

    // A light's attributes are its lighting's light.
    fixture.Set(u8"light", u8"x", u8"7");
    const auto light = fixture.EffectAs<FilterPrimitive::Lighting>(u8"lit").Light;
    REQUIRE((light && std::holds_alternative<PointLight>(*light)));
    CHECK(std::get<PointLight>(*light).Position.X() == 7.f);
  }

  TEST_CASE(
    "SVGFilterPrimitiveStandardAttributes: an absent or invalid number is the attribute's initial value",
    "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(u8"<feDropShadow id=shadow dx=x stdDeviation='1 2 3' />"
                             u8"<feSpecularLighting id=lit surfaceScale=x specularExponent=' 4 "
                             u8"'><feSpotLight id=spot specularExponent=x />"
                             u8"</feSpecularLighting>"
                             u8"<feConvolveMatrix id=convolve order=x divisor=x targetX=' 1 ' />"
                             u8"<feTurbulence id=noise numOctaves=2.5 />");

    auto &shadow = fixture.Primitive<SVGFEDropShadowElement>(u8"shadow");
    CHECK(shadow.Dx() == 2.f);
    CHECK(shadow.Dy() == 2.f);
    CHECK(shadow.StdDeviationX() == 2.f);
    CHECK(shadow.StdDeviationY() == 2.f);

    auto &lit = fixture.Primitive<SVGFESpecularLightingElement>(u8"lit");
    CHECK(lit.SurfaceScale() == 1.f);
    CHECK(lit.SpecularConstant() == 1.f);
    CHECK(lit.SpecularExponent() == 4.f);
    CHECK(fixture.Primitive<SVGFESpotLightElement>(u8"spot").SpecularExponent() == 1.f);

    auto &convolve = fixture.Primitive<SVGFEConvolveMatrixElement>(u8"convolve");
    CHECK(convolve.OrderX() == 3);
    CHECK(convolve.OrderY() == 3);
    CHECK(convolve.Divisor() == 1.f);
    CHECK(convolve.TargetX() == 1);

    CHECK(fixture.Primitive<SVGFETurbulenceElement>(u8"noise").NumOctaves() == 1);

    // A value that becomes invalid goes back to the initial value.
    fixture.Set(u8"shadow", u8"stdDeviation", u8"5");
    REQUIRE(shadow.StdDeviationX() == 5.f);
    fixture.Set(u8"shadow", u8"stdDeviation", u8"-");
    CHECK(shadow.StdDeviationX() == 2.f);
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: an invalid enumeration is the attribute's initial value",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(
      u8"<feBlend id=blend mode=multiply /><feConvolveMatrix id=convolve edgeMode=wrap />"
      u8"<feMorphology id=morphology operator=dilate />");

    fixture.Set(u8"blend", u8"mode", u8"sideways");
    CHECK(fixture.Primitive<SVGFEBlendElement>(u8"blend").Mode() == BlendMode::Normal);
    fixture.Set(u8"convolve", u8"edgeMode", u8"sideways");
    CHECK(fixture.Primitive<SVGFEConvolveMatrixElement>(u8"convolve").EdgeMode() == EdgeModeType::Duplicate);
    fixture.Set(u8"morphology", u8"operator", u8"sideways");
    CHECK(fixture.Primitive<SVGFEMorphologyElement>(u8"morphology").Operator()
          == MorphologyOperatorType::Erode);

    // feBlend's modes are <blend-mode>'s, so not plus-lighter.
    fixture.Set(u8"blend", u8"mode", u8"plus-lighter");
    CHECK(fixture.Primitive<SVGFEBlendElement>(u8"blend").ModeAnimated().BaseVal()
          == SVGFEBlendElement::SVG_FEBLEND_MODE_NORMAL);
    fixture.Set(u8"blend", u8"mode", u8"luminosity");
    CHECK(fixture.Primitive<SVGFEBlendElement>(u8"blend").ModeAnimated().BaseVal()
          == SVGFEBlendElement::SVG_FEBLEND_MODE_LUMINOSITY);
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: preserveAlpha is true only for true",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(u8"<feConvolveMatrix id=convolve preserveAlpha=true />");
    auto &convolve = fixture.Primitive<SVGFEConvolveMatrixElement>(u8"convolve");
    REQUIRE(convolve.PreserveAlpha());

    fixture.Set(u8"convolve", u8"preserveAlpha", u8"yes");
    CHECK_FALSE(convolve.PreserveAlpha());
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: setStdDeviation sets the stdDeviation attribute",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(u8"<feGaussianBlur id=blur /><feDropShadow id=shadow />");

    auto &blur = fixture.Primitive<SVGFEGaussianBlurElement>(u8"blur");
    blur.SetStdDeviation(1.5f, 3);
    CHECK(blur.GetAttribute(u8"stdDeviation") == u8"1.5 3");
    CHECK(blur.StdDeviationY() == 3.f);

    auto &shadow = fixture.Primitive<SVGFEDropShadowElement>(u8"shadow");
    shadow.SetStdDeviation(4, 4);
    CHECK(shadow.GetAttribute(u8"stdDeviation") == u8"4 4");
  }

  TEST_CASE("SVGFilterPrimitiveStandardAttributes: feImage's crossOrigin reflects crossorigin",
            "[SVG][Filters][SVGFilterPrimitiveStandardAttributes]")
  {
    PrimitiveFixture fixture(u8"<feImage id=none /><feImage id=credentials crossorigin=USE-credentials />"
                             u8"<feImage id=other crossorigin=other />");

    CHECK(fixture.Primitive<SVGFEImageElement>(u8"none").CrossOriginAnimated().BaseVal() == u8"");
    CHECK(fixture.Primitive<SVGFEImageElement>(u8"credentials").CrossOriginAnimated().BaseVal()
          == u8"use-credentials");
    CHECK(fixture.Primitive<SVGFEImageElement>(u8"other").CrossOriginAnimated().BaseVal() == u8"anonymous");
  }
}
