#include "Krystal.Web/Graphics/Layers/GraphicsLayer.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Web/Graphics/Context/NullGraphicsContext.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerAnimation.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerFactory.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerKeyframeValueList.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerTransform.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"

namespace krys::web::tests
{
  namespace
  {
    /// @brief A layer that only counts what it's asked to display.
    class TestGraphicsLayer final : public GraphicsLayer
    {
    public:
      uint32 NeedsDisplayCount {0};
      List<RectF> NeedsDisplayRects;

      TestGraphicsLayer(Type type, GraphicsLayerClient &client) noexcept : GraphicsLayer(type, client)
      {
      }

      ~TestGraphicsLayer() noexcept final
      {
        WillBeDestroyed();
      }

      void SetNeedsDisplay() noexcept final
      {
        ++NeedsDisplayCount;
      }

      void SetNeedsDisplayInRect(const RectF &rect, ShouldClipToLayer) noexcept final
      {
        NeedsDisplayRects.push_back(rect);
      }

      using GraphicsLayer::ValidateFilterKeyframes;
    };

    class TestFactory final : public GraphicsLayerFactory
    {
    public:
      KRYS_NODISCARD Ref<GraphicsLayer> CreateGraphicsLayer(GraphicsLayerType type,
                                                            GraphicsLayerClient &client) noexcept final
      {
        return CreateTestLayer(type, client);
      }

      KRYS_NODISCARD static Ref<TestGraphicsLayer> CreateTestLayer(GraphicsLayerType type,
                                                                   GraphicsLayerClient &client) noexcept
      {
        return AdoptRef(*new TestGraphicsLayer(type, client));
      }
    };

    class TestClient final : public GraphicsLayerClient
    {
    public:
      RectF PaintedClip;

      void PaintContents(const GraphicsLayer &, GraphicsContext &, const RectF &clip,
                         EnumSet<GraphicsLayerPaintBehavior>) noexcept final
      {
        PaintedClip = clip;
      }
    };

    KRYS_NODISCARD Ref<TestGraphicsLayer>
      CreateLayer(GraphicsLayerClient &client, utf8_stringview name = u8"",
                  GraphicsLayerType type = GraphicsLayerType::Normal) noexcept
    {
      // GraphicsLayer::Create only asks the factory; asking it directly keeps the concrete type.
      static TestFactory factory;
      Ref<TestGraphicsLayer> layer = factory.CreateTestLayer(type, client);
      layer->SetName(utf8_string(name));
      return layer;
    }

    KRYS_NODISCARD utf8_string Names(const GraphicsLayer &layer) noexcept
    {
      utf8_string names;
      for (const auto &child : layer.Children())
      {
        names += child->Name();
      }
      return names;
    }
  }
}

KRYS_SPECIALIZE_TYPE_TRAITS_GRAPHICSLAYER(krys::web::tests::TestGraphicsLayer, IsMaskLayer() || true)

namespace krys::web::tests
{
  TEST_CASE("GraphicsLayer: children, masks and replicas", "[Graphics][GraphicsLayer]")
  {
    TestClient client;
    auto root = CreateLayer(client, u8"r");
    auto a = CreateLayer(client, u8"a");
    auto b = CreateLayer(client, u8"b");
    auto c = CreateLayer(client, u8"c");
    auto d = CreateLayer(client, u8"d");

    root->AddChild(a);
    root->AddChild(c);
    root->AddChildAbove(b, a.get());
    CHECK(Names(*root) == u8"abc");
    root->AddChildBelow(d, a.get());
    CHECK(Names(*root) == u8"dabc");
    CHECK(d->Parent() == root.get());
    CHECK(d->HasAncestor(root.get()));
    CHECK_FALSE(root->HasAncestor(d.get()));

    // Adding a child that has a parent moves it.
    a->AddChild(d);
    CHECK(Names(*root) == u8"abc");
    CHECK(Names(*a) == u8"d");

    auto e = CreateLayer(client, u8"e");
    CHECK(root->ReplaceChild(b.get(), e));
    CHECK(Names(*root) == u8"aec");
    CHECK_FALSE(b->Parent());

    root->AddChildAtIndex(b, 0);
    CHECK(Names(*root) == u8"baec");

    c->RemoveFromParent();
    CHECK(Names(*root) == u8"bae");
    CHECK_FALSE(root->SetChildren({Ref<GraphicsLayer> {b}, Ref<GraphicsLayer> {a}, Ref<GraphicsLayer> {e}}));
    CHECK(root->SetChildren({Ref<GraphicsLayer> {e}}));
    CHECK(Names(*root) == u8"e");
    CHECK_FALSE(a->Parent());

    auto mask = CreateLayer(client, u8"m");
    root->SetMaskLayer(mask);
    CHECK(mask->IsMaskLayer());
    CHECK(mask->Parent() == root.get());
    root->SetMaskLayer(nullptr);
    CHECK_FALSE(mask->IsMaskLayer());
    CHECK_FALSE(mask->Parent());

    auto replica = CreateLayer(client, u8"p");
    root->SetReplicatedByLayer(replica);
    CHECK(root->IsReplicated());
    CHECK(root->ReplicaLayer() == replica.get());

    root->SetMaskLayer(mask);
    utf8_string order;
    GraphicsLayer::Traverse(*root, [&](GraphicsLayer &layer) { order += layer.Name(); });
    // Children, then the replica, then the mask.
    CHECK(order == u8"repm");

    RefPtr<GraphicsLayer> cleared = e;
    GraphicsLayer::UnparentAndClear(cleared);
    CHECK_FALSE(cleared);
    CHECK(root->Children().empty());
  }

  TEST_CASE("GraphicsLayer: changes that need display", "[Graphics][GraphicsLayer]")
  {
    TestClient client;
    auto layer = CreateLayer(client);

    // Layers that don't draw content needn't repaint when they're resized.
    layer->SetSize({10, 10});
    CHECK(layer->NeedsDisplayCount == 0u);
    layer->SetDrawsContent(true);
    layer->SetSize({20, 10});
    CHECK(layer->NeedsDisplayCount == 1u);
    layer->SetSize({20, 10});
    CHECK(layer->NeedsDisplayCount == 1u);

    layer->SetOffsetFromRenderer({5, 5});
    CHECK(layer->NeedsDisplayCount == 2u);
    layer->SetOffsetFromRenderer({6, 6}, GraphicsLayer::ShouldSetNeedsDisplay::DoNotSet);
    CHECK(layer->NeedsDisplayCount == 2u);

    layer->SetPaintingPhase({GraphicsLayerPaintingPhase::Foreground});
    CHECK(layer->NeedsDisplayCount == 3u);

    layer->SetScrollOffset({0, 4});
    CHECK(layer->NeedsDisplayCount == 4u);
  }

  TEST_CASE("GraphicsLayer: contents paint at the renderer's origin", "[Graphics][GraphicsLayer]")
  {
    TestClient client;
    auto layer = CreateLayer(client);
    layer->SetOffsetFromRenderer({10, 20}, GraphicsLayer::ShouldSetNeedsDisplay::DoNotSet);
    layer->SetScrollOffset({0, 5}, GraphicsLayer::ShouldSetNeedsDisplay::DoNotSet);

    NullGraphicsContext context;
    layer->PaintGraphicsLayerContents(context, {0, 0, 50, 40});
    // The clip moves by the offset from the renderer, less the scroll offset.
    CHECK(client.PaintedClip == RectF {10, 15, 50, 40});
  }

  TEST_CASE("GraphicsLayer: layer tree as text", "[Graphics][GraphicsLayer]")
  {
    TestClient client;
    auto root = CreateLayer(client);
    root->SetSize({800, 600});
    root->SetMasksToBounds(true);
    root->SetPaintingPhase({GraphicsLayerPaintingPhase::Background, GraphicsLayerPaintingPhase::Foreground});

    auto child = CreateLayer(client);
    child->SetPosition({8, 16});
    child->SetSize({100, 50});
    child->SetOpacity(0.5f);
    child->SetBlendMode(BlendMode::Multiply);
    child->SetDrawsContent(true);
    child->SetBackgroundColor(Colour {SRGBA<uint8> {255, 0, 0}});
    TransformationMatrix transform;
    transform.Translate(2, 3);
    child->SetTransform(transform);
    root->AddChild(child);

    auto mask = CreateLayer(client);
    mask->SetSize({100, 50});
    child->SetMaskLayer(mask);

    CHECK(root->LayerTreeAsText({LayerTreeAsTextOptions::IncludeClipping}) == u8R"((GraphicsLayer
  (anchor 0.50 0.50)
  (bounds 800.00 600.00)
  (clips 1)
  (children 1
    (GraphicsLayer
      (position 8.00 16.00)
      (anchor 0.50 0.50)
      (bounds 100.00 50.00)
      (opacity 0.50)
      (blendMode multiply)
      (drawsContent 1)
      (backgroundColor #FF0000)
      (transform [1.00 0.00 0.00 0.00] [0.00 1.00 0.00 0.00] [0.00 0.00 1.00 0.00] [2.00 3.00 0.00 1.00])
      (mask layer)
        (GraphicsLayer
          (anchor 0.50 0.50)
          (bounds 100.00 50.00)
        )
    )
  )
)
)");

    CHECK(root->LayerTreeAsText({LayerTreeAsTextOptions::IncludePaintingPhases})
            .contains(u8"(paintingPhases [background, foreground])"));
  }

  TEST_CASE("GraphicsLayer: coverage grows in the direction it moves", "[Graphics][GraphicsLayer]")
  {
    // No previous visible rect: just the current one.
    CHECK(GraphicsLayer::AdjustCoverageRectForMovement({}, {}, {0, 0, 100, 100}) == RectF {0, 0, 100, 100});

    // Moving down by 10 pads the bottom by twice that.
    CHECK(GraphicsLayer::AdjustCoverageRectForMovement({}, {0, 0, 100, 100}, {0, 10, 100, 100})
          == RectF {0, 10, 100, 120});

    // Moving left by 10 pads the left by twice that.
    CHECK(GraphicsLayer::AdjustCoverageRectForMovement({}, {50, 0, 100, 100}, {40, 0, 100, 100})
          == RectF {20, 0, 120, 100});
  }

  TEST_CASE("GraphicsLayer: animations", "[Graphics][GraphicsLayer]")
  {
    SECTION("names")
    {
      CHECK(GraphicsLayer::AnimationNameForTransition(AnimatedProperty::Opacity) == u8"-|transition5-");
      CHECK(AnimatedPropertyIDAsString(AnimatedProperty::Rotate) == u8"transform");
      CHECK(AnimatedPropertyIDAsString(AnimatedProperty::WebkitBackdropFilter) == u8"backdrop-filter");
    }

    SECTION("keyframe value lists are sorted by key time")
    {
      GraphicsLayerKeyframeValueList list(AnimatedProperty::Opacity);
      TimingFunction ease {CubicBezierTimingFunction::Ease()};
      list.Insert({1, 1.f});
      list.Insert({0, 0.f, ease});
      list.Insert({0.5, 0.25f});
      REQUIRE(list.Size() == 3u);
      CHECK(list.At(0).KeyTime == 0);
      CHECK(list.At(1).KeyTime == 0.5);
      CHECK(list.At(2).KeyTime == 1);

      GraphicsLayerKeyframeValueList copy(list);
      REQUIRE(copy.Size() == 3u);
      CHECK(copy.At(1).Get<float>() == 0.25f);
      CHECK(copy.At(0).Easing == ease);
      CHECK_FALSE(copy.At(1).Easing);

      GraphicsLayerKeyframeValueList transforms(AnimatedProperty::Transform);
      transforms.Insert({0, TransformOperations {TransformOperation(
                              {RotateOperation {0, 0, 1, 45}, TransformOperationType::Rotate})}});
      transforms.Insert({1, TransformOperations {}});
      GraphicsLayerKeyframeValueList transformsCopy(AnimatedProperty::Invalid);
      transformsCopy = transforms;
      CHECK(transformsCopy.Property() == AnimatedProperty::Transform);
      CHECK(transformsCopy.At(0).Get<TransformOperations>().size() == 1u);
    }

    SECTION("filter keyframes must match, except where empty")
    {
      GraphicsLayerKeyframeValueList list(AnimatedProperty::Filter);
      list.Insert({0, List<krys::FilterFunction> {}});
      list.Insert({0.5, List {krys::FilterFunction::Blur(2)}});
      list.Insert({1, List {krys::FilterFunction::Blur(4)}});
      CHECK(TestGraphicsLayer::ValidateFilterKeyframes(list) == 1);

      list.Insert({2, List {krys::FilterFunction::ColourFunction(krys::FilterFunction::Kind::Grayscale, 1)}});
      CHECK(TestGraphicsLayer::ValidateFilterKeyframes(list) == -1);
    }

    SECTION("timing")
    {
      GraphicsLayerAnimation animation;
      CHECK(animation.IsInstant());
      animation.Delay = 1;
      CHECK_FALSE(animation.IsInstant());
      animation = {.IterationDuration = 2, .Fill = FillMode::Backwards};
      CHECK_FALSE(animation.IsInstant());
      CHECK_FALSE(animation.FillsForwards());
      animation.Fill = FillMode::Both;
      CHECK(animation.FillsForwards());
    }
  }

  TEST_CASE("GraphicsLayerTransform: combines position, anchor point and transforms",
            "[Graphics][GraphicsLayer]")
  {
    TestClient client;
    auto layer = CreateLayer(client);
    layer->SetPosition({10, 20});
    layer->SetSize({100, 50});
    TransformationMatrix scale;
    scale.Scale(2);
    layer->SetTransform(scale);
    auto transform = GraphicsLayerTransform::For(*layer, {});

    // Scaled about the centre (50, 25), then moved to (10, 20).
    CHECK(transform.Layer.MapPoint(PointF {0, 0}) == PointF {-40, -5});
    CHECK(transform.Layer.MapPoint(PointF {50, 25}) == PointF {60, 45});
    // Children are placed in the layer's coordinates, transformed with it.
    CHECK(transform.Children.MapPoint(PointF {0, 0}) == PointF {-40, -5});

    // The children transform applies about the anchor point too, and the bounds origin scrolls the layer.
    TransformationMatrix half;
    half.Scale(0.5);
    layer->SetChildrenTransform(half);
    layer->SetBoundsOrigin({5, 5});
    transform = GraphicsLayerTransform::For(*layer, {});
    CHECK(transform.Layer.MapPoint(PointF {50, 25}) == PointF {55, 40});
    CHECK(transform.Children.MapPoint(PointF {50, 25}) == PointF {55, 40});
    CHECK(transform.Children.MapPoint(PointF {0, 0}) == PointF {5, 15});

    // A layer that doesn't preserve 3D flattens its children; one that does keeps their depth.
    TransformationMatrix tilt;
    tilt.Rotate3d(0, 1, 0, 45);
    layer->SetTransform(tilt);
    layer->SetChildrenTransform({});
    CHECK(GraphicsLayerTransform::For(*layer, {}).Children.IsAffine());
    layer->SetPreserves3D(true);
    CHECK_FALSE(GraphicsLayerTransform::For(*layer, {}).Children.IsAffine());
  }
}
