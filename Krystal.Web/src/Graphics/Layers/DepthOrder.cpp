#include "Krystal.Web/Graphics/Layers/DepthOrder.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include <algorithm>
#include <cmath>
#include <utility>

namespace krys::web
{
  namespace
  {
    /// @brief How much nearer something has to be to be in front, in pixels.
    constexpr auto DepthSlack = 0.05;

    /// @brief What overlaps by less than this doesn't, in square pixels.
    constexpr auto AreaSlack = 0.05;

    /// @brief As near the viewer as anything's seen.
    constexpr auto NearestSeen = 1e-4;

    /// @brief More cuts than this in one plane are left out: only so many clips can be in effect at once.
    constexpr size_t MaxCuts = 8;

    struct Corner
    {
      double X;
      double Y;
    };

    using ConvexShape = SmallList<Corner, 8>;

    /// @brief `X x + Y y + At`, for a point of the view.
    struct LinearInView
    {
      double X {0};
      double Y {0};
      double At {0};

      KRYS_NODISCARD double Of(const Corner &corner) const noexcept
      {
        return X * corner.X + Y * corner.Y + At;
      }
    };

    /// @brief A part of a plane, and where it's seen.
    struct SeenPart
    {
      PlanePart Part;
      ConvexShape Shape;
      /// @brief How near it is.
      LinearInView Depth;
    };

    KRYS_NODISCARD double AreaOf(const ConvexShape &shape) noexcept
    {
      auto twice = 0.;
      for (size_t index = 0; index < shape.size(); ++index)
      {
        const auto &corner = shape[index];
        const auto &next = shape[(index + 1) % shape.size()];
        twice += corner.X * next.Y - next.X * corner.Y;
      }
      return twice / 2;
    }

    /// @brief What of @p shape is where @p side is above 0, or below it if @p isBelow.
    KRYS_NODISCARD ConvexShape Kept(const ConvexShape &shape, const LinearInView &side, bool isBelow) noexcept
    {
      auto kept = ConvexShape {};
      for (size_t index = 0; index < shape.size(); ++index)
      {
        const auto &corner = shape[index];
        const auto &next = shape[(index + 1) % shape.size()];
        const auto at = isBelow ? -side.Of(corner) : side.Of(corner);
        const auto nextAt = isBelow ? -side.Of(next) : side.Of(next);
        if (at >= 0)
        {
          kept.push_back(corner);
        }
        if ((at > 0 && nextAt < 0) || (at < 0 && nextAt > 0))
        {
          const auto along = at / (at - nextAt);
          kept.push_back({corner.X + (next.X - corner.X) * along, corner.Y + (next.Y - corner.Y) * along});
        }
      }
      return kept;
    }

    KRYS_NODISCARD ConvexShape Overlap(const ConvexShape &shape, const ConvexShape &other) noexcept
    {
      const auto isClockwise = AreaOf(other) > 0;
      auto overlap = shape;
      for (size_t index = 0; index < other.size() && !overlap.empty(); ++index)
      {
        const auto &from = other[index];
        const auto &to = other[(index + 1) % other.size()];
        const auto x = from.Y - to.Y;
        const auto y = to.X - from.X;
        overlap = Kept(overlap, {.X = x, .Y = y, .At = -(x * from.X + y * from.Y)}, !isClockwise);
      }
      return overlap;
    }

    /// @brief Where the plane @p plane is seen, or null if it isn't: it's edge on or behind the viewer.
    KRYS_NODISCARD Maybe<SeenPart> See(const PlaneInSpace &plane, size_t index) noexcept
    {
      const auto &m = plane.ToView;

      struct Point
      {
        double X;
        double Y;
        double W;
      };

      const auto see = [&](double x, double y)
      {
        return Point {.X = m.M11() * x + m.M21() * y + m.M41(),
                      .Y = m.M12() * x + m.M22() * y + m.M42(),
                      .W = m.M14() * x + m.M24() * y + m.M44()};
      };
      const auto &bounds = plane.Bounds;
      const auto corners =
        Array<Point, 4> {see(bounds.X(), bounds.Y()), see(bounds.MaxX(), bounds.Y()),
                         see(bounds.MaxX(), bounds.MaxY()), see(bounds.X(), bounds.MaxY())};
      auto seen = SeenPart {.Part = {.Plane = index}, .Shape = {}, .Depth = {}};
      for (size_t at = 0; at < corners.size(); ++at)
      {
        const auto &corner = corners[at];
        const auto &next = corners[(at + 1) % corners.size()];
        if (corner.W >= NearestSeen)
        {
          seen.Shape.push_back({corner.X / corner.W, corner.Y / corner.W});
        }
        if ((corner.W >= NearestSeen) != (next.W >= NearestSeen))
        {
          const auto along = (NearestSeen - corner.W) / (next.W - corner.W);
          seen.Shape.push_back({(corner.X + (next.X - corner.X) * along) / NearestSeen,
                                (corner.Y + (next.Y - corner.Y) * along) / NearestSeen});
        }
      }
      if (seen.Shape.size() < 3 || std::abs(AreaOf(seen.Shape)) < AreaSlack)
      {
        return null;
      }

      // From the view back to the plane, by which how near it is there is found.
      const auto a = m.M11();
      const auto b = m.M12();
      const auto c = m.M21();
      const auto d = m.M22();
      const auto e = m.M41();
      const auto f = m.M42();
      const auto g = m.M14();
      const auto h = m.M24();
      const auto i = m.M44();
      const auto determinant = a * (d * i - f * h) - c * (b * i - f * g) + e * (b * h - d * g);
      if (determinant == 0)
      {
        return null;
      }
      const auto near = [&](double x, double y, double one)
      {
        return (m.M13() * x + m.M23() * y + m.M43() * one) / determinant;
      };
      seen.Depth = {.X = near(d * i - f * h, f * g - b * i, b * h - d * g),
                    .Y = near(e * h - c * i, a * i - e * g, c * g - a * h),
                    .At = near(c * f - e * d, e * b - a * f, a * d - b * c)};
      return seen;
    }

    /// @brief How two parts are where both are seen.
    enum class Overlapping : uint8
    {
      Apart,
      /// @brief They're as near, so they're in order.
      Alike,
      InFront,
      Behind,
      Crossing,
    };

    KRYS_NODISCARD Overlapping Compare(const SeenPart &part, const SeenPart &other) noexcept
    {
      const auto overlap = Overlap(part.Shape, other.Shape);
      if (overlap.size() < 3 || std::abs(AreaOf(overlap)) < AreaSlack)
      {
        return Overlapping::Apart;
      }
      auto least = 0.;
      auto most = 0.;
      for (const auto &corner : overlap)
      {
        const auto difference = part.Depth.Of(corner) - other.Depth.Of(corner);
        least = std::min(least, difference);
        most = std::max(most, difference);
      }
      if (least < -DepthSlack && most > DepthSlack)
      {
        return Overlapping::Crossing;
      }
      return most > DepthSlack     ? Overlapping::InFront
             : least < -DepthSlack ? Overlapping::Behind
                                   : Overlapping::Alike;
    }

    /// @brief Cuts @p part where it's as near as the plane of @p other, leaving what's behind that; the rest
    /// is given, or null if there's nothing to cut.
    KRYS_NODISCARD Maybe<SeenPart> CutBy(SeenPart &part, const SeenPart &other) noexcept
    {
      const auto difference = LinearInView {.X = part.Depth.X - other.Depth.X,
                                            .Y = part.Depth.Y - other.Depth.Y,
                                            .At = part.Depth.At - other.Depth.At};
      const auto length = std::hypot(difference.X, difference.Y);
      if (length == 0 || part.Part.Cuts.size() >= MaxCuts)
      {
        return null;
      }
      auto behind = Kept(part.Shape, difference, true);
      auto inFront = Kept(part.Shape, difference, false);
      if (behind.size() < 3 || inFront.size() < 3 || std::abs(AreaOf(behind)) < AreaSlack
          || std::abs(AreaOf(inFront)) < AreaSlack)
      {
        return null;
      }
      // The line's closest point to the middle of what it cuts, to be as exact as can be there.
      auto middle = Corner {0, 0};
      for (const auto &corner : part.Shape)
      {
        middle.X += corner.X / static_cast<double>(part.Shape.size());
        middle.Y += corner.Y / static_cast<double>(part.Shape.size());
      }
      const auto off = difference.Of(middle) / (length * length);
      const auto through = PointF(static_cast<float>(middle.X - difference.X * off),
                                  static_cast<float>(middle.Y - difference.Y * off));
      // What's in front is on the right of the line.
      const auto along =
        SizeF(static_cast<float>(difference.Y / length), static_cast<float>(-difference.X / length));
      auto nearer = part;
      nearer.Shape = krys::move(inFront);
      nearer.Part.Cuts.push_back({.Through = through, .Along = along, .IsLeft = false});
      part.Shape = krys::move(behind);
      part.Part.Cuts.push_back({.Through = through, .Along = along, .IsLeft = true});
      return nearer;
    }

    /// @brief Which parts are to be drawn before which.
    class PartOrder
    {
    private:
      struct Entry
      {
        /// @brief The parts it's in front of that are still to be drawn.
        List<size_t> Behind;
        bool IsTaken {false};
      };

      List<Entry> _entries;

    public:
      explicit PartOrder(const List<SeenPart> &parts) noexcept : _entries(parts.size())
      {
        for (size_t index = 0; index < parts.size(); ++index)
        {
          for (size_t other = index + 1; other < parts.size(); ++other)
          {
            Add(parts, index, other);
          }
        }
      }

      /// @brief The first that's in front of nothing else that's left, which is taken, or null if there's
      /// none.
      KRYS_NODISCARD Maybe<size_t> TakeFurthest() noexcept
      {
        for (size_t index = 0; index < _entries.size(); ++index)
        {
          if (!_entries[index].IsTaken && _entries[index].Behind.empty())
          {
            Take(index);
            return index;
          }
        }
        return null;
      }

      void Take(size_t index) noexcept
      {
        _entries[index].IsTaken = true;
        for (auto &entry : _entries)
        {
          std::erase(entry.Behind, index);
        }
      }

      /// @brief The first that's left, and one that it's in front of.
      KRYS_NODISCARD Pair<size_t, size_t> FirstBlocked() const noexcept
      {
        const auto entry = std::ranges::find(_entries, false, &Entry::IsTaken);
        return {static_cast<size_t>(entry - _entries.begin()), entry->Behind.front()};
      }

      /// @brief Takes in that the part @p cut of @p parts was cut, and the rest of it added at the end.
      void CompareAgain(const List<SeenPart> &parts, size_t cut) noexcept
      {
        for (auto &entry : _entries)
        {
          std::erase(entry.Behind, cut);
        }
        _entries[cut].Behind.clear();
        _entries.emplace_back();
        for (const auto changed : {cut, parts.size() - 1})
        {
          for (size_t other = 0; other < parts.size(); ++other)
          {
            if (other != changed && !_entries[other].IsTaken && !(changed != cut && other == cut))
            {
              Add(parts, changed, other);
            }
          }
        }
      }

    private:
      void Add(const List<SeenPart> &parts, size_t index, size_t other) noexcept
      {
        const auto overlapping = Compare(parts[index], parts[other]);
        if (overlapping == Overlapping::Apart)
        {
          return;
        }
        const auto isInOrder = overlapping == Overlapping::Alike || overlapping == Overlapping::Crossing;
        const auto isInFront =
          isInOrder ? parts[other].Part.Plane < parts[index].Part.Plane : overlapping == Overlapping::InFront;
        _entries[isInFront ? index : other].Behind.push_back(isInFront ? other : index);
      }
    };
  }

  List<PlanePart> OrderByDepth(Span<const PlaneInSpace> planes) noexcept
  {
    List<SeenPart> parts;
    parts.reserve(planes.size());
    for (size_t index = 0; index < planes.size(); ++index)
    {
      if (auto seen = See(planes[index], index))
      {
        parts.push_back(krys::move(*seen));
      }
    }

    // Each is cut by those before it, so what's cut off at the end is compared with them again.
    for (size_t index = 1; index < parts.size(); ++index)
    {
      for (size_t before = 0; before < index; ++before)
      {
        if (Compare(parts[index], parts[before]) != Overlapping::Crossing)
        {
          continue;
        }
        if (auto nearer = CutBy(parts[index], parts[before]))
        {
          parts.push_back(krys::move(*nearer));
        }
      }
    }

    List<PlanePart> ordered;
    ordered.reserve(parts.size());
    auto order = PartOrder(parts);
    auto areCut = false;
    while (ordered.size() < parts.size())
    {
      auto next = order.TakeFurthest();
      if (!next)
      {
        // They're each in front of another, all the way round: cutting one opens that up.
        const auto [index, behind] = order.FirstBlocked();
        if (auto nearer = areCut ? null : CutBy(parts[index], parts[behind]))
        {
          parts.push_back(krys::move(*nearer));
          order.CompareAgain(parts, index);
          areCut = true;
          continue;
        }
        next = index;
        order.Take(index);
      }
      areCut = false;
      ordered.push_back(parts[*next].Part);
    }
    return ordered;
  }
}
