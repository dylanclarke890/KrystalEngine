#include "Krystal.Web/Page/FragmentLayers.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Page/ChangedArea.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"

namespace krys::web
{
  FragmentLayers::FragmentLayers(FrameView &view, GraphicsLayerFactory &factory) noexcept
      : _view(view), _root(GraphicsLayer::Create(&factory, *this))
  {
    _root->SetName(u8"fragments");
    _root->SetDrawsContent(true);
  }

  FragmentLayers::~FragmentLayers() noexcept
  {
    GraphicsLayer::UnparentAndClear(_root);
  }

  GraphicsLayer &FragmentLayers::Update() noexcept
  {
    const auto size = SizeF(_view.FrameRect().Size());
    if (_root->Size() != size)
    {
      _root->SetSize(size);
      _root->SetNeedsDisplay();
    }
    const auto changed = _view.TakeChangedArea();
    if (changed.IsAll())
    {
      _root->SetNeedsDisplay();
    }
    for (const auto &rect : changed.Region().Rects())
    {
      _root->SetNeedsDisplayInRect(RectF(rect));
    }
    _root->FlushCompositingState(RectF({}, size));
    return *_root;
  }

  void FragmentLayers::PaintContents(const GraphicsLayer &, GraphicsContext &context, const RectF &clip,
                                     EnumSet<GraphicsLayerPaintBehavior>) noexcept
  {
    GraphicsContextStateSaver stateSaver(context);
    context.Clip(clip);
    _view.PaintFragments(context, DeviceScaleFactor());
  }

  float FragmentLayers::DeviceScaleFactor() const noexcept
  {
    const auto *document = _view.Frame().Document();
    return document ? document->DeviceScaleFactor() : 1.f;
  }
}
