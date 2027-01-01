#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/UI/Used/PointerEvents.hpp"
#include "Krystal.Web/DOM/Collections/StaticNodeList.hpp"
#include "Krystal.Web/DOM/Mixins/NonElementParentNode.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Geometry/DOMMatrix2DInit.hpp"
#include "Krystal.Web/Geometry/DOMRectReadOnly.hpp"
#include "Krystal.Web/Graphics/Images/ImageNaturalDimensions.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/SVGGeometry.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResource.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGRoot.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGViewportContainer.hpp"
#include "Krystal.Web/SVG/Animation/SMILTimeContainer.hpp"
#include "Krystal.Web/SVG/DocumentExtensions.hpp"
#include "Krystal.Web/SVG/Elements/SVGForeignObjectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGImageElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTextContentElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGUseElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGViewElement.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGAngle.hpp"
#include "Krystal.Web/SVG/SVGLength.hpp"
#include "Krystal.Web/SVG/SVGMatrix.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include "Krystal.Web/SVG/SVGNumber.hpp"
#include "Krystal.Web/SVG/SVGRect.hpp"
#include "Krystal.Web/SVG/SVGTransform.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web
{
  namespace
  {
    constexpr EnumSet<layout::LayoutOptions> SvgElementQueryLayoutOptions {
      layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible,
      layout::LayoutOptions::TreatContentVisibilityAutoAsVisible};

    // Whether a graphics element's region is to intersect the rectangle or lie within it.
    enum class SVGRegionTest : bool
    {
      Intersects,
      IsEnclosed,
    };

    // A graphics element that isn't a container: a shape, text, an image or a foreign object.
    KRYS_NODISCARD bool IsNonContainerGraphicsElement(const SVGElement &element) noexcept
    {
      return Is<SVGGeometryElement>(element) || Is<SVGTextContentElement>(element)
             || Is<SVGImageElement>(element) || Is<SVGForeignObjectElement>(element);
    }

    KRYS_NODISCARD bool IsSvgOrGElement(const SVGElement &element) noexcept
    {
      return Is<SVGSvgElement>(element) || Is<SVGGElement>(element);
    }

    // Whether @p element's region sensitive to hit detection, in @p ancestor's user space, passes @p test
    // against @p rect. The region is taken as the element's painted bounds, and as nothing when its
    // pointer-events is none.
    KRYS_NODISCARD bool RegionPasses(const SVGElement &element, const SVGSvgElement &ancestor,
                                     const RectF &rect, SVGRegionTest test) noexcept
    {
      const auto *style = RenderedStyleOf(element);
      if (!style || css::used::PointerEvents(*style) == css::computed::PointerEvents::None)
      {
        return false;
      }
      AffineTransform toAncestor;
      if (const auto *placement = painting::PlacementOf(element))
      {
        const auto *fragment = painting::SVGFragmentOf(*placement, element);
        if (!fragment)
        {
          return false;
        }
        for (const Element *current = &element; current && current != &ancestor;
             current = dom::TreeTraversal::ParentOrShadowHostElement(*current))
        {
          if (const auto *around = painting::SVGFragmentOf(*placement, *current))
          {
            toAncestor = AffineTransform(around->Transform).Multiply(toAncestor);
          }
        }
        auto region = toAncestor.MapRect(layout::SVGStrokeBoundingBox(*fragment));
        return test == SVGRegionTest::Intersects ? rect.InclusivelyIntersects(region) : rect.Contains(region);
      }
      const auto *renderer = element.Renderer();
      for (const auto *current = renderer; current && current != ancestor.Renderer();
           current = current->Parent())
      {
        toAncestor = AffineTransform(current->LocalToParentTransform()).Multiply(toAncestor);
      }
      auto region =
        toAncestor.MapRect(renderer->RepaintRectInLocalCoordinates(RepaintRectCalculation::Accurate));
      return test == SVGRegionTest::Intersects ? rect.InclusivelyIntersects(region) : rect.Contains(region);
    }

    // Finds the intersecting or enclosed descendants of @p element with @p rect in @p ancestor's user space.
    // @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__getIntersectionList
    void FindSVGRegionDescendants(const ContainerNode &element, const SVGSvgElement &ancestor,
                                  const RectF &rect, SVGRegionTest test,
                                  List<Ref<SVGElement>> &result) noexcept
    {
      for (auto *node = element.FirstChild(); node; node = node->NextSibling())
      {
        // A child that isn't displayed (display: none, or failing conditional processing or a <switch>
        // branch) has no renderer, and nor do its descendants.
        auto *child = DynamicDowncast<SVGElement>(*node);
        if (!child || !RenderedStyleOf(*child))
        {
          continue;
        }
        if (IsSvgOrGElement(*child))
        {
          FindSVGRegionDescendants(*child, ancestor, rect, test, result);
        }
        else if (auto *use = DynamicDowncast<SVGUseElement>(*child))
        {
          // Only the <use> itself is found, for the elements in its shadow tree.
          List<Ref<SVGElement>> descendants;
          if (auto *root = use->UserAgentShadowRoot())
          {
            FindSVGRegionDescendants(*root, ancestor, rect, test, descendants);
          }
          if (!descendants.empty())
          {
            result.push_back(ShareRef(*use));
          }
        }
        else if (IsNonContainerGraphicsElement(*child) && RegionPasses(*child, ancestor, rect, test))
        {
          result.push_back(ShareRef(*child));
        }
      }
    }

    // Finds the non-container graphics elements within @p element.
    // @see https://svgwg.org/svg2-draft/struct.html#__svg__SVGSVGElement__checkIntersection
    void FindNonContainerGraphicsElements(SVGElement &element, List<Ref<SVGElement>> &result) noexcept
    {
      if (IsSvgOrGElement(element))
      {
        for (auto *node = element.FirstChild(); node; node = node->NextSibling())
        {
          if (auto *child = DynamicDowncast<SVGElement>(*node))
          {
            FindNonContainerGraphicsElements(*child, result);
          }
        }
      }
      else if (Is<SVGGraphicsElement>(element))
      {
        result.push_back(ShareRef(element));
      }
    }

    KRYS_NODISCARD List<Ref<SVGElement>> SVGRegionDescendants(SVGSvgElement &svg, const DOMRectReadOnly &rect,
                                                              SVGRegionTest test) noexcept
    {
      (void)svg.NodeDocument().UpdateLayoutIgnorePendingStylesheets(SvgElementQueryLayoutOptions, &svg);
      List<Ref<SVGElement>> descendants;
      if (RenderedStyleOf(svg))
      {
        FindSVGRegionDescendants(svg, svg, rect.ToRectF(), test, descendants);
      }
      return descendants;
    }

    KRYS_NODISCARD Ref<NodeList> SVGRegionList(SVGSvgElement &svg, const DOMRectReadOnly &rect,
                                               SVGElement *referenceElement, SVGRegionTest test) noexcept
    {
      // 1. Let descendants be [...] the result of finding the intersecting (enclosed) descendants of the
      //    current svg element with rectangle rect in the current svg element's coordinate system.
      auto descendants = SVGRegionDescendants(svg, rect, test);
      // 2. If referenceElement is not null, then remove from descendants any element that does not have
      //    referenceElement as an ancestor.
      dom::SmallNodeList elements;
      for (auto &element : descendants)
      {
        if (!referenceElement || dom::TreeQueries::IsDescendant(*element, *referenceElement))
        {
          elements.push_back(element);
        }
      }
      // 3. Return a static NodeList that contains all of the elements in descendants.
      return AdoptRef(*new StaticNodeList(krys::move(elements)));
    }

    KRYS_NODISCARD bool CheckSVGRegion(SVGSvgElement &svg, SVGElement &element, const DOMRectReadOnly &rect,
                                       SVGRegionTest test) noexcept
    {
      // 1. Let descendants be [...] the result of finding the intersecting (enclosed) descendants of the
      //    current svg element with rectangle rect in the current svg element's coordinate system.
      auto descendants = SVGRegionDescendants(svg, rect, test);
      // 2. Let elements be the result of finding the non-container graphics elements within element.
      List<Ref<SVGElement>> elements;
      FindNonContainerGraphicsElements(element, elements);
      // 3. If elements is empty, then return false.
      // 4. If any element in elements is not also in descendants, then return false.
      // 5. Return true.
      return !elements.empty()
             && std::ranges::all_of(elements,
                                    [&](const Ref<SVGElement> &graphics)
                                    {
                                      return std::ranges::any_of(descendants,
                                                                 [&](const Ref<SVGElement> &found)
                                                                 { return found.get() == graphics.get(); });
                                    });
    }
  }

  SVGSvgElement::SVGSvgElement(Document &document) noexcept
      : SVGGraphicsElement(document, CreateUnique<PropertyRegistry>(*this), svg::ElementInterface::Svg),
        SVGFitToViewBox(this), _x(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal)),
        _y(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical)),
        _width(SVGAnimatedLength::Create(this, svg::LengthDirection::Horizontal, u8"100%")),
        _height(SVGAnimatedLength::Create(this, svg::LengthDirection::Vertical, u8"100%")),
        _currentTranslate(SVGPoint::Create()), _timeContainer(svg::SMILTimeContainer::Create(*this))
  {
    static bool registered = false;
    if (!registered) KRYS_UNLIKELY
    {
      registered = true;
      PropertyRegistry::RegisterProperty<&SVGSvgElement::_x>(SVGNames::XAttr());
      PropertyRegistry::RegisterProperty<&SVGSvgElement::_y>(SVGNames::YAttr());
      PropertyRegistry::RegisterProperty<&SVGSvgElement::_width>(SVGNames::WidthAttr());
      PropertyRegistry::RegisterProperty<&SVGSvgElement::_height>(SVGNames::HeightAttr());
    }

    // Out of a tree, the element is outermost.
    _currentTranslate->Attach(this, svg::PropertyAccess::ReadWrite);
    document.RegisterForDocumentSuspensionCallbacks(*this);
  }

  SVGSvgElement::~SVGSvgElement() noexcept
  {
    auto &document = NodeDocument();
    document.UnregisterForDocumentSuspensionCallbacks(*this);
    if (auto *extensions = document.SVGExtensionsIfExists())
    {
      extensions->RemoveTimeContainer(*this);
    }
    _currentTranslate->Detach();
  }

#pragma region SVGSVGElement

  Frame *SVGSvgElement::FrameForCurrentScale() const noexcept
  {
    // The magnification is the page zoom of a standalone SVG document; an <svg> in another document is
    // magnified with it.
    if (!IsConnected() || !IsOutermostSVGSVGElement() || NodeDocument().DocumentElement().get() != this)
    {
      return nullptr;
    }
    return NodeDocument().Frame();
  }

  float SVGSvgElement::CurrentScale() const noexcept
  {
    // 1. If the current svg element is not the outermost svg element, then return 1.
    // 2. Let [a b c d e f] be the 2x3 matrix that represents the document's magnification and panning
    //    transform.
    // 3. Return a.
    auto *frame = FrameForCurrentScale();
    return frame ? frame->PageZoomFactor() : 1;
  }

  void SVGSvgElement::SetCurrentScale(float scale) noexcept
  {
    krys_debug_assert(std::isfinite(scale));
    // 1. If the current svg element is not the outermost svg element, then return.
    // 2. Let scale be the value being assigned to currentScale.
    // 3. Let [a b c d e f] be the 2x3 matrix that represents the document's magnification and panning
    //    transform.
    // 4. Set the document's magnification and panning transform to [scale 0 0 scale e f].
    if (auto *frame = FrameForCurrentScale())
    {
      frame->SetPageZoomFactor(scale);
    }
  }

  Ref<NodeList> SVGSvgElement::GetIntersectionList(const DOMRectReadOnly &rect,
                                                   SVGElement *referenceElement) noexcept
  {
    return SVGRegionList(*this, rect, referenceElement, SVGRegionTest::Intersects);
  }

  Ref<NodeList> SVGSvgElement::GetEnclosureList(const DOMRectReadOnly &rect,
                                                SVGElement *referenceElement) noexcept
  {
    return SVGRegionList(*this, rect, referenceElement, SVGRegionTest::IsEnclosed);
  }

  bool SVGSvgElement::CheckIntersection(SVGElement &element, const DOMRectReadOnly &rect) noexcept
  {
    return CheckSVGRegion(*this, element, rect, SVGRegionTest::Intersects);
  }

  bool SVGSvgElement::CheckEnclosure(SVGElement &element, const DOMRectReadOnly &rect) noexcept
  {
    return CheckSVGRegion(*this, element, rect, SVGRegionTest::IsEnclosed);
  }

  void SVGSvgElement::DeselectAll() noexcept
  {
    if (NodeDocument().Frame())
    {
      NodeDocument().Selection().Clear();
    }
  }

  Ref<SVGNumber> SVGSvgElement::CreateSVGNumber() noexcept
  {
    return SVGNumber::Create();
  }

  Ref<SVGLength> SVGSvgElement::CreateSVGLength() noexcept
  {
    return SVGLength::Create();
  }

  Ref<SVGAngle> SVGSvgElement::CreateSVGAngle() noexcept
  {
    return SVGAngle::Create();
  }

  Ref<SVGPoint> SVGSvgElement::CreateSVGPoint() noexcept
  {
    return SVGPoint::Create();
  }

  Ref<SVGMatrix> SVGSvgElement::CreateSVGMatrix() noexcept
  {
    return SVGMatrix::Create();
  }

  Ref<SVGRect> SVGSvgElement::CreateSVGRect() noexcept
  {
    return SVGRect::Create();
  }

  Ref<SVGTransform> SVGSvgElement::CreateSVGTransform() noexcept
  {
    return SVGTransform::Create(svg::TransformType::Matrix);
  }

  Ref<SVGTransform> SVGSvgElement::CreateSVGTransformFromMatrix(DOMMatrix2DInit matrix) noexcept
  {
    // Members that aren't given keep the identity's values.
    AffineTransform transform;
    transform.SetA(matrix.A.value_or(1));
    transform.SetB(matrix.B.value_or(0));
    transform.SetC(matrix.C.value_or(0));
    transform.SetD(matrix.D.value_or(1));
    transform.SetE(matrix.E.value_or(0));
    transform.SetF(matrix.F.value_or(0));
    return SVGTransform::Create(transform);
  }

  RefPtr<Element> SVGSvgElement::GetElementById(DOMStringView id) noexcept
  {
    return dom::mixins::NonElementParentNode::GetElementById(*this, id);
  }

#pragma endregion

#pragma region SVG Animations

  void SVGSvgElement::PauseAnimations() noexcept
  {
    Ref timeContainer = _timeContainer;
    if (!timeContainer->IsPaused())
    {
      timeContainer->Pause();
    }
  }

  void SVGSvgElement::UnpauseAnimations() noexcept
  {
    Ref timeContainer = _timeContainer;
    if (timeContainer->IsPaused())
    {
      timeContainer->Resume();
    }
  }

  bool SVGSvgElement::AnimationsPaused() const noexcept
  {
    return _timeContainer->IsPaused();
  }

  float SVGSvgElement::GetCurrentTime() const noexcept
  {
    return static_cast<float>(_timeContainer->Elapsed().Value());
  }

  void SVGSvgElement::SetCurrentTime(float seconds) noexcept
  {
    krys_debug_assert(std::isfinite(seconds));
    _timeContainer->SetElapsed(std::max(seconds, 0.0f));
  }

  bool SVGSvgElement::HasActiveAnimation() const noexcept
  {
    return _timeContainer->IsActive();
  }

  void SVGSvgElement::PrepareForDocumentSuspension() noexcept
  {
    PauseAnimations();
  }

  void SVGSvgElement::ResumeFromDocumentSuspension() noexcept
  {
    UnpauseAnimations();
  }

#pragma endregion

#pragma region Current translate

  void SVGSvgElement::SetCurrentTranslate(const PointF &translation) noexcept
  {
    if (_currentTranslate->Value() == translation)
    {
      return;
    }
    _currentTranslate->SetValue(translation);
    CurrentTranslateDidChange();
  }

  void SVGSvgElement::CommitPropertyChange(svg::Property *property) noexcept
  {
    // Assigning to the current translate point object pans the <svg>.
    if (property == _currentTranslate.get())
    {
      CurrentTranslateDidChange();
      return;
    }
    SVGGraphicsElement::CommitPropertyChange(property);
  }

  void SVGSvgElement::UpdateCurrentTranslateAccess() noexcept
  {
    if (IsOutermostSVGSVGElement())
    {
      _currentTranslate->Reattach(this, svg::PropertyAccess::ReadWrite);
      return;
    }
    // Whenever an svg element is no longer outermost svg element, the x and y components of its current
    // translate point object must be set to 0.
    _currentTranslate->Reattach(this, svg::PropertyAccess::ReadOnly);
    SetCurrentTranslate({});
  }

  void SVGSvgElement::CurrentTranslateDidChange() noexcept
  {
    if (!BoxStyle())
    {
      return;
    }
    UpdateSVGRendererForElementChange();
    if (ParentNode() == &NodeDocument())
    {
      if (auto *view = NodeDocument().GetRenderView())
      {
        view->Repaint();
      }
    }
  }

#pragma endregion

#pragma region Viewport

  bool SVGSvgElement::HasIntrinsicWidth() const noexcept
  {
    return !Width().IsPercentage();
  }

  bool SVGSvgElement::HasIntrinsicHeight() const noexcept
  {
    return !Height().IsPercentage();
  }

  float SVGSvgElement::IntrinsicWidth() const noexcept
  {
    return HasIntrinsicWidth() ? Width().Value(svg::LengthContext(this)) : 0;
  }

  float SVGSvgElement::IntrinsicHeight() const noexcept
  {
    return HasIntrinsicHeight() ? Height().Value(svg::LengthContext(this)) : 0;
  }

  ImageNaturalDimensions SVGSvgElement::NaturalDimensions() const noexcept
  {
    auto dimensions = ImageNaturalDimensions {};
    if (HasIntrinsicWidth())
    {
      dimensions.Width = IntrinsicWidth();
    }
    if (HasIntrinsicHeight())
    {
      dimensions.Height = IntrinsicHeight();
    }
    auto size = SizeF(dimensions.Width.value_or(0), dimensions.Height.value_or(0));
    dimensions.Ratio = size.IsEmpty() ? CurrentViewBoxRect().Size() : size;
    return dimensions;
  }

  SizeF SVGSvgElement::CurrentViewportSizeExcludingZoom() const noexcept
  {
    // The laid out viewport, if there's one with a size; else the intrinsic size, if both are intrinsic.
    SizeF size;
    const auto *placement = painting::PlacementOf(*this);
    if (const auto *fragment = placement ? painting::SVGFragmentOf(*placement, *this) : nullptr)
    {
      size = fragment->Type == layout::SVGFragmentType::Root
               ? SizeF(placement->FragmentsOf(*this).front().Fragment->ContentBoxRect.Size())
                   / fragment->GeneratingBox->Style().UsedZoom()
               : fragment->Viewport.Size();
    }
    else if (auto *root = DynamicDowncast<LegacyRenderSVGRoot>(Renderer()))
    {
      size = SizeF(root->ContentBoxRect().Size()) / root->Style().UsedZoom();
    }
    else if (auto *container = DynamicDowncast<LegacyRenderSVGViewportContainer>(Renderer()))
    {
      size = container->Viewport().Size();
    }
    if (!size.IsEmpty())
    {
      return size;
    }
    if (!HasIntrinsicWidth() || !HasIntrinsicHeight())
    {
      return {};
    }
    return {IntrinsicWidth(), IntrinsicHeight()};
  }

  RectF SVGSvgElement::CurrentViewBoxRect() const noexcept
  {
    if (_currentView && _currentView->ViewBox)
    {
      return *_currentView->ViewBox;
    }
    if (auto viewBox = ViewBox(); !viewBox.IsEmpty())
    {
      return viewBox;
    }
    // The root of an SVG image without a view box scales its intrinsic size to the image's.
    if (svg::IsInSVGImage(this) && NodeDocument().DocumentElement().get() == this && RenderedStyleOf(*this))
    {
      return {0, 0, IntrinsicWidth(), IntrinsicHeight()};
    }
    return {};
  }

  AffineTransform SVGSvgElement::ViewBoxToViewTransform(float viewWidth, float viewHeight) const noexcept
  {
    // The current view's preserveAspectRatio overrides the element's, and its transform comes after.
    const auto &viewPreserveAspectRatio = _currentView && _currentView->PreserveAspectRatio
                                            ? *_currentView->PreserveAspectRatio
                                            : PreserveAspectRatio();
    const auto &preserveAspectRatio =
      _imagePreserveAspectRatio ? *_imagePreserveAspectRatio : viewPreserveAspectRatio;
    auto transform = preserveAspectRatio.ViewBoxTransform(CurrentViewBoxRect(), {viewWidth, viewHeight});
    if (_currentView && _currentView->Transform)
    {
      transform *= *_currentView->Transform;
    }
    return transform;
  }

  void SVGSvgElement::SetImagePreserveAspectRatio(
    const Maybe<svg::PreserveAspectRatio> &preserveAspectRatio) noexcept
  {
    if (_imagePreserveAspectRatio == preserveAspectRatio)
    {
      return;
    }
    _imagePreserveAspectRatio = preserveAspectRatio;
    if (auto *renderer = Renderer())
    {
      LegacyRenderSVGResource::MarkForLayoutAndParentResourceInvalidation(*renderer);
    }
    if (BoxStyle())
    {
      MarkForLayout(dom::LayoutMark::NeedsLayout);
    }
  }

  AffineTransform SVGSvgElement::LocalCoordinateSpaceTransform(svg::TransformScope scope) const noexcept
  {
    AffineTransform viewBoxTransform;
    if (!HasEmptyViewBox())
    {
      auto size = CurrentViewportSizeExcludingZoom();
      viewBoxTransform = ViewBoxToViewTransform(size.Width(), size.Height());
    }

    // An inner <svg> places its viewport at (x, y) in its parent's user space. The outermost one, for the
    // screen, maps its viewport to the document's: where its box is, without the zoom (which CSS
    // coordinates include) and the scroll position.
    AffineTransform transform;
    if (!IsOutermostSVGSVGElement())
    {
      svg::LengthContext lengthContext(this);
      transform.Translate(X().Value(lengthContext), Y().Value(lengthContext));
    }
    else if (const auto *placement =
               scope == svg::TransformScope::Screen ? painting::PlacementOf(*this) : nullptr)
    {
      if (const auto *fragment = painting::SVGFragmentOf(*placement, *this))
      {
        // FIXME: The box's CSS transforms aren't taken into account.
        const auto &placed = placement->FragmentsOf(*this).front();
        auto origin = fragment->Transform.MapPoint(PointF {}) + ToSizeF(placed.Rect.Location());
        auto location = placement->ToView(placed, RectF(origin, SizeF {})).P1();
        location.Scale(1 / fragment->GeneratingBox->Style().UsedZoom());
        transform.Translate(location.X() - viewBoxTransform.E(), location.Y() - viewBoxTransform.F());
      }
    }
    else if (scope == svg::TransformScope::Screen)
    {
      if (auto *renderer = Renderer())
      {
        PointF location;
        float unzoom = 1;
        if (auto *root = DynamicDowncast<LegacyRenderSVGRoot>(*renderer))
        {
          // The root's local-to-border-box transform includes the view box's translation, taken off below.
          location = root->LocalToBorderBoxTransform().MapPoint(location);
          unzoom = 1 / renderer->Style().UsedZoom();
        }
        // FIXME: The box's CSS transforms aren't taken into account.
        location = renderer->LocalToAbsolute(location, MapCoordinatesMode::UseTransforms);
        location.Scale(unzoom);
        transform.Translate(location.X() - viewBoxTransform.E(), location.Y() - viewBoxTransform.F());
        if (auto *view = NodeDocument().View())
        {
          auto scrollPosition = view->GetScrollPosition();
          scrollPosition.Scale(unzoom);
          transform.Translate(-scrollPosition);
        }
      }
    }
    return transform.Multiply(viewBoxTransform);
  }

  bool SVGSvgElement::HasTransformRelatedAttributes() const noexcept
  {
    if (SVGGraphicsElement::HasTransformRelatedAttributes())
    {
      return true;
    }
    // x, y and a view box give the viewport container a transform of its own.
    DOMStringAtom noNamespace = null;
    return HasAttributeNS(noNamespace, SVGNames::XAttr().LocalName())
           || HasAttributeNS(noNamespace, SVGNames::YAttr().LocalName())
           || (HasAttributeNS(noNamespace, SVGNames::ViewBoxAttr().LocalName()) && !HasEmptyViewBox());
  }

  bool SVGSvgElement::SelfHasRelativeLengths() const noexcept
  {
    return X().IsRelative() || Y().IsRelative() || Width().IsRelative() || Height().IsRelative()
           || HasAttributeNS(null, SVGNames::ViewBoxAttr().LocalName());
  }

#pragma endregion

#pragma region Views

  bool SVGSvgElement::ScrollToFragment(DOMStringView fragmentIdentifier) noexcept
  {
    auto *renderer = Renderer();
    bool hadCurrentView = _currentView.has_value();
    _currentView = null;

    // What's to be seen comes with when it's to be seen in any order.
    // FIXME: Its time segments should set the current time.
    while (fragmentIdentifier.starts_with(u8"t=") && fragmentIdentifier.contains(u8'&'))
    {
      fragmentIdentifier.remove_prefix(fragmentIdentifier.find(u8'&') + 1);
    }
    fragmentIdentifier = fragmentIdentifier.substr(0, fragmentIdentifier.find(u8"&t="));

    // An SVG view specification or a rectangle gives the view, or none if it's in error.
    auto isRectangle = fragmentIdentifier.starts_with(u8"xywh=");
    if (isRectangle || fragmentIdentifier.starts_with(u8"svgView("))
    {
      _currentView = isRectangle ? svg::ViewSpecification::ParseSpaceSegment(
                                     fragmentIdentifier, NaturalDimensions().SizeFor(null, null, {300, 150}))
                                 : svg::ViewSpecification::Parse(fragmentIdentifier);
      if (renderer && (hadCurrentView || _currentView))
      {
        LegacyRenderSVGResource::MarkForLayoutAndParentResourceInvalidation(*renderer);
      }
      if (BoxStyle() && (hadCurrentView || _currentView))
      {
        MarkForLayout(dom::LayoutMark::NeedsLayout);
      }
      return _currentView.has_value();
    }

    // A <view>'s id displays the document's root <svg> with the view attributes the <view> has overriding
    // the root's.
    // @see https://svgwg.org/svg2-draft/linking.html#SVGFragmentIdentifiers
    auto view = FindViewAnchor(fragmentIdentifier);
    auto *target = view ? ViewTargetElement(*view) : nullptr;
    if (!target)
    {
      // FIXME: Any other element's id should bring it into view and highlight it.
      return false;
    }
    if (auto *previous = target->_currentViewElement.get(); previous != view.get())
    {
      if (previous)
      {
        krys_debug_assert(previous->TargetElement() == target);
        previous->ResetTargetElement();
      }
      target->_currentViewElement = CreateWeakPtr(view.get());
      view->SetTargetElement(*target);
    }
    target->InheritViewAttributes(*view);
    if (auto *targetRenderer = target->Renderer())
    {
      LegacyRenderSVGResource::MarkForLayoutAndParentResourceInvalidation(*targetRenderer);
    }
    if (target->BoxStyle())
    {
      target->MarkForLayout(dom::LayoutMark::NeedsLayout);
    }
    _currentViewFragmentIdentifier = DOMString(fragmentIdentifier);
    return true;
  }

  void SVGSvgElement::ResetScrollAnchor() noexcept
  {
    if (!_currentView && _currentViewFragmentIdentifier.empty())
    {
      return;
    }
    if (!_currentViewFragmentIdentifier.empty())
    {
      auto view = FindViewAnchor(_currentViewFragmentIdentifier);
      if (auto *target = view ? ViewTargetElement(*view) : nullptr)
      {
        target->_currentView = null;
      }
      _currentViewFragmentIdentifier = {};
    }
    _currentView = null;
    if (auto *renderer = Renderer())
    {
      LegacyRenderSVGResource::MarkForLayoutAndParentResourceInvalidation(*renderer);
    }
    if (BoxStyle())
    {
      MarkForLayout(dom::LayoutMark::NeedsLayout);
    }
  }

  void SVGSvgElement::InheritViewAttributes(const SVGViewElement &view) noexcept
  {
    svg::ViewSpecification specification;
    DOMStringAtom noNamespace = null;
    if (view.HasAttributeNS(noNamespace, SVGNames::ViewBoxAttr().LocalName()))
    {
      specification.ViewBox = view.ViewBox();
    }
    if (view.HasAttributeNS(noNamespace, SVGNames::PreserveAspectRatioAttr().LocalName()))
    {
      specification.PreserveAspectRatio = view.PreserveAspectRatio();
    }
    _currentView = specification;
  }

  RefPtr<SVGViewElement> SVGSvgElement::FindViewAnchor(DOMStringView fragmentIdentifier) const noexcept
  {
    auto *anchor = DynamicDowncast<SVGElement>(NodeDocument().FindAnchor(fragmentIdentifier));
    return anchor ? ShareRefPtr(DynamicDowncast<SVGViewElement>(*anchor)) : nullptr;
  }

  SVGSvgElement *SVGSvgElement::ViewTargetElement(const SVGViewElement &view) noexcept
  {
    auto root = view.NodeDocument().DocumentElement();
    auto *svgRoot = DynamicDowncast<SVGElement>(root.get());
    return svgRoot ? DynamicDowncast<SVGSvgElement>(*svgRoot) : nullptr;
  }

#pragma endregion

#pragma region Tree and attribute changes

  void SVGSvgElement::OnInsert() noexcept
  {
    if (IsConnected())
    {
      Ref document = ShareRef(NodeDocument());
      auto &extensions = document->SVGExtensions();
      extensions.AddTimeContainer(*this);
      if (!extensions.AnimationsPaused())
      {
        UnpauseAnimations();
      }
      // The document begins its time containers once it's parsed and loaded; one inserted later begins now.
      if (!document->Parsing() && document->LoadEventFinished())
      {
        _timeContainer->Begin();
      }
    }
    SVGGraphicsElement::OnInsert();
    UpdateCurrentTranslateAccess();
  }

  void SVGSvgElement::OnRemove(bool isSubtreeRoot, ContainerNode &oldAncestor) noexcept
  {
    if (oldAncestor.IsConnected() && !IsConnected())
    {
      NodeDocument().SVGExtensions().RemoveTimeContainer(*this);
      PauseAnimations();
    }
    SVGGraphicsElement::OnRemove(isSubtreeRoot, oldAncestor);
    UpdateCurrentTranslateAccess();
  }

  void SVGSvgElement::OnAdopt(Document &oldDocument) noexcept
  {
    oldDocument.UnregisterForDocumentSuspensionCallbacks(*this);
    NodeDocument().RegisterForDocumentSuspensionCallbacks(*this);
    SVGGraphicsElement::OnAdopt(oldDocument);
  }

  void SVGSvgElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                       Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::XAttr())
    {
      _x->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string));
    }
    else if (name == SVGNames::YAttr())
    {
      _y->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string));
    }
    else if (name == SVGNames::WidthAttr())
    {
      _width->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Horizontal, string,
                                                            svg::NegativeLengths::Forbid, u8"100%"));
    }
    else if (name == SVGNames::HeightAttr())
    {
      _height->SetBaseValInternal(svg::Length::FromAttribute(svg::LengthDirection::Vertical, string,
                                                             svg::NegativeLengths::Forbid, u8"100%"));
    }
    SVGFitToViewBox::ParseAttribute(name, value);
    SVGGraphicsElement::AttributeChanged(name, oldValue, value);
  }

  void SVGSvgElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      InstanceInvalidationGuard guard(*this);
      SetPresentationalHintStyleIsDirty();
      UpdateSVGRendererForElementChange();
      return;
    }
    if (SVGFitToViewBox::IsKnownAttribute(attributeName))
    {
      if (auto *renderer = Renderer())
      {
        renderer->SetNeedsTransformUpdate();
        if (auto *root = DynamicDowncast<LegacyRenderSVGRoot>(*renderer))
        {
          root->SetNeedsLayoutIfNeededAfterIntrinsicSizeChange();
        }
      }
      UpdateSVGRendererForElementChange();
      return;
    }
    SVGGraphicsElement::SVGAttributeChanged(attributeName);
  }

#pragma endregion

#pragma region Rendering

  bool SVGSvgElement::IsReplaced(const css::ComputedStyle *) const noexcept
  {
    return IsOutermostSVGSVGElement();
  }

  bool SVGSvgElement::RendererIsNeeded(const css::ComputedStyle &style) noexcept
  {
    if (!IsValid())
    {
      return false;
    }
    // FIXME: A root <svg> with display: none should have no renderer, but the frame view and SVG images
    // expect the root's renderer.
    if (NodeDocument().DocumentElement().get() == this)
    {
      return true;
    }
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): an outermost <svg> in HTML is rendered too.
    return StyledElement::RendererIsNeeded(style);
  }

  RenderPtr<RenderElement> SVGSvgElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    if (IsOutermostSVGSVGElement())
    {
      return CreateRenderer<LegacyRenderSVGRoot>(*this, krys::move(style));
    }
    return CreateRenderer<LegacyRenderSVGViewportContainer>(*this, krys::move(style));
  }

#pragma endregion
}
