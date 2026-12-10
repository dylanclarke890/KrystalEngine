/*
 * Copyright (C) 2023 Igalia S.L. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Contain/ContentVisibilityDocumentState.hpp"
#include "Krystal.Web/Animation/Timelines/AnimationTimeline.hpp"
#include "Krystal.Web/Css/Animations/StyleOriginatedAnimation.hpp"
#include "Krystal.Web/Css/Contain/ContentVisibilityAutoStateChangeEvent.hpp"
#include "Krystal.Web/Dom/Events/EventDispatcher.hpp"
#include "Krystal.Web/Dom/Events/EventNames.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Ranges/SimpleRange.hpp"
#include "Krystal.Web/Dom/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/IntersectionObserver/IntersectionObserverEntry.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

namespace krys::web::css
{
  namespace
  {
    void UpdateViewportProximities(const List<Ref<IntersectionObserverEntry>> &entries,
                                   IntersectionObserver &) noexcept
    {
      krys_debug_assert(!entries.empty());

      for (auto &entry : entries)
      {
        if (RefPtr element = ShareRefPtr(entry->Target()))
        {
          element->NodeDocument().GetContentVisibilityDocumentState().UpdateViewportProximity(
            *element, entry->IsIntersecting() ? ViewportProximity::Near : ViewportProximity::Far);
        }
      }
    }
  }

  void ContentVisibilityDocumentState::Observe(Element &element) noexcept
  {
    Ref document = ShareRef(element.NodeDocument());
    auto &state = document->GetContentVisibilityDocumentState();
    if (RefPtr intersectionObserver = ShareRefPtr(state.GetIntersectionObserver(*document)))
    {
      intersectionObserver->Observe(element);
    }
  }

  void ContentVisibilityDocumentState::Unobserve(Element &element) noexcept
  {
    Ref document = ShareRef(element.NodeDocument());
    auto &state = document->GetContentVisibilityDocumentState();
    if (RefPtr intersectionObserver = state._observer)
    {
      intersectionObserver->Unobserve(element);
      state.RemoveViewportProximity(element);
    }
    element.SetContentRelevancy({});
  }

  IntersectionObserver *ContentVisibilityDocumentState::GetIntersectionObserver(Document &document) noexcept
  {
    if (!_observer)
    {
      auto observer = IntersectionObserver::Create(
        document, &UpdateViewportProximities, {.Root = &document, .RootMargin = u8"", .ScrollMargin = u8""});
      if (observer.HasException())
      {
        return nullptr;
      }
      _observer = observer.ReleaseValue();
    }
    return _observer.get();
  }

  bool ContentVisibilityDocumentState::CheckRelevancyOfContentVisibilityElement(
    Element &target, EnumSet<ContentRelevancy> relevancyToCheck) const noexcept
  {
    auto oldRelevancy = target.GetContentRelevancy();
    EnumSet<ContentRelevancy> newRelevancy;
    if (oldRelevancy)
    {
      newRelevancy = *oldRelevancy;
    }

    auto setRelevancyValue = [&](ContentRelevancy reason, bool value)
    {
      if (value)
      {
        newRelevancy.Add(reason);
      }
      else
      {
        newRelevancy.Remove(reason);
      }
    };

    if (relevancyToCheck.contains(ContentRelevancy::OnScreen))
    {
      auto viewportProximityIterator = _elementViewportProximities.find(&target);
      auto viewportProximity = ViewportProximity::Far;
      if (viewportProximityIterator != _elementViewportProximities.end())
      {
        viewportProximity = viewportProximityIterator->second;
      }
      setRelevancyValue(ContentRelevancy::OnScreen, viewportProximity == ViewportProximity::Near);
    }

    if (relevancyToCheck.contains(ContentRelevancy::Focused))
    {
      setRelevancyValue(ContentRelevancy::Focused, target.HasFocusWithin());
    }

    auto targetContainsSelection = [](Element &target)
    {
      auto selectionRange = target.NodeDocument().Selection().Selection().Range();
      return selectionRange && dom::Intersects<dom::TreeType::ComposedTree>(*selectionRange, target);
    };

    if (relevancyToCheck.contains(ContentRelevancy::Selected))
    {
      setRelevancyValue(ContentRelevancy::Selected, targetContainsSelection(target));
    }

    auto hasTopLayerInSubtree = [](const Element &target)
    {
      for (auto &element : target.NodeDocument().TopLayerElements())
      {
        if (dom::TreeQueries::IsDescendant(*element, target))
        {
          return true;
        }
      }
      return false;
    };
    if (relevancyToCheck.contains(ContentRelevancy::IsInTopLayer))
    {
      setRelevancyValue(ContentRelevancy::IsInTopLayer, hasTopLayerInSubtree(target));
    }

    if (oldRelevancy && *oldRelevancy == newRelevancy)
    {
      return false;
    }

    auto wasSkippedContent = target.IsRelevantToUser() ? IsSkippedContent::No : IsSkippedContent::Yes;
    target.SetContentRelevancy(newRelevancy);
    auto isSkippedContent = target.IsRelevantToUser() ? IsSkippedContent::No : IsSkippedContent::Yes;
    target.InvalidateStyle();
    UpdateAnimations(target, wasSkippedContent, isSkippedContent);
    html::EventLoop::Current().QueueTask(html::TaskSource::DOMManipulation, target.NodeDocument(),
                                         [protectedTarget = ShareRef(target), isSkippedContent]
                                         {
                                           if (protectedTarget->IsConnected())
                                           {
                                             ContentVisibilityAutoStateChangeEventInit init;
                                             init.Skipped = isSkippedContent == IsSkippedContent::Yes;
                                             auto event = ContentVisibilityAutoStateChangeEvent::Create(
                                               event_names::ContentVisibilityAutoStateChange, init);
                                             (void)dom::EventDispatcher::DispatchToTarget(
                                               *event, protectedTarget.get());
                                           }
                                         });
    return true;
  }

  DidUpdateAnyContentRelevancy ContentVisibilityDocumentState::UpdateRelevancyOfContentVisibilityElements(
    EnumSet<ContentRelevancy> relevancyToCheck) const noexcept
  {
    auto didUpdateAnyContentRelevancy = DidUpdateAnyContentRelevancy::No;
    // Updating relevancy queues tasks and invalidates style, but doesn't change the targets.
    for (auto &weakTarget : _observer->ObservationTargets())
    {
      if (RefPtr target = ShareRefPtr(weakTarget.get()))
      {
        if (CheckRelevancyOfContentVisibilityElement(*target, relevancyToCheck))
        {
          didUpdateAnyContentRelevancy = DidUpdateAnyContentRelevancy::Yes;
        }
      }
    }
    return didUpdateAnyContentRelevancy;
  }

  HadInitialVisibleContentVisibilityDetermination
    ContentVisibilityDocumentState::DetermineInitialVisibleContentVisibility() const noexcept
  {
    if (!_observer)
    {
      return HadInitialVisibleContentVisibilityDetermination::No;
    }
    List<Ref<Element>> elementsToCheck;
    for (auto &weakTarget : _observer->ObservationTargets())
    {
      if (RefPtr target = ShareRefPtr(weakTarget.get()))
      {
        bool checkForInitialDetermination =
          !_elementViewportProximities.contains(target.get()) && !target->IsRelevantToUser();
        if (checkForInitialDetermination)
        {
          elementsToCheck.push_back(ShareRef(*target));
        }
      }
    }
    auto hadInitialVisibleContentVisibilityDetermination =
      HadInitialVisibleContentVisibilityDetermination::No;
    if (!elementsToCheck.empty())
    {
      Ref document = ShareRef(elementsToCheck.front()->NodeDocument());
      document->UpdateIntersectionObservations({CreateWeakPtr(_observer.get())});
      for (auto &element : elementsToCheck)
      {
        (void)CheckRelevancyOfContentVisibilityElement(*element, {ContentRelevancy::OnScreen});
        if (element->IsRelevantToUser())
        {
          hadInitialVisibleContentVisibilityDetermination =
            HadInitialVisibleContentVisibilityDetermination::Yes;
        }
      }
    }
    return hadInitialVisibleContentVisibilityDetermination;
  }

  // Make sure any skipped content we want to scroll to is in the viewport, so it can be actually scrolled to
  // (i.e. the skipped content early exit in FrameView::ScrollRectToVisible does not apply anymore).
  void ContentVisibilityDocumentState::UpdateContentRelevancyForScrollIfNeeded(
    const Element &scrollAnchor) noexcept
  {
    if (!_observer)
    {
      return;
    }
    auto findSkippedContentRoot = [](const Element &element) -> RefPtr<const Element>
    {
      RefPtr<const Element> found;
      if (element.Renderer() && element.Renderer()->IsSkippedContent())
      {
        for (RefPtr candidate = ShareRefPtr(&element); candidate;
             candidate = ShareRefPtr<const Element>(candidate->ParentElementInComposedTree()))
        {
          if (candidate->Renderer()
              && candidate->Renderer()->Style().ContentVisibility() == css::computed::ContentVisibility::Auto)
          {
            found = candidate;
          }
        }
      }
      return found;
    };

    if (RefPtr scrollAnchorRoot = findSkippedContentRoot(scrollAnchor))
    {
      UpdateViewportProximity(*scrollAnchorRoot, ViewportProximity::Near);
      // Since we may not have determined initial visibility yet, force scheduling the content relevancy
      // update.
      Ref document = ShareRef(scrollAnchorRoot->NodeDocument());
      document->ScheduleContentRelevancyUpdate(ContentRelevancy::OnScreen);
      (void)document->UpdateRelevancyOfContentVisibilityElements();
    }
  }

  void ContentVisibilityDocumentState::UpdateViewportProximity(const Element &element,
                                                               ViewportProximity viewportProximity) noexcept
  {
    // No need to schedule content relevancy update for first time call, since that will be handled by
    // DetermineInitialVisibleContentVisibility.
    auto [iterator, inserted] = _elementViewportProximities.try_emplace(&element, ViewportProximity::Far);
    if (!inserted)
    {
      element.NodeDocument().ScheduleContentRelevancyUpdate(ContentRelevancy::OnScreen);
    }
    iterator->second = viewportProximity;
  }

  void ContentVisibilityDocumentState::RemoveViewportProximity(const Element &element) noexcept
  {
    _elementViewportProximities.erase(&element);
  }

  void ContentVisibilityDocumentState::UpdateAnimations(const Element &element, IsSkippedContent wasSkipped,
                                                        IsSkippedContent becomesSkipped) noexcept
  {
    if (wasSkipped == IsSkippedContent::No || becomesSkipped == IsSkippedContent::Yes)
    {
      return;
    }
    for (auto *animation : WebAnimation::Instances())
    {
      RefPtr styleOriginatedAnimation =
        ShareRefPtr(DynamicDowncast<css::StyleOriginatedAnimation>(animation));
      if (!styleOriginatedAnimation)
      {
        continue;
      }
      auto owningElement = styleOriginatedAnimation->OwningElement();
      if (!owningElement || !dom::TreeQueries::IsShadowIncludingDescendant(owningElement->Element, &element))
      {
        continue;
      }

      if (RefPtr timeline = ShareRefPtr(styleOriginatedAnimation->TimelineIgnoringPendingStyle()))
      {
        timeline->AnimationTimingDidChange(*styleOriginatedAnimation);
      }
    }
  }
}
