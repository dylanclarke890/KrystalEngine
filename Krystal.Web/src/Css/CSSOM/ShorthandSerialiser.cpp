/**
 * Copyright (C) 2023 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/CSSOM/ShorthandSerialiser.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationName.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderRadius.hpp"
#include "Krystal.Web/Css/Cascade/PropertyInitialValues.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/CSSOM/Extractor/ComputedStyleExtractor.hpp"
#include "Krystal.Web/Css/CSSOM/SideValues.hpp"
#include "Krystal.Web/Css/CSSOM/StylePropertiesInlines.hpp"
#include "Krystal.Web/Css/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontWidth.hpp"
#include "Krystal.Web/Css/Grid/GridParsing.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridAutoFlow.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridLine.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTemplateAreas.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTrackSizes.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Computed/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/ScrollAnimations/ScrollAnimationsParsing.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRangeEnd.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRangeStart.hpp"
#include "Krystal.Web/Css/Values/Keywords/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordLookup.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Variables/PendingSubstitution.hpp"
#include "Krystal.Web/Css/Variables/VariableReference.hpp"
#include <algorithm>

namespace krys::web::css
{
  namespace
  {
    class ShorthandSerialiser
    {
    private:
      PropertyShorthand _shorthand;
      /// @brief The shorthand's longhands, unless it's `all`.
      SmallList<Property, MaxShorthandLength> _longhands;
      Maybe<CSSOMString> _result;
      bool _commonSerialisationChecksSuppliedResult {false};

    public:
      template <typename TProperties>
      ShorthandSerialiser(const TProperties &properties, PropertyId shorthandId) noexcept
          : _shorthand(ShorthandForProperty(shorthandId))
      {
        _commonSerialisationChecksSuppliedResult = CommonSerialisationChecks(properties);
      }

      KRYS_NODISCARD Maybe<CSSOMString> Serialise() noexcept;

    private:
      KRYS_NODISCARD size_t Length() const noexcept
      {
        return _shorthand.Size();
      }

      KRYS_NODISCARD PropertyId LonghandProperty(size_t index) const noexcept
      {
        return _shorthand.Properties()[index];
      }

      KRYS_NODISCARD const Property &GetLonghand(size_t index) const noexcept
      {
        return _longhands[index];
      }

      KRYS_NODISCARD size_t LonghandIndex(size_t index, KRYS_MAYBE_UNUSED PropertyId longhand) const noexcept
      {
        krys_debug_assert(LonghandProperty(index) == longhand);
        return index;
      }

      KRYS_NODISCARD KeywordId LonghandKeywordId(size_t index) const noexcept
      {
        return GetLonghand(index).SerialisedKeywordId();
      }

      KRYS_NODISCARD bool IsLonghandKeywordId(size_t index, KeywordId keywordId) const noexcept
      {
        return LonghandKeywordId(index) == keywordId;
      }

      KRYS_NODISCARD bool IsLonghandValueNone(size_t index) const noexcept
      {
        return IsLonghandKeywordId(index, KeywordId::None);
      }

      KRYS_NODISCARD bool IsLonghandInitialValue(size_t index) const noexcept
      {
        return HasInitialValue(GetLonghand(index));
      }

      KRYS_NODISCARD CSSOMString SerialiseLonghandValue(size_t index) const noexcept
      {
        return GetLonghand(index).CssText();
      }

      KRYS_NODISCARD bool SubsequentLonghandsHaveInitialValues(size_t index) const noexcept;

      KRYS_NODISCARD bool CommonSerialisationChecks(const ComputedStyleExtractor &properties) noexcept;

      KRYS_NODISCARD bool CommonSerialisationChecks(const StyleProperties &properties) noexcept;

      KRYS_NODISCARD CSSOMString SerialiseLonghands() const noexcept;

      KRYS_NODISCARD CSSOMString SerialiseLonghands(size_t lengthLimit,
                                                    CSSOMStringView separator = u8" ") const noexcept;

      KRYS_NODISCARD CSSOMString SerialiseLonghandsOmittingInitialValues() const noexcept;

      KRYS_NODISCARD CSSOMString
        SerialiseLonghandsOmittingTrailingInitialValue(CSSOMStringView separator = u8" ") const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialiseCommonValue() const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialiseCommonValue(size_t startIndex, size_t count) const noexcept;

      KRYS_NODISCARD CSSOMString SerialisePair() const noexcept;

      KRYS_NODISCARD CSSOMString SerialiseQuad() const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialiseLayered() const noexcept;

      KRYS_NODISCARD CSSOMString SerialiseCoordinatingListPropertyGroup() const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialiseBorder(size_t sectionLength) const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialiseBorderImage() const noexcept;

      KRYS_NODISCARD CSSOMString SerialiseBorderRadius() const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialiseBreakInside() const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialiseFont() const noexcept;

      KRYS_NODISCARD CSSOMString SerialiseFontSynthesis() const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialiseFontVariant() const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialiseGrid() const noexcept;

      KRYS_NODISCARD CSSOMString SerialiseGridArea() const noexcept;

      KRYS_NODISCARD CSSOMString SerialiseGridRowColumn() const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialiseGridTemplate() const noexcept;

      KRYS_NODISCARD CSSOMString SerialiseOffset() const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialiseGlyphOrientationVertical() const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialisePageBreak() const noexcept;

      KRYS_NODISCARD CSSOMString SerialisePositionTry() const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialiseLineClamp() const noexcept;

      KRYS_NODISCARD CSSOMString SerialiseTextBox() const noexcept;

      KRYS_NODISCARD CSSOMString SerialiseTextWrap() const noexcept;

      KRYS_NODISCARD CSSOMString SerialiseWhiteSpace() const noexcept;

      KRYS_NODISCARD Maybe<CSSOMString> SerialiseAnimationRange() const noexcept;

      KRYS_NODISCARD CSSOMString SerialiseSingleAnimationRange(
        const specified::SingleAnimationRange &range, computed::SingleAnimationRangeType type,
        KeywordId startKeywordId = KeywordId::Invalid) const noexcept;
    };

    KRYS_NODISCARD CSSOMString NameString(KeywordId keywordId) noexcept
    {
      return CSSOMString(ToString(keywordId));
    }

    bool ShorthandSerialiser::SubsequentLonghandsHaveInitialValues(size_t startIndex) const noexcept
    {
      for (auto i = startIndex; i < Length(); ++i)
      {
        if (!IsLonghandInitialValue(i))
        {
          return false;
        }
      }

      return true;
    }

    bool ShorthandSerialiser::CommonSerialisationChecks(const ComputedStyleExtractor &properties) noexcept
    {
      krys_debug_assert(Length() && Length() <= MaxShorthandLength);

      krys_debug_assert(_shorthand.Id() != PropertyId::All);

      for (auto i = 0uz; i < Length(); ++i)
      {
        auto longhand = properties.GetProperty(LonghandProperty(i));
        if (!longhand)
        {
          _result = CSSOMString {};
          return true;
        }
        _longhands.push_back(krys::move(*longhand));
      }

      return false;
    }

    bool ShorthandSerialiser::CommonSerialisationChecks(const StyleProperties &properties) noexcept
    {
      krys_debug_assert(Length());
      krys_debug_assert(Length() <= MaxShorthandLength || _shorthand.Id() == PropertyId::All);

      Maybe<KeywordId> specialKeyword;
      bool allSpecialKeywords = true;
      Maybe<bool> importance;
      Maybe<const PendingSubstitution *> firstValueFromShorthand;
      for (auto i = 0uz; i < Length(); ++i)
      {
        auto longhand = LonghandProperty(i);

        auto propertyIndex = properties.FindPropertyIndex(longhand);
        if (!propertyIndex)
        {
          return true;
        }

        const auto &property = properties.PropertyAt(*propertyIndex);

        // Don't serialize if longhands have different importance.
        bool isImportant = property.IsImportant();
        if (importance.value_or(isImportant) != isImportant)
        {
          return true;
        }

        importance = isImportant;

        // Don't serialize if longhands have different CSS-wide keywords.
        if (!property.IsGlobalKeyword() || property.IsImplicitInitial())
        {
          if (specialKeyword)
          {
            return true;
          }

          allSpecialKeywords = false;
        }
        else
        {
          if (!allSpecialKeywords)
          {
            return true;
          }

          auto keyword = property.KeywordId();
          if (specialKeyword.value_or(keyword) != keyword)
          {
            return true;
          }

          specialKeyword = keyword;
          continue;
        }

        // Don't serialize if any longhand was set to a variable.
        if (property.TryVariableReference())
        {
          return true;
        }

        // Don't serialize if any longhand was set by a different shorthand.
        const auto *valueFromShorthand = property.TryPendingSubstitution();
        if (valueFromShorthand && valueFromShorthand->ShorthandPropertyId() != _shorthand.Id())
        {
          return true;
        }

        // Don't serialize if longhands are inconsistent about whether they were set by the shorthand.
        if (!firstValueFromShorthand)
        {
          firstValueFromShorthand = valueFromShorthand;
        }
        else
        {
          bool wasSetByShorthand = valueFromShorthand;
          bool firstWasSetByShorthand = *firstValueFromShorthand;
          if (firstWasSetByShorthand != wasSetByShorthand)
          {
            return true;
          }
        }

        if (_shorthand.Id() != PropertyId::All)
        {
          _longhands.push_back(property);
        }
      }

      if (specialKeyword)
      {
        _result = NameString(*specialKeyword);
        return true;
      }

      if (*firstValueFromShorthand)
      {
        _result = (*firstValueFromShorthand)->ShorthandValue().CssText();
        return true;
      }

      return false;
    }

    Maybe<CSSOMString> ShorthandSerialiser::Serialise() noexcept
    {
      if (_commonSerialisationChecksSuppliedResult)
      {
        return krys::move(_result);
      }

      switch (_shorthand.Id())
      {
        case PropertyId::All:                      return null;
        case PropertyId::Animation:
        case PropertyId::Background:
        case PropertyId::BackgroundPosition:
        case PropertyId::Mask:
        case PropertyId::MaskPosition:
        case PropertyId::Transition:               return SerialiseLayered();
        case PropertyId::Border:                   return SerialiseBorder(4);
        case PropertyId::BorderBlock:
        case PropertyId::BorderInline:             return SerialiseBorder(2);
        case PropertyId::BorderBlockColor:
        case PropertyId::BorderBlockStyle:
        case PropertyId::BorderBlockWidth:
        case PropertyId::BorderInlineColor:
        case PropertyId::BorderInlineStyle:
        case PropertyId::BorderInlineWidth:
        case PropertyId::BorderSpacing:
        case PropertyId::ContainIntrinsicSize:
        case PropertyId::Gap:
        case PropertyId::InsetBlock:
        case PropertyId::InsetInline:
        case PropertyId::MarginBlock:
        case PropertyId::MarginInline:
        case PropertyId::Overflow:
        case PropertyId::OverscrollBehavior:
        case PropertyId::PaddingBlock:
        case PropertyId::PaddingInline:
        case PropertyId::PlaceContent:
        case PropertyId::PlaceItems:
        case PropertyId::PlaceSelf:
        case PropertyId::ScrollMarginBlock:
        case PropertyId::ScrollMarginInline:
        case PropertyId::ScrollPaddingBlock:
        case PropertyId::ScrollPaddingInline:      return SerialisePair();
        case PropertyId::BlockStep:
        case PropertyId::BorderBlockEnd:
        case PropertyId::BorderBlockStart:
        case PropertyId::BorderBottom:
        case PropertyId::BorderInlineEnd:
        case PropertyId::BorderInlineStart:
        case PropertyId::BorderLeft:
        case PropertyId::BorderRight:
        case PropertyId::BorderTop:
        case PropertyId::ColumnRule:
        case PropertyId::Columns:
        case PropertyId::FlexFlow:
        case PropertyId::ListStyle:
        case PropertyId::Outline:
        case PropertyId::TextEmphasis:
        case PropertyId::TextDecoration:           return SerialiseLonghandsOmittingInitialValues();
        case PropertyId::BorderColor:
        case PropertyId::BorderStyle:
        case PropertyId::BorderWidth:
        case PropertyId::CornerShape:
        case PropertyId::Inset:
        case PropertyId::Margin:
        case PropertyId::Padding:
        case PropertyId::ScrollMargin:
        case PropertyId::ScrollPadding:            return SerialiseQuad();
        case PropertyId::BorderImage:
        case PropertyId::MaskBorder:               return SerialiseBorderImage();
        case PropertyId::BorderRadius:             return SerialiseBorderRadius();
        case PropertyId::Container:                return SerialiseLonghandsOmittingTrailingInitialValue(u8" / ");
        case PropertyId::Flex:
        case PropertyId::PerspectiveOrigin:        return SerialiseLonghands();
        case PropertyId::Font:                     return SerialiseFont();
        case PropertyId::FontVariant:              return SerialiseFontVariant();
        case PropertyId::FontSynthesis:            return SerialiseFontSynthesis();
        case PropertyId::GlyphOrientationVertical: return SerialiseGlyphOrientationVertical();
        case PropertyId::Grid:                     return SerialiseGrid();
        case PropertyId::GridArea:                 return SerialiseGridArea();
        case PropertyId::GridColumn:
        case PropertyId::GridRow:                  return SerialiseGridRowColumn();
        case PropertyId::GridTemplate:             return SerialiseGridTemplate();
        case PropertyId::LineClamp:                return SerialiseLineClamp();
        case PropertyId::Marker:                   return SerialiseCommonValue();
        case PropertyId::Offset:                   return SerialiseOffset();
        case PropertyId::PageBreakAfter:
        case PropertyId::PageBreakBefore:          return SerialisePageBreak();
        case PropertyId::PageBreakInside:          return SerialiseBreakInside();
        case PropertyId::PositionTry:              return SerialisePositionTry();
        case PropertyId::TextDecorationSkip:       return SerialiseLonghandValue(0);
        case PropertyId::TransformOrigin:          return SerialiseLonghandsOmittingTrailingInitialValue();
        case PropertyId::TextWrap:                 return SerialiseTextWrap();
        case PropertyId::TextBox:                  return SerialiseTextBox();
        case PropertyId::WhiteSpace:               return SerialiseWhiteSpace();
        case PropertyId::ScrollTimeline:
        case PropertyId::ViewTimeline:             return SerialiseCoordinatingListPropertyGroup();
        case PropertyId::AnimationRange:           return SerialiseAnimationRange();
        default:
        {
          krys_debug_assert_msg(false, "unexpected shorthand");
          return null;
        }
      }
    }

    CSSOMString ShorthandSerialiser::SerialiseLonghands() const noexcept
    {
      return SerialiseLonghands(Length());
    }

    CSSOMString ShorthandSerialiser::SerialiseLonghands(size_t lengthLimit,
                                                        CSSOMStringView separator) const noexcept
    {
      krys_debug_assert(lengthLimit <= Length());

      StringBuilder result;
      CSSOMStringView prefix = u8"";
      for (auto i = 0uz; i < lengthLimit; ++i)
      {
        result.Append(std::exchange(prefix, separator));
        result.Append(SerialiseLonghandValue(i));
      }

      return krys::move(result).ToString();
    }

    CSSOMString ShorthandSerialiser::SerialiseLonghandsOmittingInitialValues() const noexcept
    {
      StringBuilder result;
      CSSOMStringView prefix = u8"";
      for (const auto &longhand : _longhands)
      {
        if (!HasInitialValue(longhand))
        {
          result.Append(std::exchange(prefix, u8" "));
          result.Append(longhand.CssText());
        }
      }

      if (result.IsEmpty())
      {
        return SerialiseLonghandValue(0);
      }
      return krys::move(result).ToString();
    }

    CSSOMString ShorthandSerialiser::SerialiseLonghandsOmittingTrailingInitialValue(
      CSSOMStringView separator) const noexcept
    {
      krys_debug_assert(Length() >= 2);
      return SerialiseLonghands(Length() - IsLonghandInitialValue(Length() - 1), separator);
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialiseCommonValue() const noexcept
    {
      return SerialiseCommonValue(0, Length());
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialiseCommonValue(size_t startIndex,
                                                                 size_t count) const noexcept
    {
      Maybe<CSSOMString> result;
      for (auto i = 0uz; i < count; ++i)
      {
        auto text = SerialiseLonghandValue(startIndex + i);
        if (!result)
        {
          result = krys::move(text);
        }
        else if (*result != text)
        {
          return null;
        }
      }

      return result;
    }

    CSSOMString ShorthandSerialiser::SerialisePair() const noexcept
    {
      krys_debug_assert(Length() == 2);
      auto first = SerialiseLonghandValue(0);
      auto second = SerialiseLonghandValue(1);
      if (first != second)
      {
        return first + u8' ' + second;
      }

      return first;
    }

    CSSOMString ShorthandSerialiser::SerialiseQuad() const noexcept
    {
      krys_debug_assert(Length() == 4);
      return SerialiseSides(SerialiseLonghandValue(0), SerialiseLonghandValue(1), SerialiseLonghandValue(2),
                            SerialiseLonghandValue(3));
    }

    class LayerValues
    {
    private:
      const PropertyShorthand &_shorthand;
      Array<bool, MaxShorthandLength> _skipSerialising {};
      Array<Maybe<Property>, MaxShorthandLength> _values;

    public:
      explicit LayerValues(const PropertyShorthand &shorthand) noexcept : _shorthand(shorthand)
      {
        krys_debug_assert(_shorthand.Size() <= MaxShorthandLength);
      }

      void Set(size_t index, const Property *value, bool skipSerialising = false) noexcept
      {
        krys_debug_assert(index < _shorthand.Size());
        _skipSerialising[index] = skipSerialising || !value || HasInitialValue(*value);
        _values[index] = value ? Maybe<Property> {*value} : null;
      }

      KRYS_NODISCARD bool &Skip(size_t index) noexcept
      {
        krys_debug_assert(index < _shorthand.Size());
        return _skipSerialising[index];
      }

      KRYS_NODISCARD Maybe<KeywordId> GetKeywordId(size_t index) const noexcept
      {
        return _values[index] ? Maybe<KeywordId> {_values[index]->SerialisedKeywordId()} : null;
      }

      KRYS_NODISCARD KeywordId KeywordIdIncludingCustomIdent(size_t index) const noexcept
      {
        using Names = CommaSeparated<SmallList<specified::SingleAnimationName, 0>>;
        if (const auto *names = _values[index] ? _values[index]->TryGet<Names>() : nullptr)
        {
          const auto *name = std::get_if<specified::KeyframesName>(&(*names)[0]);
          if (const auto *identifier =
                name ? std::get_if<CustomIdentifierExcluding<keywords::None>>(name) : nullptr)
          {
            return KeywordIdFromName(identifier->Value.View());
          }
        }

        return GetKeywordId(index).value_or(KeywordId::Invalid);
      }

      KRYS_NODISCARD bool EqualKeywordIds(size_t indexA, size_t indexB) const noexcept
      {
        auto valueA = GetKeywordId(indexA);
        auto valueB = GetKeywordId(indexB);
        return valueA && valueB && *valueA == *valueB;
      }

      KRYS_NODISCARD bool IsKeywordId(size_t index) const noexcept
      {
        auto result = GetKeywordId(index);
        return result && *result != KeywordId::Invalid;
      }

      void Serialise(StringBuilder &builder) const noexcept
      {
        // If all are skipped, then serialize the first.
        auto range = Span<const bool>(_skipSerialising.data(), _shorthand.Size());
        bool allSkipped = std::ranges::find(range, false) == range.end();

        CSSOMStringView separator = builder.IsEmpty() ? u8"" : u8", ";
        auto longhands = _shorthand.Properties();
        for (auto j = 0uz; j < longhands.size(); ++j)
        {
          auto longhand = longhands[j];
          if (allSkipped ? j : _skipSerialising[j])
          {
            continue;
          }

          if (longhand == PropertyId::BackgroundSize || longhand == PropertyId::MaskSize)
          {
            separator = u8" / ";
          }

          builder.Append(separator);
          if (auto &value = _values[j])
          {
            builder.Append(value->CssText());
          }
          else
          {
            builder.Append(InitialValueTextForLonghand(longhand));
          }

          separator = u8" ";
        }
      }
    };

    CSSOMString ShorthandSerialiser::SerialiseCoordinatingListPropertyGroup() const noexcept
    {
      krys_debug_assert(Length() > 1);

      // https://drafts.csswg.org/css-values-4/#linked-properties

      SmallList<SmallList<Property, 2uz>, 4> longhandItems;
      for (auto longhandIndex = 0uz; longhandIndex < Length(); ++longhandIndex)
      {
        longhandItems.push_back(GetLonghand(longhandIndex).Items());
      }

      // The first longhand, the base property, gives the number of items, and the others' are trimmed or
      // repeated to match.
      StringBuilder result;
      for (auto listItemIndex = 0uz; listItemIndex < longhandItems[0].size(); ++listItemIndex)
      {
        LayerValues layerValues {_shorthand};
        for (auto longhandIndex = 0uz; longhandIndex < Length(); ++longhandIndex)
        {
          const auto &items = longhandItems[longhandIndex];
          layerValues.Set(longhandIndex, &items[listItemIndex % items.size()]);
        }

        // The coordinating list base property must never be skipped.
        layerValues.Skip(0) = false;
        layerValues.Serialise(result);
      }

      return krys::move(result).ToString();
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialiseLayered() const noexcept
    {
      auto numLayers = 1uz;
      SmallList<SmallList<Property, 2uz>, MaxShorthandLength> longhandItems;
      for (const auto &longhand : _longhands)
      {
        longhandItems.push_back(longhand.Items());
        numLayers = std::max(longhandItems.back().size(), numLayers);
      }

      StringBuilder result;
      for (auto i = 0uz; i < numLayers; i++)
      {
        LayerValues layerValues {_shorthand};

        for (auto j = 0uz; j < Length(); j++)
        {
          const auto &items = longhandItems[j];
          if (LonghandProperty(j) == PropertyId::BackgroundColor)
          {
            // The colour is only in the last layer.
            layerValues.Set(j, &items[0], i != numLayers - 1);
          }
          else
          {
            layerValues.Set(j, i < items.size() ? &items[i] : nullptr);
          }
        }

        bool hasUnskippedValue = false;
        for (auto j = 0uz; j < Length(); j++)
        {
          auto longhand = LonghandProperty(j);

          // A single box value sets both background-origin and background-clip.
          // A single geometry-box value sets both mask-origin and mask-clip.
          if (longhand == PropertyId::BackgroundClip || longhand == PropertyId::MaskClip)
          {
            // The previous property is origin.
            krys_debug_assert(j >= 1);
            krys_debug_assert(LonghandProperty(j - 1) == PropertyId::BackgroundOrigin
                              || LonghandProperty(j - 1) == PropertyId::MaskOrigin);
            if (layerValues.EqualKeywordIds(j - 1, j))
            {
              // If the two are the same, one value sets both.
              if (!layerValues.Skip(j - 1) && !layerValues.Skip(j))
              {
                layerValues.Skip(j) = true;
              }
            }
            else if (!layerValues.Skip(j - 1) || !layerValues.Skip(j))
            {
              // If the two are different, both need to be serialized, unless clip is invalid as origin
              if (layerValues.GetKeywordId(j) == KeywordId::NoClip)
              {
                continue;
              }

              if (layerValues.GetKeywordId(j) == KeywordId::BorderArea)
              {
                layerValues.Skip(j - 1) = layerValues.GetKeywordId(j - 1) == KeywordId::BorderBox;
                continue;
              }

              layerValues.Skip(j - 1) = false;
              layerValues.Skip(j) = false;
            }
          }

          // A single background-position value (identifier or numeric) sets the other value to center.
          // A single mask-position value (identifier or numeric) sets the other value to center.
          // Order matters when one is numeric, but not when both are identifiers.
          if (longhand == PropertyId::BackgroundPositionY || longhand == PropertyId::InternalMaskPositionY)
          {
            // The previous property is X.
            krys_debug_assert(j >= 1);
            krys_debug_assert(LonghandProperty(j - 1) == PropertyId::BackgroundPositionX
                              || LonghandProperty(j - 1) == PropertyId::InternalMaskPositionX);
            if (Length() == 2)
            {
              krys_debug_assert(j == 1);
              layerValues.Skip(0) = false;
              layerValues.Skip(1) = false;
            }
            else
            {
              // Always serialize positions to at least 2 values.
              // https://drafts.csswg.org/css-values-4/#position-serialization
              if (!layerValues.Skip(j - 1))
              {
                layerValues.Skip(j) = false;
              }
            }
          }

          // If we get to "animation-timeline" and yet haven't encountered an unskipped value,
          // this means that this "animation" shorthand only has initial values for the non
          // reset-only longhands and so we cannot serialize it. We only do this when we deal
          // with multiple layers since the single "none" case would be caught otherwise.
          if (numLayers > 1 && longhand == PropertyId::AnimationTimeline && !hasUnskippedValue)
          {
            return null;
          }

          if (layerValues.Skip(j))
          {
            continue;
          }

          hasUnskippedValue = true;

          // If we encounter one of the reset-only "animation" longhands and the value was not skipped,
          // then it was set to a non-initial value and we cannot serialize it.
          if (longhand == PropertyId::AnimationTimeline || longhand == PropertyId::AnimationRangeStart
              || longhand == PropertyId::AnimationRangeEnd)
          {
            return null;
          }

          // The syntax for background-size means that if it is present, background-position must be too.
          // The syntax for mask-size means that if it is present, mask-position must be too.
          if (longhand == PropertyId::BackgroundSize || longhand == PropertyId::MaskSize)
          {
            // The previous properties are X and Y.
            krys_debug_assert(j >= 2);
            krys_debug_assert(LonghandProperty(j - 2) == PropertyId::BackgroundPositionX
                              || LonghandProperty(j - 2) == PropertyId::InternalMaskPositionX);
            krys_debug_assert(LonghandProperty(j - 1) == PropertyId::BackgroundPositionY
                              || LonghandProperty(j - 1) == PropertyId::InternalMaskPositionY);
            layerValues.Skip(j - 2) = false;
            layerValues.Skip(j - 1) = false;
          }

          // The first value in each animation shorthand that can be parsed as a time is assigned to
          // animation-duration, and the second is assigned to animation-delay, so we must serialize
          // both if we are serializing animation-delay.
          if (longhand == PropertyId::AnimationDelay)
          {
            layerValues.Skip(LonghandIndex(0, PropertyId::AnimationDuration)) = false;
          }
        }

        // In the animation shorthand, if the value of animation-name could be parsed as one of
        // the other longhands that longhand must be serialized to avoid ambiguity.
        if (_shorthand.Id() == PropertyId::Animation)
        {
          auto animationTimingFunctionIndex = LonghandIndex(1, PropertyId::AnimationTimingFunction);
          auto animationIterationCountIndex = LonghandIndex(3, PropertyId::AnimationIterationCount);
          auto animationDirectionIndex = LonghandIndex(4, PropertyId::AnimationDirection);
          auto animationFillModeIndex = LonghandIndex(5, PropertyId::AnimationFillMode);
          auto animationPlayStateIndex = LonghandIndex(6, PropertyId::AnimationPlayState);
          auto animationNameIndex = LonghandIndex(7, PropertyId::AnimationName);
          if (!layerValues.Skip(animationNameIndex))
          {
            switch (layerValues.KeywordIdIncludingCustomIdent(animationNameIndex))
            {
              case KeywordId::Alternate:
              case KeywordId::AlternateReverse:
              case KeywordId::Normal:
              case KeywordId::Reverse:
              {
                layerValues.Skip(animationDirectionIndex) = false;
                break;
              }
              case KeywordId::Backwards:
              case KeywordId::Both:
              case KeywordId::Forwards:
              {
                layerValues.Skip(animationFillModeIndex) = false;
                break;
              }
              case KeywordId::Ease:
              case KeywordId::EaseIn:
              case KeywordId::EaseInOut:
              case KeywordId::EaseOut:
              case KeywordId::Linear:
              case KeywordId::StepEnd:
              case KeywordId::StepStart:
              {
                layerValues.Skip(animationTimingFunctionIndex) = false;
                break;
              }
              case KeywordId::Infinite:
              {
                layerValues.Skip(animationIterationCountIndex) = false;
                break;
              }
              case KeywordId::Paused:
              case KeywordId::Running:
              {
                layerValues.Skip(animationPlayStateIndex) = false;
                break;
              }
              default: break;
            }
          }
        }

        layerValues.Serialise(result);
      }

      return krys::move(result).ToString();
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialiseBorder(size_t sectionLength) const noexcept
    {
      krys_debug_assert(3 * sectionLength <= Length());

      bool mustSerialiseAsEmptyString = false;
      auto serialiseSection = [&](size_t index, KeywordId defaultValue) -> Maybe<CSSOMString>
      {
        auto value = SerialiseCommonValue(index * sectionLength, sectionLength);
        if (!value)
        {
          mustSerialiseAsEmptyString = true;
        }
        else if (*value == ToString(defaultValue))
        {
          value = null;
        }

        return value;
      };
      auto width = serialiseSection(0, KeywordId::Medium);       // widths
      auto style = serialiseSection(1, KeywordId::None);         // styles
      auto color = serialiseSection(2, KeywordId::Currentcolor); // colors
      if (mustSerialiseAsEmptyString || !SubsequentLonghandsHaveInitialValues(3 * sectionLength))
      {
        return null;
      }

      auto bits = (static_cast<int>(width.has_value()) << 2) | (static_cast<int>(style.has_value()) << 1)
                  | static_cast<int>(color.has_value());
      switch (bits)
      {
        case 0b000: return NameString(KeywordId::Medium);
        case 0b001: return *color;
        case 0b010: return *style;
        case 0b011: return *style + u8' ' + *color;
        case 0b100: return *width;
        case 0b101: return *width + u8' ' + *color;
        case 0b110: return *width + u8' ' + *style;
        case 0b111: return *width + u8' ' + *style + u8' ' + *color;
        default:    break;
      }

      krys_unreachable();
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialiseBorderImage() const noexcept
    {
      krys_debug_assert(Length() == 5);
      StringBuilder result;
      bool omittedSlice = false;
      bool omittedWidth = false;
      CSSOMStringView separator = u8"";
      for (const auto &longhand : _longhands)
      {
        if (HasInitialValue(longhand))
        {
          if (longhand.Id() == PropertyId::BorderImageSlice || longhand.Id() == PropertyId::MaskBorderSlice)
          {
            omittedSlice = true;
          }
          else if (longhand.Id() == PropertyId::BorderImageWidth
                   || longhand.Id() == PropertyId::MaskBorderWidth)
          {
            omittedWidth = true;
          }

          continue;
        }

        if (omittedSlice
            && (longhand.Id() == PropertyId::BorderImageWidth
                || longhand.Id() == PropertyId::BorderImageOutset
                || longhand.Id() == PropertyId::MaskBorderWidth
                || longhand.Id() == PropertyId::MaskBorderOutset))
        {
          return null;
        }

        CSSOMString valueText = longhand.CssText();

        // Append separator and text.
        if (longhand.Id() == PropertyId::BorderImageWidth || longhand.Id() == PropertyId::MaskBorderWidth)
        {
          separator = u8" / ";
        }
        else if (longhand.Id() == PropertyId::BorderImageOutset
                 || longhand.Id() == PropertyId::MaskBorderOutset)
        {
          separator = omittedWidth ? u8" / / " : u8" / ";
        }

        result.Append(separator);
        result.Append(valueText);
        separator = u8" ";
      }

      if (result.IsEmpty())
      {
        return NameString(KeywordId::None);
      }

      return krys::move(result).ToString();
    }

    CSSOMString ShorthandSerialiser::SerialiseBorderRadius() const noexcept
    {
      krys_debug_assert(Length() == 4);
      using Corner = specified::BorderRadius::Corner;
      auto corner = [&](size_t i) -> const Corner &
      {
        return GetLonghand(i).Get<Corner>();
      };
      // The longhands are top-left, top-right, bottom-right and bottom-left, as the axes' quads.
      auto &topLeft = corner(0uz);
      auto &topRight = corner(1uz);
      auto &bottomRight = corner(2uz);
      auto &bottomLeft = corner(3uz);
      specified::BorderRadius radii {
        .Horizontal = {topLeft->Width(), topRight->Width(), bottomRight->Width(), bottomLeft->Width()},
        .Vertical = {topLeft->Height(), topRight->Height(), bottomRight->Height(), bottomLeft->Height()},
      };
      StringBuilder result;
      css::Serialise(result, radii);
      return krys::move(result).ToString();
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialiseBreakInside() const noexcept
    {
      auto keyword = LonghandKeywordId(0);
      switch (keyword)
      {
        case KeywordId::Auto:
        case KeywordId::Avoid: return NameString(keyword);
        default:               return null;
      }
    }

    /// @brief The font-width keyword for `value`, a percentage.
    /// @note Matches only exact keyword percentages: a value that a fixed-point font selection value can't
    /// hold exactly isn't converted to a keyword even if it rounds to one.
    KRYS_NODISCARD Maybe<KeywordId> FontWidthKeyword(double value) noexcept
    {
      if (value == 50.0)
      {
        return KeywordId::UltraCondensed;
      }
      if (value == 62.5)
      {
        return KeywordId::ExtraCondensed;
      }
      if (value == 75.0)
      {
        return KeywordId::Condensed;
      }
      if (value == 87.5)
      {
        return KeywordId::SemiCondensed;
      }
      if (value == 100.0)
      {
        return KeywordId::Normal;
      }
      if (value == 112.5)
      {
        return KeywordId::SemiExpanded;
      }
      if (value == 125.0)
      {
        return KeywordId::Expanded;
      }
      if (value == 150.0)
      {
        return KeywordId::ExtraExpanded;
      }
      if (value == 200.0)
      {
        return KeywordId::UltraExpanded;
      }

      return null;
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialiseFont() const noexcept
    {
      // If all properties are set to the same system font shorthand, serialize as that.
      // If some but not all properties are, the font shorthand can't represent that, serialize as empty
      // string.
      Maybe<KeywordId> specialKeyword;
      bool allSpecialKeywords = true;
      for (const auto &longhand : _longhands)
      {
        auto keyword = longhand.KeywordId();
        if (!longhand.IsSystemFont())
        {
          allSpecialKeywords = false;
        }
        else
        {
          if (specialKeyword.value_or(keyword) != keyword)
          {
            return null;
          }

          specialKeyword = keyword;
        }
      }

      if (specialKeyword)
      {
        return allSpecialKeywords ? Maybe<CSSOMString>(NameString(*specialKeyword)) : null;
      }

      auto styleIndex = LonghandIndex(0, PropertyId::FontStyle);
      auto capsIndex = LonghandIndex(1, PropertyId::FontVariantCaps);
      auto weightIndex = LonghandIndex(2, PropertyId::FontWeight);
      auto widthIndex = LonghandIndex(3, PropertyId::FontWidth);
      auto sizeIndex = LonghandIndex(4, PropertyId::FontSize);
      auto lineHeightIndex = LonghandIndex(5, PropertyId::LineHeight);
      auto familyIndex = LonghandIndex(6, PropertyId::FontFamily);

      // Properties after font-family are reset but not represented by the shorthand.
      // If any is not the initial value, serialize as empty string.
      if (!SubsequentLonghandsHaveInitialValues(familyIndex + 1))
      {
        return null;
      }

      // Only two values of variant-caps can be serialized in the font shorthand.
      // If the value is anything else, serialize as empty string.
      auto capsKeyword = LonghandKeywordId(capsIndex);
      if (capsKeyword != KeywordId::Normal && capsKeyword != KeywordId::SmallCaps)
      {
        return null;
      }

      // Font width values can only be serialized in the font shorthand as keywords, since percentages are
      // also valid font sizes. If a font width percentage can be expressed as a keyword, then do that.
      auto widthKeyword = LonghandKeywordId(widthIndex);
      if (widthKeyword == KeywordId::Invalid)
      {
        const auto *width = GetLonghand(widthIndex).TryGet<specified::FontWidth>();
        auto percentage = width ? width->TryGet<specified::Percentage<NonNegative>>() : null;
        auto literal = percentage ? percentage->GetLiteral() : null;
        if (!literal)
        {
          return null;
        }

        auto keyword = FontWidthKeyword(literal->Value);
        if (!keyword)
        {
          return null;
        }

        widthKeyword = *keyword;
      }

      bool includeStyle = !IsLonghandInitialValue(styleIndex);
      bool includeCaps = capsKeyword != KeywordId::Normal;
      bool includeWeight = !IsLonghandInitialValue(weightIndex);
      bool includeWidth = widthKeyword != KeywordId::Normal;
      bool includeLineHeight = !IsLonghandInitialValue(lineHeightIndex);

      StringBuilder result;
      if (includeStyle)
      {
        result.Append(SerialiseLonghandValue(styleIndex));
      }

      if (includeCaps)
      {
        result.Append(includeStyle ? u8" " : u8"");
        result.Append(ToString(capsKeyword));
      }

      if (includeWeight)
      {
        result.Append(includeStyle || includeCaps ? u8" " : u8"");
        result.Append(SerialiseLonghandValue(weightIndex));
      }

      if (includeWidth)
      {
        result.Append(includeStyle || includeCaps || includeWeight ? u8" " : u8"");
        result.Append(ToString(widthKeyword));
      }

      result.Append(includeStyle || includeCaps || includeWeight || includeWidth ? u8" " : u8"");
      result.Append(SerialiseLonghandValue(sizeIndex));
      if (includeLineHeight)
      {
        result.Append(u8" / ");
        result.Append(SerialiseLonghandValue(lineHeightIndex));
      }

      result.Append(u8' ');
      result.Append(SerialiseLonghandValue(familyIndex));
      return krys::move(result).ToString();
    }

    CSSOMString ShorthandSerialiser::SerialiseFontSynthesis() const noexcept
    {
      // font-synthesis: none | [ weight || style || small-caps ]
      krys_debug_assert(Length() == 3);

      auto bits =
        static_cast<int>(!IsLonghandValueNone(LonghandIndex(0, PropertyId::FontSynthesisWeight))) << 2
        | static_cast<int>(!IsLonghandValueNone(LonghandIndex(1, PropertyId::FontSynthesisStyle))) << 1
        | static_cast<int>(!IsLonghandValueNone(LonghandIndex(2, PropertyId::FontSynthesisSmallCaps)));

      switch (bits)
      {
        case 0b000: return NameString(KeywordId::None);
        case 0b001: return NameString(KeywordId::SmallCaps);
        case 0b010: return NameString(KeywordId::Style);
        case 0b011: return u8"style small-caps";
        case 0b100: return NameString(KeywordId::Weight);
        case 0b101: return u8"weight small-caps";
        case 0b110: return u8"weight style";
        case 0b111: return u8"weight style small-caps";
        default:    break;
      }

      krys_unreachable();
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialiseFontVariant() const noexcept
    {
      if (std::ranges::any_of(_longhands, &Property::IsSystemFont))
      {
        return null;
      }

      if (IsLonghandValueNone(LonghandIndex(0, PropertyId::FontVariantLigatures)))
      {
        for (const auto &longhand : _longhands)
        {
          // font-variant cannot represent "font-variant-ligatures: none" along with any other non-normal
          // longhands.
          if (longhand.Id() != PropertyId::FontVariantLigatures && !HasInitialValue(longhand))
          {
            return null;
          }
        }
      }

      return SerialiseLonghandsOmittingInitialValues();
    }

    KRYS_NODISCARD bool IsAuto(const specified::GridTrackSize &size) noexcept
    {
      const auto *breadth = std::get_if<specified::GridTrackBreadth>(&size);
      return breadth && krys::HoldsAlternative<keywords::Auto>(*breadth);
    }

    /// @brief Whether @p value, a `grid-auto-columns` or `grid-auto-rows`, is `auto`.
    KRYS_NODISCARD bool IsGridAutoTracksAuto(const Property &value) noexcept
    {
      const auto *sizes = value.TryGet<specified::GridTrackSizes>();
      return sizes && sizes->size() == 1uz && IsAuto(*sizes->begin());
    }

    /// @brief @p autoFlow's direction and density, or null for `normal`.
    KRYS_NODISCARD const specified::GridAutoFlowKeywords *
      GridAutoFlowKeywordsOf(const Property &autoFlow) noexcept
    {
      const auto *flow = autoFlow.TryGet<specified::GridAutoFlow>();
      return flow ? std::get_if<specified::GridAutoFlowKeywords>(flow) : nullptr;
    }

    KRYS_NODISCARD bool GridAutoFlowContains(const Property &autoFlow, KeywordId id) noexcept
    {
      const auto *flow = GridAutoFlowKeywordsOf(autoFlow);
      if (!flow)
      {
        return false;
      }
      switch (id)
      {
        case KeywordId::Dense: return flow->Get<keywords::Dense>().has_value();
        case KeywordId::Row:
          return flow->Get<specified::GridAutoFlowDirection>()
                 && krys::HoldsAlternative<keywords::Row>(*flow->Get<specified::GridAutoFlowDirection>());
        case KeywordId::Column:
          return flow->Get<specified::GridAutoFlowDirection>()
                 && krys::HoldsAlternative<keywords::Column>(*flow->Get<specified::GridAutoFlowDirection>());
        default: return false;
      }
    }

    /// @brief Whether @p autoFlow is `row` alone.
    KRYS_NODISCARD bool IsGridAutoFlowRow(const Property &autoFlow) noexcept
    {
      return GridAutoFlowContains(autoFlow, KeywordId::Row)
             && !GridAutoFlowContains(autoFlow, KeywordId::Dense);
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialiseGrid() const noexcept
    {
      krys_debug_assert(Length() == 6);

      auto rowsIndex = LonghandIndex(0, PropertyId::GridTemplateRows);
      auto columnsIndex = LonghandIndex(1, PropertyId::GridTemplateColumns);
      auto areasIndex = LonghandIndex(2, PropertyId::GridTemplateAreas);
      auto autoFlowIndex = LonghandIndex(3, PropertyId::GridAutoFlow);
      auto autoRowsIndex = LonghandIndex(4, PropertyId::GridAutoRows);
      auto autoColumnsIndex = LonghandIndex(5, PropertyId::GridAutoColumns);

      auto &autoColumns = GetLonghand(autoColumnsIndex);
      auto &autoRows = GetLonghand(autoRowsIndex);
      auto &autoFlow = GetLonghand(autoFlowIndex);

      if (IsGridAutoTracksAuto(autoColumns) && IsGridAutoTracksAuto(autoRows) && IsGridAutoFlowRow(autoFlow))
      {
        return SerialiseGridTemplate();
      }

      if (!IsLonghandValueNone(areasIndex))
      {
        return null;
      }

      auto &rows = GetLonghand(rowsIndex);
      auto &columns = GetLonghand(columnsIndex);

      bool autoFlowContainsDense = GridAutoFlowContains(autoFlow, KeywordId::Dense);
      CSSOMStringView dense = autoFlowContainsDense ? u8" dense" : u8"";

      if (GridAutoFlowContains(autoFlow, KeywordId::Column))
      {
        if (!IsGridAutoTracksAuto(autoRows) || columns.KeywordId() != KeywordId::None)
        {
          return null;
        }

        auto result = SerialiseLonghandValue(rowsIndex) + u8" / auto-flow";
        result.append(dense);
        if (!IsGridAutoTracksAuto(autoColumns))
        {
          result.push_back(u8' ');
          result.append(SerialiseLonghandValue(autoColumnsIndex));
        }

        return result;
      }

      if (!GridAutoFlowContains(autoFlow, KeywordId::Row) && !autoFlowContainsDense)
      {
        return null;
      }

      if (!IsGridAutoTracksAuto(autoColumns) || rows.KeywordId() != KeywordId::None)
      {
        return null;
      }

      StringBuilder result;
      result.Append(u8"auto-flow");
      result.Append(dense);
      if (!IsGridAutoTracksAuto(autoRows))
      {
        result.Append(u8' ');
        result.Append(SerialiseLonghandValue(autoRowsIndex));
      }

      result.Append(u8" / ");
      result.Append(SerialiseLonghandValue(columnsIndex));
      return krys::move(result).ToString();
    }

    KRYS_NODISCARD bool CanOmitTrailingGridAreaValue(const Property &value, const Property &trailing) noexcept
    {
      const auto *line = value.TryGet<specified::GridLine>();
      if (line && krys::HoldsAlternative<specified::GridLineName>(*line))
      {
        return value.CssText() == trailing.CssText();
      }

      return trailing.KeywordId() == KeywordId::Auto;
    }

    CSSOMString ShorthandSerialiser::SerialiseGridArea() const noexcept
    {
      krys_debug_assert(Length() == 4);
      auto longhandsToSerialise = 4uz;
      if (CanOmitTrailingGridAreaValue(GetLonghand(1), GetLonghand(3)))
      {
        --longhandsToSerialise;
        if (CanOmitTrailingGridAreaValue(GetLonghand(0), GetLonghand(2)))
        {
          --longhandsToSerialise;
          if (CanOmitTrailingGridAreaValue(GetLonghand(0), GetLonghand(1)))
          {
            --longhandsToSerialise;
          }
        }
      }

      return SerialiseLonghands(longhandsToSerialise, u8" / ");
    }

    CSSOMString ShorthandSerialiser::SerialiseGridRowColumn() const noexcept
    {
      krys_debug_assert(Length() == 2);
      return SerialiseLonghands(CanOmitTrailingGridAreaValue(GetLonghand(0), GetLonghand(1)) ? 1 : 2,
                                u8" / ");
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialiseGridTemplate() const noexcept
    {
      krys_debug_assert(Length() >= 3);

      auto rowsIndex = LonghandIndex(0, PropertyId::GridTemplateRows);
      auto columnsIndex = LonghandIndex(1, PropertyId::GridTemplateColumns);
      auto areasIndex = LonghandIndex(2, PropertyId::GridTemplateAreas);

      const auto *areas = GetLonghand(areasIndex).TryGet<specified::GridTemplateAreas>();
      if (!areas || areas->IsNone())
      {
        if (IsLonghandValueNone(rowsIndex) && IsLonghandValueNone(columnsIndex))
        {
          return NameString(KeywordId::None);
        }

        return SerialiseLonghands(2, u8" / ");
      }

      // Depending on the values of grid-template-rows and grid-template-columns, we may not
      // be able to completely represent them in this version of the grid-template shorthand: it takes track
      // sizes and lines' names, not repeat() or subgrid.
      auto explicitTracksOf = [&](size_t index) -> const specified::GridTrackList *
      {
        const auto *list = GetLonghand(index).TryGet<specified::GridTemplateList>();
        const auto *tracks = list ? std::get_if<specified::GridTrackList>(list) : nullptr;
        bool isExplicit =
          tracks
          && std::ranges::none_of(*tracks, [](const specified::GridTrackListItem &item)
                                  { return krys::HoldsAlternative<specified::GridRepeatFunction>(item); });
        return isExplicit ? tracks : nullptr;
      };

      const auto *rows = explicitTracksOf(rowsIndex);
      if (!rows || (!IsLonghandValueNone(columnsIndex) && !explicitTracksOf(columnsIndex)))
      {
        return null;
      }

      StringBuilder result;
      auto row = 0uz;
      for (const auto &item : *rows)
      {
        if (!result.IsEmpty())
        {
          result.Append(u8' ');
        }

        if (krys::HoldsAlternative<specified::GridLineNames>(item))
        {
          css::Serialise(result, item);
          continue;
        }

        result.Append(u8'"');
        result.Append(areas->StringForRow(row));
        result.Append(u8'"');
        if (!IsAuto(std::get<specified::GridTrackSize>(item)))
        {
          result.Append(u8' ');
          css::Serialise(result, item);
        }

        row++;
      }

      if (!IsLonghandValueNone(columnsIndex))
      {
        result.Append(u8" / ");
        result.Append(SerialiseLonghandValue(columnsIndex));
      }

      return krys::move(result).ToString();
    }

    CSSOMString ShorthandSerialiser::SerialiseOffset() const noexcept
    {
      auto positionIndex = LonghandIndex(0, PropertyId::OffsetPosition);
      auto pathIndex = LonghandIndex(1, PropertyId::OffsetPath);
      auto distanceIndex = LonghandIndex(2, PropertyId::OffsetDistance);
      auto rotateIndex = LonghandIndex(3, PropertyId::OffsetRotate);
      auto anchorIndex = LonghandIndex(4, PropertyId::OffsetAnchor);

      bool includeDistance = !IsLonghandInitialValue(distanceIndex);
      bool includeRotate = !IsLonghandInitialValue(rotateIndex);
      bool includePath = includeDistance || includeRotate || !IsLonghandInitialValue(pathIndex);
      bool includePosition = !includePath || !IsLonghandInitialValue(positionIndex);
      bool includeAnchor = !IsLonghandInitialValue(anchorIndex);

      if (!includeDistance && !includeRotate && !includeAnchor)
      {
        if (includePosition && includePath)
        {
          return SerialiseLonghands(2);
        }

        if (includePosition)
        {
          return SerialiseLonghandValue(positionIndex);
        }

        krys_debug_assert(includePath);
        return SerialiseLonghandValue(pathIndex);
      }

      StringBuilder result;
      if (includePosition)
      {
        result.Append(SerialiseLonghandValue(positionIndex));
      }

      if (includePath)
      {
        result.Append(includePosition ? u8" " : u8"");
        result.Append(SerialiseLonghandValue(pathIndex));
      }

      if (includeDistance)
      {
        result.Append(u8' ');
        result.Append(SerialiseLonghandValue(distanceIndex));
      }

      if (includeRotate)
      {
        result.Append(u8' ');
        result.Append(SerialiseLonghandValue(rotateIndex));
      }

      if (includeAnchor)
      {
        result.Append(u8" / ");
        result.Append(SerialiseLonghandValue(anchorIndex));
      }

      return krys::move(result).ToString();
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialiseGlyphOrientationVertical() const noexcept
    {
      switch (LonghandKeywordId(0))
      {
        case KeywordId::Mixed:    return NameString(KeywordId::Auto);
        case KeywordId::Upright:  return CSSOMString(u8"0deg");
        case KeywordId::Sideways: return CSSOMString(u8"90deg");
        default:                  return null;
      }
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialisePageBreak() const noexcept
    {
      auto keyword = LonghandKeywordId(0);
      switch (keyword)
      {
        case KeywordId::Page:  return NameString(KeywordId::Always);
        case KeywordId::Auto:
        case KeywordId::Avoid:
        case KeywordId::Left:
        case KeywordId::Right: return NameString(keyword);
        default:               return null;
      }
    }

    CSSOMString ShorthandSerialiser::SerialisePositionTry() const noexcept
    {
      auto positionTryOrderIndex = LonghandIndex(0, PropertyId::PositionTryOrder);
      auto positionTryFallbacksIndex = LonghandIndex(1, PropertyId::PositionTryFallbacks);

      auto positionTryFallbacksSerialisation = SerialiseLonghandValue(positionTryFallbacksIndex);
      if (IsLonghandInitialValue(positionTryOrderIndex))
      {
        return positionTryFallbacksSerialisation;
      }

      return SerialiseLonghandValue(positionTryOrderIndex) + u8' ' + positionTryFallbacksSerialisation;
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialiseLineClamp() const noexcept
    {
      auto isMaxLinesInitial = IsLonghandInitialValue(0);
      auto isBlockEllipsisInitial = IsLonghandInitialValue(1);
      if (isMaxLinesInitial && isBlockEllipsisInitial)
      {
        return NameString(KeywordId::None);
      }

      if (isMaxLinesInitial != isBlockEllipsisInitial)
      {
        return null;
      }

      auto blockEllipsis = LonghandKeywordId(1);
      if (isBlockEllipsisInitial || (!isMaxLinesInitial && blockEllipsis == KeywordId::Auto))
      {
        return SerialiseLonghands(1);
      }

      // FIXME: Add check for correct order.
      return SerialiseLonghands(2);
    }

    CSSOMString ShorthandSerialiser::SerialiseTextBox() const noexcept
    {
      auto textBoxTrim = LonghandKeywordId(0);
      auto &textBoxEdge = GetLonghand(LonghandIndex(1, PropertyId::TextBoxEdge));
      bool textBoxEdgeIsAuto = textBoxEdge.KeywordId() == KeywordId::Auto;

      if (textBoxTrim == KeywordId::None && textBoxEdgeIsAuto)
      {
        return NameString(KeywordId::Normal);
      }

      if (textBoxEdgeIsAuto)
      {
        return NameString(textBoxTrim);
      }

      if (textBoxTrim == KeywordId::TrimBoth)
      {
        return textBoxEdge.CssText();
      }

      return NameString(textBoxTrim) + u8' ' + textBoxEdge.CssText();
    }

    CSSOMString ShorthandSerialiser::SerialiseTextWrap() const noexcept
    {
      auto mode = LonghandKeywordId(0);
      auto style = LonghandKeywordId(1);

      if (style == KeywordId::Auto)
      {
        return NameString(mode);
      }

      if (mode == KeywordId::Wrap)
      {
        return NameString(style);
      }

      return NameString(mode) + u8' ' + NameString(style);
    }

    CSSOMString
      ShorthandSerialiser::SerialiseSingleAnimationRange(const specified::SingleAnimationRange &range,
                                                         computed::SingleAnimationRangeType type,
                                                         KeywordId startKeywordId) const noexcept
    {
      using specified::NamedAnimationRange;
      bool isStartValue = type == computed::SingleAnimationRangeType::Start;
      bool isSameNameAsStart = range.NameKeyword() == startKeywordId;
      if (const auto *named = std::get_if<NamedAnimationRange>(&range))
      {
        if (!named->Offset())
        {
          if (isStartValue || !isSameNameAsStart)
          {
            return NameString(range.NameKeyword());
          }
          return {};
        }

        // A 0% offset is left out, unless the end needs it to differ from the start's name.
        bool isDefaultValue = *named->Offset() == specified::LengthPercentage<> {0_css_percentage};
        if (isDefaultValue && (isStartValue || !isSameNameAsStart))
        {
          return NameString(range.NameKeyword());
        }
        return css::Serialise(range);
      }

      if (std::holds_alternative<specified::LengthPercentage<>>(range))
      {
        return css::Serialise(range);
      }

      // normal
      if (isStartValue)
      {
        return NameString(KeywordId::Normal);
      }
      return {};
    }

    Maybe<CSSOMString> ShorthandSerialiser::SerialiseAnimationRange() const noexcept
    {
      using specified::SingleAnimationRangeEnd;
      using specified::SingleAnimationRangeStart;
      const auto &starts = GetLonghand(0).Get<CommaSeparated<SmallList<SingleAnimationRangeStart, 0>>>();
      const auto &ends = GetLonghand(1).Get<CommaSeparated<SmallList<SingleAnimationRangeEnd, 0>>>();
      // Lists of different lengths can't be represented by the shorthand.
      if (starts.size() != ends.size())
      {
        return null;
      }

      StringBuilder result;
      for (auto i = 0uz; i < starts.size(); ++i)
      {
        if (i)
        {
          result.Append(u8", ");
        }
        auto startId = starts[i].NameKeyword();
        result.Append(SerialiseSingleAnimationRange(starts[i], computed::SingleAnimationRangeType::Start));
        auto end = SerialiseSingleAnimationRange(ends[i], computed::SingleAnimationRangeType::End, startId);
        if (!end.empty())
        {
          result.Append(u8' ', end);
        }
      }
      return krys::move(result).ToString();
    }

    CSSOMString ShorthandSerialiser::SerialiseWhiteSpace() const noexcept
    {
      auto whiteSpaceCollapse = LonghandKeywordId(0);
      auto textWrapMode = LonghandKeywordId(1);

      // Convert to backwards-compatible keywords if possible.
      if (whiteSpaceCollapse == KeywordId::Collapse && textWrapMode == KeywordId::Wrap)
      {
        return NameString(KeywordId::Normal);
      }

      if (whiteSpaceCollapse == KeywordId::Preserve && textWrapMode == KeywordId::Nowrap)
      {
        return NameString(KeywordId::Pre);
      }

      if (whiteSpaceCollapse == KeywordId::Preserve && textWrapMode == KeywordId::Wrap)
      {
        return NameString(KeywordId::PreWrap);
      }

      if (whiteSpaceCollapse == KeywordId::PreserveBreaks && textWrapMode == KeywordId::Wrap)
      {
        return NameString(KeywordId::PreLine);
      }

      // Omit default longhand values.
      if (whiteSpaceCollapse == KeywordId::Collapse)
      {
        return NameString(textWrapMode);
      }

      if (textWrapMode == KeywordId::Wrap)
      {
        return NameString(whiteSpaceCollapse);
      }

      return NameString(whiteSpaceCollapse) + u8' ' + NameString(textWrapMode);
    }
  }

  Maybe<CSSOMString> SerialiseShorthandValue(const StyleProperties &properties, PropertyId shorthand) noexcept
  {
    return ShorthandSerialiser(properties, shorthand).Serialise();
  }

  CSSOMString SerialiseShorthandValue(const ComputedStyleExtractor &extractor, PropertyId shorthand) noexcept
  {
    return ShorthandSerialiser(extractor, shorthand).Serialise().value_or(CSSOMString {});
  }
}
