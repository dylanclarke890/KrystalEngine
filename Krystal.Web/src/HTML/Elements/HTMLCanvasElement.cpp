/*
 * Copyright (C) 2004-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alp Toker <alp@atoker.com>
 * Copyright (C) 2010 Torch Mobile (Beijing) Co. Ltd. All rights reserved.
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

#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Image/ImageEncoder.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/HTML/Attributes/ReflectAttribute.hpp"
#include "Krystal.Web/HTML/Canvas/CanvasRenderingContext2D.hpp"
#include "Krystal.Web/HTML/Canvas/EngineTextureRenderingContext.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderHTMLCanvas.hpp"

namespace krys::web
{
  HTMLCanvasElement::HTMLCanvasElement(Document &document) noexcept
      : HTMLElement(document, html::HTMLElementInterface::Canvas),
        CanvasBase(SizeI(static_cast<int32>(DefaultWidth), static_cast<int32>(DefaultHeight)))
  {
  }

  HTMLCanvasElement::~HTMLCanvasElement() noexcept
  {
    _context = nullptr; // Ensure this goes away before the ImageBuffer.
    std::ignore = SetImageBuffer(nullptr);
  }

#pragma region HTMLCanvasElement

  // https://html.spec.whatwg.org/multipage/canvas.html#dom-canvas-width
  uint32 HTMLCanvasElement::Width() const noexcept
  {
    return html::Reflect<uint32, html::ReflectDefault<uint32> {DefaultWidth}>(*this, u8"width");
  }

  void HTMLCanvasElement::Width(uint32 value) noexcept
  {
    html::Reflect<uint32, html::ReflectDefault<uint32> {DefaultWidth}>(*this, u8"width", value);
  }

  uint32 HTMLCanvasElement::Height() const noexcept
  {
    return html::Reflect<uint32, html::ReflectDefault<uint32> {DefaultHeight}>(*this, u8"height");
  }

  void HTMLCanvasElement::Height(uint32 value) noexcept
  {
    html::Reflect<uint32, html::ReflectDefault<uint32> {DefaultHeight}>(*this, u8"height", value);
  }

  // https://html.spec.whatwg.org/multipage/canvas.html#dom-canvas-getcontext
  RefPtr<html::CanvasRenderingContext> HTMLCanvasElement::GetContext(DOMStringView contextId) noexcept
  {
    // 1. If options is not an object, then set options to null. (Skipped: GetContext2d takes the options.)
    // 2. Set options to the result of converting options to a JavaScript value. (Skipped: as above.)
    // 3. Run the steps in the cell of the following table whose column header matches this canvas element's
    //    canvas context mode and whose row header matches contextId:
    // (The context mode is the context's type. There's no placeholder mode, as there's no OffscreenCanvas,
    // and an unsupported value is null in every mode.)
    if (Is2dType(contextId))
    {
      return GetContext2d();
    }
    if (contextId == html::EngineTextureRenderingContext::ContextType)
    {
      if (_context)
      {
        return ShareRefPtr(DynamicDowncast<html::EngineTextureRenderingContext>(_context.get()));
      }
      return ShareRefPtr(CreateContextEngineTexture());
    }
    return nullptr;
  }

  RefPtr<html::CanvasRenderingContext2D>
    HTMLCanvasElement::GetContext2d(html::CanvasRenderingContext2DSettings &&settings) noexcept
  {
    // none: Let context be the result of running the 2D context creation algorithm given this and options.
    // Set this's context mode to 2d. Return context.
    if (!_context)
    {
      return ShareRefPtr(CreateContext2d(krys::move(settings)));
    }
    // 2d: Return the same object as was returned the last time the method was invoked with this same first
    // argument. Any other mode: Return null.
    return ShareRefPtr(DynamicDowncast<html::CanvasRenderingContext2D>(_context.get()));
  }

  KRYS_NODISCARD static DOMString ToEncodingMimeType(DOMStringView mimeType) noexcept
  {
    if (!img::EncodedImageFormatForMimeType(mimeType))
    {
      return u8"image/png";
    }
    return text::ToASCIILower(mimeType);
  }

  // https://html.spec.whatwg.org/multipage/canvas.html#a-serialisation-of-the-bitmap-as-a-file
  KRYS_NODISCARD static Maybe<double> QualityInRange(Maybe<double> quality) noexcept
  {
    if (!quality || *quality < 0 || *quality > 1)
    {
      return null;
    }
    return quality;
  }

  // https://html.spec.whatwg.org/multipage/canvas.html#dom-canvas-todataurl
  DOMString HTMLCanvasElement::ToDataUrl(DOMStringView mimeType, Maybe<double> quality) noexcept
  {
    // 1. (Skipped: a canvas is always origin-clean, as there are no origins; see DIFFERENCES.md.)

    // 2. If this canvas element's bitmap has no pixels (i.e. either its horizontal dimension or its vertical
    //    dimension is zero), then return the string "data:,".
    if (Size().IsEmpty())
    {
      return u8"data:,";
    }

    // 3. Let file be a serialization of this canvas element's bitmap as a file, passing type and quality if
    //    given.
    auto encodingMimeType = ToEncodingMimeType(mimeType);
    auto buffer = MakeRenderingResultsAvailable();

    // 4. If file is null, then return "data:,".
    if (!buffer)
    {
      return u8"data:,";
    }

    // 5. Return a data: URL representing file.
    return buffer->ToDataUrl(encodingMimeType, QualityInRange(quality));
  }

#pragma endregion

  bool HTMLCanvasElement::Is2dType(DOMStringView type) noexcept
  {
    return type == u8"2d";
  }

  // https://html.spec.whatwg.org/multipage/canvas.html#2d-context-creation-algorithm
  html::CanvasRenderingContext2D *
    HTMLCanvasElement::CreateContext2d(html::CanvasRenderingContext2DSettings &&settings) noexcept
  {
    krys_debug_assert(!_context);

    // 1. Let settings be the result of converting options to the dictionary type
    //    CanvasRenderingContext2DSettings.
    // 2. Let context be a new CanvasRenderingContext2D object.
    // 3. Initialize context's canvas attribute to point to target.
    // 4. Set context's output bitmap to the same bitmap as target's bitmap (so that they are shared).
    // 5. Set bitmap dimensions to the numeric values of target's width and height content attributes.
    // (The bitmap is already that size.)
    // 6. Run the canvas settings output bitmap initialization algorithm, given context and settings.
    // 7. Return context.

    auto context =
      html::CanvasRenderingContext2D::Create(*this, krys::move(settings), NodeDocument().InQuirksMode());
    auto *context2d = context.get();
    _context = krys::move(context);

    // Need to make sure a RenderLayer and compositing layer get created for the Canvas.
    InvalidateStyleAndLayerComposition();
    return context2d;
  }

  html::EngineTextureRenderingContext *HTMLCanvasElement::CreateContextEngineTexture() noexcept
  {
    krys_debug_assert(!_context);
    auto context = CreateUnique<html::EngineTextureRenderingContext>(*this);
    auto *engineTextureContext = context.get();
    _context = krys::move(context);

    // Need to make sure a RenderLayer and compositing layer get created for the Canvas.
    InvalidateStyleAndLayerComposition();
    if (auto *box = GetRenderBox())
    {
      box->ContentChanged(ContentChangeType::Canvas);
    }
    return engineTextureContext;
  }

  Maybe<RectF> HTMLCanvasElement::ComputeDirtyRectangleIfNeeded(const Maybe<RectF> &rect) const noexcept
  {
    if (!rect)
    {
      return null;
    }

    if (UsesContentsAsLayerContents())
    {
      return null;
    }

    RectF destRect;
    auto *renderer = GetRenderBox();
    if (auto *renderReplaced = DynamicDowncast<RenderReplaced>(*renderer))
    {
      destRect = RectF(renderReplaced->ReplacedContentRect());
    }
    else
    {
      destRect = RectF(renderer->ContentBoxRect());
    }

    RectF dirtyRect = MapRect(*rect, RectF {{}, SizeF(Size())}, destRect);
    dirtyRect.Intersect(destRect);
    if (dirtyRect.IsEmpty())
    {
      return null;
    }
    return dirtyRect;
  }

  void HTMLCanvasElement::DidDraw(const Maybe<RectF> &rect) noexcept
  {
    if (auto *view = NodeDocument().View(); !view || !view->ShowDrawn(*this))
    {
      MarkForLayout(dom::LayoutMark::NeedsRepaint);
    }
    ClearCopiedImage();
    if (auto *renderer = GetRenderBox())
    {
      auto dirtyRect = ComputeDirtyRectangleIfNeeded(rect);
      if (UsesContentsAsLayerContents())
      {
        renderer->ContentChanged(ContentChangeType::CanvasPixels, dirtyRect);
      }
      else if (dirtyRect)
      {
        renderer->RepaintRectangle(LayoutRect(EnclosingRectI(*dirtyRect)));
      }
    }

    html::CanvasBase::DidDraw(rect);
  }

  void HTMLCanvasElement::ClearImageBuffer() const noexcept
  {
    krys_debug_assert(HasCreatedImageBuffer());
    krys_debug_assert(!_didClearImageBuffer);
    krys_debug_assert(_context);

    _didClearImageBuffer = true;

    if (auto *canvas = DynamicDowncast<html::CanvasRenderingContext2D>(_context.get()))
    {
      // No need to undo transforms/clip/etc. because we are called right after the context is reset.
      canvas->ClearRect(0, 0, Width(), Height());
    }
  }

  const css::ParserContext &HTMLCanvasElement::CssParserContext() const noexcept
  {
    return NodeDocument().CssParserContext();
  }

  Document *HTMLCanvasElement::CanvasDocument() const noexcept
  {
    return &NodeDocument();
  }

  bool HTMLCanvasElement::NeedsPreparationForDisplay() const noexcept
  {
    return _context && _context->NeedsPreparationForDisplay();
  }

  void HTMLCanvasElement::PrepareForDisplay() noexcept
  {
    krys_debug_assert(NeedsPreparationForDisplay());
    if (_context)
    {
      _context->PrepareForDisplay();
    }
  }

  bool HTMLCanvasElement::UsesContentsAsLayerContents() const noexcept
  {
    auto *renderBox = GetRenderBox();
    if (!renderBox)
    {
      return false;
    }
    if (!_context)
    {
      return false;
    }
    return renderBox->HasAcceleratedCompositing() && _context->DelegatesDisplay();
  }

  void HTMLCanvasElement::Paint(GraphicsContext &context, const LayoutRect &rect) noexcept
  {
    if (!_context)
    {
      return;
    }
    _context->ClearAccumulatedDirtyRect();

    if (context.PaintingDisabled())
    {
      return;
    }

    // A composited context's pixels are the layer's contents, unless they're printed or snapshotted.
    if (UsesContentsAsLayerContents() && !NodeDocument().Printing() && !_isSnapshotting)
    {
      return;
    }

    if (_context->CompositingResultsNeedUpdating())
    {
      _context->PrepareForDisplay();
    }

    if (_context->IsSurfaceBufferTransparentBlack(html::CanvasRenderingContext::SurfaceBuffer::DisplayBuffer))
    {
      const bool skipTransparentBlackDraw =
        context.GetCompositeMode() == CompositeMode {CompositeOperator::SourceOver, BlendMode::Normal};
      if (!skipTransparentBlackDraw)
      {
        context.FillRect(RectF(SnappedRectI(rect)), Colour::transparentBlack);
      }
      return;
    }

    if (_context->Is2d())
    {
      if (auto buffer =
            _context->SurfaceBufferToImageBuffer(html::CanvasRenderingContext::SurfaceBuffer::DisplayBuffer))
      {
        context.DrawImageBuffer(*buffer, RectF(SnappedRectI(rect)),
                                ImagePaintingOptions(context.CompositeOperation()));
      }
      return;
    }

    if (auto image =
          _context->SurfaceBufferToNativeImage(html::CanvasRenderingContext::SurfaceBuffer::DisplayBuffer))
    {
      context.DrawNativeImage(*image, RectF(SnappedRectI(rect)), RectF({}, SizeF(image->Size())),
                              ImagePaintingOptions(context.CompositeOperation()));
    }
  }

  void HTMLCanvasElement::OnAttributeChanged(const DOMStringAtom &localName, Maybe<DOMStringView> oldValue,
                                             Maybe<DOMStringView> value,
                                             const DOMStringAtom &namespaceURI) noexcept
  {
    if (namespaceURI == null && (localName == u8"width" || localName == u8"height"))
    {
      DidUpdateSizeProperties();
    }
    HTMLElement::OnAttributeChanged(localName, oldValue, value, namespaceURI);
  }

  void HTMLCanvasElement::OnAdopt(Document &oldDocument) noexcept
  {
    HTMLElement::OnAdopt(oldDocument);

    // The context's pending preparation moves with the canvas, to be done in its new document's update.
    if (auto *context = RenderingContext(); context && context->IsInPreparationForDisplayOrFlush())
    {
      oldDocument.RemoveCanvasNeedingPreparationForDisplayOrFlush(*context);
      AddCanvasNeedingPreparationForDisplayOrFlush();
    }
  }

  bool HTMLCanvasElement::HasPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                             const DOMStringAtom &namespaceURI) const noexcept
  {
    if (namespaceURI == null && (localName == u8"width" || localName == u8"height"))
    {
      return true;
    }
    return HTMLElement::HasPresentationalHintsForAttribute(localName, namespaceURI);
  }

  void HTMLCanvasElement::CollectPresentationalHintsForAttribute(const DOMStringAtom &localName,
                                                                 const DOMStringAtom &namespaceURI,
                                                                 DOMStringView value,
                                                                 css::MutableStyleProperties &style) noexcept
  {
    if (namespaceURI != null)
    {
      HTMLElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
      return;
    }
    if (localName == u8"width")
    {
      ApplyAspectRatioWithoutDimensionalRulesFromWidthAndHeightAttributesToStyle(
        value, AttributeOrEmpty(u8"height"), style);
      return;
    }
    if (localName == u8"height")
    {
      ApplyAspectRatioWithoutDimensionalRulesFromWidthAndHeightAttributesToStyle(AttributeOrEmpty(u8"width"),
                                                                                 value, style);
      return;
    }
    HTMLElement::CollectPresentationalHintsForAttribute(localName, namespaceURI, value, style);
  }

  RenderPtr<RenderElement> HTMLCanvasElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<RenderHTMLCanvas>(*this, krys::move(style));
  }

  // https://html.spec.whatwg.org/multipage/canvas.html#concept-canvas-set-bitmap-dimensions
  void HTMLCanvasElement::DidUpdateSizeProperties() noexcept
  {
    const bool hadImageBuffer = HasCreatedImageBuffer();

    // 1. Reset the rendering context to its default state.
    if (auto *context = DynamicDowncast<html::CanvasRenderingContext2D>(_context.get()))
    {
      context->Reset();
    }
    else
    {
      ResetGraphicsContextState();
    }

    // 2. Resize the output bitmap to the new width and height.
    // 3. Let canvas be the canvas element to which the rendering context's canvas attribute was initialized.
    // 4. If the numeric value of canvas's width content attribute differs from width, then set canvas's width
    //    content attribute to the shortest possible string representing width as a valid non-negative
    //    integer.
    // 5. If the numeric value of canvas's height content attribute differs from height, then set canvas's
    //    height content attribute to the shortest possible string representing height as a valid non-negative
    //    integer.
    // (The new size is the attributes', so they don't differ.)
    SizeI oldSize = Size();
    SizeI newSize(static_cast<int32>(Width()), static_cast<int32>(Height()));
    // If the size of an existing buffer matches, we can just clear it instead of reallocating.
    // This optimization is only done for 2D canvases for now.
    if (HasCreatedImageBuffer() && oldSize == newSize && _context && _context->Is2d() && Buffer())
    {
      if (!_didClearImageBuffer)
      {
        ClearImageBuffer();
      }
      return;
    }

    SetSize(newSize);
    SetHasCreatedImageBuffer(false);
    std::ignore = SetImageBuffer(nullptr);
    ClearCopiedImage();

    if (auto *context = DynamicDowncast<html::GPUBasedCanvasRenderingContext>(_context.get()))
    {
      context->Reshape();
    }

    if (BoxStyle() && (oldSize != Size() || hadImageBuffer))
    {
      MarkForLayout(oldSize != Size() ? dom::LayoutMark::NeedsBoxes : dom::LayoutMark::NeedsRepaint);
    }
    if (auto *canvasRenderer = DynamicDowncast<RenderHTMLCanvas>(Renderer()))
    {
      if (oldSize != Size())
      {
        canvasRenderer->CanvasSizeChanged();
        if (canvasRenderer->HasAcceleratedCompositing())
        {
          canvasRenderer->ContentChanged(ContentChangeType::Canvas);
        }
      }
      if (hadImageBuffer)
      {
        canvasRenderer->Repaint();
      }
    }
  }

  void HTMLCanvasElement::CreateImageBuffer() const noexcept
  {
    krys_debug_assert(!HasCreatedImageBuffer());

    SetHasCreatedImageBuffer(true);
    _didClearImageBuffer = true;
    std::ignore = SetImageBuffer(AllocateImageBuffer());

    if (_context && _context->Is2d())
    {
      // Recalculate compositing requirements if acceleration state changed.
      const_cast<HTMLCanvasElement *>(this)->InvalidateStyleAndLayerComposition();
      const_cast<HTMLCanvasElement *>(this)->MarkForLayout(dom::LayoutMark::NeedsRepaint);
      if (auto *renderer = GetRenderBox())
      {
        if (UsesContentsAsLayerContents())
        {
          renderer->ContentChanged(ContentChangeType::Canvas);
        }
      }
    }
  }

  NativeImage *HTMLCanvasElement::CopiedImage() const noexcept
  {
    if (!_copiedImage)
    {
      auto buffer = const_cast<HTMLCanvasElement *>(this)->MakeRenderingResultsAvailable();
      if (buffer)
      {
        _copiedImage = buffer->CopyNativeImage();
      }
    }
    return _copiedImage.get();
  }

  void HTMLCanvasElement::ClearCopiedImage() const noexcept
  {
    _copiedImage = nullptr;
    _didClearImageBuffer = false;
  }
}
