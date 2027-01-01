#include "Krystal.Web/Painting/HitTesting/FragmentHitTest.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGTextFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/Overflow.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/CSS/Transforms/Used/TransformStyle.hpp"
#include "Krystal.Web/CSS/UI/Used/PointerEvents.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLMapElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/Effects/BoxEffects.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Layers/PositionedFragments.hpp"
#include "Krystal.Web/Painting/Layers/ScrollbarGeometry.hpp"
#include "Krystal.Web/Painting/Layers/ScrollbarPainting.hpp"
#include "Krystal.Web/Painting/Layers/StackingContexts.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/ListBoxRows.hpp"
#include "Krystal.Web/Painting/Placement/SVGGeometry.hpp"
#include "Krystal.Web/Painting/Text/FragmentHighlights.hpp"
#include "Krystal.Web/Painting/Text/TextPainting.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestRequest.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/HitTesting/PointerEventsHitRules.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include <algorithm>
#include <ranges>
#include <utility>

namespace krys::web::painting
{
  namespace
  {
    /// @brief Whether the pixel that starts at @p point is in @p rect: one that starts at its far edges
    /// isn't.
    KRYS_NODISCARD bool Covers(const RectF &rect, PointF point) noexcept
    {
      return point.X() >= rect.X() && point.X() < rect.MaxX() && point.Y() >= rect.Y()
             && point.Y() < rect.MaxY();
    }

    /// @brief Looks for what's at a location among the fragments of a fragment tree. Each of its functions
    /// returns whether it can stop: a hit was found, and the request isn't for everything at the location.
    class FragmentHitTester
    {
    private:
      /// @brief The space that what's looked at is in.
      struct Space
      {
        /// @brief The location, in it.
        HitTestLocation Location;

        /// @brief What takes it to the plane of the nearest box around it that flattens what's in it.
        TransformationMatrix ToPlane;
      };

      /// @brief The box whose stacking context a layer is in, which may have perspective.
      struct Around
      {
        const layout::Box *Box {nullptr};
        LayoutRect BorderBox;
      };

      /// @brief A hit in a 3D rendering context, and how near it is.
      struct Candidate
      {
        double Depth {0};
        HitTestResult Result;
        bool Stops {false};
      };

      const HitTestRequest &_request;
      HitTestResult *_result;
      FragmentPaintScope _scope;
      Space _space;
      /// @brief The location in the plane that the current 3D rendering context is flattened into.
      HitTestLocation _planeLocation;
      /// @brief How near the last hit is, in its 3D rendering context.
      double _depth {0};

    public:
      FragmentHitTester(const HitTestRequest &request, const HitTestLocation &location, HitTestResult &result,
                        const FragmentPaintScope &scope) noexcept
          : _request(request), _result(&result), _scope(scope), _space {location, {}},
            _planeLocation(location)
      {
      }

      bool HitTree(const layout::BoxFragment &root) noexcept
      {
        return HitStackingContext(root, {});
      }

    private:
#pragma region Results

      /// @brief The node hit where @p box is: its own, or that of the box it was made for.
      KRYS_NODISCARD Node *NodeOf(const layout::Box &box) const noexcept
      {
        for (const auto *owner = &box; !Is<layout::InitialContainingBlock>(*owner); owner = &owner->Parent())
        {
          auto *node = owner->IsInlineTextBox() ? FragmentTextNode(*_scope.Tree, *owner)
                                                : _scope.Tree->GeneratingNode(*owner);
          if (!node)
          {
            node = _scope.Tree->BackdropElement(*owner);
          }
          if (node)
          {
            return node;
          }
        }
        return nullptr;
      }

      KRYS_NODISCARD bool IsVisible(const css::ComputedStyle &style) const noexcept
      {
        return IsVisibleToHitTesting(style, _request)
               && (_request.IgnoreCSSPointerEventsProperty()
                   || css::used::PointerEvents(style) != css::computed::PointerEvents::None);
      }

      /// @brief How near the location is in the plane it's in.
      KRYS_NODISCARD double Depth() const noexcept
      {
        return _space.ToPlane.IsAffine()
                 ? 0
                 : _space.ToPlane.MapPoint(Point3F(_space.Location.TransformedPoint())).Z();
      }

      /// @brief Adds a hit on @p box, at @p localPoint in it, which covers @p rect.
      template <typename TRect>
      bool Add(const layout::Box &box, LayoutPoint localPoint, const TRect &rect) noexcept
      {
        auto *node = NodeOf(box);
        if (!node)
        {
          return false;
        }
        if (!_result->InnerNode())
        {
          _result->SetInnerNode(node);
          if (!_result->InnerNonSharedNode())
          {
            _result->SetInnerNonSharedNode(node);
          }
          // What a pseudo-element's content generates has boxes with no node, in the pseudo-element's.
          const auto *styled = &box;
          while (!styled->Style().GetPseudoElementIdentifier() && !_scope.Tree->GeneratingNode(*styled)
                 && styled->HasParent())
          {
            styled = &styled->Parent();
          }
          _result->SetPseudoElementIdentifier(styled->Style().GetPseudoElementIdentifier());
          _result->SetLocalPoint(localPoint);
        }
        _depth = Depth();
        return _result->AddNodeToListBasedTestResult(node, _request, _space.Location, rect)
               == HitTestProgress::Stop;
      }

      /// @brief Where the location is in @p fragment's box, whose content is at @p offset: from its
      /// block-start side, if blocks run to the left in it.
      KRYS_NODISCARD LayoutPoint LocalPointIn(const layout::BoxFragment &fragment,
                                              LayoutPoint offset) const noexcept
      {
        auto point = _space.Location.Point() - ToLayoutSize(offset);
        const auto &box = *fragment.GeneratingBox;
        if (!box.IsReplacedBox() && box.Style().GetWritingMode().IsVertical()
            && box.Style().GetWritingMode().IsBlockFlipped())
        {
          point.SetX(fragment.BorderBoxRect.Width() - point.X());
        }
        return point;
      }

#pragma endregion

#pragma region Clips

      KRYS_NODISCARD bool IsIn(const FragmentOverflowClip &clip) const noexcept
      {
        if (!_space.Location.Intersects(FragmentOverflowClipRect(clip)))
        {
          return false;
        }
        const auto &style = clip.Box->Style();
        return clip.IsClipProperty || !css::computed::HasBorderRadius(style)
               || _space.Location.Intersects(
                 BorderShape::ShapeForBorderRect(style, clip.BorderBox).DeprecatedInnerRoundedRect());
      }

      /// @brief Whether the location is over a scrollbar of @p fragment, at @p location, or its resizer, and
      /// gives @p result the scrollbar if it's not null.
      KRYS_NODISCARD bool IsOverScrollbar(const layout::BoxFragment &fragment, LayoutPoint location,
                                          HitTestResult *result = nullptr) const noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        auto *element = _scope.Tree->GeneratingElement(box);
        auto isListBox = layout::ListBoxOf(element) != nullptr;
        if (!element || !(box.IsScrollContainer() || isListBox))
        {
          return false;
        }
        auto rects =
          FragmentScrollbarRectsOf(fragment, LayoutRect({}, fragment.BorderBoxRect.Size()), isListBox);
        auto point = RoundedPointI(_space.Location.Point() - ToLayoutSize(location));
        if (rects.Resizer.Contains(point))
        {
          return true;
        }
        auto isVertical = rects.Vertical.Contains(point);
        if (!isVertical && !rects.Horizontal.Contains(point))
        {
          return false;
        }
        const auto *scroller = result ? element->ExistingScroller() : nullptr;
        if (auto *scrollbar =
              scroller ? (isVertical ? scroller->VerticalScrollbar() : scroller->HorizontalScrollbar())
                       : nullptr)
        {
          result->SetScrollbar(ShareRefPtr(scrollbar));
        }
        return true;
      }

      /// @brief Enters the content that @p fragment paints with the flow it's in, at @p offset, moving that
      /// by how far it's scrolled.
      /// @return Whether the location is in what it clips that to.
      KRYS_NODISCARD bool EnterFlow(const layout::BoxFragment &fragment, LayoutPoint &offset) const noexcept
      {
        if (auto clip = FragmentControlClip(fragment, offset, _scope);
            clip && !_space.Location.Intersects(*clip))
        {
          return false;
        }
        if (!ClipsOverflowInFlow(fragment))
        {
          return !Is<HTMLSelectElement>(_scope.Tree->GeneratingElement(*fragment.GeneratingBox))
                 || !IsOverScrollbar(fragment, offset);
        }
        if (!IsIn(FragmentOverflowClipOf(fragment, offset)) || IsOverScrollbar(fragment, offset))
        {
          return false;
        }
        offset -= FragmentScrollOffset(*fragment.GeneratingBox, _scope);
        return true;
      }

      /// @brief Whether @p point, in the user space of what has @p box as its object bounding box, is in what
      /// the `<clipPath>` @p clipPath leaves of it.
      KRYS_NODISCARD bool IsInClipPath(const layout::SVGFragment &clipPath, const RectF &box,
                                       PointF point) const noexcept
      {
        if (auto shape = layout::SVGClipPathShape(clipPath, box))
        {
          return shape->Path.Contains(point, shape->WindRule);
        }
        // It's clipped itself, or has more than one shape in it.
        if (clipPath.References && clipPath.References->Effects.ClipPath
            && !IsInClipPath(*clipPath.References->Effects.ClipPath, box, point))
        {
          return false;
        }
        auto toContent = layout::SVGContentTransformIn(clipPath, box).Inverse();
        if (!toContent)
        {
          return false;
        }
        auto inContent = toContent->MapPoint(point);
        return std::ranges::any_of(
          layout::SVGClippingShapesOf(clipPath),
          [&](const layout::SVGClippingShape &clipping)
          {
            auto transform =
              clipping.Use ? clipping.Use->Transform * clipping.Shape->Transform : clipping.Shape->Transform;
            auto toShape = transform.Inverse();
            if (!toShape)
            {
              return false;
            }
            auto inShape = toShape->MapPoint(inContent);
            if (clipping.Shape->TextPart.Text)
            {
              return SVGTextCharacters(clipping.Shape).At(inShape).has_value();
            }
            const auto &shapeBox = *clipping.Shape->GeneratingBox;
            const auto *element = DynamicDowncast<SVGElement>(_scope.Tree->GeneratingElement(shapeBox));
            return element
                   && SVGShapePathOf(*clipping.Shape, *element)
                        .Contains(inShape, css::ConvertToPlatform(shapeBox.Style().ClipRule()));
          });
      }

      /// @brief Whether the location is in what the `clip-path` of @p box leaves of it.
      KRYS_NODISCARD bool IsInClipPathOf(const layout::Box &box,
                                         const FragmentClipReference &reference) const noexcept
      {
        const auto &style = box.Style();
        auto point = _space.Location.TransformedPoint();
        if (style.ClipPath().IsReference())
        {
          const auto *effects = FragmentEffects(box, _scope);
          auto [transform, userBox] = UserSpaceOf(style, reference.BorderBox, 1.f);
          auto toUser = transform.Inverse();
          return !effects || !effects->ClipPath || !toUser
                 || !layout::HasSVGEffectIn(*effects->ClipPath, userBox)
                 || IsInClipPath(*effects->ClipPath, userBox, toUser->MapPoint(point));
        }
        auto shape = FragmentClipShapeOf(style, reference, 1.f);
        return !shape || shape->Path.Contains(point, shape->WindRule);
      }

      /// @brief Whether the location is in all of @p clips but the viewport's, which the whole test starts
      /// in.
      KRYS_NODISCARD bool IsInAll(const List<FragmentOverflowClip> &clips) const noexcept
      {
        return std::ranges::all_of(clips, [&](const FragmentOverflowClip &clip)
                                   { return Is<layout::InitialContainingBlock>(*clip.Box) || IsIn(clip); });
      }

      /// @brief Whether it's in those around the stacking context that's looked at, if they don't clip it
      /// all.
      KRYS_NODISCARD bool IsInOuterClips() const noexcept
      {
        return !_scope.OuterClips || IsInAll(*_scope.OuterClips);
      }

#pragma endregion

#pragma region Layers

      /// @brief Enters the space that @p matrix takes to the current one; what's in the current one is in its
      /// 3D rendering context if @p isInContext, and otherwise flattened into its plane.
      /// @return Whether the location is anywhere in it.
      KRYS_NODISCARD bool EnterSpace(const TransformationMatrix &matrix, bool isInContext) noexcept
      {
        auto toPlane = isInContext ? _space.ToPlane : TransformationMatrix {};
        toPlane *= matrix;
        // From the last plane everything was flattened into, where the location is known.
        auto flat = toPlane;
        flat.Flatten();
        auto toSpace = flat.Inverse();
        if (!toSpace)
        {
          return false;
        }
        const auto &outer = isInContext ? _planeLocation : _space.Location;
        auto point = toSpace->MapPoint(outer.TransformedPoint());
        // What's behind the viewer isn't seen.
        if (flat.M14() * point.X() + flat.M24() * point.Y() + flat.M44() <= 0)
        {
          return false;
        }
        if (!isInContext)
        {
          _planeLocation = _space.Location;
        }
        auto quad = toSpace->MapQuad(outer.TransformedRect());
        _space = {HitTestLocation(point, _result->IsRectBasedTest() ? quad : QuadF(quad.BoundingBox())),
                  toPlane};
        return true;
      }

      /// @brief Looks in @p layer, in the stacking context of @p around: in what clips it and its transform.
      bool HitLayer(const PositionedFragment &layer, const Around &around) noexcept
      {
        const auto &fragment = *layer.Fragment;
        const auto &box = layer.InlineBox ? *layer.InlineBox : *fragment.GeneratingBox;
        const auto &style = box.Style();
        auto keepsLayersOutside = EstablishesStackingContext(box) && HasLayersOutsideClips(layer.Clips, box);
        if (!keepsLayersOutside && !IsInAll(layer.Clips))
        {
          return false;
        }
        auto outerClips = std::exchange(_scope.OuterClips, keepsLayersOutside ? &layer.Clips : nullptr);
        auto outer = _space;
        auto outerPlane = _planeLocation;
        auto restore = MakeScopeExit(
          [&]
          {
            _space = outer;
            _planeLocation = outerPlane;
            _scope.OuterClips = outerClips;
          });
        auto borderBox = layer.BorderBox;
        const auto isChild = around.Box && !layer.InlineBox && &layout::NamedParentOf(box) == around.Box;
        auto isInContext = isChild && css::used::Preserves3D(around.Box->Style());
        if (!layer.InlineBox)
        {
          const auto *motionPath = static_cast<const MotionPathData *>(nullptr);
          if (auto found = _scope.MotionPaths->find(&fragment); found != _scope.MotionPaths->end())
          {
            motionPath = &found->second;
          }
          auto parent = isChild ? around : Around {};
          auto matrix = FragmentTransformOf(fragment, borderBox, parent.Box, parent.BorderBox, motionPath);
          if (!matrix && css::used::Preserves3D(style))
          {
            // Its 3D rendering context is flattened into its own plane.
            matrix.emplace();
            matrix->Translate(borderBox.X().ToDouble(), borderBox.Y().ToDouble());
          }
          if (matrix)
          {
            if (!EnterSpace(*matrix, isInContext))
            {
              return false;
            }
            borderBox.SetLocation({});
          }
          if (style.BackfaceVisibility() == css::computed::BackfaceVisibility::Hidden)
          {
            auto fromPlane = _space.ToPlane.Inverse();
            if (fromPlane && fromPlane->M33() < 0)
            {
              return false;
            }
          }
          if (HasClipProperty(box) && !IsIn(FragmentClipPropertyOf(fragment, borderBox.Location())))
          {
            return false;
          }
        }
        if (!style.ClipPath().IsNone()
            && !IsInClipPathOf(box, FragmentClipReferenceOf(fragment, borderBox, layer.InlineBox)))
        {
          return false;
        }
        if (layer.InlineBox)
        {
          return EstablishesStackingContext(box) ? HitStackingContext(fragment, borderBox.Location(), &box)
                                                 : HitBlockContents(fragment, borderBox.Location(), &box);
        }
        if (!EstablishesStackingContext(box))
        {
          return HitLayerFlow(fragment, borderBox.Location()) || HitBox(fragment, borderBox);
        }
        if (css::used::Preserves3D(style))
        {
          return HitRenderingContext(fragment, borderBox);
        }
        return HitStackingContext(fragment, borderBox.Location())
               || (IsInOuterClips() && HitBox(fragment, borderBox));
      }

      /// @brief The layers in the stacking context of @p fragment, at @p offset, or of @p inlineBox on its
      /// lines, from the bottom up, and how many are under its content.
      KRYS_NODISCARD Pair<List<PositionedFragment>, size_t>
        LayersOf(const layout::BoxFragment &fragment, LayoutPoint offset,
                 const layout::Box *inlineBox) const noexcept
      {
        auto layers = StackingContextLayers(fragment, offset, _scope, inlineBox);
        std::ranges::stable_sort(layers, {}, &PositionedFragment::ZIndex);
        auto under =
          std::ranges::find_if(layers, [](const PositionedFragment &layer) { return layer.ZIndex >= 0; })
          - layers.begin();
        return {krys::move(layers), static_cast<size_t>(under)};
      }

      bool HitStackingContext(const layout::BoxFragment &fragment, LayoutPoint offset,
                              const layout::Box *inlineBox = nullptr) noexcept
      {
        auto [layers, underCount] = LayersOf(fragment, offset, inlineBox);
        auto around = Around {inlineBox ? nullptr : fragment.GeneratingBox.get(),
                              LayoutRect(offset, fragment.BorderBoxRect.Size())};
        for (auto index = layers.size(); index-- > underCount;)
        {
          if (HitLayer(layers[index], around))
          {
            return true;
          }
        }
        if (IsInOuterClips()
            && (inlineBox ? HitBlockContents(fragment, offset, inlineBox) : HitLayerFlow(fragment, offset)))
        {
          return true;
        }
        for (auto index = underCount; index-- > 0;)
        {
          if (HitLayer(layers[index], around))
          {
            return true;
          }
        }
        return false;
      }

      /// @brief Looks in the 3D rendering context of @p fragment, at @p borderBox: at what's nearest first,
      /// or as painted where that's the same.
      /// @see https://drafts.csswg.org/css-transforms-2/#3d-rendering-contexts
      bool HitRenderingContext(const layout::BoxFragment &fragment, const LayoutRect &borderBox) noexcept
      {
        auto [layers, underCount] = LayersOf(fragment, borderBox.Location(), nullptr);
        auto around = Around {fragment.GeneratingBox.get(), borderBox};
        auto candidates = List<Candidate> {};
        auto look = [&](const auto &hit)
        {
          auto candidate = Candidate {.Result = HitTestResult(_result->GetHitTestLocation())};
          auto *outer = std::exchange(_result, &candidate.Result);
          _depth = 0;
          candidate.Stops = hit();
          candidate.Depth = _depth;
          _result = outer;
          if (candidate.Result.InnerNode())
          {
            candidates.push_back(krys::move(candidate));
          }
        };
        for (auto index = layers.size(); index-- > underCount;)
        {
          look([&] { return HitLayer(layers[index], around); });
        }
        look([&] { return HitLayerFlow(fragment, borderBox.Location()) || HitBox(fragment, borderBox); });
        for (auto index = underCount; index-- > 0;)
        {
          look([&] { return HitLayer(layers[index], around); });
        }
        std::ranges::stable_sort(candidates, std::ranges::greater {}, &Candidate::Depth);
        for (auto &candidate : candidates)
        {
          if (_request.ResultIsElementList())
          {
            _result->Append(candidate.Result, _request);
          }
          else
          {
            *_result = candidate.Result;
          }
          _depth = candidate.Depth;
          if (candidate.Stops)
          {
            return true;
          }
        }
        return false;
      }

      /// @brief Looks in the flow of @p fragment, a layer at @p location.
      bool HitLayerFlow(const layout::BoxFragment &fragment, LayoutPoint location) noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        auto isViewport = Is<layout::InitialContainingBlock>(box);
        if (!box.ClipsOverflow() && !isViewport)
        {
          return HitBlockContents(fragment, location);
        }
        if (!isViewport
            && (!IsIn(FragmentOverflowClipOf(fragment, location)) || IsOverScrollbar(fragment, location)))
        {
          return false;
        }
        return HitBlockContents(fragment, location - FragmentScrollOffset(box, _scope));
      }

#pragma endregion

#pragma region Flow

      /// @brief Looks in the content of @p fragment, at @p offset, or of @p layer, an inline box on its
      /// lines.
      bool HitBlockContents(const layout::BoxFragment &fragment, LayoutPoint offset,
                            const layout::Box *layer = nullptr) noexcept
      {
        return HitInlineContent(fragment, offset, layer) || HitFloats(fragment, offset, layer)
               || HitBlockBoxes(fragment, offset, layer);
      }

      /// @brief Looks in what's painted whole at @p borderBox: @p fragment and all that's in it.
      bool HitWhole(const layout::BoxFragment &fragment, const LayoutRect &borderBox) noexcept
      {
        return HitBlockContents(fragment, borderBox.Location()) || HitBox(fragment, borderBox);
      }

      bool HitInlineContent(const layout::BoxFragment &fragment, LayoutPoint offset,
                            const layout::Box *layer) noexcept
      {
        if (!layer && !EnterFlow(fragment, offset))
        {
          return false;
        }
        const auto &container = *fragment.GeneratingBox;
        if (!layer && fragment.SVG && HitSVG(fragment, offset))
        {
          return true;
        }
        auto isPaintedWithLines = [](const layout::Box &box)
        {
          return box.IsBlockLevelBox() && box.IsInFlow() && box.Parent().IsInlineBox();
        };
        auto hitChild = [&](const layout::BoxFragment &child)
        {
          return !IsPaintedSeparately(child) && !SkipsFlowChild(fragment, child, layer)
                 && HitInlineContent(child, offset + ToLayoutSize(child.BorderBoxRect.Location()), nullptr);
        };
        for (const auto &child : fragment.Children | std::views::reverse)
        {
          if (!isPaintedWithLines(*child.GeneratingBox) && hitChild(child))
          {
            return true;
          }
        }
        auto children = ChildFragmentFinder(fragment);
        const layout::Box *heldBlock = nullptr;
        for (const auto &line : fragment.Lines | std::views::reverse)
        {
          if (HitLine(fragment, line, offset, children, layer))
          {
            return true;
          }
          // All its fragments, if columns break it, at the last of the lines for it: they're next to each
          // other among those painted with lines.
          if (!line.HeldBlock || std::exchange(heldBlock, line.HeldBlock.get()) == line.HeldBlock.get())
          {
            continue;
          }
          const auto isOther = [&](const layout::BoxFragment &child)
          {
            return child.GeneratingBox.get() != heldBlock && isPaintedWithLines(*child.GeneratingBox);
          };
          const auto found = children.IndexOf(*heldBlock);
          auto end = found;
          while (end < fragment.Children.size() && !isOther(fragment.Children[end]))
          {
            ++end;
          }
          for (auto index = end; index > 0 && !isOther(fragment.Children[index - 1]); --index)
          {
            const auto &child = fragment.Children[index - 1];
            if (child.GeneratingBox.get() == heldBlock && hitChild(child))
            {
              return true;
            }
          }
        }
        if (layer || !(container.IsFlexBox() || container.IsGridFormattingContext()))
        {
          return false;
        }
        return std::ranges::any_of(
          fragment.Children | std::views::reverse, [&](const layout::BoxFragment &child)
          { return IsAtomicFragment(child) && HitWhole(child, BoxAt(child, offset)); });
      }

      KRYS_NODISCARD static LayoutRect BoxAt(const layout::BoxFragment &child, LayoutPoint offset) noexcept
      {
        auto borderBox = child.BorderBoxRect;
        borderBox.MoveBy(offset);
        return borderBox;
      }

      /// @brief Looks at what's on @p line of @p fragment: the inline boxes and text, and the atomic
      /// inline-level boxes with what's in them. The inline boxes around a block, on a line of its own, are
      /// looked at behind it.
      bool HitLine(const layout::BoxFragment &fragment, const layout::LineFragment &line, LayoutPoint offset,
                   ChildFragmentFinder &children, const layout::Box *layer) noexcept
      {
        for (const auto &item : line.Items | std::views::reverse)
        {
          const auto &box = *item.GeneratingBox;
          if (item.IsFullyTruncated || (layer && !IsInInlineBox(box, *layer))
              || OutermostLayerInlineBox(box, *fragment.GeneratingBox, layer))
          {
            continue;
          }
          if (box.IsAtomicInlineBox())
          {
            if (const auto *child = children.Find(box);
                child && IsAtomicFragment(*child) && HitWhole(*child, BoxAt(*child, offset)))
            {
              return true;
            }
            continue;
          }
          if (!line.HeldBlock && HitItem(fragment, item, offset))
          {
            return true;
          }
        }
        return false;
      }

      bool HitItem(const layout::BoxFragment &fragment, const layout::InlineFragment &item,
                   LayoutPoint offset) noexcept
      {
        const auto &box = *item.GeneratingBox;
        auto rect = item.Rect;
        rect.MoveBy(offset);
        return IsVisible(box.Style()) && _space.Location.Intersects(rect)
               && Add(box, LocalPointIn(fragment, offset), rect);
      }

      bool HitFloats(const layout::BoxFragment &fragment, LayoutPoint offset,
                     const layout::Box *layer) noexcept
      {
        if (!layer && !EnterFlow(fragment, offset))
        {
          return false;
        }
        for (const auto &child : fragment.Children | std::views::reverse)
        {
          if (IsLayerFragment(child) || IsAtomicFragment(child) || child.GeneratingBox->IsRenderedLegend()
              || SkipsFlowChild(fragment, child, layer))
          {
            continue;
          }
          auto borderBox = BoxAt(child, offset);
          if (IsFloatFragment(child) ? HitWhole(child, borderBox)
                                     : HitFloats(child, borderBox.Location(), nullptr))
          {
            return true;
          }
        }
        return false;
      }

      bool HitBlockBoxes(const layout::BoxFragment &fragment, LayoutPoint offset,
                         const layout::Box *layer) noexcept
      {
        if (!layer && !EnterFlow(fragment, offset))
        {
          return false;
        }
        for (const auto &child : fragment.Children | std::views::reverse)
        {
          if (IsPaintedSeparately(child) || SkipsFlowChild(fragment, child, layer))
          {
            continue;
          }
          auto borderBox = BoxAt(child, offset);
          if (HitBlockBoxes(child, borderBox.Location(), nullptr) || HitBox(child, borderBox))
          {
            return true;
          }
        }
        // The inline boxes around the blocks in them.
        for (const auto &line : fragment.Lines | std::views::reverse)
        {
          if (!line.HeldBlock)
          {
            continue;
          }
          for (const auto &item : line.Items | std::views::reverse)
          {
            const auto &box = *item.GeneratingBox;
            if ((!layer || IsInInlineBox(box, *layer))
                && !OutermostLayerInlineBox(box, *fragment.GeneratingBox, layer)
                && HitItem(fragment, item, offset))
            {
              return true;
            }
          }
        }
        return false;
      }

      /// @brief Looks at the box of @p fragment itself, at @p borderBox: a fieldset's with its legend, and
      /// any with its scrollbars.
      bool HitBox(const layout::BoxFragment &fragment, const LayoutRect &borderBox) noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        if (fragment.RareData().LegendGap)
        {
          for (const auto &child : fragment.Children)
          {
            if (child.GeneratingBox->IsRenderedLegend() && !IsLayerFragment(child)
                && HitWhole(child, BoxAt(child, borderBox.Location())))
            {
              return true;
            }
          }
        }
        const auto &style = box.Style();
        // A table's rows aren't there but for their cells, nor are the boxes made to hold others.
        if (Is<layout::InitialContainingBlock>(box) || (box.IsInternalTableBox() && !box.IsTableCell())
            || (box.IsAnonymous() && !_scope.Tree->GeneratingNode(box) && !_scope.Tree->BackdropElement(box))
            || !IsVisible(style))
        {
          return false;
        }
        auto localPoint = LocalPointIn(fragment, borderBox.Location());
        if (IsOverScrollbar(fragment, borderBox.Location(), _result) && Add(box, localPoint, LayoutRect {}))
        {
          return true;
        }
        if (!_space.Location.Intersects(borderBox)
            || (css::computed::HasBorderRadius(style)
                && !_space.Location.Intersects(
                  BorderShape::ShapeForBorderRect(style, borderBox).DeprecatedRoundedRect())))
        {
          return false;
        }
        auto *image = DynamicDowncast<HTMLImageElement>(_scope.Tree->GeneratingElement(box));
        auto isFirst = !_result->InnerNode();
        auto stops = Add(box, localPoint, borderBox);
        if (image && isFirst)
        {
          HitImageMap(*image, fragment, borderBox.Location());
        }
        return stops;
      }

      /// @brief Gives the area of @p image's map at the location in its place, if it has one.
      void HitImageMap(HTMLImageElement &image, const layout::BoxFragment &fragment,
                       LayoutPoint location) noexcept
      {
        RefPtr<HTMLMapElement> map = ShareRefPtr(image.AssociatedMapElement());
        if (!map)
        {
          return;
        }
        const auto &content = fragment.ContentBoxRect;
        auto point = _space.Location.Point() - ToLayoutSize(location) - ToLayoutSize(content.Location());
        point.Scale(1 / fragment.GeneratingBox->Style().UsedZoom());
        if (map->MapMouseEvent(point, content.Size(), *_result))
        {
          _result->SetInnerNonSharedNode(&image);
        }
      }

#pragma endregion

#pragma region SVG

      /// @brief Looks in the outermost `<svg>` @p fragment, at @p location.
      bool HitSVG(const layout::BoxFragment &fragment, LayoutPoint location) noexcept
      {
        const auto &svg = fragment.SVG->Content;
        auto point = _space.Location.TransformedPoint() - ToSizeF(PointF(location));
        auto clips = css::computed::IsNonVisibleOverflow(fragment.GeneratingBox->Style().OverflowX());
        auto toContent = svg.Transform.Inverse();
        if (svg.HasEmptyViewBox || !toContent || (clips && !Covers(RectF(fragment.ContentBoxRect), point)))
        {
          return false;
        }
        auto toBox = AffineTransform {};
        toBox.Translate(PointF(location));
        return HitSVGChildren(svg, toContent->MapPoint(point), toBox * svg.Transform);
      }

      /// @brief Looks in what's in @p fragment, in whose user space, which @p toSpace takes to the current
      /// one, the location is @p point.
      bool HitSVGChildren(const layout::SVGFragment &fragment, PointF point,
                          const AffineTransform &toSpace) noexcept
      {
        return std::ranges::any_of(fragment.Children | std::views::reverse,
                                   [&](const layout::SVGFragment &child)
                                   { return HitSVGFragment(child, point, toSpace); });
      }

      bool AddSVG(const layout::Box &box, PointF point) noexcept
      {
        return Add(box, LayoutPoint(point), LayoutRect {});
      }

      /// @brief Looks at @p fragment and in it. The location is @p pointInParent in its parent's user space.
      bool HitSVGFragment(const layout::SVGFragment &fragment, PointF pointInParent,
                          const AffineTransform &parentToSpace) noexcept
      {
        const auto &box = *fragment.GeneratingBox;
        const auto &style = box.Style();
        if (fragment.Type == layout::SVGFragmentType::Hidden || fragment.HasEmptyViewBox)
        {
          return false;
        }
        if (fragment.Type == layout::SVGFragmentType::Viewport
            && css::computed::IsNonVisibleOverflow(style.OverflowX()))
        {
          auto toViewport = fragment.ViewportTransform.Inverse();
          if (!toViewport || !Covers(fragment.Viewport, toViewport->MapPoint(pointInParent)))
          {
            return false;
          }
        }
        auto fromParent = fragment.Transform.Inverse();
        if (!fromParent)
        {
          return false;
        }
        auto point = fromParent->MapPoint(pointInParent);
        if (fragment.ClipShape && !fragment.ClipShape->Path.Contains(point, fragment.ClipShape->WindRule))
        {
          return false;
        }
        if (const auto *clipPath = fragment.References ? fragment.References->Effects.ClipPath : nullptr)
        {
          auto effectBox = layout::SVGEffectBoxOf(fragment);
          if (layout::HasSVGEffectIn(*clipPath, effectBox) && !IsInClipPath(*clipPath, effectBox, point))
          {
            return false;
          }
        }
        auto toSpace = parentToSpace * fragment.Transform;
        auto rulesFor = [&](PointerEventsHitTestingTargetType type)
        {
          return PointerEventsHitRules(type, _request, css::used::PointerEvents(style));
        };
        switch (fragment.Type)
        {
          case layout::SVGFragmentType::Shape:
            return IsShapeHit(fragment, rulesFor(PointerEventsHitTestingTargetType::SVGPath), point)
                   && AddSVG(box, point);
          case layout::SVGFragmentType::Image:
          {
            auto rules = rulesFor(PointerEventsHitTestingTargetType::SVGImage);
            return (IsVisible(style) || !rules.RequireVisible) && rules.CanHitFill
                   && fragment.ObjectBoundingBox && Covers(*fragment.ObjectBoundingBox, point)
                   && AddSVG(box, point);
          }
          case layout::SVGFragmentType::Text:
            return HitSVGText(fragment, rulesFor(PointerEventsHitTestingTargetType::SVGText), point);
          case layout::SVGFragmentType::ForeignObject: return HitForeignContent(fragment, point, toSpace);
          default:                                     break;
        }
        if (HitSVGChildren(fragment, point, toSpace))
        {
          return true;
        }
        auto canHitBox = _request.GetType().contains(HitTestRequest::Type::AccessibilityHitTest)
                         || style.PointerEvents() == css::computed::PointerEvents::BoundingBox;
        return canHitBox && fragment.ObjectBoundingBox && Covers(*fragment.ObjectBoundingBox, point)
               && AddSVG(box, point);
      }

      KRYS_NODISCARD bool IsShapeHit(const layout::SVGFragment &fragment, const PointerEventsHitRules &rules,
                                     PointF point) const noexcept
      {
        const auto &style = fragment.GeneratingBox->Style();
        const auto *element =
          DynamicDowncast<SVGElement>(_scope.Tree->GeneratingElement(*fragment.GeneratingBox));
        if (!element || fragment.Shape.Type == layout::SVGShapeType::None
            || (!IsVisible(style) && rules.RequireVisible))
        {
          return false;
        }
        return (rules.CanHitStroke && (!style.Stroke().IsNone() || !rules.RequireStroke)
                && IsPointInSVGStroke(fragment, *element, point, rules.RequireStroke))
               || (rules.CanHitFill && (!style.Fill().IsNone() || !rules.RequireFill)
                   && IsPointInSVGFill(fragment, *element, point))
               || (rules.CanHitBoundingBox && fragment.ObjectBoundingBox
                   && Covers(*fragment.ObjectBoundingBox, point));
      }

      /// @brief Looks at the characters of the `<text>` @p fragment, from the last, which is over the others.
      bool HitSVGText(const layout::SVGFragment &fragment, const PointerEventsHitRules &rules,
                      PointF point) noexcept
      {
        const auto *text = fragment.TextPart.Text;
        if (!text)
        {
          return false;
        }
        for (const auto &run : text->Runs | std::views::reverse)
        {
          const auto &item = text->FragmentOf(run);
          const auto &style = item.GeneratingBox->Style();
          auto isPainted = (rules.CanHitStroke && (!style.Stroke().IsNone() || !rules.RequireStroke))
                           || (rules.CanHitFill && (!style.Fill().IsNone() || !rules.RequireFill));
          if (!isPainted || (!IsVisible(style) && rules.RequireVisible)
              || (run.Clip && !Covers(*run.Clip, point)))
          {
            continue;
          }
          const auto &metrics = item.Style().MetricsOfPrimaryFont();
          for (const auto &character : run.Characters | std::views::reverse)
          {
            auto toRun = text->TransformOf(run, character).Inverse();
            auto cell =
              RectF(character.Left, -metrics.Ascent, character.Width, metrics.Ascent + metrics.Descent);
            if (character.IsHidden || !toRun || !Covers(cell, toRun->MapPoint(point)))
            {
              continue;
            }
            if (AddSVG(*item.GeneratingBox, point))
            {
              return true;
            }
            break;
          }
        }
        return false;
      }

      /// @brief Looks in the boxes that the `<foreignObject>` @p fragment holds, which aren't part of the 3D
      /// rendering context it's in.
      bool HitForeignContent(const layout::SVGFragment &fragment, PointF point,
                             const AffineTransform &toSpace) noexcept
      {
        if (!fragment.ForeignContent
            || (css::computed::IsNonVisibleOverflow(fragment.GeneratingBox->Style().OverflowX())
                && !Covers(fragment.Viewport, point)))
        {
          return false;
        }
        auto outer = _space;
        auto outerPlane = _planeLocation;
        auto outerScope = _scope;
        auto restore = MakeScopeExit(
          [&]
          {
            _space = outer;
            _planeLocation = outerPlane;
            _scope = outerScope;
          });
        if (!EnterSpace(TransformationMatrix(toSpace), false))
        {
          return false;
        }
        auto viewport = _scope.Viewport;
        viewport.MoveBy(-LayoutPoint(fragment.Viewport.Location()));
        _scope.OuterClips = nullptr;
        auto stuck =
          WithStuckFragments(*_scope.Tree, *fragment.ForeignContent, *_scope.ScrollStates, viewport);
        const auto &root = stuck ? *stuck : *fragment.ForeignContent;
        auto motionPaths = HashMap<const layout::BoxFragment *, MotionPathData> {};
        FragmentAncestors ancestors;
        ancestors.push_back({&root, {}});
        CollectMotionPaths(ancestors, motionPaths, 1.f);
        _scope.MotionPaths = &motionPaths;
        const auto &content = root.Children.front();
        return HitStackingContext(content, content.BorderBoxRect.Location()
                                             + ToLayoutSize(LayoutPoint(fragment.Viewport.Location())));
      }

#pragma endregion
    };

    /// @brief The nearest link at or above @p node in the composed tree.
    KRYS_NODISCARD Element *LinkAround(Node &node) noexcept
    {
      for (auto *current = &node; current; current = current->ParentInComposedTree())
      {
        if (auto *element = DynamicDowncast<Element>(*current); element && css::IsLink(*element))
        {
          return element;
        }
      }
      return nullptr;
    }

    /// @brief If @p result is on a text field or its text, but not a button in it, puts it on its text.
    void MoveToText(HitTestResult &result, const FragmentPlacement &placement,
                    const FragmentPaintScope &scope, PointF pointInView) noexcept
    {
      auto &node = *result.InnerNode();
      auto *control = DynamicDowncast<HTMLElement>(&node);
      if (!Is<HTMLInputElement>(control) && !Is<HTMLTextAreaElement>(control))
      {
        control = DynamicDowncast<HTMLElement>(dom::TreeTraversal::ShadowHost(node));
      }
      RefPtr<HTMLElement> text;
      if (auto *input = DynamicDowncast<HTMLInputElement>(control); input && input->IsTextField())
      {
        auto inner = input->InnerTextElement();
        if (&node == input || &node == input->ContainerElement()
            || (inner && dom::TreeQueries::IsInclusiveDescendant(node, *inner)))
        {
          text = inner;
        }
      }
      else if (auto *area = DynamicDowncast<HTMLTextAreaElement>(control))
      {
        auto inner = area->InnerTextElement();
        if (&node == area || &node == inner.get())
        {
          text = inner;
        }
      }
      auto fragments = text ? placement.FragmentsOf(*text) : Span<const PlacedFragment> {};
      if (fragments.empty())
      {
        return;
      }
      const auto &placed = fragments.front();
      auto point = placement.FromView(placed, pointInView);
      if (!point)
      {
        return;
      }
      result.SetInnerNode(text.get());
      result.SetInnerNonSharedNode(text.get());
      result.SetLocalPoint(LayoutPoint(*point - ToSizeF(placed.Rect.Location()))
                           + FragmentScrollOffset(*placed.Fragment->GeneratingBox, scope));
    }
  }

  bool HitTestFragmentTree(const layout::BoxTree &tree, const layout::BoxFragment &laidOut,
                           const FragmentScrollStates &scrollStates, const FragmentPlacement &placement,
                           const HitTestRequest &request, const HitTestLocation &location, PointF pointInView,
                           HitTestResult &result) noexcept
  {
    auto stuck = WithStuckFragments(tree, laidOut, scrollStates);
    const auto &root = stuck ? *stuck : laidOut;
    auto motionPaths = HashMap<const layout::BoxFragment *, MotionPathData> {};
    FragmentAncestors ancestors;
    ancestors.push_back({&root, {}});
    CollectMotionPaths(ancestors, motionPaths, 1.f);
    auto scope = FragmentPaintScope {.Viewport = root.BorderBoxRect,
                                     .Tree = &tree,
                                     .ScrollStates = &scrollStates,
                                     .Effects = root.RareData().BoxEffects.get(),
                                     .View = ViewRect(root),
                                     .MotionPaths = &motionPaths};
    // Where it's painted: in the view, which is scrolled.
    auto inView = HitTestLocation(location, -FragmentScrollOffset(*root.GeneratingBox, scope));
    auto isInViewport = inView.Intersects(root.BorderBoxRect);
    auto stops = (isInViewport || request.IgnoreClipping())
                 && FragmentHitTester(request, inView, result, scope).HitTree(root);
    // A pointer outside every box still gets its events, as does one that left the view while it's down.
    if (auto *rootElement = stops ? nullptr : tree.GetDocument().DocumentElement().get();
        rootElement && (isInViewport || request.Active() || request.Release()))
    {
      if (!result.InnerNode())
      {
        result.SetInnerNode(rootElement);
        result.SetInnerNonSharedNode(rootElement);
        result.SetLocalPoint(location.Point());
      }
      if (isInViewport)
      {
        result.AddNodeToListBasedTestResult(rootElement, request, inView, root.BorderBoxRect);
      }
      stops = true;
    }
    if (!result.InnerNode())
    {
      return stops;
    }
    // An option has no box of its own in a list box, which draws them.
    if (auto *select = DynamicDowncast<HTMLSelectElement>(*result.InnerNode());
        select && !result.GetScrollbar())
    {
      auto rows = ListBoxRows::Of(placement, *select);
      auto index = rows ? rows->IndexAt(result.LocalPoint()) : -1;
      if (index >= 0)
      {
        auto *option = select->ListItems()[static_cast<size_t>(index)].get();
        result.SetInnerNode(option);
        result.SetInnerNonSharedNode(option);
      }
    }
    if (!result.GetScrollbar())
    {
      MoveToText(result, placement, scope, pointInView);
    }
    if (!result.UrlElement())
    {
      result.SetUrlElement(LinkAround(*result.InnerNode()));
    }
    return stops;
  }
}
