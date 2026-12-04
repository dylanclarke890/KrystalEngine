#include "Krystal.Booey/Compositing/LayerAnimation.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerKeyframeValueList.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"
#include <chrono>

namespace krys::boo::tests
{
  namespace
  {
    using namespace std::chrono_literals;

    constexpr MonotonicTime::duration Start = std::chrono::duration_cast<MonotonicTime::duration>(10s);

    /// @brief A linear one second animation, @p iterations times in @p direction.
    KRYS_NODISCARD web::GraphicsLayerAnimation
      LinearAnimation(double iterations = 1,
                      web::PlaybackDirection direction = web::PlaybackDirection::Normal) noexcept
    {
      return {.IterationDuration = 1, .Iterations = iterations, .Direction = direction};
    }

    /// @brief Opacity from 0 to 1.
    KRYS_NODISCARD web::GraphicsLayerKeyframeValueList Fade() noexcept
    {
      web::GraphicsLayerKeyframeValueList keyframes(web::AnimatedProperty::Opacity);
      keyframes.Insert({0, 0.f});
      keyframes.Insert({1, 1.f});
      return keyframes;
    }

    KRYS_NODISCARD double OpacityAt(LayerAnimations &animations, MonotonicTime::duration time) noexcept
    {
      AnimatedValues result;
      animations.Sample(result, time);
      REQUIRE(result.Opacity);
      return *result.Opacity;
    }
  }

  TEST_CASE("LayerAnimation: samples its keyframes at the layer's times", "[UI][Compositing]")
  {
    LayerAnimations animations;
    animations.Add(LayerAnimation(u8"fade", Fade(), LinearAnimation(), Start, {}));
    CHECK(OpacityAt(animations, Start) == 0);
    CHECK(OpacityAt(animations, Start + 250ms) == Catch::Approx(0.25));
    CHECK(OpacityAt(animations, Start + 500ms) == Catch::Approx(0.5));
    CHECK(animations.IsPlaying());

    SECTION("it ends on its last keyframe")
    {
      CHECK(OpacityAt(animations, Start + 2s) == 1);
      CHECK_FALSE(animations.IsPlaying());
    }

    SECTION("pausing holds it at an offset")
    {
      animations.Pause(u8"fade", web::Seconds {0.3});
      CHECK(OpacityAt(animations, Start + 900ms) == Catch::Approx(0.3));
      CHECK_FALSE(animations.IsPlaying());
    }

    SECTION("a suspension holds it where it was, and it plays on from there")
    {
      (void)OpacityAt(animations, Start + 200ms);
      animations.Suspend(Start + 300ms);
      CHECK(OpacityAt(animations, Start + 800ms) == Catch::Approx(0.3));
      CHECK_FALSE(animations.IsPlaying());

      // Resumed 500ms later, it's 100ms further on 100ms after that.
      animations.Resume(Start + 800ms);
      CHECK(OpacityAt(animations, Start + 900ms) == Catch::Approx(0.4));
      CHECK(animations.IsPlaying());
    }

    SECTION("a paused animation stays paused through a suspension")
    {
      animations.Pause(u8"fade", web::Seconds {0.3});
      animations.Suspend(Start + 500ms);
      animations.Resume(Start + 600ms);
      CHECK(OpacityAt(animations, Start + 900ms) == Catch::Approx(0.3));
      CHECK_FALSE(animations.IsPlaying());
    }

    SECTION("removing it leaves the layer's own values")
    {
      animations.Remove(u8"fade");
      AnimatedValues result;
      animations.Sample(result, Start + 500ms);
      CHECK_FALSE(result.Opacity);
    }
  }

  TEST_CASE("LayerAnimation: alternate iterations play backwards", "[UI][Compositing]")
  {
    LayerAnimations animations;
    animations.Add(
      LayerAnimation(u8"fade", Fade(), LinearAnimation(2, web::PlaybackDirection::Alternate), Start, {}));
    CHECK(OpacityAt(animations, Start + 250ms) == Catch::Approx(0.25));
    CHECK(OpacityAt(animations, Start + 1'250ms) == Catch::Approx(0.75));
  }

  TEST_CASE("LayerAnimation: its time passes at the playback rate", "[UI][Compositing]")
  {
    LayerAnimations animations;
    auto fast = LinearAnimation();
    fast.PlaybackRate = 2;
    animations.Add(LayerAnimation(u8"fast", Fade(), fast, Start, web::Seconds {0.2}));
    CHECK(OpacityAt(animations, Start + 100ms) == Catch::Approx(0.4));

    // Backwards, it holds its start once it gets there (until the main thread stops it).
    LayerAnimations backwards;
    auto reverse = LinearAnimation();
    reverse.PlaybackRate = -1;
    backwards.Add(LayerAnimation(u8"back", Fade(), reverse, Start, web::Seconds {0.8}));
    CHECK(OpacityAt(backwards, Start + 300ms) == Catch::Approx(0.5));
    CHECK(OpacityAt(backwards, Start + 1s) == 0);
  }

  TEST_CASE("LayerAnimation: a fractional iteration count ends partway through an iteration",
            "[UI][Compositing]")
  {
    LayerAnimations animations;
    animations.Add(LayerAnimation(u8"fade", Fade(), LinearAnimation(1.5), Start, {}));
    CHECK(OpacityAt(animations, Start + 2s) == Catch::Approx(0.5));

    LayerAnimations alternate;
    alternate.Add(
      LayerAnimation(u8"fade", Fade(), LinearAnimation(1.25, web::PlaybackDirection::Alternate), Start, {}));
    CHECK(OpacityAt(alternate, Start + 2s) == Catch::Approx(0.75));
  }

  TEST_CASE("LayerAnimation: the effect's easing applies across the keyframes", "[UI][Compositing]")
  {
    // Opacity 0, 1 halfway, then 0. With ease-in on the effect, 300ms in is ease-in(0.3) through the
    // keyframes, in the first interval; easing each interval instead would give ease-in(0.6) of it.
    web::GraphicsLayerKeyframeValueList keyframes(web::AnimatedProperty::Opacity);
    keyframes.Insert({0, 0.f});
    keyframes.Insert({0.5, 1.f});
    keyframes.Insert({1, 0.f});
    auto animation = LinearAnimation();
    animation.Easing = CubicBezierTimingFunction::EaseIn();
    const double eased = animation.Easing.TransformProgress(0.3, 1);

    LayerAnimations animations;
    animations.Add(LayerAnimation(u8"pulse", keyframes, animation, Start, {}));
    CHECK(OpacityAt(animations, Start + 300ms) == Catch::Approx(eased * 2));

    SECTION("an overshooting easing extrapolates the first interval")
    {
      animation.Easing = CubicBezierTimingFunction {0.5, -1, 0.5, 1};
      const double overshoot = animation.Easing.TransformProgress(0.1, 1);
      REQUIRE(overshoot < 0);
      LayerAnimations overshooting;
      overshooting.Add(LayerAnimation(u8"pulse", keyframes, animation, Start, {}));
      CHECK(OpacityAt(overshooting, Start + 100ms) == Catch::Approx(overshoot * 2));
    }

    SECTION("keyframes without their own easing take a CSS animation's keyframe easing")
    {
      animation.Easing = {};
      animation.KeyframeEasing = CubicBezierTimingFunction::EaseIn();
      LayerAnimations css;
      css.Add(LayerAnimation(u8"pulse", keyframes, animation, Start, {}));
      CHECK(OpacityAt(css, Start + 150ms)
            == Catch::Approx(animation.KeyframeEasing->TransformProgress(0.3, 1)));
    }
  }

  TEST_CASE("LayerAnimation: transform animations combine into the layer's transform", "[UI][Compositing]")
  {
    web::GraphicsLayerKeyframeValueList keyframes(web::AnimatedProperty::Transform);
    keyframes.Insert({0, web::TransformOperations(web::TransformOperation(
                           {web::ScaleOperation {1, 1}, web::TransformOperationType::Scale}))});
    keyframes.Insert({1, web::TransformOperations(web::TransformOperation(
                           {web::ScaleOperation {3, 3}, web::TransformOperationType::Scale}))});

    LayerAnimations animations;
    animations.Add(LayerAnimation(u8"grow", keyframes, LinearAnimation(), Start, {}));
    AnimatedValues result;
    animations.Sample(result, Start + 500ms);
    REQUIRE(result.Transform);
    CHECK(result.Transform->A() == Catch::Approx(2));
    CHECK(result.Transform->D() == Catch::Approx(2));
  }
}
