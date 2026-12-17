#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Paint/BlendMode.hpp"
#include "Krystal.Web/CSS/Align/Computed/AlignNonInheritedData.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/AnchorPositionNonInheritedData.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Used/AnchorPositionNonInheritedData.hpp"
#include "Krystal.Web/CSS/Animations/Computed/AnimationsNonInheritedData.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundsNonInheritedData.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersNonInheritedData.hpp"
#include "Krystal.Web/CSS/Box/Computed/BoxNonInheritedData.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakNonInheritedData.hpp"
#include "Krystal.Web/CSS/Color/Computed/ColorNonInheritedData.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/CompositingNonInheritedData.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContainNonInheritedData.hpp"
#include "Krystal.Web/CSS/Content/Computed/ContentNonInheritedData.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/CSS2NonInheritedData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/CSS2NonInheritedData.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Display/Computed/DisplayNonInheritedData.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/FilterEffectsNonInheritedData.hpp"
#include "Krystal.Web/CSS/Flexbox/Computed/FlexboxNonInheritedData.hpp"
#include "Krystal.Web/CSS/Forms/Computed/FormsNonInheritedData.hpp"
#include "Krystal.Web/CSS/Gaps/Computed/GapsNonInheritedData.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridNonInheritedData.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImagesNonInheritedData.hpp"
#include "Krystal.Web/CSS/Inline/Computed/InlineNonInheritedData.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListsNonInheritedData.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingNonInheritedData.hpp"
#include "Krystal.Web/CSS/Motion/Computed/MotionNonInheritedData.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolNonInheritedData.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/OverflowNonInheritedData.hpp"
#include "Krystal.Web/CSS/Overscroll/Computed/OverscrollNonInheritedData.hpp"
#include "Krystal.Web/CSS/PointerEvents/Computed/PointerEventsNonInheritedData.hpp"
#include "Krystal.Web/CSS/Position/Computed/PositionNonInheritedData.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/RhythmNonInheritedData.hpp"
#include "Krystal.Web/CSS/ScrollAnchoring/Computed/ScrollAnchoringNonInheritedData.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ScrollAnimationsNonInheritedData.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ScrollTimelines.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ViewTimelines.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Used/ScrollAnimationsNonInheritedData.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsNonInheritedData.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapNonInheritedData.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/ShapesNonInheritedData.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/SizingNonInheritedData.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGNonInheritedData.hpp"
#include "Krystal.Web/CSS/Tables/Computed/TablesNonInheritedData.hpp"
#include "Krystal.Web/CSS/Text/Computed/TextNonInheritedData.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationNonInheritedData.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsNonInheritedData.hpp"
#include "Krystal.Web/CSS/Transitions/Computed/TransitionsNonInheritedData.hpp"
#include "Krystal.Web/CSS/UI/Computed/UINonInheritedData.hpp"
#include "Krystal.Web/CSS/UI/Used/UINonInheritedData.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomPropertyMap.hpp"
#include "Krystal.Web/CSS/Viewport/Computed/ViewportNonInheritedData.hpp"
#include "Krystal.Web/CSS/WillChange/Computed/WillChangeNonInheritedData.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/WritingModesNonInheritedData.hpp"

namespace krys::web::css::computed
{
  struct NonInheritedData
  {
    BreakNonInheritedData Break;
    AlignNonInheritedData Align;
    used::ScrollAnimationsNonInheritedData UsedScrollAnimations;
    DataRef<ScrollAnimationsNonInheritedData> ScrollAnimations;
    TransitionsNonInheritedData Transitions;
    AnimationsNonInheritedData Animations;
    DataRef<SVGNonInheritedData> SVG;
    used::UINonInheritedData UsedUI;
    UINonInheritedData UI;
    PointerEventsNonInheritedData PointerEvents;
    DataRef<TransformsNonInheritedData> Transforms;
    FilterEffectsNonInheritedData FilterEffects;
    ImagesNonInheritedData Images;
    DataRef<MaskingNonInheritedData> Masking;
    DataRef<BordersNonInheritedData> Borders;
    BackgroundsNonInheritedData Backgrounds;
    ColorNonInheritedData Color;
    WritingModesNonInheritedData WritingModes;
    ListsNonInheritedData Lists;
    TextDecorationNonInheritedData TextDecoration;
    TextNonInheritedData Text;
    used::AnchorPositionNonInheritedData UsedAnchorPosition;
    used::CSS2NonInheritedData UsedCSS2;
    TablesNonInheritedData Tables;
    MulticolNonInheritedData Multicol;
    DataRef<GridNonInheritedData> Grid;
    FlexboxNonInheritedData Flexbox;
    DataRef<AnchorPositionNonInheritedData> AnchorPosition;
    ScrollSnapNonInheritedData ScrollSnap;
    ScrollAnchoringNonInheritedData ScrollAnchoring;
    OverscrollNonInheritedData Overscroll;
    OverflowNonInheritedData Overflow;
    DisplayNonInheritedData Display;
    BoxNonInheritedData Box;
    PositionNonInheritedData Position;
    CSS2NonInheritedData CSS2;
    InlineNonInheritedData Inline;
    SizingNonInheritedData Sizing;
    CompositingNonInheritedData Compositing;
    ViewportNonInheritedData Viewport;
    WillChangeNonInheritedData WillChange;
    ShapesNonInheritedData Shapes;
    ScrollbarsNonInheritedData Scrollbars;
    RhythmNonInheritedData Rhythm;
    MotionNonInheritedData Motion;
    FormsNonInheritedData Forms;
    ContentNonInheritedData Content;
    ContainNonInheritedData Contain;
    GapsNonInheritedData Gaps;

    CustomPropertyMap CustomProperties;
    HashSet<CSSOMStringAtom> CustomPaintWatchedProperties;
    CSSOMStringAtom PseudoElementNameArgument {null};
    uint8 AnchorFunctionScrollCompensatedAxes : 2 {0};
    bool TransformStyleForcedToFlat : 1 {false};
    bool NativeAppearanceDisabled : 1 {false};
    bool UsesAnchorFunctions : 1 {false};
    bool IsPopoverInvoker : 1 {false};
    bool UseSVGZoomRulesForLength : 1 {false};
    bool HasAttrContent : 1 {false};
    bool HasDisplayAffectedByAnimations : 1 {false};
    bool HasExplicitlySetColorScheme : 1 {false};
    bool HasExplicitlySetDirection : 1 {false};
    bool HasExplicitlySetWritingMode : 1 {false};
    bool HasExplicitlySetBorderTopLeftRadius : 1 {false};
    bool HasExplicitlySetBorderTopRightRadius : 1 {false};
    bool HasExplicitlySetBorderBottomRightRadius : 1 {false};
    bool HasExplicitlySetBorderBottomLeftRadius : 1 {false};

    KRYS_NODISCARD bool operator==(const NonInheritedData &) const noexcept = default;
  };
}
