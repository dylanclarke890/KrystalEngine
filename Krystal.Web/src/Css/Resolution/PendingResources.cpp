/*
 * Copyright (C) 2016 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Resolution/PendingResources.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceLoader.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"

namespace krys::web::css
{
  namespace
  {
    void LoadPendingImage(web::Document &document, const StyleImage *styleImage) noexcept
    {
      if (!styleImage || !styleImage->IsPending())
      {
        return;
      }

      ResourceLoaderOptions options = CachedResourceLoader::DefaultCachedResourceOptions();

      const_cast<StyleImage &>(*styleImage).Load(document.GetCachedResourceLoader(), options);
    }
  }

  void LoadPendingResources(ComputedStyle &style, web::Document &document) noexcept
  {
    for (auto &backgroundLayer : style.BackgroundLayers().UsedValues())
    {
      LoadPendingImage(document, backgroundLayer.GetImage().TryStyleImage().get());
    }

    if (auto *contentData = style.Content().TryData())
    {
      for (auto &contentItem : contentData->List)
      {
        if (auto *image = std::get_if<computed::Content::Image>(&contentItem))
        {
          LoadPendingImage(document, image->Value.Value.get());
        }
      }
    }

    if (auto cursorImages = style.Cursor().Images)
    {
      for (auto &cursorImage : *cursorImages)
      {
        LoadPendingImage(document, cursorImage.Image.get());
      }
    }

    LoadPendingImage(document, style.ListStyleImage().TryStyleImage().get());
    LoadPendingImage(document, style.BorderImageSource().TryStyleImage().get());
    LoadPendingImage(document, style.MaskBorderSource().TryStyleImage().get());

    for (auto &maskLayer : style.MaskLayers().UsedValues())
    {
      LoadPendingImage(document, maskLayer.GetImage().TryStyleImage().get());
    }

    if (RefPtr<StyleImage> shapeValueImage = style.ShapeOutside().GetImage())
    {
      LoadPendingImage(document, shapeValueImage.get());
    }

    // Are there other pseudo-elements that need resource loading?
    if (auto *firstLineStyle = style.GetCachedPseudoStyle({css::PseudoElementType::FirstLine}))
    {
      LoadPendingResources(*firstLineStyle, document);
    }
  }
}
