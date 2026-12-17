#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakInheritedData.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/ColorAdjustInheritedData.hpp"
#include "Krystal.Web/CSS/ColorHDR/Computed/ColorHDRInheritedData.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContentVisibility.hpp"
#include "Krystal.Web/CSS/Contain/Used/ContainInheritedData.hpp"
#include "Krystal.Web/CSS/Content/Computed/ContentInheritedData.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/FillStrokeInheritedData.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/FilterEffectsInheritedData.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontsInheritedData.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImagesInheritedData.hpp"
#include "Krystal.Web/CSS/Inline/Computed/InlineInheritedData.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListsInheritedData.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingInheritedData.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathMLInheritedData.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/OverflowInheritedData.hpp"
#include "Krystal.Web/CSS/PointerEvents/Computed/TouchAction.hpp"
#include "Krystal.Web/CSS/PointerEvents/Used/PointerEventsInheritedData.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyInheritedData.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsInheritedData.hpp"
#include "Krystal.Web/CSS/Speech/Computed/SpeechInheritedData.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGInheritedData.hpp"
#include "Krystal.Web/CSS/Tables/Computed/TablesInheritedData.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextInheritedData.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationInheritedData.hpp"
#include "Krystal.Web/CSS/TextDecoration/Used/TextDecorationInheritedData.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIInheritedData.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomPropertyMap.hpp"
#include "Krystal.Web/CSS/Viewport/Computed/Zoom.hpp"
#include "Krystal.Web/CSS/Viewport/Used/ViewportInheritedData.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/WritingModesInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/LineBoxSizing.hpp"

namespace krys::web::css::computed
{
  struct InheritedData
  {
    BreakInheritedData Break;
    DataRef<FillStrokeInheritedData> FillStroke;
    DataRef<SVGInheritedData> SVG;
    used::PointerEventsInheritedData UsedPointerEvents;
    UIInheritedData UI;
    FilterEffectsInheritedData FilterEffects;
    ImagesInheritedData Images;
    MaskingInheritedData Masking;
    used::TextDecorationInheritedData UsedTextDecoration;
    InlineInheritedData Inline;
    FontsInheritedData Fonts;
    WritingModesInheritedData WritingModes;
    ListsInheritedData Lists;
    TextDecorationInheritedData TextDecoration;
    TextInheritedData Text;
    TablesInheritedData Tables;
    OverflowInheritedData Overflow;
    used::ViewportInheritedData UsedViewport;
    used::ContainInheritedData UsedContain;
    SpeechInheritedData Speech;
    ScrollbarsInheritedData Scrollbars;
    RubyInheritedData Ruby;
    MathMLInheritedData MathML;
    ContentInheritedData Content;
    ColorHDRInheritedData ColorHDR;
    ColorAdjustInheritedData ColorAdjust;

    float DeviceScaleFactor {1.0f};
    CustomPropertyMap CustomProperties;
    uint8 LineBoxSizing : EnumBitWidth<web::LineBoxSizing> {ToUnderlying(web::LineBoxSizing::Normal)};
    bool EffectiveInert : 1 {false};
    bool EffectivelyTransparent : 1 {false};
    bool IsInSubtreeWithBlendMode : 1 {false};
    bool IsForceHidden : 1 {false};
    bool AutoRevealsWhenFound : 1 {false};
    bool InsideSubmitButton : 1 {false};
    bool HasExplicitlySetStrokeColor : 1 {false};
    bool HasExplicitlySetStrokeWidth : 1 {false};

    KRYS_NODISCARD bool operator==(const InheritedData &) const noexcept = default;
  };
}
