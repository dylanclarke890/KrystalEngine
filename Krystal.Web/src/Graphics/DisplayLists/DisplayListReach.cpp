#include "Krystal.Web/Graphics/DisplayLists/DisplayListReach.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Paint/CompositeOperator.hpp"
#include "Krystal.Paint/DropShadow.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextState.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListItems.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/Images/ImagePaintingOptions.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Graphics/TextRuns/GlyphRun.hpp"

#include <algorithm>
#include <cmath>

namespace krys::web::display_list
{
  namespace
  {
    /// @brief Whether what's drawn with @p compositeOperator leaves what it doesn't cover as it was.
    KRYS_NODISCARD bool KeepsWhatIsAround(CompositeOperator compositeOperator) noexcept
    {
      switch (compositeOperator)
      {
        case CompositeOperator::SourceOver:
        case CompositeOperator::SourceAtop:
        case CompositeOperator::DestinationOver:
        case CompositeOperator::DestinationOut:
        case CompositeOperator::Xor:
        case CompositeOperator::PlusDarker:
        case CompositeOperator::PlusLighter:
        case CompositeOperator::Difference:      return true;
        case CompositeOperator::Clear:
        case CompositeOperator::Copy:
        case CompositeOperator::SourceIn:
        case CompositeOperator::SourceOut:
        case CompositeOperator::DestinationIn:
        case CompositeOperator::DestinationAtop: return false;
      }
      return false;
    }

    /// @brief What of the state decides how far what's drawn in it reaches.
    struct ReachState
    {
      AffineTransform Transform;
      RectF Clip {RectF::InfiniteRect()};
      Maybe<krys::DropShadow> Shadow;
      float StrokeThickness {0};
      float MiterLimit {4};
      bool StrokesText {false};
      bool KeepsWhatIsAround {true};
      bool ShadowsIgnoreTransforms {false};
      bool HasLayerFilter {false};
      /// @brief Whether a filter takes from what's outside of what shows.
      bool IsFiltered {false};
    };

    /// @brief What's between a save, or where a transparency layer begins, and its end.
    struct OpenGroup
    {
      /// @brief Where its own is among the reaches.
      size_t Index;
      RectF Bounds;
      bool ReachesAnywhere;
    };

    class ReachFinder
    {
    private:
      List<Reach> _reaches;
      SmallList<ReachState, 8> _states;
      SmallList<OpenGroup, 8> _groups;
      uint32 _index {0};
      bool _isKnown {true};

    public:
      ReachFinder() noexcept
      {
        _states.emplace_back();
      }

      KRYS_NODISCARD List<Reach> Find(Span<const Item> items) noexcept
      {
        for (const auto &item : items)
        {
          std::visit([&](const auto &visited) { Add(visited); }, item);
          if (!_isKnown)
          {
            return {};
          }
          ++_index;
        }
        // One may be left open.
        std::erase_if(_reaches, [](const Reach &reach) { return !reach.End; });
        return krys::move(_reaches);
      }

    private:
      KRYS_NODISCARD ReachState &State() noexcept
      {
        return _states.back();
      }

      void Open() noexcept
      {
        _groups.push_back({_reaches.size(), {}, false});
        _reaches.push_back({_index, 0, {}});
        _states.push_back(State());
      }

      void Close() noexcept
      {
        if (_groups.empty())
        {
          _isKnown = false;
          return;
        }
        const auto group = _groups.back();
        _groups.pop_back();
        _states.pop_back();
        if (!group.ReachesAnywhere)
        {
          _reaches[group.Index].End = _index + 1;
          _reaches[group.Index].Bounds = group.Bounds;
        }
        AddToGroup(group.Bounds, group.ReachesAnywhere);
      }

      void AddToGroup(const RectF &bounds, bool reachesAnywhere) noexcept
      {
        if (!_groups.empty())
        {
          _groups.back().Bounds.Unite(bounds);
          _groups.back().ReachesAnywhere = _groups.back().ReachesAnywhere || reachesAnywhere;
        }
      }

      void AddAnywhere() noexcept
      {
        AddToGroup({}, true);
      }

      /// @brief Adds something that's drawn in @p rect, in the current coordinates, or up to @p past outside
      /// of it.
      void AddDrawn(const RectF &rect, float past = 0, bool keepsWhatIsAround = true) noexcept
      {
        const auto &state = State();
        if (state.IsFiltered || !state.KeepsWhatIsAround || !keepsWhatIsAround || rect.Width() < 0
            || rect.Height() < 0 || (state.Shadow && state.ShadowsIgnoreTransforms))
        {
          AddAnywhere();
          return;
        }
        auto reached = rect;
        reached.Inflate(past);
        auto bounds = state.Transform.MapRect(reached);
        if (state.Shadow && state.Shadow->IsVisible())
        {
          // A blur is as good as gone past twice its radius.
          constexpr auto BlurReach = 2.f;
          const auto &shadow = *state.Shadow;
          reached.Inflate(BlurReach * std::max(shadow.BlurRadius.Width(), shadow.BlurRadius.Height()));
          reached.Move(shadow.Offset);
          bounds.Unite(state.Transform.MapRect(reached));
        }
        // What's drawn between pixels, and lines thinner than one.
        constexpr auto Margin = 1.f;
        bounds.Inflate(Margin);
        bounds.Intersect(state.Clip);
        if (std::isnan(bounds.X()) || std::isnan(bounds.Y()) || std::isnan(bounds.Width())
            || std::isnan(bounds.Height()))
        {
          AddAnywhere();
          return;
        }
        _reaches.push_back({_index, _index + 1, bounds});
        AddToGroup(bounds, false);
      }

      void ClipTo(const RectF &rect) noexcept
      {
        auto clip = State().Transform.MapRect(rect);
        clip.Inflate(1);
        State().Clip.Intersect(clip);
      }

      /// @brief How far past its path a stroke may go.
      KRYS_NODISCARD float StrokeReach() noexcept
      {
        return State().StrokeThickness * std::max(1.f, State().MiterLimit);
      }

#pragma region State

      void Add(const Save &) noexcept
      {
        Open();
      }

      void Add(const Restore &) noexcept
      {
        Close();
      }

      void Add(const BeginTransparencyLayer &) noexcept
      {
        const auto isFiltered = State().HasLayerFilter;
        State().HasLayerFilter = false;
        const auto keepsWhatIsAround = State().KeepsWhatIsAround;
        Open();
        _groups.back().ReachesAnywhere = isFiltered || !keepsWhatIsAround;
        State().IsFiltered = State().IsFiltered || isFiltered;
      }

      void Add(const BeginTransparencyLayerWithCompositeMode &item) noexcept
      {
        Open();
        _groups.back().ReachesAnywhere = !KeepsWhatIsAround(item.GetCompositeMode().Operation);
        State().KeepsWhatIsAround = true;
      }

      void Add(const EndTransparencyLayer &) noexcept
      {
        Close();
      }

      void Add(const Translate &item) noexcept
      {
        State().Transform.Translate(item.X(), item.Y());
      }

      void Add(const Rotate &item) noexcept
      {
        State().Transform.Rotate(rad2deg(static_cast<double>(item.Angle())));
      }

      void Add(const Scale &item) noexcept
      {
        State().Transform.Scale(item.Amount());
      }

      void Add(const ConcatenateTransform &item) noexcept
      {
        State().Transform.Multiply(item.Transform());
      }

      void Add(const ApplyDeviceScaleFactor &item) noexcept
      {
        State().Transform.Scale({item.ScaleFactor(), item.ScaleFactor()});
      }

      void Add(const SetTransform &) noexcept
      {
        _isKnown = false;
      }

      void Add(const ResetClip &) noexcept
      {
        _isKnown = false;
      }

      void Add(const Clip &item) noexcept
      {
        ClipTo(item.Rect());
      }

      void Add(const ClipRoundedRect &item) noexcept
      {
        ClipTo(item.Rect().Rect());
      }

      void Add(const ClipPath &item) noexcept
      {
        ClipTo(item.GetPath().FastBoundingRect());
      }

      void Add(const ClipToImageBuffer &item) noexcept
      {
        ClipTo(item.DestinationRect());
      }

      void Add(const ClipOut &) noexcept
      {
      }

      void Add(const ClipOutRoundedRect &) noexcept
      {
      }

      void Add(const ClipOutToPath &) noexcept
      {
      }

      void Add(const SetInlineFillColor &) noexcept
      {
      }

      void Add(const SetInlineStroke &item) noexcept
      {
        if (const auto thickness = item.Thickness())
        {
          State().StrokeThickness = *thickness;
        }
      }

      void Add(const SetState &item) noexcept
      {
        using enum GraphicsContextStateChange;
        const auto &changed = item.State();
        const auto changes = changed.Changes();
        auto &state = State();
        if (changes.contains(StrokeThickness))
        {
          state.StrokeThickness = changed.StrokeThickness();
        }
        if (changes.contains(StrokeStyle))
        {
          state.MiterLimit = changed.GetStrokeStyle().MiterLimit;
        }
        if (changes.contains(CompositeMode))
        {
          state.KeepsWhatIsAround = KeepsWhatIsAround(changed.GetCompositeMode().Operation);
        }
        if (changes.contains(DropShadow))
        {
          state.Shadow = changed.DropShadow();
        }
        if (changes.contains(LayerFilter))
        {
          state.HasLayerFilter = changed.GetLayerFilter().has_value();
        }
        if (changes.contains(TextDrawingMode))
        {
          state.StrokesText = changed.GetTextDrawingMode().contains(web::TextDrawingMode::Stroke);
        }
        if (changes.contains(ShadowsIgnoreTransforms))
        {
          state.ShadowsIgnoreTransforms = changed.ShadowsIgnoreTransforms();
        }
      }

#pragma endregion

#pragma region Drawing

      void Add(const DrawGlyphs &item) noexcept
      {
        const auto &instance = item.GetFont()->Instance();
        if (instance.Orientation == FontOrientation::Vertical)
        {
          AddAnywhere();
          return;
        }
        // Made bold or slanted, and hinted, a glyph is a little past its outline.
        constexpr auto Synthesised = .4f;
        auto bounds = item.Run().InkBounds();
        bounds.MoveBy(item.LocalAnchor());
        AddDrawn(bounds, instance.Size * Synthesised + (State().StrokesText ? StrokeReach() : 0));
      }

      void Add(const DrawControlPart &item) noexcept
      {
        constexpr auto PastControl = 16.f;
        AddDrawn(item.BorderRect().Rect(), PastControl);
      }

      void Add(const DrawDisplayList &) noexcept
      {
        AddAnywhere();
      }

      void Add(const DrawFilteredImageBuffer &) noexcept
      {
        AddAnywhere();
      }

      void Add(const DrawImageBuffer &item) noexcept
      {
        AddDrawn(item.DestinationRect(), 0, KeepsWhatIsAround(item.Options().GetCompositeOperator()));
      }

      void Add(const DrawNativeImage &item) noexcept
      {
        AddDrawn(item.DestinationRect(), 0, KeepsWhatIsAround(item.Options().GetCompositeOperator()));
      }

      void Add(const DrawPatternNativeImage &item) noexcept
      {
        AddDrawn(item.DestRect(), 0, KeepsWhatIsAround(item.Options().GetCompositeOperator()));
      }

      void Add(const DrawPatternImageBuffer &item) noexcept
      {
        AddDrawn(item.DestRect(), 0, KeepsWhatIsAround(item.Options().GetCompositeOperator()));
      }

      void Add(const DrawRect &item) noexcept
      {
        AddDrawn(item.Rect(), item.BorderThickness());
      }

      void Add(const DrawLine &item) noexcept
      {
        const auto from = item.Point1();
        const auto to = item.Point2();
        AddDrawn({std::min(from.X(), to.X()), std::min(from.Y(), to.Y()), std::abs(to.X() - from.X()),
                  std::abs(to.Y() - from.Y())},
                 State().StrokeThickness);
      }

      void Add(const DrawLinesForText &item) noexcept
      {
        auto begin = 0.f;
        auto end = 0.f;
        for (const auto &segment : item.LineSegments())
        {
          begin = std::min({begin, segment.Begin, segment.End});
          end = std::max({end, segment.Begin, segment.End});
        }
        // A second line is under the first, by up to twice as much as they're thick.
        constexpr auto Lines = 4.f;
        AddDrawn({item.Point().X() + begin, item.Point().Y(), end - begin, item.Thickness()},
                 Lines * item.Thickness() + Lines);
      }

      void Add(const DrawDotsForDocumentMarker &item) noexcept
      {
        AddDrawn(item.Rect(), item.Rect().Height());
      }

      void Add(const DrawEllipse &item) noexcept
      {
        AddDrawn(item.Rect(), State().StrokeThickness);
      }

      void Add(const DrawPath &item) noexcept
      {
        AddDrawn(item.GetPath().FastBoundingRect(), StrokeReach());
      }

      /// @brief How far outside of what it's around a focus ring may be, but for its width.
      constexpr static float PastFocus = 8;

      void Add(const DrawFocusRingPath &item) noexcept
      {
        AddDrawn(item.GetPath().FastBoundingRect(), item.OutlineWidth() + PastFocus);
      }

      void Add(const DrawFocusRingRects &item) noexcept
      {
        auto bounds = RectF {};
        for (const auto &rect : item.Rects())
        {
          bounds.Unite(rect);
        }
        AddDrawn(bounds, std::abs(item.OutlineOffset()) + item.OutlineWidth() + PastFocus);
      }

      void Add(const FillCompositedRect &item) noexcept
      {
        AddDrawn(item.Rect(), 0, KeepsWhatIsAround(item.GetCompositeOperator()));
      }

      template <typename TItem>
      requires SameAsAnyOf<TItem, FillRect, FillRectWithColor, FillRectWithGradient,
                           FillRectWithGradientAndSpaceTransform, FillRectWithRoundedHole, FillEllipse,
                           ClearRect>
      void Add(const TItem &item) noexcept
      {
        AddDrawn(item.Rect());
      }

      void Add(const FillRoundedRect &item) noexcept
      {
        AddDrawn(item.RoundedRect().Rect());
      }

      void Add(const FillPath &item) noexcept
      {
        AddDrawn(item.GetPath().FastBoundingRect());
      }

      void Add(const StrokeRect &item) noexcept
      {
        AddDrawn(item.Rect(), item.LineWidth() * std::max(1.f, State().MiterLimit));
      }

      void Add(const StrokePath &item) noexcept
      {
        AddDrawn(item.GetPath().FastBoundingRect(), StrokeReach());
      }

      void Add(const StrokeEllipse &item) noexcept
      {
        AddDrawn(item.Rect(), State().StrokeThickness);
      }

#pragma endregion
    };
  }

  List<Reach> FindReaches(Span<const Item> items) noexcept
  {
    return ReachFinder().Find(items);
  }
}
