#include "Krystal.Maths/TimingFunction.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Maths/SpringSolver.hpp"
#include "Krystal.Maths/UnitBezier.hpp"
#include <limits>

namespace krys
{
  double TimingFunction::TransformProgress(double progress, double duration, Before before) const noexcept
  {
    return SwitchOn(
      _function,
      [&](const LinearTimingFunction &function) { return LinearEasing(function.Points, progress); },
      [&](const CubicBezierTimingFunction &function)
      {
        if (function.IsLinear() || duration >= std::numeric_limits<double>::max())
        {
          return progress;
        }
        // Solved to a thousandth of a millisecond of the animation: a longer one needs more precision to move
        // smoothly.
        return UnitBezier(function.X1, function.Y1, function.X2, function.Y2)
          .Solve(progress, 1.0 / (1'000.0 * duration));
      },
      [&](const StepsTimingFunction &function)
      { return StepEasing(progress, function.Steps, function.Position, before == Before::Yes); },
      [&](const SpringTimingFunction &function)
      {
        return SpringSolver(function.Mass, function.Stiffness, function.Damping, function.InitialVelocity)
          .Solve(progress * duration);
      });
  }
}
