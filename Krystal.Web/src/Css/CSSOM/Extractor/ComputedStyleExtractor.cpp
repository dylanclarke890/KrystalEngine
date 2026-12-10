/*
 * Copyright (C) 2004 Zack Rusin <zack@kde.org>
 * Copyright (C) 2004-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alexey Proskuryakov <ap@webkit.org>
 * Copyright (C) 2007 Nicholas Shanks <webkit@nickshanks.com>
 * Copyright (C) 2011 Sencha, Inc. All rights reserved.
 * Copyright (C) 2013 Adobe Systems Incorporated. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
 * 02110-1301  USA
 */

#include "Krystal.Web/Css/CSSOM/Extractor/ComputedStyleExtractor.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/CSSOM/Extractor/ComputedStyleExtractorGenerated.hpp"
#include "Krystal.Web/Css/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/CSSOM/ShorthandSerialiser.hpp"
#include "Krystal.Web/Css/Resolution/Rules/ScopeRuleSets.hpp"
#include "Krystal.Web/Css/Resolution/Styleable.hpp"
#include "Krystal.Web/Css/Resolution/StyleResolver.hpp"
#include "Krystal.Web/Css/Resolution/StyleScope.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Values/Interpolation/Interpolation.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParser.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/Dom/Internals/Iterators/ComposedTreeAncestorIterator.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Svg/Elements/SVGElement.hpp"

namespace krys::web::css
{
  namespace
  {
    enum class ForcedLayout : uint8
    {
      No,
      Yes,
      ParentDocument,
    };

    using PhysicalDirection = BoxSide;
    using FlowRelativeDirection = LogicalBoxSide;

    KRYS_NODISCARD Element *StyleElementForNode(Node *node) noexcept
    {
      if (!node)
      {
        return nullptr;
      }
      if (auto *element = DynamicDowncast<Element>(*node))
      {
        return element;
      }
      return dom::ComposedTreeAncestors(*node).First();
    }

    KRYS_NODISCARD bool HasValidStyleForProperty(Element &element, PropertyId) noexcept
    {
      if (element.StyleValidity() != StyleValidity::Valid)
      {
        return false;
      }
      if (element.NodeDocument().HasPendingFullStyleRebuild())
      {
        return false;
      }
      if (!element.NodeDocument().ChildNeedsStyleRecalc())
      {
        return true;
      }

      // FIXME: Animations. A property with a running keyframe effect doesn't have a valid style.

      auto isQueryContainer = [&](Element &element)
      {
        const auto *style = element.GetRenderStyle();
        return style && style->ContainerType() != computed::ContainerType::Normal;
      };

      if (isQueryContainer(element))
      {
        return false;
      }

      const auto *currentElement = &element;
      for (auto &ancestor : dom::ComposedTreeAncestors(element))
      {
        if (ancestor.StyleValidity() != StyleValidity::Valid)
        {
          return false;
        }

        if (isQueryContainer(ancestor))
        {
          return false;
        }

        if (ancestor.DirectChildNeedsStyleRecalc() && currentElement->StyleIsAffectedByPreviousSibling())
        {
          return false;
        }

        currentElement = &ancestor;
      }

      return true;
    }

    KRYS_NODISCARD const RenderStyle *
      ComputeRenderStyleForProperty(Element &element,
                                    const Maybe<PseudoElementIdentifier> &pseudoElementIdentifier,
                                    PropertyId propertyID, UniquePtr<RenderStyle> &ownedStyle) noexcept
    {
      if (lerp::IsAccelerated(propertyID, element.NodeDocument().GetSettings()))
      {
        Styleable styleable(element, pseudoElementIdentifier);
        if (styleable.Renderer() && styleable.IsRunningAcceleratedAnimationOfProperty(propertyID))
        {
          ownedStyle = styleable.Renderer()->AnimatedStyle();
          return ownedStyle.get();
        }
      }

      return element.ComputedStyle(pseudoElementIdentifier);
    }

    KRYS_NODISCARD bool IsLayoutDependent(PropertyId propertyID, const RenderStyle *style,
                                          const RenderElement *renderer) noexcept
    {
      auto isNonReplacedInline = [](auto &renderer)
      {
        return renderer.IsInline() && !renderer.IsBlockLevelReplacedOrAtomicInline();
      };

      auto formattingContextRootStyle = [](auto &renderer) -> const RenderStyle &
      {
        const RenderElement *ancestorToUse =
          (renderer.IsFlexItem() || renderer.IsGridItem()) ? renderer.Parent() : renderer.ContainingBlock();
        if (ancestorToUse)
        {
          return ancestorToUse->Style();
        }
        krys_debug_assert_msg(false, "a box has a parent or a containing block");
        return renderer.Style();
      };

      auto mapLogicalToPhysicalPaddingProperty = [&](auto direction, auto &renderer) -> PropertyId
      {
        switch (MapSideLogicalToPhysical(formattingContextRootStyle(renderer).GetWritingMode(), direction))
        {
          case PhysicalDirection::Top:    return PropertyId::PaddingTop;
          case PhysicalDirection::Right:  return PropertyId::PaddingRight;
          case PhysicalDirection::Bottom: return PropertyId::PaddingBottom;
          case PhysicalDirection::Left:   return PropertyId::PaddingLeft;
          default:
            krys_debug_assert_msg(false, "a flow-relative side maps to a physical side");
            return PropertyId::Invalid;
        }
      };

      auto paddingIsLayoutDependent = [&](auto lengthGetter) -> bool
      {
        return renderer && style && renderer->IsRenderBox() && !(style->*lengthGetter)().IsFixed();
      };

      switch (propertyID)
      {
        case PropertyId::Top:
        case PropertyId::Bottom:
        case PropertyId::Left:
        case PropertyId::Right:
        case PropertyId::InsetBlockStart:
        case PropertyId::InsetBlockEnd:
        case PropertyId::InsetInlineStart:
        case PropertyId::InsetInlineEnd:   return renderer && style && renderer->IsRenderBox();
        case PropertyId::Width:
        case PropertyId::Height:
        case PropertyId::InlineSize:
        case PropertyId::BlockSize:
          return renderer && !renderer->IsRenderOrLegacyRenderSVGModelObject()
                 && !isNonReplacedInline(*renderer);
        case PropertyId::Margin:
        case PropertyId::MarginBlock:
        case PropertyId::MarginBlockStart:
        case PropertyId::MarginBlockEnd:
        case PropertyId::MarginInline:
        case PropertyId::MarginInlineStart:
        case PropertyId::MarginInlineEnd:
        case PropertyId::MarginTop:
        case PropertyId::MarginRight:
        case PropertyId::MarginBottom:
        case PropertyId::MarginLeft:        return renderer && renderer->IsRenderBox();
        case PropertyId::PerspectiveOrigin:
        case PropertyId::TransformOrigin:
        case PropertyId::Transform:
        case PropertyId::Filter:         // Why are filters layout-dependent?
        case PropertyId::BackdropFilter: // Why are backdrop-filters layout-dependent?
          return true;
        case PropertyId::Padding:
          return IsLayoutDependent(PropertyId::PaddingBlock, style, renderer)
                 || IsLayoutDependent(PropertyId::PaddingInline, style, renderer);
        case PropertyId::PaddingBlock:
          return IsLayoutDependent(PropertyId::PaddingBlockStart, style, renderer)
                 || IsLayoutDependent(PropertyId::PaddingBlockEnd, style, renderer);
        case PropertyId::PaddingInline:
          return IsLayoutDependent(PropertyId::PaddingInlineStart, style, renderer)
                 || IsLayoutDependent(PropertyId::PaddingInlineEnd, style, renderer);
        case PropertyId::PaddingBlockStart:
          if (const auto *renderBox = DynamicDowncast<RenderBox>(renderer))
          {
            return IsLayoutDependent(
              mapLogicalToPhysicalPaddingProperty(FlowRelativeDirection::BlockStart, *renderBox), style,
              renderBox);
          }
          return false;
        case PropertyId::PaddingBlockEnd:
          if (const auto *renderBox = DynamicDowncast<RenderBox>(renderer))
          {
            return IsLayoutDependent(
              mapLogicalToPhysicalPaddingProperty(FlowRelativeDirection::BlockEnd, *renderBox), style,
              renderBox);
          }
          return false;
        case PropertyId::PaddingInlineStart:
          if (const auto *renderBox = DynamicDowncast<RenderBox>(renderer))
          {
            return IsLayoutDependent(
              mapLogicalToPhysicalPaddingProperty(FlowRelativeDirection::InlineStart, *renderBox), style,
              renderBox);
          }
          return false;
        case PropertyId::PaddingInlineEnd:
          if (const auto *renderBox = DynamicDowncast<RenderBox>(renderer))
          {
            return IsLayoutDependent(
              mapLogicalToPhysicalPaddingProperty(FlowRelativeDirection::InlineEnd, *renderBox), style,
              renderBox);
          }
          return false;
        case PropertyId::PaddingTop:          return paddingIsLayoutDependent(&RenderStyle::PaddingTop);
        case PropertyId::PaddingRight:        return paddingIsLayoutDependent(&RenderStyle::PaddingRight);
        case PropertyId::PaddingBottom:       return paddingIsLayoutDependent(&RenderStyle::PaddingBottom);
        case PropertyId::PaddingLeft:         return paddingIsLayoutDependent(&RenderStyle::PaddingLeft);
        case PropertyId::GridTemplateColumns:
        case PropertyId::GridTemplateRows:
        case PropertyId::GridTemplate:
        case PropertyId::Grid:                return renderer && renderer->IsRenderGrid();
        default:                              return false;
      }
    }
  }

  ComputedStyleExtractor::ComputedStyleExtractor(
    Node *node, const Maybe<PseudoElementIdentifier> &pseudoElementIdentifier) noexcept
      : ComputedStyleExtractor(StyleElementForNode(node), pseudoElementIdentifier)
  {
  }

  ComputedStyleExtractor::ComputedStyleExtractor(Node *node) noexcept : ComputedStyleExtractor(node, null)
  {
  }

  ComputedStyleExtractor::ComputedStyleExtractor(
    Element *element, const Maybe<PseudoElementIdentifier> &pseudoElementIdentifier) noexcept
      : _element(ShareRefPtr(element)), _pseudoElementIdentifier(pseudoElementIdentifier)
  {
  }

  ComputedStyleExtractor::ComputedStyleExtractor(Element *element) noexcept
      : ComputedStyleExtractor(element, null)
  {
  }

  CSSOMString ComputedStyleExtractor::FontSizeTextPreferringKeyword() const noexcept
  {
    RefPtr element = _element;
    if (!element)
    {
      return {};
    }

    element->NodeDocument().UpdateLayoutIgnorePendingStylesheets();

    const auto *style = element->ComputedStyle(_pseudoElementIdentifier);
    if (!style)
    {
      return {};
    }

    if (auto sizeIdentifier = style->GetFontDescription().KeywordSizeAsIdentifier();
        sizeIdentifier != ValueId::Invalid)
    {
      return CSSOMString(ToString(sizeIdentifier));
    }

    return css::FormatCSSNumberValue(SerialisableNumber {
      .Value = AdjustFloatForAbsoluteZoom(style->GetFontDescription().ComputedSize, *style),
      .Suffix = u8"px"});
  }

  bool ComputedStyleExtractor::UseFixedFontDefaultSize() const noexcept
  {
    RefPtr element = _element;
    if (!element)
    {
      return false;
    }

    const auto *style = element->ComputedStyle(_pseudoElementIdentifier);
    if (!style)
    {
      return false;
    }

    return style->GetFontDescription().UseFixedDefaultSize();
  }

  const RenderElement *ComputedStyleExtractor::ComputeRenderer() const noexcept
  {
    RefPtr element = _element;
    if (!element)
    {
      return nullptr;
    }
    if (_pseudoElementIdentifier)
    {
      return Styleable(*element, _pseudoElementIdentifier).Renderer();
    }
    if (element->HasDisplayContents())
    {
      return nullptr;
    }
    return element->Renderer();
  }

  bool ComputedStyleExtractor::UpdateStyleIfNeededForProperty(Element &element,
                                                              PropertyId propertyID) noexcept
  {
    Ref document = ShareRef(element.NodeDocument());

    document->StyleScope().FlushPendingUpdate();

    auto hasValidStyle = [&]
    {
      auto shorthand = css::ShorthandForProperty(propertyID);
      if (shorthand.Size())
      {
        for (auto longhand : shorthand)
        {
          if (!HasValidStyleForProperty(element, longhand))
          {
            return false;
          }
        }
        return true;
      }
      return HasValidStyleForProperty(element, propertyID);
    }();

    if (hasValidStyle)
    {
      return false;
    }

    document->UpdateStyleIfNeeded();
    return true;
  }

  const RenderStyle *
    ComputedStyleExtractor::ComputeStyleForCustomProperty(UniquePtr<RenderStyle> &ownedStyle) const noexcept
  {
    RefPtr element = _element;
    if (!element)
    {
      return nullptr;
    }

    UpdateStyleIfNeededForProperty(*element, PropertyId::Custom);

    const auto *style =
      ComputeRenderStyleForProperty(*element, _pseudoElementIdentifier, PropertyId::Custom, ownedStyle);
    if (!style)
    {
      return nullptr;
    }

    // FIXME: Frames. Upstream updates the owner element's document's layout when the document has a style
    // with viewport units.

    return style;
  }

  CSSOMString ComputedStyleExtractor::CustomPropertyValueSerialisation(
    const CSSOMStringAtom &propertyName) const noexcept
  {
    UniquePtr<RenderStyle> ownedStyle;
    if (const auto *style = ComputeStyleForCustomProperty(ownedStyle))
    {
      return CustomPropertyValueSerialisationInStyle(*style, propertyName);
    }
    return {};
  }

  CSSOMString ComputedStyleExtractor::CustomPropertyValueSerialisationInStyle(
    const RenderStyle &style, const CSSOMStringAtom &propertyName) noexcept
  {
    if (const auto *value = style.CustomPropertyValue(propertyName))
    {
      return value->PropertyValueSerialisation(style);
    }
    return {};
  }

  const RenderStyle *ComputedStyleExtractor::ComputeStyle(PropertyId propertyID, UpdateLayout updateLayout,
                                                          UniquePtr<RenderStyle> &ownedStyle) const noexcept
  {
    RefPtr element = _element;
    if (!element)
    {
      return nullptr;
    }

    if (!css::IsExposed(propertyID, element->NodeDocument().CssParserContext().PropertySettings))
    {
      // Exit quickly, and avoid us ever having to update layout in this case.
      return nullptr;
    }

    const RenderStyle *style = nullptr;
    auto forcedLayout = ForcedLayout::No;

    if (updateLayout == UpdateLayout::Yes)
    {
      Ref document = ShareRef(element->NodeDocument());

      UpdateStyleIfNeededForProperty(*element, propertyID);
      const auto *renderer = ComputeRenderer();
      if (propertyID == PropertyId::Display && !renderer)
      {
        auto *svgElement = DynamicDowncast<SVGElement>(*element);
        if (svgElement && !svgElement->IsValid())
        {
          return nullptr;
        }
      }

      style = ComputeRenderStyleForProperty(*element, _pseudoElementIdentifier, propertyID, ownedStyle);

      forcedLayout = [&]
      {
        // FIXME: Some of these cases could be narrowed down or optimized better.
        if (IsLayoutDependent(propertyID, style, renderer))
        {
          return ForcedLayout::Yes;
        }
        // FIXME: Why?
        if (element->IsInShadowTree())
        {
          return ForcedLayout::Yes;
        }
        // FIXME: Frames. A document in a frame forces its layout when its rule sets have viewport-dependent
        // media queries or container queries, and its parent document's when it has viewport units.
        return ForcedLayout::No;
      }();

      if (forcedLayout == ForcedLayout::Yes)
      {
        document->UpdateLayoutIgnorePendingStylesheets(
          {layout::LayoutOptions::TreatContentVisibilityHiddenAsVisible,
           layout::LayoutOptions::TreatContentVisibilityAutoAsVisible},
          element.get());
      }
    }

    if (updateLayout == UpdateLayout::No || forcedLayout != ForcedLayout::No)
    {
      style = ComputeRenderStyleForProperty(*element, _pseudoElementIdentifier, propertyID, ownedStyle);
    }

    return style;
  }

  Maybe<Property> ComputedStyleExtractor::GetProperty(
    PropertyId propertyID, UpdateLayout updateLayout,
    ComputedStyleExtractorState::PropertyValueType valueType) const noexcept
  {
    krys_debug_assert(!css::IsShorthand(propertyID));
    auto text = PropertyValueSerialisation(propertyID, updateLayout, valueType);
    if (text.empty())
    {
      return null;
    }
    return PropertyParser::ParseStylePropertyLonghand(propertyID, text, css::UASheetParserContext());
  }

  CSSOMString ComputedStyleExtractor::PropertyValueSerialisation(
    PropertyId propertyID, UpdateLayout updateLayout,
    ComputedStyleExtractorState::PropertyValueType valueType) const noexcept
  {
    UniquePtr<RenderStyle> ownedStyle;
    const auto *style = ComputeStyle(propertyID, updateLayout, ownedStyle);
    if (!style)
    {
      return {};
    }

    auto canUseShorthandSerialiserForPropertyValue = [&]()
    {
      switch (propertyID)
      {
        case PropertyId::Gap:
        case PropertyId::GridArea:
        case PropertyId::GridColumn:
        case PropertyId::GridRow:
        case PropertyId::GridTemplate: return true;
        default:                       return false;
      }
    };
    if (css::IsShorthand(propertyID) && canUseShorthandSerialiserForPropertyValue())
    {
      return css::SerialiseShorthandValue(*this, propertyID);
    }

    return PropertyValueSerialisationInStyle(
      *style, propertyID,
      valueType == ComputedStyleExtractorState::PropertyValueType::Resolved ? ComputeRenderer() : nullptr,
      valueType);
  }

  CSSOMString ComputedStyleExtractor::PropertyValueSerialisationInStyle(
    const RenderStyle &style, PropertyId propertyID, const RenderElement *renderer,
    ComputedStyleExtractorState::PropertyValueType valueType) const noexcept
  {
    krys_debug_assert(
      css::IsExposed(propertyID, _element->NodeDocument().CssParserContext().PropertySettings));

    StringBuilder builder;

    ComputedStyleExtractorState state {
      .ValueType = valueType,
      .Style = style,
      .Element = _element,
      .PseudoElementIdentifier = _pseudoElementIdentifier,
      .Renderer = renderer,
    };
    ComputedStyleExtractorGenerated::ExtractValueSerialisation(state, builder, propertyID);

    return krys::move(builder).ToString();
  }

  bool ComputedStyleExtractor::HasSameValue(const Property &property) const noexcept
  {
    if (!_element)
    {
      return false;
    }
    if (property.Id() == PropertyId::FontSize && property.IsValueId())
    {
      _element->NodeDocument().UpdateLayoutIgnorePendingStylesheets();
      const auto *style = _element->ComputedStyle(_pseudoElementIdentifier);
      if (style && style->GetFontDescription().KeywordSizeAsIdentifier() == property.ValueId())
      {
        return true;
      }
    }
    auto computed = GetProperty(property.Id());
    return computed && computed->HasSameValueAs(property);
  }

  Ref<MutableStyleProperties>
    ComputedStyleExtractor::CopyProperties(Span<const PropertyId> properties) const noexcept
  {
    List<Property> list;
    for (auto property : properties)
    {
      if (auto computed = GetProperty(property))
      {
        list.push_back(krys::move(*computed));
      }
    }
    return MutableStyleProperties::Create(krys::move(list));
  }

  Ref<MutableStyleProperties> ComputedStyleExtractor::CopyProperties() const noexcept
  {
    List<Property> list;
    for (auto property : css::AllLonghandProperties())
    {
      if (auto computed = GetProperty(property))
      {
        list.push_back(krys::move(*computed));
      }
    }
    return MutableStyleProperties::Create(krys::move(list));
  }
}
