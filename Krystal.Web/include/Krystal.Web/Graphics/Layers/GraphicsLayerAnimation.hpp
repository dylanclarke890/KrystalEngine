#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/TimingFunction.hpp"
#include "Krystal.Web/Animation/Timing/FillMode.hpp"
#include "Krystal.Web/Animation/Timing/PlaybackDirection.hpp"

namespace krys::web
{
  /// @brief The timing of an animation the host runs on a graphics layer: its effect's timing, resolved.
  /// @see https://drafts.csswg.org/web-animations-1/#timing-model
  struct GraphicsLayerAnimation
  {
    /// @brief Seconds from the start of the animation to its first iteration.
    double Delay {0};
    /// @brief Seconds each iteration takes.
    double IterationDuration {0};
    /// @brief How many iterations play, which can be fractional, or infinity.
    double Iterations {1};
    PlaybackDirection Direction {PlaybackDirection::Normal};
    /// @brief How fast its time passes, negative when it plays backwards.
    double PlaybackRate {1};
    /// @brief Whether it applies before and after its iterations (not `Auto`, which is resolved).
    FillMode Fill {FillMode::None};
    /// @brief The timing function for each iteration's progress.
    TimingFunction Easing {};
    /// @brief The timing function between keyframes that don't have their own, if not `Easing` (a CSS
    /// animation's `animation-timing-function`).
    Maybe<TimingFunction> KeyframeEasing {};

    KRYS_NODISCARD bool operator==(const GraphicsLayerAnimation &) const noexcept = default;

    /// @brief Whether it's over as soon as it starts, with no time for a layer to show it.
    KRYS_NODISCARD constexpr bool IsInstant() const noexcept
    {
      return !IterationDuration && Delay <= 0;
    }

    KRYS_NODISCARD constexpr bool FillsForwards() const noexcept
    {
      return Fill == FillMode::Forwards || Fill == FillMode::Both;
    }
  };
}
