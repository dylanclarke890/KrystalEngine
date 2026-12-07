/*
 * Copyright (C) 2007-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2010, 2011 Google Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Editing/EditingStyle.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/Css/Internals/Resolver.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ColorOrAuto.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSStyleProperties.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Extractor/Extractor.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StylePropertiesInlines.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/Css/Modules/Fonts/ResolveForFont.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontFamilies.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontSize.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontStyle.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontWeight.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextDecorationLine.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Css/Values/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValuePool.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/StyledElement.hpp"
#include "Krystal.Web/Dom/Nodes/Text.hpp"
#include "Krystal.Web/Dom/Ranges/SimpleRange.hpp"
#include "Krystal.Web/Dom/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Commands/ApplyStyleCommand.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/Editing/Markup/HTMLInterchange.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Editing/Selection/VisibleSelection.hpp"
#include "Krystal.Web/Editing/Selection/VisibleUnits.hpp"
#include "Krystal.Web/Graphics/Fonts/FontCache.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSelectionAlgorithm.hpp"
#include "Krystal.Web/Html/Elements/HTMLFontElement.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include <algorithm>
#include <array>

namespace krys::web
{
  using css::PropertyId;
  using css::ValueId;

  namespace
  {
    constexpr std::array EditingProperties {
      PropertyId::CaretColor,
      PropertyId::Color,
      PropertyId::FontFamily,
      PropertyId::FontSize,
      PropertyId::FontStyle,
      PropertyId::FontVariantCaps,
      PropertyId::FontWeight,
      PropertyId::LetterSpacing,
      PropertyId::Orphans,
      PropertyId::TextAlign,
      PropertyId::TextIndent,
      PropertyId::TextTransform,
      PropertyId::TextWrapMode,
      PropertyId::WhiteSpaceCollapse,
      PropertyId::Widows,
      PropertyId::WordSpacing,
      PropertyId::InternalTextDecorationsInEffect,

      // Non-inheritable properties
      PropertyId::BackgroundColor,
      PropertyId::TextDecorationLine,
      PropertyId::TextDecorationThickness,
      PropertyId::TextDecorationStyle,
      PropertyId::TextDecorationColor,
    };

    constexpr std::array PostLayoutEditingProperties {
      PropertyId::FontWeight, PropertyId::FontStyle, PropertyId::InternalTextDecorationsInEffect,
      PropertyId::Direction,  PropertyId::TextAlign, PropertyId::Color,
    };

    constexpr size_t NumAllEditingProperties = EditingProperties.size();
    constexpr size_t NumInheritableEditingProperties = NumAllEditingProperties - 5;

    enum class EditingPropertiesToInclude : uint8
    {
      OnlyInheritableEditingProperties,
      AllEditingProperties,
      PostLayoutProperties,
    };

    template <typename TStyleDeclaration>
    KRYS_NODISCARD Ref<css::MutableStyleProperties>
      CopyEditingProperties(TStyleDeclaration *style, EditingPropertiesToInclude type) noexcept
    {
      if (type == EditingPropertiesToInclude::AllEditingProperties)
      {
        return style->CopyProperties(Span<const PropertyId>(EditingProperties));
      }
      if (type == EditingPropertiesToInclude::PostLayoutProperties)
      {
        return style->CopyProperties(Span<const PropertyId>(PostLayoutEditingProperties));
      }
      return style->CopyProperties(
        Span<const PropertyId>(EditingProperties).first(NumInheritableEditingProperties));
    }

    KRYS_NODISCARD bool IsEditingProperty(PropertyId id) noexcept
    {
      return std::ranges::find(EditingProperties, id) != EditingProperties.end();
    }

    KRYS_NODISCARD Ref<css::MutableStyleProperties>
      CopyPropertiesFromComputedStyle(style::Extractor &computedStyle,
                                      EditingStyle::PropertiesToInclude propertiesToInclude) noexcept
    {
      switch (propertiesToInclude)
      {
        case EditingStyle::PropertiesToInclude::OnlyEditingInheritableProperties:
          return CopyEditingProperties(&computedStyle,
                                       EditingPropertiesToInclude::OnlyInheritableEditingProperties);
        case EditingStyle::PropertiesToInclude::EditingPropertiesInEffect:
          return CopyEditingProperties(&computedStyle, EditingPropertiesToInclude::AllEditingProperties);
        case EditingStyle::PropertiesToInclude::PostLayoutProperties:
          return CopyEditingProperties(&computedStyle, EditingPropertiesToInclude::PostLayoutProperties);
        case EditingStyle::PropertiesToInclude::AllProperties: break;
      }
      return computedStyle.CopyProperties();
    }

    KRYS_NODISCARD Ref<css::MutableStyleProperties>
      CopyPropertiesFromComputedStyle(Node *node,
                                      EditingStyle::PropertiesToInclude propertiesToInclude) noexcept
    {
      style::Extractor computedStyle(node);
      return CopyPropertiesFromComputedStyle(computedStyle, propertiesToInclude);
    }

    KRYS_NODISCARD RefPtr<css::Value> ExtractPropertyValue(const css::StyleProperties &style,
                                                           PropertyId propertyID) noexcept
    {
      return style.GetPropertyCSSValue(propertyID);
    }

    KRYS_NODISCARD RefPtr<css::Value> ExtractPropertyValue(style::Extractor &computedStyle,
                                                           PropertyId propertyID) noexcept
    {
      return computedStyle.PropertyValue(propertyID);
    }

    /// @brief The angle @p value, a `font-style`, gives `oblique`, or null if it doesn't give one (0 if it
    /// depends on the element).
    KRYS_NODISCARD Maybe<FontSelectionValue> FontObliqueAngleOf(const css::Value &value) noexcept
    {
      auto fontStyle = css::SpecifiedFrom<css::specified::FontStyle>(value);
      const auto *oblique =
        fontStyle ? std::get_if<css::specified::FontObliqueWithAngle>(&*fontStyle) : nullptr;
      if (!oblique)
      {
        return null;
      }
      const auto &angle = get<1>(*oblique);
      if (css::RequiresConversionData(angle))
      {
        return NormalItalicValue();
      }
      return FontSelectionValue {
        static_cast<float>(style::ConvertToStyleNoConversionDataRequired(angle).Value)};
    }

    /// @brief The number @p value, a `font-weight`, is, or null if it isn't one.
    KRYS_NODISCARD Maybe<FontSelectionValue> FontWeightNumberOf(const css::Value &value) noexcept
    {
      auto fontWeight = css::SpecifiedFrom<css::specified::FontWeight>(value);
      const auto *number = fontWeight ? std::get_if<css::specified::FontWeightNumber>(&*fontWeight) : nullptr;
      if (!number || css::RequiresConversionData(*number))
      {
        return null;
      }
      return FontSelectionValue {
        static_cast<float>(style::ConvertToStyleNoConversionDataRequired(*number).Value)};
    }

    // This synthesizes ValueId::Bold and ValueId::Italic when appropriate, and never returns
    // ValueId::Oblique.
    template <typename T>
    KRYS_NODISCARD ValueId IdentifierForStyleProperty(T &style, PropertyId propertyID) noexcept
    {
      RefPtr<css::Value> value = ExtractPropertyValue(style, propertyID);
      if (!value)
      {
        return ValueId::Invalid;
      }
      if (propertyID == PropertyId::FontStyle)
      {
        if (auto angle = FontObliqueAngleOf(*value))
        {
          return *angle >= ItalicThreshold() ? ValueId::Italic : ValueId::Normal;
        }
      }
      if (propertyID == PropertyId::FontWeight)
      {
        if (auto weight = FontWeightNumberOf(*value); weight && *weight >= BoldThreshold())
        {
          return ValueId::Bold;
        }
      }
      auto identifier = value->ValueId();
      if (identifier == ValueId::Oblique)
      {
        krys_debug_assert(propertyID == PropertyId::FontStyle);
        return ValueId::Italic;
      }
      return identifier;
    }

    enum class LegacyFontSizeMode : bool
    {
      AlwaysUseLegacyFontSize,
      UseLegacyFontSizeOnlyIfPixelValuesMatch,
    };

    KRYS_NODISCARD int32 LegacyFontSizeFromCSSValue(Document &document, const css::Value &value,
                                                    bool shouldUseFixedFontDefaultSize,
                                                    LegacyFontSizeMode mode) noexcept;

    KRYS_NODISCARD bool HasTransparentBackgroundColor(css::StyleProperties *style) noexcept;

    KRYS_NODISCARD RefPtr<css::Value> BackgroundColorInEffect(Node *node) noexcept;

    using DecorationLines = css::specified::TextDecorationLineKeywords;

    /// @brief The lines @p value, a `text-decoration-line`, draws, or null if it isn't a combination of them.
    KRYS_NODISCARD Maybe<DecorationLines> DecorationLinesOf(const css::Value *value) noexcept
    {
      const auto *typed = DynamicDowncast<css::TypedValue<css::specified::TextDecorationLine>>(value);
      const auto *lines = typed ? std::get_if<DecorationLines>(&typed->Get().Value) : nullptr;
      return lines ? Maybe<DecorationLines> {*lines} : null;
    }

    KRYS_NODISCARD Ref<css::Value> CreateDecorationLineValue(const DecorationLines &lines) noexcept
    {
      return css::TypedValue<css::specified::TextDecorationLine>::Create({lines});
    }

    KRYS_NODISCARD bool CompareCSSValuePtr(const RefPtr<css::Value> &first,
                                           const RefPtr<css::Value> &second) noexcept
    {
      if (first && second)
      {
        return first->Equals(*second);
      }
      return !first && !second;
    }
  }

  class HTMLElementEquivalent
  {
  protected:
    const PropertyId _propertyID;
    const RefPtr<css::PrimitiveValue> _primitiveValue;
    const Maybe<TagName> _tagName;

  public:
    HTMLElementEquivalent(PropertyId id, ValueId primitiveValue, TagName tagName) noexcept
        : _propertyID(id), _primitiveValue(css::PrimitiveValue::Create(primitiveValue)), _tagName(tagName)
    {
      krys_debug_assert(primitiveValue != ValueId::Invalid);
    }

    virtual ~HTMLElementEquivalent() noexcept = default;

    KRYS_NODISCARD virtual bool Matches(const Element &element) const noexcept
    {
      return !_tagName || IsHTMLElementOfType(&element, *_tagName);
    }

    KRYS_NODISCARD virtual bool HasAttribute() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool PropertyExistsInStyle(const EditingStyle &style) const noexcept
    {
      return style._mutableStyle && style._mutableStyle->GetPropertyCSSValue(_propertyID);
    }

    KRYS_NODISCARD virtual bool ValueIsPresentInStyle(Element &element,
                                                      const EditingStyle &style) const noexcept
    {
      return Matches(element)
             && style._mutableStyle->PropertyAsValueId(_propertyID) == _primitiveValue->ValueId();
    }

    virtual void AddToStyle(Element *, EditingStyle *style) const noexcept
    {
      style->SetProperty(_propertyID, _primitiveValue->CssText(css::DefaultSerialisationContext()));
    }

  protected:
    explicit HTMLElementEquivalent(PropertyId id) noexcept : _propertyID(id)
    {
    }

    HTMLElementEquivalent(PropertyId id, TagName tagName) noexcept : _propertyID(id), _tagName(tagName)
    {
    }
  };

  class HTMLTextDecorationEquivalent : public HTMLElementEquivalent
  {
  private:
    bool _isUnderline;

  public:
    HTMLTextDecorationEquivalent(ValueId primitiveValue, TagName tagName) noexcept
        : HTMLElementEquivalent(PropertyId::TextDecorationLine, primitiveValue, tagName),
          _isUnderline(primitiveValue == ValueId::Underline)
    {
    }

    KRYS_NODISCARD bool PropertyExistsInStyle(const EditingStyle &style) const noexcept override
    {
      if (ChangeInStyle(style) != TextDecorationChange::None)
      {
        return true;
      }

      if (!style._mutableStyle)
      {
        return false;
      }

      auto &mutableStyle = *style._mutableStyle;
      return mutableStyle.GetPropertyCSSValue(PropertyId::InternalTextDecorationsInEffect)
             || mutableStyle.GetPropertyCSSValue(PropertyId::TextDecorationLine);
    }

    KRYS_NODISCARD bool ValueIsPresentInStyle(Element &element,
                                              const EditingStyle &style) const noexcept override
    {
      if (!Matches(element))
      {
        return false;
      }
      auto change = ChangeInStyle(style);
      if (change != TextDecorationChange::None)
      {
        return change == TextDecorationChange::Add;
      }
      auto *mutableStyle = style.Style();
      RefPtr<css::Value> styleValue =
        mutableStyle->GetPropertyCSSValue(PropertyId::InternalTextDecorationsInEffect);
      if (!styleValue)
      {
        styleValue = mutableStyle->GetPropertyCSSValue(PropertyId::TextDecorationLine);
      }
      auto lines = DecorationLinesOf(styleValue.get());
      return lines && (_isUnderline ? lines->Underline.has_value() : lines->LineThrough.has_value());
    }

  private:
    KRYS_NODISCARD TextDecorationChange ChangeInStyle(const EditingStyle &style) const noexcept
    {
      return _isUnderline ? style.UnderlineChange() : style.StrikeThroughChange();
    }
  };

  namespace
  {
    KRYS_NODISCARD bool FontWeightValueIsBold(const css::Value &fontWeight) noexcept
    {
      if (auto number = FontWeightNumberOf(fontWeight))
      {
        return *number >= BoldThreshold();
      }
      return fontWeight.ValueId() == ValueId::Bold;
    }
  }

  class HTMLFontWeightEquivalent : public HTMLElementEquivalent
  {
  public:
    explicit HTMLFontWeightEquivalent(TagName tagName) noexcept
        : HTMLElementEquivalent(PropertyId::FontWeight, ValueId::Bold, tagName)
    {
    }

  private:
    KRYS_NODISCARD bool ValueIsPresentInStyle(Element &element,
                                              const EditingStyle &style) const noexcept override
    {
      RefPtr<css::Value> value = style._mutableStyle->GetPropertyCSSValue(_propertyID);
      return Matches(element) && value && FontWeightValueIsBold(*value);
    }
  };

  class HTMLAttributeEquivalent : public HTMLElementEquivalent
  {
  protected:
    DOMStringAtom _attrName;

  public:
    HTMLAttributeEquivalent(PropertyId id, TagName tagName, DOMStringAtom attrName) noexcept
        : HTMLElementEquivalent(id, tagName), _attrName(krys::move(attrName))
    {
    }

    HTMLAttributeEquivalent(PropertyId id, DOMStringAtom attrName) noexcept
        : HTMLElementEquivalent(id), _attrName(krys::move(attrName))
    {
    }

    KRYS_NODISCARD bool Matches(const Element &element) const noexcept override
    {
      return HTMLElementEquivalent::Matches(element) && element.HasAttribute(_attrName);
    }

    KRYS_NODISCARD bool HasAttribute() const noexcept override
    {
      return true;
    }

    KRYS_NODISCARD bool ValueIsPresentInStyle(Element &element,
                                              const EditingStyle &style) const noexcept override
    {
      RefPtr<css::Value> value = AttributeValueAsCSSValue(&element);
      RefPtr<css::Value> styleValue = style._mutableStyle->GetPropertyCSSValue(_propertyID);

      return CompareCSSValuePtr(value, styleValue);
    }

    void AddToStyle(Element *element, EditingStyle *style) const noexcept override
    {
      if (RefPtr<css::Value> value = AttributeValueAsCSSValue(element))
      {
        style->SetProperty(_propertyID, value->CssText(css::DefaultSerialisationContext()));
      }
    }

    KRYS_NODISCARD virtual RefPtr<css::Value> AttributeValueAsCSSValue(Element *element) const noexcept
    {
      krys_debug_assert(element);
      auto value = element->GetAttribute(_attrName);
      if (!value)
      {
        return nullptr;
      }

      auto dummyStyle = css::MutableStyleProperties::Create();
      (void)dummyStyle->SetProperty(_propertyID, *value);
      return dummyStyle->GetPropertyCSSValue(_propertyID);
    }

    KRYS_NODISCARD DOMStringAtom AttributeName() const noexcept
    {
      return _attrName;
    }
  };

  class HTMLFontSizeEquivalent : public HTMLAttributeEquivalent
  {
  public:
    HTMLFontSizeEquivalent() noexcept : HTMLAttributeEquivalent(PropertyId::FontSize, TagName::font, u8"size")
    {
    }

    KRYS_NODISCARD RefPtr<css::Value> AttributeValueAsCSSValue(Element *element) const noexcept override
    {
      krys_debug_assert(element);
      auto value = element->GetAttribute(_attrName);
      if (!value)
      {
        return nullptr;
      }
      auto size = HTMLFontElement::CSSValueFromFontSizeNumber(*value);
      if (!size)
      {
        return nullptr;
      }
      return css::PrimitiveValue::Create(*size);
    }
  };

  Ref<EditingStyle> EditingStyle::Create() noexcept
  {
    return CreateRef<EditingStyle>();
  }

  Ref<EditingStyle> EditingStyle::Create(Node *node, PropertiesToInclude propertiesToInclude) noexcept
  {
    return CreateRef<EditingStyle>(node, propertiesToInclude);
  }

  Ref<EditingStyle> EditingStyle::Create(const Position &position,
                                         PropertiesToInclude propertiesToInclude) noexcept
  {
    return CreateRef<EditingStyle>(position, propertiesToInclude);
  }

  Ref<EditingStyle> EditingStyle::Create(const css::StyleProperties *style) noexcept
  {
    return CreateRef<EditingStyle>(style);
  }

  Ref<EditingStyle> EditingStyle::Create(const CSSStyleProperties *style) noexcept
  {
    return CreateRef<EditingStyle>(style);
  }

  Ref<EditingStyle> EditingStyle::Create(PropertyId propertyID, const DOMString &value) noexcept
  {
    return CreateRef<EditingStyle>(propertyID, value);
  }

  Ref<EditingStyle> EditingStyle::Create(PropertyId propertyID, ValueId value) noexcept
  {
    return CreateRef<EditingStyle>(propertyID, value);
  }

  EditingStyle::EditingStyle() noexcept = default;

  EditingStyle::EditingStyle(Node *node, PropertiesToInclude propertiesToInclude) noexcept
  {
    Init(node, propertiesToInclude);
  }

  EditingStyle::EditingStyle(const Position &position, PropertiesToInclude propertiesToInclude) noexcept
  {
    Init(position.DeprecatedNode(), propertiesToInclude);
  }

  EditingStyle::EditingStyle(const CSSStyleProperties *style) noexcept
  {
    if (style)
    {
      _mutableStyle = style->CopyProperties();
    }
  }

  EditingStyle::EditingStyle(const css::StyleProperties *style) noexcept
  {
    if (style)
    {
      _mutableStyle = style->MutableCopy();
    }
  }

  EditingStyle::EditingStyle(PropertyId propertyID, const DOMString &value) noexcept
  {
    SetProperty(propertyID, value);
  }

  EditingStyle::EditingStyle(PropertyId propertyID, ValueId value) noexcept
  {
    _mutableStyle = css::MutableStyleProperties::Create();
    (void)_mutableStyle->SetProperty(propertyID, value);
  }

  EditingStyle::~EditingStyle() noexcept = default;

  namespace
  {
    KRYS_NODISCARD Colour CSSValueToColor(const css::Value *value) noexcept
    {
      if (!value)
      {
        return Colour::transparentBlack;
      }

      const css::specified::Color *specified = nullptr;
      if (const auto *colorValue = DynamicDowncast<css::TypedValue<css::specified::Color>>(*value))
      {
        specified = &colorValue->Get();
      }
      else if (const auto *colorOrAuto =
                 DynamicDowncast<css::TypedValue<css::specified::ColorOrAuto>>(*value))
      {
        specified = std::get_if<css::specified::Color>(&colorOrAuto->Get());
      }
      auto color = specified ? specified->GetAbsoluteColor() : Colour {};
      if (!color.IsValid())
      {
        return Colour::transparentBlack;
      }
      return color;
    }

    template <typename T>
    KRYS_NODISCARD Colour TextColorFromStyle(T &style) noexcept
    {
      return CSSValueToColor(ExtractPropertyValue(style, PropertyId::Color).get());
    }

    template <typename T>
    KRYS_NODISCARD Colour CaretColorFromStyle(T &style) noexcept
    {
      return CSSValueToColor(ExtractPropertyValue(style, PropertyId::CaretColor).get());
    }

    template <typename T>
    KRYS_NODISCARD Colour BackgroundColorFromStyle(T &style) noexcept
    {
      return CSSValueToColor(ExtractPropertyValue(style, PropertyId::BackgroundColor).get());
    }

    KRYS_NODISCARD Colour RGBABackgroundColorInEffect(Node *node) noexcept
    {
      return CSSValueToColor(BackgroundColorInEffect(node).get());
    }

    KRYS_NODISCARD ValueId TextAlignResolvingStartAndEnd(ValueId textAlign, ValueId direction) noexcept
    {
      switch (textAlign)
      {
        case ValueId::Center:
        case ValueId::InternalCenter: return ValueId::Center;
        case ValueId::Justify:        return ValueId::Justify;
        case ValueId::Left:
        case ValueId::InternalLeft:   return ValueId::Left;
        case ValueId::Right:
        case ValueId::InternalRight:  return ValueId::Right;
        case ValueId::Start:          return direction != ValueId::Rtl ? ValueId::Left : ValueId::Right;
        case ValueId::End:            return direction == ValueId::Rtl ? ValueId::Right : ValueId::Left;
        default:                      break;
      }
      return ValueId::Invalid;
    }

    template <typename T>
    KRYS_NODISCARD ValueId TextAlignResolvingStartAndEnd(T &style) noexcept
    {
      return TextAlignResolvingStartAndEnd(IdentifierForStyleProperty(style, PropertyId::TextAlign),
                                           IdentifierForStyleProperty(style, PropertyId::Direction));
    }
  }

  void EditingStyle::Init(Node *initialNode, PropertiesToInclude propertiesToInclude) noexcept
  {
    RefPtr<Node> node = ShareRefPtr(initialNode);
    if (auto *tabSpan = ParentTabSpanNode(node.get()))
    {
      node = ShareRefPtr<Node>(tabSpan->ParentNode());
    }
    else if (TabSpanNode(node.get()))
    {
      node = ShareRefPtr<Node>(node->ParentNode());
    }

    style::Extractor computedStyleAtPosition(node.get());
    // FIXME: It's strange to not set background-color and text-decoration when propertiesToInclude is
    // EditingPropertiesInEffect. However the selection boundaries test fails without this ternary.
    _mutableStyle = CopyPropertiesFromComputedStyle(
      computedStyleAtPosition, propertiesToInclude == PropertiesToInclude::EditingPropertiesInEffect
                                 ? PropertiesToInclude::OnlyEditingInheritableProperties
                                 : propertiesToInclude);

    auto &mutableStyle = *_mutableStyle;
    if (propertiesToInclude == PropertiesToInclude::EditingPropertiesInEffect)
    {
      if (RefPtr<css::Value> value = BackgroundColorInEffect(node.get()))
      {
        (void)mutableStyle.SetProperty(PropertyId::BackgroundColor,
                                       value->CssText(css::DefaultSerialisationContext()));
      }
      if (RefPtr<css::Value> value =
            computedStyleAtPosition.PropertyValue(PropertyId::InternalTextDecorationsInEffect))
      {
        (void)mutableStyle.SetProperty(PropertyId::TextDecorationLine,
                                       value->CssText(css::DefaultSerialisationContext()));
        (void)mutableStyle.SetProperty(PropertyId::TextDecorationThickness, ValueId::Auto);
        (void)mutableStyle.SetProperty(PropertyId::TextDecorationStyle, ValueId::Solid);
        (void)mutableStyle.SetProperty(PropertyId::TextDecorationColor, ValueId::Currentcolor);
        (void)mutableStyle.RemoveProperty(PropertyId::InternalTextDecorationsInEffect);
      }
    }

    if (node && node->ComputedStyle())
    {
      bool shouldSetFontSize = false;
      {
        auto *renderStyle = node->ComputedStyle();
        shouldSetFontSize = renderStyle->GetFontDescription().KeywordSize;
      }

      if (shouldSetFontSize)
      {
        if (auto cssValue = computedStyleAtPosition.GetFontSizeCSSValuePreferringKeyword())
        {
          (void)mutableStyle.SetProperty(PropertyId::FontSize,
                                         cssValue->CssText(css::DefaultSerialisationContext()));
        }
      }
    }

    _shouldUseFixedDefaultFontSize = computedStyleAtPosition.UseFixedFontDefaultSize();
  }

  void EditingStyle::SetProperty(PropertyId propertyID, const DOMString &value,
                                 css::IsImportant important) noexcept
  {
    if (!_mutableStyle)
    {
      _mutableStyle = css::MutableStyleProperties::Create();
    }

    (void)_mutableStyle->SetProperty(propertyID, value, important);
  }

  bool EditingStyle::IsEmpty() const noexcept
  {
    return (!_mutableStyle || _mutableStyle->empty()) && UnderlineChange() == TextDecorationChange::None
           && StrikeThroughChange() == TextDecorationChange::None;
  }

  Ref<css::MutableStyleProperties> EditingStyle::StyleWithResolvedTextDecorations() const noexcept
  {
    bool hasTextDecorationChanges =
      UnderlineChange() != TextDecorationChange::None || StrikeThroughChange() != TextDecorationChange::None;
    if (_mutableStyle && !hasTextDecorationChanges)
    {
      return ShareRef(*_mutableStyle);
    }

    Ref<css::MutableStyleProperties> style =
      _mutableStyle ? _mutableStyle->MutableCopy() : css::MutableStyleProperties::Create();

    DecorationLines lines;
    if (UnderlineChange() == TextDecorationChange::Add)
    {
      lines.Underline.emplace();
    }
    if (StrikeThroughChange() == TextDecorationChange::Add)
    {
      lines.LineThrough.emplace();
    }
    if (lines == DecorationLines {})
    {
      (void)style->RemoveProperty(PropertyId::TextDecorationLine);
    }
    else
    {
      style->SetProperty(PropertyId::TextDecorationLine, CreateDecorationLineValue(lines));
    }

    (void)style->SetProperty(PropertyId::TextDecorationThickness, ValueId::Auto);
    (void)style->SetProperty(PropertyId::TextDecorationStyle, ValueId::Solid);
    (void)style->SetProperty(PropertyId::TextDecorationColor, ValueId::Currentcolor);

    return style;
  }

  Maybe<WritingDirection> EditingStyle::TextDirection() const noexcept
  {
    if (!_mutableStyle)
    {
      return null;
    }

    auto unicodeBidi = _mutableStyle->PropertyAsValueId(PropertyId::UnicodeBidi);

    if (unicodeBidi == ValueId::Embed)
    {
      auto direction = _mutableStyle->PropertyAsValueId(PropertyId::Direction);
      if (!direction)
      {
        return null;
      }

      return direction == ValueId::Ltr ? WritingDirection::LeftToRight : WritingDirection::RightToLeft;
    }

    if (unicodeBidi == ValueId::Normal)
    {
      return WritingDirection::Natural;
    }

    return null;
  }

  void EditingStyle::SetStyle(RefPtr<css::MutableStyleProperties> &&style) noexcept
  {
    _mutableStyle = krys::move(style);
    // FIXME: We should be able to figure out whether or not font is fixed width for mutable style.
    // We need to check font-family is monospace as in FontDescription but we don't want to duplicate code
    // here.
    _shouldUseFixedDefaultFontSize = false;
  }

  void EditingStyle::OverrideWithStyle(const css::StyleProperties &style) noexcept
  {
    MergeStyle(&style, CSSPropertyOverrideMode::OverrideValues);
  }

  namespace
  {
    template <typename Keyword>
    void ApplyTextDecorationChange(Maybe<Keyword> &line, TextDecorationChange change) noexcept
    {
      switch (change)
      {
        case TextDecorationChange::None:   break;
        case TextDecorationChange::Add:    line.emplace(); break;
        case TextDecorationChange::Remove: line.reset(); break;
      }
    }
  }

  void EditingStyle::OverrideTypingStyleAt(const EditingStyle &style, const Position &position) noexcept
  {
    MergeStyle(style._mutableStyle.get(), CSSPropertyOverrideMode::OverrideValues);

    PrepareToApplyAt(position, ShouldPreserveWritingDirection::Yes);

    auto underlineChange = style.UnderlineChange();
    auto strikeThroughChange = style.StrikeThroughChange();
    if (underlineChange == TextDecorationChange::None && strikeThroughChange == TextDecorationChange::None)
    {
      return;
    }

    if (!_mutableStyle)
    {
      _mutableStyle = css::MutableStyleProperties::Create();
    }

    RefPtr<css::Value> value =
      _mutableStyle->GetPropertyCSSValue(PropertyId::InternalTextDecorationsInEffect);
    auto lines = DecorationLinesOf(value.get()).value_or(DecorationLines {});
    ApplyTextDecorationChange(lines.Underline, underlineChange);
    ApplyTextDecorationChange(lines.LineThrough, strikeThroughChange);
    _mutableStyle->SetProperty(PropertyId::InternalTextDecorationsInEffect, CreateDecorationLineValue(lines));
  }

  void EditingStyle::Clear() noexcept
  {
    _mutableStyle = nullptr;
    _shouldUseFixedDefaultFontSize = false;
    SetUnderlineChange(TextDecorationChange::None);
    SetStrikeThroughChange(TextDecorationChange::None);
  }

  Ref<EditingStyle> EditingStyle::Copy() const noexcept
  {
    auto copy = EditingStyle::Create();
    if (_mutableStyle)
    {
      copy->_mutableStyle = _mutableStyle->MutableCopy();
    }
    copy->_shouldUseFixedDefaultFontSize = _shouldUseFixedDefaultFontSize;
    copy->_underlineChange = _underlineChange;
    copy->_strikeThroughChange = _strikeThroughChange;
    return copy;
  }

  namespace
  {
    // This is the list of properties we want to copy in the CopyBlockProperties() function.
    // It is the list of CSS properties that apply specially to block-level elements.
    constexpr std::array BlockProperties {
      PropertyId::Orphans,
      PropertyId::Overflow, // This can be also be applied to replaced elements
      PropertyId::ColumnCount,     PropertyId::ColumnGap,       PropertyId::RowGap,
      PropertyId::ColumnRuleColor, PropertyId::ColumnRuleStyle, PropertyId::ColumnRuleWidth,
      PropertyId::ColumnWidth,     PropertyId::TextAlign,       PropertyId::TextAlignLast,
      PropertyId::TextJustify,     PropertyId::TextIndent,      PropertyId::Widows,
    };
  }

  Ref<EditingStyle> EditingStyle::ExtractAndRemoveBlockProperties() noexcept
  {
    auto result = EditingStyle::Create();
    if (_mutableStyle)
    {
      result->_mutableStyle = _mutableStyle->CopyProperties(Span<const PropertyId>(BlockProperties));
      (void)_mutableStyle->RemoveProperties(Span<const PropertyId>(BlockProperties));
    }
    return result;
  }

  Ref<EditingStyle> EditingStyle::ExtractAndRemoveTextDirection() noexcept
  {
    auto textDirection = EditingStyle::Create();
    textDirection->_mutableStyle = css::MutableStyleProperties::Create();
    auto &mutableStyleForTextDirection = *textDirection->_mutableStyle;
    auto &mutableStyle = *_mutableStyle;
    (void)mutableStyleForTextDirection.SetProperty(
      PropertyId::UnicodeBidi, ValueId::Embed,
      css::IsImportant(mutableStyle.PropertyIsImportant(PropertyId::UnicodeBidi)));
    (void)mutableStyleForTextDirection.SetProperty(
      PropertyId::Direction, mutableStyle.GetPropertyValue(PropertyId::Direction),
      css::IsImportant(mutableStyle.PropertyIsImportant(PropertyId::Direction)));

    (void)mutableStyle.RemoveProperty(PropertyId::UnicodeBidi);
    (void)mutableStyle.RemoveProperty(PropertyId::Direction);

    return textDirection;
  }

  void EditingStyle::RemoveBlockProperties() noexcept
  {
    if (!_mutableStyle)
    {
      return;
    }

    (void)_mutableStyle->RemoveProperties(Span<const PropertyId>(BlockProperties));
  }

  void EditingStyle::RemoveStyleAddedByNode(Node *node) noexcept
  {
    if (!node || !node->ParentNode())
    {
      return;
    }
    auto parentStyle =
      CopyPropertiesFromComputedStyle(node->ParentNode(), PropertiesToInclude::EditingPropertiesInEffect);
    auto nodeStyle = CopyPropertiesFromComputedStyle(node, PropertiesToInclude::EditingPropertiesInEffect);
    RemoveEquivalentProperties(*parentStyle);
    RemoveEquivalentProperties(*nodeStyle);
  }

  void EditingStyle::RemoveStyleConflictingWithStyleOfNode(Node &node) noexcept
  {
    if (!node.ParentNode() || !_mutableStyle)
    {
      return;
    }

    auto parentStyle =
      CopyPropertiesFromComputedStyle(node.ParentNode(), PropertiesToInclude::EditingPropertiesInEffect);
    auto nodeStyle = EditingStyle::Create(&node, PropertiesToInclude::EditingPropertiesInEffect);
    nodeStyle->RemoveEquivalentProperties(*parentStyle);

    for (auto property : *nodeStyle->Style())
    {
      (void)_mutableStyle->RemoveProperty(property.Id());
    }
  }

  void EditingStyle::CollapseTextDecorationProperties() noexcept
  {
    if (!_mutableStyle)
    {
      return;
    }

    auto &mutableStyle = *_mutableStyle;
    RefPtr<css::Value> textDecorationsInEffect =
      mutableStyle.GetPropertyCSSValue(PropertyId::InternalTextDecorationsInEffect);
    if (!textDecorationsInEffect)
    {
      return;
    }

    if (DecorationLinesOf(textDecorationsInEffect.get()))
    {
      auto isImportant = css::IsImportant(mutableStyle.PropertyIsImportant(PropertyId::TextDecorationLine));
      (void)mutableStyle.SetProperty(PropertyId::TextDecoration,
                                     textDecorationsInEffect->CssText(css::DefaultSerialisationContext()),
                                     isImportant);
    }
    else
    {
      (void)mutableStyle.RemoveProperty(PropertyId::TextDecoration);
    }
    (void)mutableStyle.RemoveProperty(PropertyId::InternalTextDecorationsInEffect);
  }

  namespace
  {
    // CSS properties that create a visual difference only when applied to text.
    constexpr std::array TextOnlyProperties {
      PropertyId::TextDecorationLine,
      PropertyId::InternalTextDecorationsInEffect,
      PropertyId::FontStyle,
      PropertyId::FontWeight,
      PropertyId::Color,
    };

    template <typename T>
    KRYS_NODISCARD Ref<css::MutableStyleProperties>
      GetPropertiesNotIn(css::StyleProperties &styleWithRedundantProperties, T &baseStyle) noexcept;
  }

  TriState EditingStyle::TriStateOfStyle(EditingStyle *style) const noexcept
  {
    if (!style || !style->_mutableStyle)
    {
      return TriState::False;
    }
    return TriStateOfStyle(*style->_mutableStyle, ShouldIgnoreTextOnlyProperties::No);
  }

  template <typename T>
  TriState EditingStyle::TriStateOfStyle(
    T &styleToCompare, ShouldIgnoreTextOnlyProperties shouldIgnoreTextOnlyProperties) const noexcept
  {
    if (!_mutableStyle)
    {
      return TriState::True;
    }

    auto difference = GetPropertiesNotIn(*_mutableStyle, styleToCompare);

    if (shouldIgnoreTextOnlyProperties == ShouldIgnoreTextOnlyProperties::Yes)
    {
      (void)difference->RemoveProperties(Span<const PropertyId>(TextOnlyProperties));
    }

    if (difference->empty())
    {
      return TriState::True;
    }
    if (difference->size() == _mutableStyle->size())
    {
      return TriState::False;
    }

    return TriState::Indeterminate;
  }

  TriState EditingStyle::TriStateOfStyle(const VisibleSelection &selection) const noexcept
  {
    if (!selection.IsCaretOrRange())
    {
      return TriState::False;
    }

    if (selection.IsCaret())
    {
      return TriStateOfStyle(EditingStyle::StyleAtSelectionStart(selection).get());
    }

    TriState state = TriState::False;
    bool nodeIsStart = true;
    for (auto *node = selection.Start().DeprecatedNode(); node; node = dom::TreeQueries::Next(*node))
    {
      if (node->Renderer() && node->HasEditableStyle())
      {
        style::Extractor computedStyle(node);
        TriState nodeState =
          TriStateOfStyle(computedStyle, Is<Text>(*node) ? ShouldIgnoreTextOnlyProperties::No
                                                         : ShouldIgnoreTextOnlyProperties::Yes);
        if (nodeIsStart)
        {
          state = nodeState;
          nodeIsStart = false;
        }
        else if (state != nodeState && Is<Text>(*node))
        {
          state = TriState::Indeterminate;
          break;
        }
      }

      if (node == selection.End().DeprecatedNode())
      {
        break;
      }
    }

    return state;
  }

  bool EditingStyle::ConflictsWithInlineStyleOfElement(StyledElement &element,
                                                       RefPtr<css::MutableStyleProperties> *newInlineStylePtr,
                                                       EditingStyle *extractedStyle) const noexcept
  {
    RefPtr<const css::StyleProperties> inlineStyle = ShareRefPtr(element.InlineStyle());
    if (!inlineStyle)
    {
      return false;
    }
    bool conflicts = false;
    RefPtr<css::MutableStyleProperties> newInlineStyle;
    if (newInlineStylePtr)
    {
      newInlineStyle = inlineStyle->MutableCopy();
      *newInlineStylePtr = newInlineStyle;
    }

    bool shouldRemoveUnderline = UnderlineChange() == TextDecorationChange::Remove;
    bool shouldRemoveStrikeThrough = StrikeThroughChange() == TextDecorationChange::Remove;
    if (shouldRemoveUnderline || shouldRemoveStrikeThrough)
    {
      if (auto lines =
            DecorationLinesOf(inlineStyle->GetPropertyCSSValue(PropertyId::TextDecorationLine).get()))
      {
        auto newLines = *lines;
        DecorationLines extractedLines;

        if (shouldRemoveUnderline && lines->Underline)
        {
          if (!newInlineStyle)
          {
            return true;
          }
          newLines.Underline.reset();
          extractedLines.Underline.emplace();
        }

        if (shouldRemoveStrikeThrough && lines->LineThrough)
        {
          if (!newInlineStyle)
          {
            return true;
          }
          newLines.LineThrough.reset();
          extractedLines.LineThrough.emplace();
        }

        if (extractedLines != DecorationLines {})
        {
          conflicts = true;
          if (newLines == DecorationLines {})
          {
            (void)newInlineStyle->RemoveProperty(PropertyId::TextDecoration);
          }
          else
          {
            (void)newInlineStyle->SetProperty(PropertyId::TextDecorationThickness, ValueId::Auto);
            (void)newInlineStyle->SetProperty(PropertyId::TextDecorationStyle, ValueId::Solid);
            (void)newInlineStyle->SetProperty(PropertyId::TextDecorationColor, ValueId::Currentcolor);
            newInlineStyle->SetProperty(PropertyId::TextDecorationLine, CreateDecorationLineValue(newLines));
          }
          if (extractedStyle)
          {
            auto isImportant =
              css::IsImportant(inlineStyle->PropertyIsImportant(PropertyId::TextDecorationLine));
            extractedStyle->SetProperty(
              PropertyId::TextDecoration,
              CreateDecorationLineValue(extractedLines)->CssText(css::DefaultSerialisationContext()),
              isImportant);
          }
        }
      }
    }

    if (!_mutableStyle)
    {
      return conflicts;
    }

    for (auto property : *_mutableStyle)
    {
      auto propertyID = property.Id();

      // We don't override whitespace property of a tab span because that would collapse the tab into a space.
      if ((propertyID == PropertyId::WhiteSpaceCollapse || propertyID == PropertyId::TextWrapMode)
          && TabSpanNode(&element))
      {
        continue;
      }

      if (propertyID == PropertyId::InternalTextDecorationsInEffect
          && inlineStyle->GetPropertyCSSValue(PropertyId::TextDecorationLine))
      {
        if (!newInlineStyle)
        {
          return true;
        }
        conflicts = true;
        (void)newInlineStyle->RemoveProperty(PropertyId::TextDecoration);
        if (extractedStyle)
        {
          auto isImportant =
            css::IsImportant(inlineStyle->PropertyIsImportant(PropertyId::TextDecorationLine));
          extractedStyle->SetProperty(PropertyId::TextDecoration,
                                      inlineStyle->GetPropertyValue(PropertyId::TextDecorationLine),
                                      isImportant);
        }
      }

      if (!inlineStyle->GetPropertyCSSValue(propertyID))
      {
        continue;
      }

      if (propertyID == PropertyId::UnicodeBidi && inlineStyle->GetPropertyCSSValue(PropertyId::Direction))
      {
        if (!newInlineStyle)
        {
          return true;
        }
        conflicts = true;
        (void)newInlineStyle->RemoveProperty(PropertyId::Direction);
        if (extractedStyle)
        {
          auto isImportant = css::IsImportant(inlineStyle->PropertyIsImportant(propertyID));
          extractedStyle->SetProperty(propertyID, inlineStyle->GetPropertyValue(propertyID), isImportant);
        }
      }

      if (!newInlineStyle)
      {
        return true;
      }

      conflicts = true;
      (void)newInlineStyle->RemoveProperty(propertyID);
      if (extractedStyle)
      {
        auto isImportant = css::IsImportant(inlineStyle->PropertyIsImportant(propertyID));
        extractedStyle->SetProperty(propertyID, inlineStyle->GetPropertyValue(propertyID), isImportant);
      }
    }

    return conflicts;
  }

  namespace
  {
    KRYS_NODISCARD Span<const HTMLElementEquivalent *const> HTMLElementEquivalents() noexcept
    {
      static const HTMLElementEquivalent *const equivalents[] = {
        new HTMLFontWeightEquivalent(TagName::b),
        new HTMLFontWeightEquivalent(TagName::strong),

        new HTMLElementEquivalent(PropertyId::VerticalAlign, ValueId::Sub, TagName::sub),
        new HTMLElementEquivalent(PropertyId::VerticalAlign, ValueId::Super, TagName::sup),
        new HTMLElementEquivalent(PropertyId::FontStyle, ValueId::Italic, TagName::i),
        new HTMLElementEquivalent(PropertyId::FontStyle, ValueId::Italic, TagName::em),

        new HTMLTextDecorationEquivalent(ValueId::Underline, TagName::u),
        new HTMLTextDecorationEquivalent(ValueId::LineThrough, TagName::s),
        new HTMLTextDecorationEquivalent(ValueId::LineThrough, TagName::strike),
      };
      return equivalents;
    }

    KRYS_NODISCARD Span<const HTMLAttributeEquivalent *const> HTMLAttributeEquivalents() noexcept
    {
      static const HTMLAttributeEquivalent *const equivalents[] = {
        // ElementIsStyledSpanOrHTMLEquivalent depends on the fact each HTMLAttributeEquivalent matches
        // exactly
        // one attribute of exactly one element except dir.
        new HTMLAttributeEquivalent(PropertyId::Color, TagName::font, u8"color"),
        new HTMLAttributeEquivalent(PropertyId::FontFamily, TagName::font, u8"face"),
        new HTMLFontSizeEquivalent,

        new HTMLAttributeEquivalent(PropertyId::Direction, u8"dir"),
        new HTMLAttributeEquivalent(PropertyId::UnicodeBidi, u8"dir"),
      };
      return equivalents;
    }
  }

  bool EditingStyle::ConflictsWithImplicitStyleOfElement(
    Element &element, EditingStyle *extractedStyle,
    ShouldExtractMatchingStyle shouldExtractMatchingStyle) const noexcept
  {
    if (IsEmpty())
    {
      return false;
    }

    for (auto *equivalent : HTMLElementEquivalents())
    {
      if (equivalent->Matches(element) && equivalent->PropertyExistsInStyle(*this)
          && (shouldExtractMatchingStyle == ShouldExtractMatchingStyle::Yes
              || !equivalent->ValueIsPresentInStyle(element, *this)))
      {
        if (extractedStyle)
        {
          equivalent->AddToStyle(&element, extractedStyle);
        }
        return true;
      }
    }
    return false;
  }

  bool EditingStyle::ConflictsWithImplicitStyleOfAttributes(Element &element) const noexcept
  {
    if (IsEmpty())
    {
      return false;
    }

    for (auto *equivalent : HTMLAttributeEquivalents())
    {
      if (equivalent->Matches(element) && equivalent->PropertyExistsInStyle(*this)
          && !equivalent->ValueIsPresentInStyle(element, *this))
      {
        return true;
      }
    }

    return false;
  }

  bool EditingStyle::ExtractConflictingImplicitStyleOfAttributes(
    Element &element, ShouldPreserveWritingDirection shouldPreserveWritingDirection,
    EditingStyle *extractedStyle, List<DOMStringAtom> &conflictingAttributes,
    ShouldExtractMatchingStyle shouldExtractMatchingStyle) const noexcept
  {
    // HTMLAttributeEquivalent::AddToStyle doesn't support unicode-bidi and direction properties
    krys_debug_assert(!extractedStyle
                      || shouldPreserveWritingDirection == ShouldPreserveWritingDirection::Yes);
    if (!_mutableStyle)
    {
      return false;
    }

    bool removed = false;
    for (auto *equivalent : HTMLAttributeEquivalents())
    {
      // unicode-bidi and direction are pushed down separately so don't push down with other styles.
      if (shouldPreserveWritingDirection == ShouldPreserveWritingDirection::Yes
          && equivalent->AttributeName() == u8"dir")
      {
        continue;
      }

      if (!equivalent->Matches(element) || !equivalent->PropertyExistsInStyle(*this)
          || (shouldExtractMatchingStyle == ShouldExtractMatchingStyle::No
              && equivalent->ValueIsPresentInStyle(element, *this)))
      {
        continue;
      }

      if (extractedStyle)
      {
        equivalent->AddToStyle(&element, extractedStyle);
      }
      conflictingAttributes.push_back(equivalent->AttributeName());
      removed = true;
    }

    return removed;
  }

  bool EditingStyle::StyleIsPresentInComputedStyleOfNode(Node &node) const noexcept
  {
    if (IsEmpty())
    {
      return true;
    }
    style::Extractor computedStyle(&node);

    bool shouldAddUnderline = UnderlineChange() == TextDecorationChange::Add;
    bool shouldAddLineThrough = StrikeThroughChange() == TextDecorationChange::Add;
    if (shouldAddUnderline || shouldAddLineThrough)
    {
      RefPtr<css::Value> value = computedStyle.PropertyValue(PropertyId::TextDecorationLine);
      auto lines = DecorationLinesOf(value.get()).value_or(DecorationLines {});
      if ((shouldAddUnderline && !lines.Underline) || (shouldAddLineThrough && !lines.LineThrough))
      {
        return false;
      }
    }

    return !_mutableStyle || GetPropertiesNotIn(*_mutableStyle, computedStyle)->empty();
  }

  bool EditingStyle::ElementIsStyledSpanOrHTMLEquivalent(const Element &element) noexcept
  {
    bool elementIsSpanOrElementEquivalent = false;
    if (IsHTMLElementOfType(&element, TagName::span))
    {
      elementIsSpanOrElementEquivalent = true;
    }
    else
    {
      for (auto *equivalent : HTMLElementEquivalents())
      {
        if (equivalent->Matches(element))
        {
          elementIsSpanOrElementEquivalent = true;
          break;
        }
      }
    }

    if (!element.HasAttributes())
    {
      return elementIsSpanOrElementEquivalent; // span, b, etc... without any attributes
    }

    uint32 matchedAttributes = 0;
    for (auto *equivalent : HTMLAttributeEquivalents())
    {
      if (equivalent->Matches(element) && equivalent->AttributeName() != u8"dir")
      {
        matchedAttributes++;
      }
    }

    if (!elementIsSpanOrElementEquivalent && !matchedAttributes)
    {
      return false; // element is not a span, a html element equivalent, or font element.
    }

    if (element.HasAttribute(u8"style"))
    {
      if (auto *styledElement = DynamicDowncast<StyledElement>(element))
      {
        if (auto *style = styledElement->InlineStyle())
        {
          for (auto property : *style)
          {
            if (!IsEditingProperty(property.Id()))
            {
              return false;
            }
          }
        }
      }
      matchedAttributes++;
    }

    // font with color attribute, span with style attribute, etc...
    auto attributeCount = static_cast<uint32>(element.AttributeList().size());
    krys_debug_assert(matchedAttributes <= attributeCount);
    return matchedAttributes >= attributeCount;
  }

  void EditingStyle::PrepareToApplyAt(const Position &position,
                                      ShouldPreserveWritingDirection shouldPreserveWritingDirection) noexcept
  {
    if (!_mutableStyle)
    {
      return;
    }
    auto &mutableStyle = *_mutableStyle;

    // ReplaceSelectionCommand::HandleStyleSpans() requires that this function only removes the editing style.
    // If this function was modified in the future to delete all redundant properties, then add a boolean
    // value to indicate which one of editingStyleAtPosition or computedStyle is called.
    auto editingStyleAtPosition =
      EditingStyle::Create(position, PropertiesToInclude::EditingPropertiesInEffect);
    auto &styleAtPosition = *editingStyleAtPosition->_mutableStyle;

    Maybe<ValueId> unicodeBidi;
    Maybe<ValueId> direction;
    if (shouldPreserveWritingDirection == ShouldPreserveWritingDirection::Yes)
    {
      unicodeBidi = mutableStyle.PropertyAsValueId(PropertyId::UnicodeBidi);
      direction = mutableStyle.PropertyAsValueId(PropertyId::Direction);
    }

    RemoveEquivalentProperties(styleAtPosition);

    if (TextAlignResolvingStartAndEnd(mutableStyle) == TextAlignResolvingStartAndEnd(styleAtPosition))
    {
      (void)mutableStyle.RemoveProperty(PropertyId::TextAlign);
    }

    if (EqualIgnoringSemanticColour(TextColorFromStyle(mutableStyle), TextColorFromStyle(styleAtPosition)))
    {
      (void)mutableStyle.RemoveProperty(PropertyId::Color);
    }

    if (EqualIgnoringSemanticColour(CaretColorFromStyle(mutableStyle), CaretColorFromStyle(styleAtPosition)))
    {
      (void)mutableStyle.RemoveProperty(PropertyId::CaretColor);
    }

    if (HasTransparentBackgroundColor(&mutableStyle)
        || CSSValueToColor(mutableStyle.GetPropertyCSSValue(PropertyId::BackgroundColor).get())
             == RGBABackgroundColorInEffect(position.GetContainerNode()))
    {
      (void)mutableStyle.RemoveProperty(PropertyId::BackgroundColor);
    }

    if (unicodeBidi)
    {
      (void)mutableStyle.SetProperty(PropertyId::UnicodeBidi, *unicodeBidi);
      if (direction)
      {
        (void)mutableStyle.SetProperty(PropertyId::Direction, *direction);
      }
    }
  }

  void EditingStyle::MergeTypingStyle(Document &document) noexcept
  {
    RefPtr<EditingStyle> typingStyle = ShareRefPtr(document.Selection().TypingStyle());
    if (!typingStyle || typingStyle.get() == this)
    {
      return;
    }

    MergeStyle(typingStyle->_mutableStyle.get(), CSSPropertyOverrideMode::OverrideValues);
  }

  void EditingStyle::MergeInlineStyleOfElement(StyledElement &element, CSSPropertyOverrideMode mode,
                                               PropertiesToInclude propertiesToInclude) noexcept
  {
    auto *inlineStyle = element.InlineStyle();
    if (!inlineStyle)
    {
      return;
    }

    switch (propertiesToInclude)
    {
      case PropertiesToInclude::AllProperties: MergeStyle(inlineStyle, mode); return;
      case PropertiesToInclude::OnlyEditingInheritableProperties:
        MergeStyle(
          CopyEditingProperties(inlineStyle, EditingPropertiesToInclude::OnlyInheritableEditingProperties)
            .get(),
          mode);
        return;
      case PropertiesToInclude::EditingPropertiesInEffect:
        MergeStyle(CopyEditingProperties(inlineStyle, EditingPropertiesToInclude::AllEditingProperties).get(),
                   mode);
        return;
      case PropertiesToInclude::PostLayoutProperties:
        MergeStyle(CopyEditingProperties(inlineStyle, EditingPropertiesToInclude::PostLayoutProperties).get(),
                   mode);
        return;
    }
  }

  namespace
  {
    KRYS_NODISCARD bool ElementMatchesAndPropertyIsNotInInlineStyleDecl(
      const HTMLElementEquivalent &equivalent, const StyledElement &element,
      EditingStyle::CSSPropertyOverrideMode mode, EditingStyle &style) noexcept
    {
      if (!equivalent.Matches(element))
      {
        return false;
      }
      if (mode != EditingStyle::CSSPropertyOverrideMode::OverrideValues
          && equivalent.PropertyExistsInStyle(style))
      {
        return false;
      }

      return !element.InlineStyle()
             || !equivalent.PropertyExistsInStyle(*EditingStyle::Create(element.InlineStyle()));
    }

    KRYS_NODISCARD RefPtr<css::MutableStyleProperties>
      ExtractEditingProperties(const css::StyleProperties *style,
                               EditingStyle::PropertiesToInclude propertiesToInclude) noexcept
    {
      if (!style)
      {
        return nullptr;
      }

      switch (propertiesToInclude)
      {
        case EditingStyle::PropertiesToInclude::OnlyEditingInheritableProperties:
          return CopyEditingProperties(style, EditingPropertiesToInclude::OnlyInheritableEditingProperties);
        case EditingStyle::PropertiesToInclude::PostLayoutProperties:
          return CopyEditingProperties(style, EditingPropertiesToInclude::PostLayoutProperties);
        case EditingStyle::PropertiesToInclude::AllProperties:
        case EditingStyle::PropertiesToInclude::EditingPropertiesInEffect: break;
      }
      return CopyEditingProperties(style, EditingPropertiesToInclude::AllEditingProperties);
    }
  }

  void EditingStyle::MergeInlineAndImplicitStyleOfElement(
    StyledElement &element, CSSPropertyOverrideMode mode, PropertiesToInclude propertiesToInclude,
    StandardFontFamilySerializationMode standardFontFamilySerializationMode) noexcept
  {
    auto styleFromRules = EditingStyle::Create();
    styleFromRules->MergeStyleFromRulesForSerialization(element, standardFontFamilySerializationMode);

    if (auto *inlineStyle = element.InlineStyle())
    {
      (void)styleFromRules->_mutableStyle->MergeAndOverrideOnConflict(*inlineStyle);
    }

    styleFromRules->_mutableStyle =
      ExtractEditingProperties(styleFromRules->_mutableStyle.get(), propertiesToInclude);
    MergeStyle(styleFromRules->_mutableStyle.get(), mode);

    for (auto *equivalent : HTMLElementEquivalents())
    {
      if (ElementMatchesAndPropertyIsNotInInlineStyleDecl(*equivalent, element, mode, *this))
      {
        equivalent->AddToStyle(&element, this);
      }
    }

    for (auto *equivalent : HTMLAttributeEquivalents())
    {
      if (equivalent->AttributeName() == u8"dir")
      {
        continue; // We don't want to include directionality
      }
      if (ElementMatchesAndPropertyIsNotInInlineStyleDecl(*equivalent, element, mode, *this))
      {
        equivalent->AddToStyle(&element, this);
      }
    }
  }

  Ref<EditingStyle> EditingStyle::WrappingStyleForSerialization(
    Node &context, bool shouldAnnotate,
    StandardFontFamilySerializationMode standardFontFamilySerializationMode) noexcept
  {
    if (shouldAnnotate)
    {
      auto wrappingStyle = EditingStyle::Create(&context, PropertiesToInclude::EditingPropertiesInEffect);

      // Call CollapseTextDecorationProperties first or otherwise it'll copy the value over from in-effect to
      // text-decorations.
      wrappingStyle->CollapseTextDecorationProperties();

      return wrappingStyle;
    }

    auto wrappingStyle = EditingStyle::Create();

    // When not annotating for interchange, we only preserve inline style declarations.
    for (auto *node = &context; node && !Is<Document>(*node); node = node->ParentNode())
    {
      if (auto *element = DynamicDowncast<StyledElement>(*node))
      {
        wrappingStyle->MergeInlineAndImplicitStyleOfElement(
          *element, CSSPropertyOverrideMode::DoNotOverrideValues,
          PropertiesToInclude::EditingPropertiesInEffect, standardFontFamilySerializationMode);
      }
    }

    return wrappingStyle;
  }

  void EditingStyle::MergeStyle(const css::StyleProperties *style, CSSPropertyOverrideMode mode) noexcept
  {
    if (!style)
    {
      return;
    }

    if (!_mutableStyle)
    {
      _mutableStyle = style->MutableCopy();
      return;
    }

    auto &mutableStyle = *_mutableStyle;
    for (auto property : *style)
    {
      auto value = mutableStyle.GetPropertyCSSValue(property.Id());

      // text decorations never override values.
      if ((property.Id() == PropertyId::TextDecorationLine
           || property.Id() == PropertyId::InternalTextDecorationsInEffect)
          && value)
      {
        if (auto propertyLines = DecorationLinesOf(property.Value()))
        {
          if (auto lines = DecorationLinesOf(value.get()))
          {
            if (propertyLines->Underline)
            {
              lines->Underline.emplace();
            }
            if (propertyLines->LineThrough)
            {
              lines->LineThrough.emplace();
            }
            mutableStyle.SetProperty(property.Id(), CreateDecorationLineValue(*lines),
                                     css::IsImportant(property.IsImportant()));
            continue;
          }
          value = nullptr; // text-decoration: none is equivalent to not having the property.
        }
      }

      if (mode == CSSPropertyOverrideMode::OverrideValues
          || (mode == CSSPropertyOverrideMode::DoNotOverrideValues && !value))
      {
        mutableStyle.SetProperty(property.Id(), ShareRef(const_cast<css::Value &>(*property.Value())),
                                 css::IsImportant(property.IsImportant()));
      }
    }
  }

  namespace
  {
    KRYS_NODISCARD Ref<css::MutableStyleProperties>
      StyleFromMatchedRulesForElement(Element &element, uint32 rulesToInclude) noexcept
    {
      auto style = css::MutableStyleProperties::Create();

      if (!element.IsConnected())
      {
        return style;
      }

      for (auto &matchedRule : element.StyleResolver().StyleRulesForElement(&element, rulesToInclude))
      {
        (void)style->MergeAndOverrideOnConflict(matchedRule->Properties());
      }

      return style;
    }
  }

  void EditingStyle::MergeStyleFromRules(StyledElement &element) noexcept
  {
    auto styleFromMatchedRules = StyleFromMatchedRulesForElement(element, style::Resolver::AuthorCSSRules);
    // Styles from the inline style declaration, held in the variable "style", take precedence
    // over those from matched rules.
    if (_mutableStyle)
    {
      (void)styleFromMatchedRules->MergeAndOverrideOnConflict(*_mutableStyle);
    }

    Clear();
    _mutableStyle = krys::move(styleFromMatchedRules);
  }

  namespace
  {
    KRYS_NODISCARD DOMString LoneFontFamilyName(const css::Value &value) noexcept
    {
      const auto *families = DynamicDowncast<css::TypedValue<css::specified::FontFamilies>>(value);
      if (!families || families->Get().size() != 1)
      {
        return {};
      }
      return krys::SwitchOn(
        *families->Get().begin(), [](const css::specified::FontFamilyName &name)
        { return name.Value.ToString(); }, [](css::specified::PrimitiveKeyword auto keyword)
        { return DOMString(css::ToString(keyword.Value)); });
    }
  }

  void EditingStyle::MergeStyleFromRulesForSerialization(
    StyledElement &element, StandardFontFamilySerializationMode standardFontFamilySerializationMode) noexcept
  {
    MergeStyleFromRules(element);

    // The property value, if it's a percentage, may not reflect the actual computed value.
    // For example: style="height: 1%; overflow: visible;" in quirksmode
    // FIXME: There are others like this.
    auto fromComputedStyle = css::MutableStyleProperties::Create();
    style::Extractor computedStyle(&element);
    auto &mutableStyle = *_mutableStyle;
    bool shouldRemoveFontFamily = false;
    {
      for (auto property : mutableStyle)
      {
        const auto &value = *property.Value();
        if (property.Id() == PropertyId::FontFamily)
        {
          auto familyName = LoneFontFamilyName(value);
          if (FontCache::IsSystemFontForbiddenForEditing(familyName)
              || (standardFontFamilySerializationMode == StandardFontFamilySerializationMode::Strip
                  && familyName == css::generic_font_family_names::StandardFamily().View()))
          {
            shouldRemoveFontFamily = true;
          }
          continue;
        }
        auto primitiveValue = value.AsPrimitive();
        if (!primitiveValue)
        {
          continue;
        }
        if (primitiveValue->IsPercentage())
        {
          if (auto computedPropertyValue = computedStyle.PropertyValue(property.Id()))
          {
            (void)fromComputedStyle->AddParsedProperty(
              css::Property(property.Id(), ShareRef(*computedPropertyValue)));
          }
        }
      }
    }
    if (shouldRemoveFontFamily)
    {
      (void)mutableStyle.RemoveProperty(PropertyId::FontFamily);
      (void)fromComputedStyle->RemoveProperty(PropertyId::FontFamily);
    }
    (void)mutableStyle.MergeAndOverrideOnConflict(*fromComputedStyle);
  }

  namespace
  {
    void RemovePropertiesInStyle(css::MutableStyleProperties &styleToRemovePropertiesFrom,
                                 css::MutableStyleProperties &style) noexcept
    {
      List<PropertyId> properties;
      for (auto property : style)
      {
        properties.push_back(property.Id());
      }
      (void)styleToRemovePropertiesFrom.RemoveProperties(Span<const PropertyId>(properties));
    }
  }

  Ref<css::MutableStyleProperties>
    EditingStyle::RemoveInlineStyleRedundantDueToMatchedRules(StyledElement &element) noexcept
  {
    auto styleFromMatchedRules =
      StyleFromMatchedRulesForElement(element, style::Resolver::AllButEmptyCSSRules);
    if (!styleFromMatchedRules->empty())
    {
      _mutableStyle = GetPropertiesNotIn(*_mutableStyle, *styleFromMatchedRules);
    }
    return styleFromMatchedRules;
  }

  void EditingStyle::RemoveStyleInContextNotOverridenByMatchedRules(
    StyledElement &element, Node *context, css::MutableStyleProperties &styleFromMatchedRules) noexcept
  {
    auto computedStyle = EditingStyle::Create(context, PropertiesToInclude::EditingPropertiesInEffect);
    if (RefPtr<css::MutableStyleProperties> computedStyleMutableStyle = computedStyle->_mutableStyle)
    {
      if (!computedStyleMutableStyle->GetPropertyCSSValue(PropertyId::BackgroundColor))
      {
        (void)computedStyleMutableStyle->SetProperty(PropertyId::BackgroundColor, ValueId::Transparent);
      }

      // If white-space differs from context, do not remove white-space longhand values.
      // They are necessary for reconstructing the corresponding white-space shorthand value.
      auto &mutableStyle = *_mutableStyle;
      auto whiteSpaceCollapse = mutableStyle.GetPropertyCSSValue(PropertyId::WhiteSpaceCollapse);
      auto contextWhiteSpaceCollapse =
        computedStyleMutableStyle->GetPropertyCSSValue(PropertyId::WhiteSpaceCollapse);

      auto textWrapMode = mutableStyle.GetPropertyCSSValue(PropertyId::TextWrapMode);
      auto contextTextWrapMode = computedStyleMutableStyle->GetPropertyCSSValue(PropertyId::TextWrapMode);

      if (whiteSpaceCollapse != contextWhiteSpaceCollapse || textWrapMode != contextTextWrapMode)
      {
        (void)computedStyleMutableStyle->RemoveProperty(PropertyId::WhiteSpaceCollapse);
        (void)computedStyleMutableStyle->RemoveProperty(PropertyId::TextWrapMode);
      }

      RefPtr<EditingStyle> computedStyleOfElement;
      auto replaceSpecifiedValueWithComputedValue = [&](const PropertyId id)
      {
        if (!mutableStyle.FindPropertyIndex(id))
        {
          return;
        }
        if (!computedStyleOfElement)
        {
          computedStyleOfElement =
            EditingStyle::Create(&element, PropertiesToInclude::EditingPropertiesInEffect);
        }

        if (!computedStyleOfElement->_mutableStyle)
        {
          return;
        }

        auto computedValue = computedStyleOfElement->_mutableStyle->GetPropertyValue(id);
        if (computedValue.empty())
        {
          return;
        }

        (void)mutableStyle.SetProperty(id, computedValue);
      };
      auto replaceSemanticColorWithComputedValue = [&](const PropertyId id)
      {
        auto color = mutableStyle.PropertyAsColor(id);
        if (!color || (color->IsVisible() && !color->IsSemantic()))
        {
          return;
        }
        replaceSpecifiedValueWithComputedValue(id);
      };

      // Replace semantic color identifiers with RGB values so that comparsions in GetPropertiesNotIn below
      // would work.
      replaceSemanticColorWithComputedValue(PropertyId::Color);
      replaceSemanticColorWithComputedValue(PropertyId::CaretColor);
      replaceSemanticColorWithComputedValue(PropertyId::BackgroundColor);

      // This avoid us from comparing non-resolved css-wide keywords (like initial) to resolved values (like
      // text-decoration-style: solid) This will make sure GetPropertiesNotIn below would work, just like the
      // semantic example above.
      replaceSpecifiedValueWithComputedValue(PropertyId::TextDecorationLine);
      replaceSpecifiedValueWithComputedValue(PropertyId::TextDecorationThickness);
      replaceSpecifiedValueWithComputedValue(PropertyId::TextDecorationStyle);
      replaceSpecifiedValueWithComputedValue(PropertyId::TextDecorationColor);

      RemovePropertiesInStyle(*computedStyleMutableStyle, styleFromMatchedRules);
      _mutableStyle = GetPropertiesNotIn(mutableStyle, *computedStyleMutableStyle);
    }
  }

  void EditingStyle::RemoveDisplayPropertyFromSpanStyleIfRedundant(
    StyledElement &element, css::MutableStyleProperties &styleFromMatchedRules) noexcept
  {
    // If this element is a span and has display: inline or float: none, remove them unless they are
    // overridden by rules. These rules are added by serialization code to wrap text nodes.
    if (!IsStyleSpanOrSpanWithOnlyStyleAttribute(element))
    {
      return;
    }

    auto &mutableStyle = *_mutableStyle;
    if (!styleFromMatchedRules.GetPropertyCSSValue(PropertyId::Display)
        && IdentifierForStyleProperty(mutableStyle, PropertyId::Display) == ValueId::Inline)
    {
      (void)mutableStyle.RemoveProperty(PropertyId::Display);
    }
    if (!styleFromMatchedRules.GetPropertyCSSValue(PropertyId::Float)
        && IdentifierForStyleProperty(mutableStyle, PropertyId::Float) == ValueId::None)
    {
      (void)mutableStyle.RemoveProperty(PropertyId::Float);
    }
  }

  void EditingStyle::RemoveStyleFromRulesAndContext(StyledElement &element, Node *context) noexcept
  {
    if (!_mutableStyle)
    {
      return;
    }

    auto styleFromMatchedRules = RemoveInlineStyleRedundantDueToMatchedRules(element);
    RemoveStyleInContextNotOverridenByMatchedRules(element, context, *styleFromMatchedRules);
    RemoveDisplayPropertyFromSpanStyleIfRedundant(element, *styleFromMatchedRules);
  }

  void EditingStyle::RemovePropertiesInElementDefaultStyle(Element &element) noexcept
  {
    if (!_mutableStyle || _mutableStyle->empty())
    {
      return;
    }

    auto defaultStyle = StyleFromMatchedRulesForElement(element, style::Resolver::UAAndUserCSSRules);

    RemovePropertiesInStyle(*_mutableStyle, *defaultStyle);
  }

  template <typename T>
  void EditingStyle::RemoveEquivalentProperties(T &style) noexcept
  {
    List<PropertyId> propertiesToRemove;
    List<PropertyId> alreadyHandled;
    auto &mutableStyle = *_mutableStyle;
    for (auto property : mutableStyle)
    {
      auto id = property.Id();
      if (std::ranges::find(alreadyHandled, id) != alreadyHandled.end())
      {
        continue;
      }
      if (!style.PropertyMatches(property.Id(), property.Value()))
      {
        continue;
      }

      // Only the text-decoration longhands support serializing with the shorthand in all editing properties.
      auto shorthandID = property.ShorthandId();
      if (shorthandID != PropertyId::TextDecoration)
      {
        propertiesToRemove.push_back(property.Id());
        continue;
      }

      // Do not remove equivalent properties when they share a shorthand with non-equivalent ones, and the
      // removal would prevent them from being serialized with the shorthand.
      if (mutableStyle.GetPropertyValue(shorthandID).empty())
      {
        propertiesToRemove.push_back(property.Id());
        continue;
      }
      auto shorthand = css::ShorthandForProperty(shorthandID);
      bool canRemoveAllLonghands = true;
      for (auto longhandID : shorthand)
      {
        if (id != longhandID
            && !style.PropertyMatches(longhandID, mutableStyle.GetPropertyCSSValue(longhandID).get()))
        {
          canRemoveAllLonghands = false;
          break;
        }
      }
      for (auto longhandID : shorthand)
      {
        if (canRemoveAllLonghands)
        {
          propertiesToRemove.push_back(longhandID);
        }
        alreadyHandled.push_back(longhandID);
      }
    }
    (void)mutableStyle.RemoveProperties(Span<const PropertyId>(propertiesToRemove));
  }

  void EditingStyle::ForceDisplayInline() noexcept
  {
    if (!_mutableStyle)
    {
      _mutableStyle = css::MutableStyleProperties::Create();
    }
    (void)_mutableStyle->SetProperty(PropertyId::Display, ValueId::Inline, css::IsImportant::Yes);
  }

  void EditingStyle::AddDisplayContents() noexcept
  {
    if (!_mutableStyle)
    {
      _mutableStyle = css::MutableStyleProperties::Create();
    }
    (void)_mutableStyle->SetProperty(PropertyId::Display, ValueId::Contents);
  }

  bool EditingStyle::ConvertPositionStyle() noexcept
  {
    if (!_mutableStyle)
    {
      return false;
    }

    auto &mutableStyle = *_mutableStyle;
    auto sticky = css::PrimitiveValue::Create(ValueId::Sticky);
    if (mutableStyle.PropertyMatches(PropertyId::Position, sticky.get()))
    {
      mutableStyle.SetProperty(PropertyId::Position, css::PrimitiveValue::Create(ValueId::Static),
                               css::IsImportant(mutableStyle.PropertyIsImportant(PropertyId::Position)));
      return false;
    }
    auto fixed = css::PrimitiveValue::Create(ValueId::Fixed);
    if (mutableStyle.PropertyMatches(PropertyId::Position, fixed.get()))
    {
      mutableStyle.SetProperty(PropertyId::Position, css::PrimitiveValue::Create(ValueId::Absolute),
                               css::IsImportant(mutableStyle.PropertyIsImportant(PropertyId::Position)));
      return true;
    }
    auto absolute = css::PrimitiveValue::Create(ValueId::Absolute);
    if (mutableStyle.PropertyMatches(PropertyId::Position, absolute.get()))
    {
      return true;
    }
    return false;
  }

  bool EditingStyle::IsFloating() noexcept
  {
    RefPtr<css::Value> v = _mutableStyle->GetPropertyCSSValue(PropertyId::Float);
    auto noneValue = css::PrimitiveValue::Create(ValueId::None);
    return v && !v->Equals(*noneValue);
  }

  int32 EditingStyle::LegacyFontSize(Document &document) const noexcept
  {
    auto cssValue = _mutableStyle->GetPropertyCSSValue(PropertyId::FontSize);
    if (!cssValue)
    {
      return 0;
    }
    return LegacyFontSizeFromCSSValue(document, *cssValue, _shouldUseFixedDefaultFontSize,
                                      LegacyFontSizeMode::AlwaysUseLegacyFontSize);
  }

  bool EditingStyle::HasStyle(PropertyId propertyID, const DOMString &value) noexcept
  {
    return EditingStyle::Create(propertyID, value)->TriStateOfStyle(this) != TriState::False;
  }

  namespace
  {
    template <typename T>
    KRYS_NODISCARD bool FontWeightIsBold(T &style) noexcept
    {
      RefPtr<css::Value> fontWeight = ExtractPropertyValue(style, PropertyId::FontWeight);
      return fontWeight && FontWeightValueIsBold(*fontWeight);
    }
  }

  bool EditingStyle::FontWeightIsBold() noexcept
  {
    if (!_mutableStyle)
    {
      return false;
    }

    return web::FontWeightIsBold(*_mutableStyle);
  }

  bool EditingStyle::FontStyleIsItalic() noexcept
  {
    if (!_mutableStyle)
    {
      return false;
    }
    RefPtr<css::Value> fontStyle = ExtractPropertyValue(*_mutableStyle, PropertyId::FontStyle);
    if (!fontStyle)
    {
      return false;
    }

    auto keyword = fontStyle->ValueId();
    return keyword == ValueId::Oblique || keyword == ValueId::Italic
           || FontObliqueAngleOf(*fontStyle).has_value();
  }

  bool EditingStyle::WebkitTextDecorationsInEffectIsUnderline() noexcept
  {
    if (!_mutableStyle)
    {
      return false;
    }
    auto value = ExtractPropertyValue(*_mutableStyle, PropertyId::InternalTextDecorationsInEffect);
    auto lines = DecorationLinesOf(value.get());
    return lines && lines->Underline;
  }

  RefPtr<EditingStyle> EditingStyle::StyleAtSelectionStart(const VisibleSelection &selection,
                                                           bool shouldUseBackgroundColorInEffect,
                                                           PropertiesToInclude propertiesToInclude) noexcept
  {
    if (selection.IsNone())
    {
      return nullptr;
    }

    Position position = AdjustedSelectionStartForStyleComputation(selection);

    // If the pos is at the end of a text node, then this node is not fully selected.
    // Move it to the next deep equivalent position to avoid removing the style from this node.
    // e.g. if pos was at Position("hello", 5) in <b>hello<div>world</div></b>, we want Position("world", 0)
    // instead. We only do this for range because caret at Position("hello", 5) in <b>hello</b>world should
    // give you font-weight: bold.
    if (auto *text = DynamicDowncast<Text>(position.GetContainerNode());
        text && selection.IsRange()
        && static_cast<size_t>(position.ComputeOffsetInContainerNode()) == text->Length())
    {
      position = NextVisuallyDistinctCandidate(position);
    }

    RefPtr<Element> element = position.AnchorElementAncestor();
    if (!element)
    {
      return nullptr;
    }

    auto style = EditingStyle::Create(element.get(), propertiesToInclude);
    style->MergeTypingStyle(element->NodeDocument());

    // If background color is transparent, traverse parent nodes until we hit a different value or document
    // root Also, if the selection is a range, ignore the background color at the start of selection, and find
    // the background color of the common ancestor.
    if (shouldUseBackgroundColorInEffect
        && (selection.IsRange() || HasTransparentBackgroundColor(style->_mutableStyle.get())))
    {
      if (auto range = selection.ToNormalizedRange())
      {
        if (RefPtr<css::Value> value = BackgroundColorInEffect(dom::CommonInclusiveAncestor(*range)))
        {
          style->SetProperty(PropertyId::BackgroundColor, value->CssText(css::DefaultSerialisationContext()));
        }
      }
    }

    return style;
  }

  WritingDirection EditingStyle::TextDirectionForSelection(const VisibleSelection &selection,
                                                           EditingStyle *typingStyle,
                                                           bool &hasNestedOrMultipleEmbeddings) noexcept
  {
    hasNestedOrMultipleEmbeddings = true;

    if (selection.IsNone())
    {
      return WritingDirection::Natural;
    }

    Position position = selection.Start().Downstream();

    RefPtr<Node> node = ShareRefPtr(position.DeprecatedNode());
    if (!node)
    {
      return WritingDirection::Natural;
    }

    Position end;
    if (selection.IsRange())
    {
      end = selection.End().Upstream();
      auto range = dom::CreateSimpleRange(position, end);
      for (auto &intersectingNode : dom::IntersectingNodes(*range))
      {
        if (!Is<StyledElement>(intersectingNode))
        {
          continue;
        }
        auto value = style::Extractor(&intersectingNode).PropertyValue(PropertyId::UnicodeBidi);
        auto valueID = value ? css::LonghandValueId(PropertyId::UnicodeBidi, *value) : ValueId::Invalid;
        if (valueID == ValueId::Embed || valueID == ValueId::BidiOverride)
        {
          return WritingDirection::Natural;
        }
      }
    }

    if (selection.IsCaret())
    {
      if (typingStyle)
      {
        if (auto direction = typingStyle->TextDirection())
        {
          hasNestedOrMultipleEmbeddings = false;
          return *direction;
        }
      }
      node = ShareRefPtr(selection.VisibleStart().DeepEquivalent().DeprecatedNode());
    }

    // The selection is either a caret with no typing attributes or a range in which no embedding is added, so
    // just use the start position to decide.
    auto block = EnclosingBlock(node);
    auto foundDirection = WritingDirection::Natural;

    for (; node != block; node = ShareRefPtr<Node>(node->ParentNode()))
    {
      if (!Is<StyledElement>(*node))
      {
        continue;
      }

      style::Extractor computedStyle(node.get());
      RefPtr<css::Value> unicodeBidi = computedStyle.PropertyValue(PropertyId::UnicodeBidi);
      auto *unicodeBidiPrimitive = DynamicDowncast<css::PrimitiveValue>(unicodeBidi.get());
      if (!unicodeBidiPrimitive)
      {
        continue;
      }

      auto unicodeBidiValue = unicodeBidiPrimitive->ValueId();
      if (unicodeBidiValue == ValueId::Normal)
      {
        continue;
      }

      if (unicodeBidiValue == ValueId::BidiOverride)
      {
        return WritingDirection::Natural;
      }

      krys_debug_assert(IsEmbedOrIsolate(unicodeBidiValue));
      RefPtr<css::Value> direction = computedStyle.PropertyValue(PropertyId::Direction);
      auto *directionPrimitive = DynamicDowncast<css::PrimitiveValue>(direction.get());
      if (!directionPrimitive)
      {
        continue;
      }

      auto directionValue = directionPrimitive->ValueId();
      if (directionValue != ValueId::Ltr && directionValue != ValueId::Rtl)
      {
        continue;
      }

      if (foundDirection != WritingDirection::Natural)
      {
        return WritingDirection::Natural;
      }

      // In the range case, make sure that the embedding element persists until the end of the range.
      if (selection.IsRange() && !dom::TreeQueries::IsDescendant(*end.DeprecatedNode(), *node))
      {
        return WritingDirection::Natural;
      }

      foundDirection =
        directionValue == ValueId::Ltr ? WritingDirection::LeftToRight : WritingDirection::RightToLeft;
    }
    hasNestedOrMultipleEmbeddings = false;
    return foundDirection;
  }

  namespace
  {
    void ReconcileTextDecorationProperties(css::MutableStyleProperties &style) noexcept
    {
      auto textDecorationsInEffect = style.GetPropertyCSSValue(PropertyId::InternalTextDecorationsInEffect);
      auto textDecoration = style.GetPropertyCSSValue(PropertyId::TextDecorationLine);
      // We shouldn't have both text-decoration and -webkit-text-decorations-in-effect because that wouldn't
      // make sense.
      krys_debug_assert(!textDecorationsInEffect || !textDecoration);
      if (textDecorationsInEffect)
      {
        (void)style.SetProperty(PropertyId::TextDecoration,
                                textDecorationsInEffect->CssText(css::DefaultSerialisationContext()));
        (void)style.RemoveProperty(PropertyId::InternalTextDecorationsInEffect);
        textDecoration = textDecorationsInEffect;
      }

      // If text-decoration is set to "none", remove the property because we don't want to add redundant
      // "text-decoration: none".
      if (textDecoration && !DecorationLinesOf(textDecoration.get()))
      {
        (void)style.RemoveProperty(PropertyId::TextDecoration);
      }
    }
  }

  // FIXME: Styling with CSS (the editor's styleWithCSS), with rich editing commands; until then elements
  // express the styles they can, as is upstream's default.
  StyleChange::StyleChange(EditingStyle *style, const Position &position) noexcept
  {
    auto *document = position.DeprecatedNode() ? &position.DeprecatedNode()->NodeDocument() : nullptr;
    if (!style || style->IsEmpty() || !document || !document->Frame())
    {
      return;
    }

    auto *node = position.GetContainerNode();
    if (!node)
    {
      return;
    }

    style::Extractor computedStyle(node);

    // FIXME: take care of background-color in effect
    auto mutableStyle = style->Style() ? GetPropertiesNotIn(*style->Style(), computedStyle)
                                       : css::MutableStyleProperties::Create();

    ReconcileTextDecorationProperties(*mutableStyle);
    constexpr bool shouldStyleWithCSS = false;
    if (!shouldStyleWithCSS)
    {
      ExtractTextStyles(*document, *mutableStyle, computedStyle.UseFixedFontDefaultSize());
    }

    bool shouldAddUnderline = style->UnderlineChange() == TextDecorationChange::Add;
    bool shouldAddStrikeThrough = style->StrikeThroughChange() == TextDecorationChange::Add;
    if (shouldAddUnderline || shouldAddStrikeThrough)
    {
      RefPtr<css::Value> value = computedStyle.PropertyValue(PropertyId::InternalTextDecorationsInEffect);
      auto inEffect = DecorationLinesOf(value.get());
      if (!inEffect)
      {
        value = computedStyle.PropertyValue(PropertyId::TextDecorationLine);
        inEffect = DecorationLinesOf(value.get());
      }

      auto lines = inEffect.value_or(DecorationLines {});
      bool hasUnderline = lines.Underline.has_value();
      bool hasLineThrough = lines.LineThrough.has_value();

      if (shouldStyleWithCSS)
      {
        if (shouldAddUnderline && !hasUnderline)
        {
          lines.Underline.emplace();
        }
        if (shouldAddStrikeThrough && !hasLineThrough)
        {
          lines.LineThrough.emplace();
        }
        (void)mutableStyle->SetProperty(PropertyId::TextDecoration, CreateDecorationLineValue(lines)->CssText(
                                                                      css::DefaultSerialisationContext()));
      }
      else
      {
        _applyUnderline = shouldAddUnderline && !hasUnderline;
        _applyLineThrough = shouldAddStrikeThrough && !hasLineThrough;
      }
    }

    // Changing the whitespace style in a tab span would collapse the tab into a space.
    if (auto *positionDeprecatedNode = position.DeprecatedNode())
    {
      if (ParentTabSpanNode(positionDeprecatedNode) || TabSpanNode(positionDeprecatedNode))
      {
        (void)mutableStyle->RemoveProperty(PropertyId::WhiteSpaceCollapse);
        (void)mutableStyle->RemoveProperty(PropertyId::TextWrapMode);
      }
    }

    // If unicode-bidi is present in mutableStyle and direction is not, then add direction to mutableStyle.
    // FIXME: Shouldn't this be done in GetPropertiesNotIn?
    if (mutableStyle->GetPropertyCSSValue(PropertyId::UnicodeBidi)
        && !style->Style()->GetPropertyCSSValue(PropertyId::Direction))
    {
      (void)mutableStyle->SetProperty(PropertyId::Direction,
                                      style->Style()->GetPropertyValue(PropertyId::Direction));
    }

    if (!mutableStyle->empty())
    {
      _cssStyle = krys::move(mutableStyle);
    }
  }

  StyleChange::~StyleChange() noexcept = default;

  bool StyleChange::operator==(const StyleChange &other) const noexcept
  {
    if (_applyBold != other._applyBold || _applyItalic != other._applyItalic
        || _applyUnderline != other._applyUnderline || _applyLineThrough != other._applyLineThrough
        || _applySubscript != other._applySubscript || _applySuperscript != other._applySuperscript
        || _applyFontColor != other._applyFontColor || _applyFontFace != other._applyFontFace
        || _applyFontSize != other._applyFontSize)
    {
      return false;
    }

    return (!_cssStyle && !other._cssStyle)
           || (_cssStyle && other._cssStyle
               && _cssStyle->AsText(css::DefaultSerialisationContext())
                    == other._cssStyle->AsText(css::DefaultSerialisationContext()));
  }

  namespace
  {
    void SetTextDecorationProperty(css::MutableStyleProperties &style, const DecorationLines &lines,
                                   PropertyId propertyID) noexcept
    {
      if (lines != DecorationLines {})
      {
        auto isImportant = css::IsImportant(style.PropertyIsImportant(
          propertyID == PropertyId::TextDecoration ? PropertyId::TextDecorationLine : propertyID));
        (void)style.SetProperty(propertyID,
                                CreateDecorationLineValue(lines)->CssText(css::DefaultSerialisationContext()),
                                isImportant);
      }
      else
      {
        // text-decoration: none is redundant since it does not remove any text decorations.
        (void)style.RemoveProperty(propertyID);
      }
    }
  }

  void StyleChange::ExtractTextStyles(Document &document, css::MutableStyleProperties &style,
                                      bool shouldUseFixedFontDefaultSize) noexcept
  {
    if (IdentifierForStyleProperty(style, PropertyId::FontWeight) == ValueId::Bold)
    {
      (void)style.RemoveProperty(PropertyId::FontWeight);
      _applyBold = true;
    }

    auto fontStyle = IdentifierForStyleProperty(style, PropertyId::FontStyle);
    if (fontStyle == ValueId::Italic)
    {
      (void)style.RemoveProperty(PropertyId::FontStyle);
      _applyItalic = true;
    }

    // Assuming ReconcileTextDecorationProperties has been called, there should not be
    // -webkit-text-decorations-in-effect Furthermore, text-decoration: none has been trimmed so that
    // text-decoration property is always a combination of lines.
    auto textDecorationValue = style.GetPropertyCSSValue(PropertyId::TextDecorationLine);
    if (auto lines = DecorationLinesOf(textDecorationValue.get()))
    {
      _applyUnderline = _applyUnderline || lines->Underline;
      _applyLineThrough = _applyLineThrough || lines->LineThrough;

      // Elements draw these two, so the style needn't.
      lines->Underline.reset();
      lines->LineThrough.reset();
      SetTextDecorationProperty(style, *lines, PropertyId::TextDecoration);
    }

    auto verticalAlign = IdentifierForStyleProperty(style, PropertyId::VerticalAlign);
    switch (verticalAlign)
    {
      case ValueId::Sub:
        (void)style.RemoveProperty(PropertyId::VerticalAlign);
        _applySubscript = true;
        break;
      case ValueId::Super:
        (void)style.RemoveProperty(PropertyId::VerticalAlign);
        _applySuperscript = true;
        break;
      default: break;
    }

    if (style.GetPropertyCSSValue(PropertyId::Color))
    {
      auto color = TextColorFromStyle(style);
      if (color.IsOpaque())
      {
        _applyFontColor = SerialisationForHtml(color);
        (void)style.RemoveProperty(PropertyId::Color);
      }
    }

    // Remove quotes for Outlook 2007 compatibility.
    _applyFontFace = style.GetPropertyValue(PropertyId::FontFamily);
    std::erase(_applyFontFace, u8'"');
    (void)style.RemoveProperty(PropertyId::FontFamily);

    if (RefPtr<css::Value> fontSize = style.GetPropertyCSSValue(PropertyId::FontSize))
    {
      if (int32 legacyFontSize =
            LegacyFontSizeFromCSSValue(document, *fontSize, shouldUseFixedFontDefaultSize,
                                       LegacyFontSizeMode::UseLegacyFontSizeOnlyIfPixelValuesMatch))
      {
        _applyFontSize = DOMString(reinterpret_cast<const char8_t *>(std::to_string(legacyFontSize).c_str()));
        (void)style.RemoveProperty(PropertyId::FontSize);
      }
    }
  }

  namespace
  {
    void DiffTextDecorations(css::MutableStyleProperties &style, PropertyId propertyID,
                             const css::Value *refTextDecoration) noexcept
    {
      auto textDecorationValue = style.GetPropertyCSSValue(propertyID);
      auto lines = DecorationLinesOf(textDecorationValue.get());
      auto refLines = DecorationLinesOf(refTextDecoration);
      if (!lines || !refLines)
      {
        return;
      }
      auto removeShared = [](auto &line, const auto &refLine)
      {
        if (refLine)
        {
          line.reset();
        }
      };
      removeShared(lines->Underline, refLines->Underline);
      removeShared(lines->Overline, refLines->Overline);
      removeShared(lines->LineThrough, refLines->LineThrough);
      removeShared(lines->Blink, refLines->Blink);
      SetTextDecorationProperty(style, *lines, propertyID);
    }

    template <typename T>
    KRYS_NODISCARD Ref<css::MutableStyleProperties>
      ExtractPropertiesNotIn(css::StyleProperties &styleWithRedundantProperties, T &baseStyle) noexcept
    {
      auto result = EditingStyle::Create(&styleWithRedundantProperties);
      result->RemoveEquivalentProperties(baseStyle);
      krys_debug_assert(result->Style());
      Ref<css::MutableStyleProperties> mutableStyle = ShareRef(*result->Style());

      auto baseTextDecorationsInEffect =
        ExtractPropertyValue(baseStyle, PropertyId::InternalTextDecorationsInEffect);
      DiffTextDecorations(*mutableStyle, PropertyId::TextDecorationLine, baseTextDecorationsInEffect.get());
      DiffTextDecorations(*mutableStyle, PropertyId::InternalTextDecorationsInEffect,
                          baseTextDecorationsInEffect.get());

      if (ExtractPropertyValue(baseStyle, PropertyId::FontWeight)
          && FontWeightIsBold(*mutableStyle) == FontWeightIsBold(baseStyle))
      {
        (void)mutableStyle->RemoveProperty(PropertyId::FontWeight);
      }

      if (ExtractPropertyValue(baseStyle, PropertyId::Color)
          && EqualIgnoringSemanticColour(TextColorFromStyle(*mutableStyle), TextColorFromStyle(baseStyle)))
      {
        (void)mutableStyle->RemoveProperty(PropertyId::Color);
      }

      if (ExtractPropertyValue(baseStyle, PropertyId::CaretColor)
          && EqualIgnoringSemanticColour(CaretColorFromStyle(*mutableStyle), CaretColorFromStyle(baseStyle)))
      {
        (void)mutableStyle->RemoveProperty(PropertyId::CaretColor);
      }

      if (ExtractPropertyValue(baseStyle, PropertyId::TextAlign)
          && TextAlignResolvingStartAndEnd(*mutableStyle) == TextAlignResolvingStartAndEnd(baseStyle))
      {
        (void)mutableStyle->RemoveProperty(PropertyId::TextAlign);
      }

      if (ExtractPropertyValue(baseStyle, PropertyId::BackgroundColor)
          && EqualIgnoringSemanticColour(BackgroundColorFromStyle(*mutableStyle),
                                         BackgroundColorFromStyle(baseStyle)))
      {
        (void)mutableStyle->RemoveProperty(PropertyId::BackgroundColor);
      }

      return mutableStyle;
    }

    template <typename T>
    Ref<css::MutableStyleProperties> GetPropertiesNotIn(css::StyleProperties &styleWithRedundantProperties,
                                                        T &baseStyle) noexcept
    {
      return ExtractPropertiesNotIn(styleWithRedundantProperties, baseStyle);
    }

    int32 LegacyFontSizeFromCSSValue(Document &document, const css::Value &value,
                                     bool shouldUseFixedFontDefaultSize, LegacyFontSizeMode mode) noexcept
    {
      auto fontSize = css::SpecifiedFrom<css::specified::FontSize>(value);
      const auto *length =
        fontSize ? std::get_if<css::specified::LengthPercentage<css::NonNegative>>(&*fontSize) : nullptr;
      if (length)
      {
        // Only a length that doesn't depend on fonts has a size here.
        auto dependencies = css::CollectComputedStyleDependencies(*length);
        if (!dependencies.Properties.empty() || !dependencies.RootProperties.empty())
        {
          return 0;
        }
        auto pixels = krys::SwitchOn(
          style::ConvertToStyle(*length, css::ToLengthConversionData::WithoutElement()),
          [](const css::computed::LengthPercentage<css::NonNegative>::Dimension &dimension) -> Maybe<int32>
          { return style::RoundForImpreciseConversion<int32>(dimension.UnresolvedValue()); },
          [](const auto &) -> Maybe<int32> { return null; });
        if (!pixels)
        {
          return 0;
        }
        int32 pixelFontSize = *pixels;
        int32 legacyFontSize =
          style::LegacyFontSizeForPixelSize(pixelFontSize, shouldUseFixedFontDefaultSize, document);
        // Use legacy font size only if pixel value matches exactly to that of legacy font size.
        auto cssPrimitiveEquivalent =
          static_cast<ValueId>(legacyFontSize - 1 + static_cast<int32>(ValueId::XSmall));
        if (mode == LegacyFontSizeMode::AlwaysUseLegacyFontSize
            || style::FontSizeForKeyword(static_cast<uint32>(cssPrimitiveEquivalent),
                                         shouldUseFixedFontDefaultSize, document)
                 == static_cast<float>(pixelFontSize))
        {
          return legacyFontSize;
        }

        return 0;
      }

      auto keyword = value.ValueId();
      if (ValueId::XSmall <= keyword && keyword <= ValueId::XxxLarge)
      {
        return static_cast<int32>(keyword) - static_cast<int32>(ValueId::XSmall) + 1;
      }

      return 0;
    }

    KRYS_NODISCARD bool IsTransparentColorValue(const css::Value *value) noexcept
    {
      if (!value)
      {
        return true;
      }
      if (value->ValueId() == ValueId::Transparent)
      {
        return true;
      }
      return !CSSValueToColor(value).IsVisible();
    }

    bool HasTransparentBackgroundColor(css::StyleProperties *style) noexcept
    {
      return IsTransparentColorValue(style->GetPropertyCSSValue(PropertyId::BackgroundColor).get());
    }

    RefPtr<css::Value> BackgroundColorInEffect(Node *node) noexcept
    {
      for (auto *ancestor = node; ancestor; ancestor = ancestor->ParentNode())
      {
        auto value = style::Extractor(ancestor).PropertyValue(PropertyId::BackgroundColor);
        if (!IsTransparentColorValue(value.get()))
        {
          return value;
        }
      }
      return nullptr;
    }
  }
}
