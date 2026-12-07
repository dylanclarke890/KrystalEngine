/*
 * Copyright (C) 2024 Igalia S.L.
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

/*
 * Copyright (C) 2023 Sony Interactive Entertainment Inc. All rights reserved.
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

#include "Krystal.Web/Graphics/Fonts/WebFonts/WebFontData.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Types/SharedBuffer.hpp"
#include "Krystal.Text/FontTag.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontTechnology.hpp"
#include "Krystal.Web/Graphics/Fonts/FontCreationContext.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDatabase.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDescription.hpp"
#include "Krystal.Web/Graphics/Fonts/FontInstance.hpp"

namespace krys::web
{
  RefPtr<WebFontData> WebFontData::Create(SharedBuffer &buffer, const CSSOMString &itemInCollection) noexcept
  {
    // FIXME: The named face of a font collection, once collections are matched by name.
    (void)itemInCollection;
    auto bytes = buffer.GetSpan();
    auto data =
      text::FontFileData::Create(List<byte>(reinterpret_cast<const byte *>(bytes.data()),
                                            reinterpret_cast<const byte *>(bytes.data()) + bytes.size()));
    auto face = text::FreeTypeFace::Create(krys::move(data), 0);
    if (!face)
    {
      return nullptr;
    }
    return AdoptRef(*new WebFontData(krys::move(face)));
  }

  FontInstance WebFontData::CreateInstance(const FontDescription &description, bool bold, bool italic,
                                           const FontCreationContext &fontCreationContext) const noexcept
  {
    auto size = description.AdjustedSizeForFontFace(fontCreationContext.SizeAdjust());
    const auto &descriptors = fontCreationContext.FontFaceCapabilities();

    // A face that says nothing of a style it has an axis for reaches it, without synthesis (as Chrome).
    // Selection took it to be normal; an `ital` axis is always used, as its value isn't a range a descriptor
    // can limit.
    if (bold && !descriptors.Weight && Face->HasVariationAxis(text::FontTagValue("wght")))
    {
      bold = false;
    }
    if (italic
        && (Face->HasVariationAxis(text::FontTagValue("ital"))
            || (!descriptors.Slope && Face->HasVariationAxis(text::FontTagValue("slnt")))))
    {
      italic = false;
    }

    FontInstance instance {.Face = InstanceOfFace(*Face, description, descriptors),
                           .Size = size,
                           .Synthetic = {.Bold = bold, .Oblique = italic},
                           .Orientation = description.Orientation,
                           .WidthVariant = description.WidthVariant,
                           .RenderingMode = description.RenderingMode};
    ApplyFontSizeAdjust(instance, description.SizeAdjust, description.ComputedSize);
    ApplyFontFaceRules(instance, description, fontCreationContext);
    return instance;
  }

  bool WebFontData::SupportsFormat(CSSOMStringView format) noexcept
  {
    for (auto supported : {u8"truetype", u8"opentype", u8"woff2", u8"woff2-variations", u8"woff-variations",
                           u8"truetype-variations", u8"opentype-variations", u8"woff"})
    {
      if (text::IsASCIICaselessEqual(format, utf8_stringview(supported)))
      {
        return true;
      }
    }

    return false;
  }

  bool WebFontData::SupportsTechnology(css::FontTechnology technology) noexcept
  {
    using enum css::FontTechnology;

    switch (technology)
    {
      case ColorCbdt:
      case ColorColrv0:
      case ColorColrv1:
      case ColorSbix:
      case ColorSvg:
      case FeaturesAat:
      case FeaturesOpentype:
      case Palettes:
      case Variations:       return true;
      case FeaturesGraphite:
      case Incremental:
      case Invalid:          return false;
    }

    return false;
  }
}
