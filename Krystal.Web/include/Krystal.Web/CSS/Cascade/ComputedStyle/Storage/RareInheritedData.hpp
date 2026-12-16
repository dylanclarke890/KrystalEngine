#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Paint/StrokeStyle.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakInheritedData.hpp"
#include "Krystal.Web/CSS/Color/Computed/ColorOrAuto.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/ColorAdjustInheritedData.hpp"
#include "Krystal.Web/CSS/ColorHDR/Computed/ColorHDRInheritedData.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContentVisibility.hpp"
#include "Krystal.Web/CSS/Contain/Used/ContainInheritedData.hpp"
#include "Krystal.Web/CSS/Content/Computed/ContentInheritedData.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeMiterlimit.hpp"
#include "Krystal.Web/CSS/FillStroke/Computed/StrokeWidth.hpp"
#include "Krystal.Web/CSS/Fonts/Computed/FontsInheritedData.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageRendering.hpp"
#include "Krystal.Web/CSS/Inline/Computed/InlineInheritedData.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListsInheritedData.hpp"
#include "Krystal.Web/CSS/MathML/Computed/MathMLInheritedData.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/OverflowInheritedData.hpp"
#include "Krystal.Web/CSS/PointerEvents/Computed/TouchAction.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyInheritedData.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsInheritedData.hpp"
#include "Krystal.Web/CSS/Speech/Computed/SpeechInheritedData.hpp"
#include "Krystal.Web/CSS/SVG/Computed/PaintOrder.hpp"
#include "Krystal.Web/CSS/Tables/Computed/TablesInheritedData.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextInheritedData.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationInheritedData.hpp"
#include "Krystal.Web/CSS/TextDecoration/Used/TextDecorationInheritedData.hpp"
#include "Krystal.Web/CSS/UI/Computed/Cursor.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserModify.hpp"
#include "Krystal.Web/CSS/UI/Computed/UserSelect.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomPropertyMap.hpp"
#include "Krystal.Web/CSS/Viewport/Computed/Zoom.hpp"
#include "Krystal.Web/CSS/Viewport/Used/ViewportInheritedData.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/WritingModesInheritedData.hpp"
#include "Krystal.Web/Rendering/Style/LineBoxSizing.hpp"

namespace krys::web::css::computed
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class RareInheritedData final : public RefCounted<RareInheritedData>
  {
  public:
    // Whether these properties were set explicitly, here to pack against the reference count.
    bool HasExplicitlySetStrokeColor : 1;
    bool HasExplicitlySetStrokeWidth : 1;

    css::computed::ColorOrAuto AccentColor;
    css::computed::ColorOrAuto CaretColor;
    uint8 ImageOrientation : EnumBitWidth<css::computed::ImageOrientation>;
    uint8 ImageRendering : EnumBitWidth<css::computed::ImageRendering>;
    BreakInheritedData Break;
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
    css::computed::PaintOrder::RawType PaintOrder;
    css::computed::Color StrokeColor;
    uint8 CapStyle : EnumBitWidth<LineCap>;
    uint8 JoinStyle : EnumBitWidth<LineJoin>;
    css::computed::StrokeMiterlimit StrokeMiterLimit;
    css::computed::StrokeWidth StrokeWidth;
    uint8 UserSelect : EnumBitWidth<css::computed::UserSelect>;
    uint8 UserModify : EnumBitWidth<css::computed::UserModify>;

    // Not properties.
    float DeviceScaleFactor;
    css::computed::Cursor::ImagesType CursorImages;
    DataRef<css::computed::CustomPropertyMap> CustomProperties;
    css::computed::TouchAction UsedTouchAction;
    uint8 LineBoxSizing : EnumBitWidth<web::LineBoxSizing>;
    bool EffectiveInert : 1;
    bool EffectivelyTransparent : 1;
    bool IsInSubtreeWithBlendMode : 1;
    bool IsForceHidden : 1;
    bool AutoRevealsWhenFound : 1;
    bool InsideSubmitButton : 1;

    KRYS_NODISCARD static Ref<RareInheritedData> Create() noexcept;

    KRYS_NODISCARD Ref<RareInheritedData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const RareInheritedData &) const noexcept;

  private:
    RareInheritedData() noexcept;

    RareInheritedData(const RareInheritedData &other) noexcept;
  };
}
