#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Paint/StrokeStyle.hpp"
#include "Krystal.Web/CSS/Break/Computed/Orphans.hpp"
#include "Krystal.Web/CSS/Break/Computed/Widows.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Color/Computed/ColorOrAuto.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/ColorScheme.hpp"
#include "Krystal.Web/CSS/ColorHDR/Computed/DynamicRangeLimit.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContentVisibility.hpp"
#include "Krystal.Web/CSS/Content/Computed/Quotes.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeMiterlimit.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeWidth.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrNone.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageRendering.hpp"
#include "Krystal.Web/CSS/Inline/Computed/LineFitEdge.hpp"
#include "Krystal.Web/CSS/Inline/Computed/TextBoxEdge.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathDepth.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathShift.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathStyle.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/BlockEllipsis.hpp"
#include "Krystal.Web/CSS/PointerEvents/Computed/TouchAction.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyAlign.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyOverhang.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyPosition.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarColor.hpp"
#include "Krystal.Web/CSS/Speech/Computed/SpeakAs.hpp"
#include "Krystal.Web/CSS/SVG/Computed/PaintOrder.hpp"
#include "Krystal.Web/CSS/Text/Computed/HangingPunctuation.hpp"
#include "Krystal.Web/CSS/Text/Computed/HyphenateCharacter.hpp"
#include "Krystal.Web/CSS/Text/Computed/HyphenateLimitChars.hpp"
#include "Krystal.Web/CSS/Text/Computed/HyphenateLimitLines.hpp"
#include "Krystal.Web/CSS/Text/Computed/Hyphens.hpp"
#include "Krystal.Web/CSS/Text/Computed/LineBreak.hpp"
#include "Krystal.Web/CSS/Text/Computed/OverflowWrap.hpp"
#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextAlignLast.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextIndent.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextJustify.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextSecurity.hpp"
#include "Krystal.Web/CSS/Text/Computed/WordBreak.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationSkipInk.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextEmphasisPosition.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextEmphasisStyle.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextShadow.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextUnderlineOffset.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextUnderlinePosition.hpp"
#include "Krystal.Web/CSS/UI/Computed/Cursor.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserModify.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserSelect.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomPropertyMap.hpp"
#include "Krystal.Web/CSS/Viewport/Computed/Zoom.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/TextCombineUpright.hpp"
#include "Krystal.Web/Rendering/Style/LineBoxSizing.hpp"

namespace krys::web
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StyleRareInheritedData final : public RefCounted<StyleRareInheritedData>
  {
  public:
    // Whether these properties were set explicitly, here to pack against the reference count.
    bool HasExplicitlySetStrokeColor : 1;
    bool HasExplicitlySetStrokeWidth : 1;

    css::computed::ColorScheme ColorScheme;
    css::computed::MathDepth MathDepth;
    uint8 RubyPosition : EnumBitWidth<css::computed::RubyPosition>;
    css::computed::ColorOrAuto AccentColor;
    css::computed::BlockEllipsis BlockEllipsis;
    css::computed::ColorOrAuto CaretColor;
    css::computed::DynamicRangeLimit DynamicRangeLimit;
    css::computed::HangingPunctuation::RawType HangingPunctuation;
    css::computed::HyphenateCharacter HyphenateCharacter;
    css::computed::HyphenateLimitChars HyphenateLimitChars;
    css::computed::HyphenateLimitLines HyphenateLimitLines;
    uint8 Hyphens : EnumBitWidth<css::computed::Hyphens>;
    uint8 ImageOrientation : EnumBitWidth<css::computed::ImageOrientation>;
    uint8 ImageRendering : EnumBitWidth<css::computed::ImageRendering>;
    uint8 LineBreak : EnumBitWidth<css::computed::LineBreak>;
    css::computed::LineFitEdge LineFitEdge;
    css::computed::ImageOrNone ListStyleImage;
    css::computed::ListStyleType ListStyleType;
    uint8 MathShift : EnumBitWidth<css::computed::MathShift>;
    uint8 MathStyle : EnumBitWidth<css::computed::MathStyle>;
    css::computed::Orphans Orphans;
    uint8 OverflowWrap : EnumBitWidth<css::computed::OverflowWrap>;
    css::computed::PaintOrder::RawType PaintOrder;
    css::computed::Quotes Quotes;
    uint8 RubyAlign : EnumBitWidth<css::computed::RubyAlign>;
    uint8 RubyOverhang : EnumBitWidth<css::computed::RubyOverhang>;
    css::computed::ScrollbarColor ScrollbarColor;
    css::computed::SpeakAs::RawType SpeakAs;
    css::computed::Color StrokeColor;
    uint8 CapStyle : EnumBitWidth<LineCap>;
    uint8 JoinStyle : EnumBitWidth<LineJoin>;
    css::computed::StrokeMiterlimit StrokeMiterLimit;
    css::computed::StrokeWidth StrokeWidth;
    css::computed::TabSize TabSize;
    uint8 TextAlignLast : EnumBitWidth<css::computed::TextAlignLast>;
    css::computed::TextBoxEdge TextBoxEdge;
    uint8 TextCombine : EnumBitWidth<css::computed::TextCombineUpright>;
    uint8 TextDecorationSkipInk : EnumBitWidth<css::computed::TextDecorationSkipInk>;
    css::computed::Color TextEmphasisColor;
    css::computed::TextEmphasisPosition::RawType TextEmphasisPosition;
    css::computed::TextEmphasisStyle TextEmphasisStyle;
    css::computed::TextIndent TextIndent;
    uint8 TextJustify : EnumBitWidth<css::computed::TextJustify>;
    css::computed::TextShadow TextShadow;
    css::computed::TextUnderlineOffset TextUnderlineOffset;
    css::computed::TextUnderlinePosition::RawType TextUnderlinePosition;
    uint8 UserSelect : EnumBitWidth<css::computed::UserSelect>;
    css::computed::Widows Widows;
    uint8 WordBreak : EnumBitWidth<css::computed::WordBreak>;
    uint8 TextSecurity : EnumBitWidth<css::computed::TextSecurity>;
    uint8 UserModify : EnumBitWidth<css::computed::UserModify>;

    // Not properties.
    float UsedZoom;
    float DeviceScaleFactor;
    css::computed::Cursor::ImagesType CursorImages;
    DataRef<css::computed::CustomPropertyMap> CustomProperties;
    css::computed::TouchAction UsedTouchAction;
    uint8 LineBoxSizing : EnumBitWidth<web::LineBoxSizing>;
    uint8 UsedContentVisibility : EnumBitWidth<css::computed::ContentVisibility>;
    bool EffectiveInert : 1;
    bool EffectivelyTransparent : 1;
    bool IsInSubtreeWithBlendMode : 1;
    bool IsForceHidden : 1;
    bool AutoRevealsWhenFound : 1;
    bool InsideSubmitButton : 1;

    KRYS_NODISCARD static Ref<StyleRareInheritedData> Create() noexcept;

    KRYS_NODISCARD Ref<StyleRareInheritedData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StyleRareInheritedData &) const noexcept;

  private:
    StyleRareInheritedData() noexcept;

    StyleRareInheritedData(const StyleRareInheritedData &other) noexcept;
  };
}
