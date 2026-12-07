/*
 * Copyright (C) 2019 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials
 *    provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER “AS IS” AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/TypedOM/CSSImageValue.hpp"
#include "Krystal.Web/Css/Modules/Content/Specified/Content.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/ImageOrNone.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/ShapeOutside.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedStorage.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceLoader.hpp"
#include "Krystal.Web/Loader/Cache/MemoryCache.hpp"

namespace krys::web
{
  Ref<CSSImageValue> CSSImageValue::Create(css::specified::Image image, web::Document &document) noexcept
  {
    return AdoptRef(*new CSSImageValue(krys::move(image), document));
  }

  CSSImageValue::CSSImageValue(css::specified::Image image, web::Document &document) noexcept
      : _image(krys::move(image)), _document(CreateWeakPtr(&document))
  {
  }

  CSSImageValue::~CSSImageValue() noexcept = default;

  void CSSImageValue::Serialise(StringBuilder &builder, EnumSet<SerialisationArguments>) const noexcept
  {
    css::Serialise(builder, css::DefaultSerialisationContext(), _image);
  }

  Maybe<css::Property> CSSImageValue::ToDeclaration(css::PropertyId property) const noexcept
  {
    if (css::IsShorthand(property))
    {
      return null;
    }
    const auto *operations = &css::OperationsOfProperty(property);
    css::specified::ImageOrNone image {_image};
    if (operations == &css::SpecifiedType<css::specified::ImageOrNone>::Operations)
    {
      return css::Property(property, krys::move(image));
    }
    using Images = css::CommaSeparatedList<css::specified::ImageOrNone>;
    if (operations == &css::SpecifiedType<Images>::Operations)
    {
      Images images;
      images.Value.push_back(krys::move(image));
      return css::Property(property, krys::move(images));
    }
    if (property == css::PropertyId::ShapeOutside)
    {
      return css::Property(property, css::specified::ShapeOutside {_image});
    }
    if (property == css::PropertyId::Content)
    {
      css::specified::ContentList content;
      content.Items.Value.push_back(_image);
      return css::Property(property, css::specified::Content {krys::move(content)});
    }
    return null;
  }

  CachedImage *CSSImageValue::Image() const noexcept
  {
    const auto *imageUrl = std::get_if<css::specified::ImageUrl>(&_image.Value);
    if (!imageUrl || imageUrl->IsInvalid() || !_document)
    {
      return nullptr;
    }
    auto resourceUrl = MemoryCache::RemoveFragmentIdentifierIfNeeded(imageUrl->Location.Resolved);
    return DynamicDowncast<CachedImage>(_document->GetCachedResourceLoader().GetCachedResource(resourceUrl));
  }

  web::Document *CSSImageValue::Document() const noexcept
  {
    return _document.get();
  }
}
