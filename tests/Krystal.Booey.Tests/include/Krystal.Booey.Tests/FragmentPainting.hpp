#pragma once

#include "Krystal.Booey.Tests/RepaintFixture.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/Page/FrameFragments.hpp"
#include "Krystal.Web/Page/FrameView.hpp"

namespace krys::boo::tests
{
  /// @brief Paints the page @p view shows, @p width by @p height, with the fragment tree and with the render
  /// tree.
  KRYS_NODISCARD inline Pair<GoldenImage, GoldenImage> PaintWithBothTrees(RepaintFixture &fixture, View &view,
                                                                          uint32 width, uint32 height)
  {
    auto expected = fixture.Repainted(view);

    auto fragments =
      web::FrameFragments(view.Document(), web::LayoutSize(web::LayoutUnit(static_cast<int32>(width)),
                                                           web::LayoutUnit(static_cast<int32>(height))));
    web::DisplayListRecorder recorder(SizeF(static_cast<float>(width), static_cast<float>(height)));
    fragments.Paint(recorder, *view.Document().View());
    return {fixture.Replayed(view, *recorder.TakeDisplayList()), krys::move(expected)};
  }
}
