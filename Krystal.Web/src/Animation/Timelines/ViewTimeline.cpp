/*
 * Copyright (C) 2023-2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Animation/Timelines/ViewTimeline.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Animation/Timelines/AnimationTimelinesController.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Computed/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/ScrollAnimationsParsing.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/ViewTimelineInsetItem.hpp"
#include "Krystal.Web/Css/Modules/ScrollSnap/Computed/ScrollPadding.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSNumericFactory.hpp"
#include "Krystal.Web/Css/Modules/TypedOM/CSSUnitValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperDeprecatedCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValuePool.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollingConstraints.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollableArea.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderBoxModelObject.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGModelObject.hpp"
#include <utility>
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueCreation.hpp"

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD bool IsValidInset(const RefPtr<css::PrimitiveValue> &inset) noexcept
    {
      return !inset || inset->ValueId() == css::ValueId::Auto || inset->IsLength() || inset->IsPercentage();
    }
  }

  ExceptionOr<Ref<ViewTimeline>> ViewTimeline::Create(web::Document &document,
                                                      const ViewTimelineOptions &options) noexcept
  {
    auto viewTimeline = AdoptRef(*new ViewTimeline(options.Axis));

    auto specifiedInsetsOrException = viewTimeline->ValidateSpecifiedInsets(options.Inset, document);
    if (specifiedInsetsOrException.HasException())
    {
      return specifiedInsetsOrException.ReleaseException();
    }

    auto specifiedInsets = specifiedInsetsOrException.ReleaseValue();
    if (!IsValidInset(specifiedInsets.Start) || !IsValidInset(specifiedInsets.End))
    {
      return Exception {ExceptionCode::TypeError};
    }

    viewTimeline->_specifiedInsets = krys::move(specifiedInsets);
    viewTimeline->SetSubject(options.Subject.get());
    if (RefPtr subject = options.Subject)
    {
      (void)subject->NodeDocument().UpdateLayoutIgnorePendingStylesheets();
    }
    viewTimeline->CacheCurrentTime();

    return viewTimeline;
  }

  Ref<ViewTimeline> ViewTimeline::Create(const CSSOMStringAtom &name, ScrollAxis axis,
                                         const css::computed::ViewTimelineInsetItem &insets) noexcept
  {
    return AdoptRef(*new ViewTimeline(name, axis, insets));
  }

  ViewTimeline::ViewTimeline(ScrollAxis axis) noexcept
      : ScrollTimeline(null, axis), _insets(css::keywords::Auto {})
  {
  }

  ViewTimeline::ViewTimeline(const CSSOMStringAtom &name, ScrollAxis axis,
                             css::computed::ViewTimelineInsetItem insets) noexcept
      : ScrollTimeline(name, axis), _insets(krys::move(insets))
  {
  }

  auto ViewTimeline::ValidateSpecifiedInsets(const ViewTimelineInsetValue &inset,
                                             const web::Document &document) noexcept
    -> ExceptionOr<SpecifiedViewTimelineInsets>
  {
    // https://drafts.csswg.org/scroll-animations-1/#dom-viewtimeline-viewtimeline

    // FIXME: note that we use CSSKeywordish instead of CSSKeywordValue to match Chrome, issue being tracked
    // at https://github.com/w3c/csswg-drafts/issues/11477.

    // If a DOMString value is provided as an inset, parse it as a <'view-timeline-inset'> value;
    if (const auto *insetString = std::get_if<DOMString>(&inset))
    {
      if (insetString->empty())
      {
        return Exception {ExceptionCode::TypeError};
      }
      auto consumedInset =
        css::parse_property::ParseSingleViewTimelineInsetItem(*insetString, document.CssParserContext());
      if (!consumedInset)
      {
        return Exception {ExceptionCode::TypeError};
      }

      // FIXME: Keep the typed insets once ViewTimeline converts them itself.
      auto primitiveValueFor =
        [](const css::specified::ViewTimelineInset &inset) -> RefPtr<css::PrimitiveValue>
      {
        return DynamicDowncast<css::PrimitiveValue>(
          css::CreateValue(css::ValuePool::MainThreadPool(), inset));
      };
      const auto &item =
        Downcast<css::TypedValue<css::specified::ViewTimelineInsetItem>>(*consumedInset).Get();
      return SpecifiedViewTimelineInsets {primitiveValueFor(item.Start),
                                          item.End ? primitiveValueFor(*item.End) : nullptr};
    }

    auto cssPrimitiveValueForCSSNumericValue =
      [&](const RefPtr<CSSNumericValue> &numericValue) -> ExceptionOr<RefPtr<css::PrimitiveValue>>
    {
      if (const auto *insetValue = DynamicDowncast<CSSUnitValue>(numericValue.get()))
      {
        auto cssValue = insetValue->ToCSSValue();
        return DynamicDowncast<css::PrimitiveValue>(krys::move(cssValue));
      }
      return RefPtr<css::PrimitiveValue> {};
    };

    auto cssPrimitiveValueForCSSKeywordValue =
      [&](const Ref<CSSKeywordValue> &keywordValue) -> ExceptionOr<RefPtr<css::PrimitiveValue>>
    {
      if (keywordValue->Value() != u8"auto")
      {
        return Exception {ExceptionCode::TypeError};
      }
      return RefPtr<css::PrimitiveValue> {};
    };

    auto cssPrimitiveValueForIndividualInset =
      [&](const ViewTimelineIndividualInset &individualInset) -> ExceptionOr<RefPtr<css::PrimitiveValue>>
    {
      if (const auto *numericInset = std::get_if<RefPtr<CSSNumericValue>>(&individualInset))
      {
        return cssPrimitiveValueForCSSNumericValue(*numericInset);
      }
      if (const auto *stringInset = std::get_if<DOMString>(&individualInset))
      {
        return cssPrimitiveValueForCSSKeywordValue(CSSKeywordValue::RectifyKeywordish(*stringInset));
      }
      krys_debug_assert(std::holds_alternative<RefPtr<CSSKeywordValue>>(individualInset));
      return cssPrimitiveValueForCSSKeywordValue(
        CSSKeywordValue::RectifyKeywordish(std::get<RefPtr<CSSKeywordValue>>(individualInset)));
    };

    // if a sequence is provided, the first value represents the start inset and the second value represents
    // the end inset. If the sequence has only one value, it is duplicated. If it has zero values or more than
    // two values, or if it contains a CSSKeywordValue whose value is not "auto", throw a TypeError.
    const auto &insetList = std::get<List<ViewTimelineIndividualInset>>(inset);
    auto numberOfInsets = insetList.size();

    if (!numberOfInsets || numberOfInsets > 2)
    {
      return Exception {ExceptionCode::TypeError};
    }

    auto startInsetOrException = cssPrimitiveValueForIndividualInset(insetList.at(0));
    if (startInsetOrException.HasException())
    {
      return startInsetOrException.ReleaseException();
    }
    auto startInset = startInsetOrException.ReleaseValue();

    if (numberOfInsets == 1)
    {
      return SpecifiedViewTimelineInsets {startInset, startInset};
    }

    auto endInsetOrException = cssPrimitiveValueForIndividualInset(insetList.at(1));
    if (endInsetOrException.HasException())
    {
      return endInsetOrException.ReleaseException();
    }
    auto endInset = endInsetOrException.ReleaseValue();
    return SpecifiedViewTimelineInsets {startInset, endInset};
  }

  const web::Element *ViewTimeline::Subject() const noexcept
  {
    if (auto subject = _subject.GetStyleable())
    {
      return &subject->Element;
    }
    return nullptr;
  }

  void ViewTimeline::SetSubject(web::Element *subject) noexcept
  {
    if (subject)
    {
      SetSubject(style::Styleable::FromElement(*subject));
    }
    else
    {
      RemoveTimelineFromDocument(_subject.GetElement().get());
      _subject = style::WeakStyleable();
    }
  }

  void ViewTimeline::SetSubject(const style::Styleable &styleable) noexcept
  {
    if (_subject == style::WeakStyleable(styleable))
    {
      return;
    }

    RefPtr previousSubject = ShareRefPtr(_subject.GetElement().get());
    _subject = styleable;

    if (previousSubject && &previousSubject->NodeDocument() == &styleable.Element.NodeDocument())
    {
      return;
    }

    RemoveTimelineFromDocument(previousSubject.get());

    styleable.Element.NodeDocument().EnsureTimelinesController().AddTimeline(*this);
  }

  AnimationTimelinesController *ViewTimeline::Controller() const noexcept
  {
    if (auto subject = _subject.GetStyleable())
    {
      return &subject->Element.NodeDocument().EnsureTimelinesController();
    }
    return nullptr;
  }

  StickinessAdjustmentData StickinessAdjustmentData::ComputeStickinessAdjustmentData(
    const StickyPositionViewportConstraints &constraints,
    ScrollTimeline::ResolvedScrollDirection scrollDirection, float scrollContainerSize, float subjectSize,
    float subjectOffset) noexcept
  {
    // For a sticky container, determine the amount of adjustment that is possible, which is the distance from
    // the edge of the sticky container to the edge of its containing block. We also need to determine where
    // the subject element is relative to the scroller when the stickiness occurs, so that we can properly
    // adjust the start and end of the range, as well as for a specific animation-range.

    StickinessAdjustmentData data;

    auto computeSubjectStickinessLocation = [](float stickyBoxStuckPosition, float stickyBoxStaticPosition,
                                               float scrollContainerSize, float subjectSize,
                                               float subjectOffset)
    {
      float subjectPositionInScroller = stickyBoxStuckPosition + subjectOffset - stickyBoxStaticPosition;
      if (subjectPositionInScroller > scrollContainerSize)
      {
        return StickinessLocation::BeforeEntry;
      }
      if (subjectPositionInScroller + subjectSize > scrollContainerSize)
      {
        return StickinessLocation::DuringEntry;
      }
      if (subjectPositionInScroller + subjectSize < 0)
      {
        return StickinessLocation::AfterExit;
      }
      if (subjectPositionInScroller < 0)
      {
        return StickinessLocation::DuringExit;
      }
      return StickinessLocation::WhileContained;
    };

    if (scrollDirection.IsVertical)
    {
      if (constraints.HasAnchorEdge(AnchorEdge::Top))
      {
        data.StickyTopOrLeftAdjustment =
          constraints.ContainingBlockRect().MaxY() - constraints.StickyBoxRect().MaxY();
        data.TopOrLeftAdjustmentLocation =
          computeSubjectStickinessLocation(constraints.TopOffset(), constraints.StickyBoxRect().Y(),
                                           scrollContainerSize, subjectSize, subjectOffset);
      }
      if (constraints.HasAnchorEdge(AnchorEdge::Bottom))
      {
        data.StickyBottomOrRightAdjustment =
          constraints.ContainingBlockRect().Y() - constraints.StickyBoxRect().Y();
        data.BottomOrRightAdjustmentLocation = computeSubjectStickinessLocation(
          scrollContainerSize - constraints.BottomOffset() - constraints.StickyBoxRect().Height(),
          constraints.StickyBoxRect().Y(), scrollContainerSize, subjectSize, subjectOffset);
      }
    }
    else
    {
      if (constraints.HasAnchorEdge(AnchorEdge::Left))
      {
        data.StickyTopOrLeftAdjustment =
          constraints.ContainingBlockRect().MaxX() - constraints.StickyBoxRect().MaxX();
        data.TopOrLeftAdjustmentLocation =
          computeSubjectStickinessLocation(constraints.LeftOffset(), constraints.StickyBoxRect().X(),
                                           scrollContainerSize, subjectSize, subjectOffset);
      }
      if (constraints.HasAnchorEdge(AnchorEdge::Right))
      {
        data.StickyBottomOrRightAdjustment =
          constraints.ContainingBlockRect().X() - constraints.StickyBoxRect().X();
        data.BottomOrRightAdjustmentLocation = computeSubjectStickinessLocation(
          scrollContainerSize - constraints.RightOffset() - constraints.StickyBoxRect().Width(),
          constraints.StickyBoxRect().X(), scrollContainerSize, subjectSize, subjectOffset);
      }
    }
    return data;
  }

  float StickinessAdjustmentData::EntryDistanceAdjustment() const noexcept
  {
    float entryDistanceAdjustment = 0;
    if (TopOrLeftAdjustmentLocation == StickinessLocation::DuringEntry)
    {
      entryDistanceAdjustment += StickyTopOrLeftAdjustment;
    }
    if (BottomOrRightAdjustmentLocation == StickinessLocation::DuringEntry)
    {
      entryDistanceAdjustment -= StickyBottomOrRightAdjustment;
    }
    return entryDistanceAdjustment;
  }

  float StickinessAdjustmentData::ExitDistanceAdjustment() const noexcept
  {
    float exitDistanceAdjustment = 0;
    if (TopOrLeftAdjustmentLocation == StickinessLocation::DuringExit)
    {
      exitDistanceAdjustment += StickyTopOrLeftAdjustment;
    }
    if (BottomOrRightAdjustmentLocation == StickinessLocation::DuringExit)
    {
      exitDistanceAdjustment -= StickyBottomOrRightAdjustment;
    }
    return exitDistanceAdjustment;
  }

  float StickinessAdjustmentData::RangeStartAdjustment() const noexcept
  {
    float rangeStartAdjustment = 0;
    if (TopOrLeftAdjustmentLocation == StickinessLocation::BeforeEntry)
    {
      rangeStartAdjustment += StickyTopOrLeftAdjustment;
    }
    if (BottomOrRightAdjustmentLocation != StickinessLocation::BeforeEntry)
    {
      rangeStartAdjustment += StickyBottomOrRightAdjustment;
    }
    return rangeStartAdjustment;
  }

  float StickinessAdjustmentData::RangeEndAdjustment() const noexcept
  {
    float rangeEndAdjustment = 0;
    if (TopOrLeftAdjustmentLocation != StickinessLocation::AfterExit)
    {
      rangeEndAdjustment += StickyTopOrLeftAdjustment;
    }
    if (BottomOrRightAdjustmentLocation == StickinessLocation::AfterExit)
    {
      rangeEndAdjustment += StickyBottomOrRightAdjustment;
    }
    return rangeEndAdjustment;
  }

  void ViewTimeline::CacheCurrentTime() noexcept
  {
    auto previousCurrentTimeData = _cachedCurrentTimeData;

    auto pointForLocalToContainer = [](const ScrollableArea &area) -> PointF
    {
      // For subscrollers we need to ajust the point fed into LocalToContainerPoint as the returned value can
      // be outside of the scroller.
      if (Is<RenderLayerScrollableArea>(area))
      {
        return PointF(area.GetScrollOffset());
      }
      return {};
    };

    _cachedCurrentTimeData = [&]() -> CurrentTimeData
    {
      auto subject = _subject.GetStyleable();
      if (!subject)
      {
        return {};
      }

      const auto *subjectRenderer = subject->Renderer();
      if (!subjectRenderer)
      {
        return {};
      }

      const auto *sourceRenderer = SourceScrollerRenderer();
      auto *sourceScrollableArea =
        ScrollableAreaForSourceRenderer(sourceRenderer, subject->Element.NodeDocument());
      if (!sourceScrollableArea)
      {
        return {};
      }

      auto scrollDirection = GetResolvedScrollDirection();
      auto scrollOffset =
        static_cast<float>(scrollDirection.IsVertical ? sourceScrollableArea->GetScrollOffset().Y()
                                                      : sourceScrollableArea->GetScrollOffset().X());
      auto scrollContainerSize =
        static_cast<float>(scrollDirection.IsVertical ? sourceScrollableArea->VisibleHeight()
                                                      : sourceScrollableArea->VisibleWidth());

      // https://drafts.csswg.org/scroll-animations-1/#view-timelines-ranges
      // Transforms and sticky position offsets are ignored, but relative and absolute positioning are
      // accounted for.
      EnumSet<MapCoordinatesMode> options {MapCoordinatesMode::IgnoreStickyOffsets};
      auto subjectOffsetFromSource = subjectRenderer->LocalToContainerPoint(
        pointForLocalToContainer(*sourceScrollableArea), sourceRenderer, options);
      float subjectOffset =
        scrollDirection.IsVertical ? subjectOffsetFromSource.Y() : subjectOffsetFromSource.X();

      // Ensure borders are subtracted.
      auto scrollerPaddingBoxOrigin = sourceRenderer->PaddingBoxRect().Location();
      subjectOffset -=
        scrollDirection.IsVertical ? scrollerPaddingBoxOrigin.Y() : scrollerPaddingBoxOrigin.X();

      auto subjectBounds = [&]() -> SizeF
      {
        if (const auto *subjectRenderBoxModelObject = DynamicDowncast<RenderBoxModelObject>(subjectRenderer))
        {
          return SizeF(subjectRenderBoxModelObject->BorderBoundingBox().Size());
        }
        if (Is<LegacyRenderSVGModelObject>(subjectRenderer))
        {
          return subjectRenderer->ObjectBoundingBox().Size();
        }
        return {};
      }();

      auto subjectSize = scrollDirection.IsVertical ? subjectBounds.Height() : subjectBounds.Width();

      if (_specifiedInsets)
      {
        RefPtr subjectElement = ShareRefPtr(&subject->Element);

        auto computedInset = [&](const css::PrimitiveValue &specifiedInset)
        {
          return style::DeprecatedConvertCSSValueToStyle<css::computed::ViewTimelineInsetItem::Length>(
                   subjectElement, specifiedInset)
            .value_or(css::computed::ViewTimelineInsetItem::Length {css::keywords::Auto {}});
        };

        if (_specifiedInsets->Start && _specifiedInsets->End)
        {
          _insets = {computedInset(*_specifiedInsets->Start), computedInset(*_specifiedInsets->End)};
        }
        else if (_specifiedInsets->Start)
        {
          _insets = {computedInset(*_specifiedInsets->Start)};
        }
        else if (_specifiedInsets->End)
        {
          _insets = {css::computed::ViewTimelineInsetItem::Length {css::keywords::Auto {}},
                     computedInset(*_specifiedInsets->End)};
        }
        else
        {
          _insets = {css::computed::ViewTimelineInsetItem::Length {css::keywords::Auto {}},
                     css::computed::ViewTimelineInsetItem::Length {css::keywords::Auto {}}};
        }
      }

      enum class PaddingEdge : bool
      {
        Start,
        End,
      };
      auto scrollPadding = [&](PaddingEdge edge) -> const css::computed::ScrollPaddingEdge &
      {
        const auto &scrollPaddingBox = sourceRenderer->Style().GetScrollPaddingBox();
        if (edge == PaddingEdge::Start)
        {
          return scrollDirection.IsVertical ? scrollPaddingBox.Top() : scrollPaddingBox.Left();
        }
        return scrollDirection.IsVertical ? scrollPaddingBox.Bottom() : scrollPaddingBox.Right();
      };

      float insetStart = 0;
      float insetEnd = 0;

      if (_insets.Start().IsAuto())
      {
        insetStart = style::Evaluate<float>(scrollPadding(PaddingEdge::Start), scrollContainerSize,
                                            style::ZoomNeeded {});
      }
      else
      {
        insetStart = style::Evaluate<float>(_insets.Start(), scrollContainerSize, style::ZoomNeeded {});
      }

      if (_insets.End().IsAuto())
      {
        insetEnd =
          style::Evaluate<float>(scrollPadding(PaddingEdge::End), scrollContainerSize, style::ZoomNeeded {});
      }
      else
      {
        insetEnd = style::Evaluate<float>(_insets.End(), scrollContainerSize, style::ZoomNeeded {});
      }

      StickinessAdjustmentData stickyData;
      if (const auto *stickyContainer = DynamicDowncast<RenderBoxModelObject>(StickyContainer()))
      {
        RectF constrainingRect = stickyContainer->ConstrainingRectForStickyPosition();
        StickyPositionViewportConstraints constraints;
        stickyContainer->ComputeStickyPositionConstraints(constraints, constrainingRect);
        stickyData = StickinessAdjustmentData::ComputeStickinessAdjustmentData(
          constraints, scrollDirection, scrollContainerSize, subjectSize, subjectOffset);
      }

      return {scrollOffset, scrollContainerSize, subjectOffset, subjectSize, insetStart,
              insetEnd,     stickyData};
    }();

    auto metricsChanged =
      previousCurrentTimeData.ScrollContainerSize != _cachedCurrentTimeData.ScrollContainerSize
      || previousCurrentTimeData.SubjectOffset != _cachedCurrentTimeData.SubjectOffset
      || previousCurrentTimeData.SubjectSize != _cachedCurrentTimeData.SubjectSize
      || previousCurrentTimeData.InsetStart != _cachedCurrentTimeData.InsetStart
      || previousCurrentTimeData.InsetEnd != _cachedCurrentTimeData.InsetEnd
      || previousCurrentTimeData.StickinessData != _cachedCurrentTimeData.StickinessData;

    if (metricsChanged)
    {
      SourceMetricsDidChange();
    }
  }

  AnimationTimeline::ShouldUpdateAnimationsAndSendEvents
    ViewTimeline::DocumentWillUpdateAnimationsAndSendEvents() noexcept
  {
    CacheCurrentTime();
    if (_subject.GetElement() && _subject.GetElement()->IsConnected())
    {
      return ShouldUpdateAnimationsAndSendEvents::Yes;
    }
    return ShouldUpdateAnimationsAndSendEvents::No;
  }

  css::computed::SingleAnimationRange ViewTimeline::DefaultRange() const noexcept
  {
    return css::computed::SingleAnimationRange::DefaultForViewTimeline();
  }

  RefPtr<web::Element> ViewTimeline::Source() const noexcept
  {
    if (auto subject = _subject.GetStyleable())
    {
      (void)subject->Element.NodeDocument().UpdateStyleIfNeeded();
    }
    return ScrollTimeline::Source();
  }

  RefPtr<web::Element> ViewTimeline::SourceIgnoringPendingStyle() const noexcept
  {
    if (const auto *sourceRender = SourceScrollerRenderer())
    {
      return ShareRefPtr(sourceRender->GetElement());
    }
    return nullptr;
  }

  const RenderBox *ViewTimeline::SourceScrollerRenderer() const noexcept
  {
    auto subject = _subject.GetStyleable();
    if (!subject)
    {
      return nullptr;
    }

    const auto *subjectRenderer = subject->Renderer();
    if (!subjectRenderer)
    {
      return {};
    }

    // https://drafts.csswg.org/scroll-animations-1/#dom-scrolltimeline-source
    // Determine source renderer by looking for the nearest ancestor that establishes a scroll container
    return subjectRenderer->EnclosingScrollableContainer();
  }

  const RenderElement *ViewTimeline::StickyContainer() const noexcept
  {
    auto subject = _subject.GetStyleable();
    if (!subject)
    {
      return nullptr;
    }

    const RenderElement *renderer = subject->Renderer();

    const auto *scrollerRenderer = SourceScrollerRenderer();
    while (renderer && renderer != scrollerRenderer)
    {
      if (renderer->IsStickilyPositioned())
      {
        return renderer;
      }
      renderer = renderer->ContainingBlock();
    }
    return nullptr;
  }

  ScrollTimeline::Data ViewTimeline::ComputeTimelineData(UseCachedCurrentTime) const noexcept
  {
    // FIXME: account for UseCachedCurrentTime parameter.
    if (!_cachedCurrentTimeData.ScrollOffset && !_cachedCurrentTimeData.ScrollContainerSize)
    {
      return {};
    }

    auto rangeStart = _cachedCurrentTimeData.SubjectOffset - _cachedCurrentTimeData.ScrollContainerSize;
    auto range = _cachedCurrentTimeData.SubjectSize + _cachedCurrentTimeData.ScrollContainerSize;
    auto rangeEnd = rangeStart + range;

    return {_cachedCurrentTimeData.ScrollOffset,
            rangeStart + _cachedCurrentTimeData.InsetEnd
              + _cachedCurrentTimeData.StickinessData.RangeStartAdjustment(),
            rangeEnd - _cachedCurrentTimeData.InsetStart
              + _cachedCurrentTimeData.StickinessData.RangeEndAdjustment()};
  }

  Pair<double, double>
    ViewTimeline::IntervalForTimelineRangeName(const ScrollTimeline::Data &data,
                                               css::computed::SingleAnimationRangeName name) const noexcept
  {
    auto subjectRangeStart = [&]() -> double
    {
      switch (name)
      {
        case css::computed::SingleAnimationRangeName::Normal:
        case css::computed::SingleAnimationRangeName::Omitted:
        case css::computed::SingleAnimationRangeName::Cover:
        case css::computed::SingleAnimationRangeName::EntryCrossing: return data.RangeStart;
        case css::computed::SingleAnimationRangeName::Entry:
          // https://drafts.csswg.org/scroll-animations-1/#valdef-animation-timeline-range-entry
          // 0% is equivalent to 0% of the cover range.
          return IntervalForTimelineRangeName(data, css::computed::SingleAnimationRangeName::Cover).first;
        case css::computed::SingleAnimationRangeName::Contain:
          return data.RangeStart + _cachedCurrentTimeData.SubjectSize
                 + _cachedCurrentTimeData.StickinessData.EntryDistanceAdjustment();
        case css::computed::SingleAnimationRangeName::Exit:
          // https://drafts.csswg.org/scroll-animations-1/#valdef-animation-timeline-range-exit
          // 0% is equivalent to 100% of the contain range.
          return IntervalForTimelineRangeName(data, css::computed::SingleAnimationRangeName::Contain).second;
        case css::computed::SingleAnimationRangeName::ExitCrossing:
          return data.RangeEnd - _cachedCurrentTimeData.SubjectSize
                 - _cachedCurrentTimeData.StickinessData.ExitDistanceAdjustment();
      }
      krys_unreachable();
    }();

    auto subjectRangeEnd = [&]() -> double
    {
      switch (name)
      {
        case css::computed::SingleAnimationRangeName::Normal:
        case css::computed::SingleAnimationRangeName::Omitted:
        case css::computed::SingleAnimationRangeName::Cover:
        case css::computed::SingleAnimationRangeName::ExitCrossing: return data.RangeEnd;
        case css::computed::SingleAnimationRangeName::Exit:
          // https://drafts.csswg.org/scroll-animations-1/#valdef-animation-timeline-range-exit
          // 100% is equivalent to 100% of the cover range.
          return IntervalForTimelineRangeName(data, css::computed::SingleAnimationRangeName::Cover).second;
        case css::computed::SingleAnimationRangeName::Contain:
          return data.RangeEnd - _cachedCurrentTimeData.SubjectSize
                 - _cachedCurrentTimeData.StickinessData.ExitDistanceAdjustment();
        case css::computed::SingleAnimationRangeName::Entry:
          // https://drafts.csswg.org/scroll-animations-1/#valdef-animation-timeline-range-entry
          // 100% is equivalent to 0% of the contain range.
          return IntervalForTimelineRangeName(data, css::computed::SingleAnimationRangeName::Contain).first;
        case css::computed::SingleAnimationRangeName::EntryCrossing:
          return data.RangeStart + _cachedCurrentTimeData.SubjectSize
                 + _cachedCurrentTimeData.StickinessData.EntryDistanceAdjustment();
      }
      krys_unreachable();
    }();

    if (subjectRangeEnd < subjectRangeStart)
    {
      std::swap(subjectRangeStart, subjectRangeEnd);
    }

    return {subjectRangeStart, subjectRangeEnd};
  }

  template <typename F>
  double ViewTimeline::MapOffsetToTimelineRange(const ScrollTimeline::Data &data,
                                                css::computed::SingleAnimationRangeName name,
                                                F valueWithinSubjectRange) const noexcept
  {
    auto timelineRange = data.RangeEnd - data.RangeStart;
    krys_debug_assert(timelineRange);
    auto [subjectRangeStart, subjectRangeEnd] = IntervalForTimelineRangeName(data, name);
    auto subjectRange = subjectRangeEnd - subjectRangeStart;
    auto positionWithinContainer =
      subjectRangeStart + valueWithinSubjectRange(static_cast<float>(subjectRange));
    auto positionWithinTimelineRange = positionWithinContainer - data.RangeStart;
    return positionWithinTimelineRange / timelineRange;
  }

  Pair<double, double> ViewTimeline::OffsetIntervalForTimelineRangeName(
    css::computed::SingleAnimationRangeName name) const noexcept
  {
    auto data = ComputeTimelineData();
    auto computeOffset = [&](double offset)
    {
      return MapOffsetToTimelineRange(data, name,
                                      [&](float subjectRange) -> double { return offset * subjectRange; });
    };
    return {computeOffset(0), computeOffset(1)};
  }

  Pair<double, double> ViewTimeline::OffsetIntervalForAttachmentRange(
    const css::computed::SingleAnimationRange &attachmentRange) const noexcept
  {
    auto data = ComputeTimelineData();
    auto timelineRange = data.RangeEnd - data.RangeStart;
    krys_debug_assert(timelineRange);

    auto offsetForSingleTimelineRange = [&](const auto &rangeToConvert) -> double
    {
      auto [conversionRangeStart, conversionRangeEnd] =
        IntervalForTimelineRangeName(data, rangeToConvert.GetName());
      auto conversionRange = conversionRangeEnd - conversionRangeStart;
      auto convertedValue = style::Evaluate<float>(rangeToConvert.GetOffset(),
                                                   static_cast<float>(conversionRange), style::ZoomNeeded {});
      auto position = conversionRangeStart + convertedValue;
      return (position - data.RangeStart) / timelineRange;
    };

    return {offsetForSingleTimelineRange(attachmentRange.Start),
            offsetForSingleTimelineRange(attachmentRange.End)};
  }

  Pair<WebAnimationTime, WebAnimationTime> ViewTimeline::IntervalForAttachmentRange(
    const css::computed::SingleAnimationRange &attachmentRange) const noexcept
  {
    // https://drafts.csswg.org/scroll-animations-1/#view-timelines-ranges
    auto data = ComputeTimelineData();
    auto timelineRange = data.RangeEnd - data.RangeStart;
    if (!timelineRange)
    {
      return {WebAnimationTime::FromPercentage(0), WebAnimationTime::FromPercentage(100)};
    }

    auto computeTime = [&](const auto &rangeToConvert)
    {
      auto mappedOffset = MapOffsetToTimelineRange(
        data, rangeToConvert.GetName(), [&](float subjectRange) -> double
        { return style::Evaluate<float>(rangeToConvert.GetOffset(), subjectRange, style::ZoomNeeded {}); });
      return WebAnimationTime::FromPercentage(mappedOffset * 100);
    };

    auto attachmentRangeOrDefault = attachmentRange.IsDefault() ? DefaultRange() : attachmentRange;
    return {computeTime(attachmentRangeOrDefault.Start), computeTime(attachmentRangeOrDefault.End)};
  }

  Ref<CSSNumericValue> ViewTimeline::StartOffset() const noexcept
  {
    return CSSNumericFactory::Px(ComputeTimelineData().RangeStart);
  }

  Ref<CSSNumericValue> ViewTimeline::EndOffset() const noexcept
  {
    return CSSNumericFactory::Px(ComputeTimelineData().RangeEnd);
  }
}
