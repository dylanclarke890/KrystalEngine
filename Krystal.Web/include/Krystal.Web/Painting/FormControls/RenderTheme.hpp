/*
 * Copyright (C) 2005-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Time/MonotonicTime.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/CSS/Borders/Computed/LineWidth.hpp"
#include "Krystal.Web/CSS/Box/Computed/Padding.hpp"
#include "Krystal.Web/CSS/Color/ColorOptions.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/MinimumSize.hpp"
#include "Krystal.Web/CSS/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/CSS/UI/Computed/Appearance.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Graphics/Controls/ControlStyle.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Platform/Choosers/PopupMenuStyle.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  class Element;
  class HTMLElement;
  class HTMLInputElement;

  class ControlPart;
  enum class DocumentMarkerLineStyleMode : uint8;
  class FileList;
  class FontCascade;
  struct FontCascadeDescription;
  class GraphicsContext;
  struct PaintInfo;
  class RenderBox;
  class RenderElement;
  class RenderLayerModelObject;
  class RenderMeter;
  class RenderObject;
  class RenderProgress;
  class RenderText;
  struct Settings;

  /// @brief Decides which elements have a native appearance, adjusts their styles and sizes, and paints them;
  /// also the platform's colours (selections, focus rings, system colours).
  class RenderTheme
  {
    KRYS_NON_COPY_MOVABLE(RenderTheme);

  protected:
    struct ColorCache
    {
      HashMap<int32, Colour> SystemStyleColors;

      Colour SystemLinkColor;
      Colour SystemActiveLinkColor;
      Colour SystemFocusRingColor;
      Colour SystemControlAccentColor;

      Colour ActiveSelectionBackgroundColor;
      Colour InactiveSelectionBackgroundColor;
      Colour ActiveSelectionForegroundColor;
      Colour InactiveSelectionForegroundColor;

      Colour ActiveListBoxSelectionBackgroundColor;
      Colour InactiveListBoxSelectionBackgroundColor;
      Colour ActiveListBoxSelectionForegroundColor;
      Colour InactiveListBoxSelectionForegroundColor;

      Colour TextSearchHighlightColor;
      Colour AnnotationHighlightBackgroundColor;
      Colour AnnotationHighlightForegroundColor;

      Colour SpellingMarkerColor;
      Colour DictationAlternativesMarkerColor;
      Colour AutocorrectionReplacementMarkerColor;
      Colour GrammarMarkerColor;
    };

  private:
    mutable HashMap<uint8, ColorCache> _colorCacheMap;

    bool _useFormSemanticContext {false};

  protected:
    RenderTheme() noexcept;

    virtual ~RenderTheme() noexcept;

  public:
    enum class InnerSpinButtonLayout : uint8
    {
      Vertical,
      HorizontalUpLeft,
      HorizontalUpRight,
    };

    /// @brief The platform's theme.
    KRYS_NODISCARD static RenderTheme &Singleton() noexcept;

    virtual void PurgeCaches() noexcept;

    // This method is called whenever style has been computed for an element and the appearance
    // property has been set to a value other than "none".  The theme should map in all of the appropriate
    // metrics and defaults given the contents of the style.  This includes sophisticated operations like
    // selection of control size based off the font, the disabling of appearance when CSS properties that
    // disable native appearance are set, or if the appearance is not supported by the theme.
    void AdjustStyle(css::ComputedStyle &, const css::ComputedStyle &parentStyle,
                     const web::Element *) noexcept;

    KRYS_NODISCARD virtual bool CanCreateControlPartForBackground(css::computed::Appearance) const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool CanCreateControlPartForBorderOnly(css::computed::Appearance) const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool CanCreateControlPartForDecorations(css::computed::Appearance) const noexcept
    {
      return false;
    }

    KRYS_NODISCARD static RefPtr<ControlPart> CreateControlPart(css::computed::Appearance) noexcept;

    /// @brief Gives @p part, the one that draws the control @p element shows, its values.
    /// @param sliderTrackRect A slider's track, relative to its border box.
    static void UpdateControlPart(ControlPart &part, const web::Element &element,
                                  const RectI &sliderTrackRect) noexcept;

    // These methods are called to paint the widget as a background of the RenderElement. A widget's
    // foreground, e.g., the text of a button, is always rendered by the engine itself. The boolean return
    // value indicates whether the CSS border/background should also be painted.
    bool Paint(const RenderBox &, ControlPart &, const PaintInfo &, const LayoutRect &) noexcept;

    bool Paint(const RenderBox &, const PaintInfo &, const LayoutRect &) noexcept;

    /// @brief The part of a control's painting that its theme may do instead of its style.
    enum class ControlPaintPhase : uint8
    {
      Background,
      Decorations,
      Border,
    };

    /// @brief Paints @p phase of the control @p element shows with @p style, whose appearance is native, with
    /// its border box at @p rect.
    /// @param sliderTrackRect A slider's track, relative to its border box.
    /// @return Whether its CSS background and borders (or in the border phase, its borders) are painted too.
    bool PaintControl(GraphicsContext &context, const web::Element &element, const css::ComputedStyle &style,
                      const LayoutRect &rect, ControlPaintPhase phase,
                      const RectI &sliderTrackRect = {}) const noexcept;

    static bool PaintBorderOnly(const RenderBox &, const PaintInfo &) noexcept;

    void PaintDecorations(const RenderBox &, const PaintInfo &, const LayoutRect &) noexcept;

    // The remaining methods should be implemented by the platform-specific portion of the theme.

    /// @brief The theme's own user agent style sheet, added to the default style sheets.
    KRYS_NODISCARD virtual utf8_stringview ExtraDefaultStyleSheet() noexcept
    {
      return {};
    }

    KRYS_NODISCARD virtual LayoutRect AdjustedPaintRect(const RenderBox &,
                                                        const LayoutRect &paintRect) const noexcept
    {
      return paintRect;
    }

    // A method to obtain the baseline position for a "leaf" control.  This will only be used if a baseline
    // position cannot be determined by examining child content. Checkboxes and radio buttons are examples of
    // controls that need to do this.
    KRYS_NODISCARD virtual int32 BaselinePosition(const RenderBox &) const noexcept;

    // A method for asking if a control is a container or not.  Leaf controls have to have some special
    // behavior (like the baseline position API above).
    KRYS_NODISCARD static bool IsControlContainer(css::computed::Appearance) noexcept;

    // A method asking if the control changes its tint when the window has focus or not.
    KRYS_NODISCARD virtual bool ControlSupportsTints(const RenderElement &) const noexcept
    {
      return false;
    }

    // Whether or not the control has been styled enough by the author to disable the native appearance.
    KRYS_NODISCARD virtual bool IsControlStyled(const css::ComputedStyle &) const noexcept;

    // A general method asking if any control tinting is supported at all.
    KRYS_NODISCARD virtual bool SupportsControlTints() const noexcept
    {
      return false;
    }

    // Some controls may spill out of their containers (e.g., the check on a macOS checkbox). When these
    // controls repaint, the theme needs to communicate this inflated rect to the engine so that it can
    // invalidate the whole control.
    virtual void InflateRectForControlRenderer(const RenderElement &, RectF &) noexcept
    {
    }

    virtual void AdjustRepaintRect(const RenderBox &, RectF &) noexcept
    {
    }

    // A method asking if the theme is able to draw the focus ring.
    KRYS_NODISCARD virtual bool SupportsFocusRing(const css::ComputedStyle &) const noexcept;

    // A method asking if the theme's controls actually care about redrawing when hovered.
    KRYS_NODISCARD virtual bool SupportsHover() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool SupportsBoxShadow(const css::ComputedStyle &) const noexcept
    {
      return false;
    }

    KRYS_NODISCARD bool UseFormSemanticContext() const noexcept
    {
      return _useFormSemanticContext;
    }

    void SetUseFormSemanticContext(bool value) noexcept
    {
      _useFormSemanticContext = value;
    }

    KRYS_NODISCARD virtual bool SupportsLargeFormControls() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool SearchFieldShouldAppearAsTextField(const css::ComputedStyle &,
                                                                   const Settings &) const noexcept
    {
      return false;
    }

    // Text selection colors.
    KRYS_NODISCARD Colour ActiveSelectionBackgroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD Colour InactiveSelectionBackgroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour TransformSelectionBackgroundColor(const Colour &,
                                                                    css::ColorOptions) const noexcept;

    KRYS_NODISCARD Colour ActiveSelectionForegroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD Colour InactiveSelectionForegroundColor(css::ColorOptions) const noexcept;

    // List box selection colors
    KRYS_NODISCARD Colour ActiveListBoxSelectionBackgroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD Colour ActiveListBoxSelectionForegroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD Colour InactiveListBoxSelectionBackgroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD Colour InactiveListBoxSelectionForegroundColor(css::ColorOptions) const noexcept;

    // Highlighting color for search matches.
    KRYS_NODISCARD Colour TextSearchHighlightColor(css::ColorOptions) const noexcept;

    // Default highlighting color for app highlights.
    KRYS_NODISCARD Colour AnnotationHighlightBackgroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD Colour AnnotationHighlightForegroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD static Colour DatePlaceholderTextColor(const Colour &textColor,
                                                          const Colour &backgroundColor) noexcept;

    KRYS_NODISCARD Colour DocumentMarkerLineColor(const RenderText &,
                                                  DocumentMarkerLineStyleMode) const noexcept;

    KRYS_NODISCARD Colour FocusRingColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour PlatformFocusRingColor(css::ColorOptions) const noexcept
    {
      return Colour::black;
    }

    KRYS_NODISCARD static float PlatformFocusRingWidth() noexcept
    {
      return 3;
    }

    KRYS_NODISCARD static float PlatformFocusRingOffset(float outlineWidth) noexcept
    {
      return std::max<float>(outlineWidth - PlatformFocusRingWidth(), 0);
    }

    virtual void PlatformColorsDidChange() noexcept;

    /// @brief How long the caret stays on and off as it blinks; none if it doesn't blink.
    KRYS_NODISCARD virtual Maybe<MonotonicTime::duration> CaretBlinkInterval() const noexcept
    {
      return std::chrono::milliseconds(500);
    }

    // System fonts and colors for CSS.
    KRYS_NODISCARD virtual Colour SystemColor(css::KeywordId, css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual int32 MinimumMenuListSize(const css::ComputedStyle &) const noexcept
    {
      return 0;
    }

    virtual void AdjustSliderThumbSize(css::ComputedStyle &, const web::Element *) const noexcept
    {
    }

    KRYS_NODISCARD virtual css::computed::PaddingBox
      PopupInternalPaddingBox(const css::ComputedStyle &) const noexcept;

    KRYS_NODISCARD virtual PopupMenuStyle::Size PopupMenuSize(const css::ComputedStyle &,
                                                              RectI &) const noexcept
    {
      return PopupMenuStyle::Size::Normal;
    }

    KRYS_NODISCARD virtual ScrollbarWidth ScrollbarWidthStyleForPart(css::computed::Appearance) noexcept
    {
      return ScrollbarWidth::Auto;
    }

    KRYS_NODISCARD virtual MonotonicTime::duration
      AnimationRepeatIntervalForProgressBar(const RenderProgress &) const noexcept
    {
      return {};
    }

    KRYS_NODISCARD virtual MonotonicTime::duration AnimationDurationForProgressBar() const noexcept
    {
      return {};
    }

    /// @brief The rect of the bar the theme draws for a progress bar with its border box at @p bounds.
    KRYS_NODISCARD virtual RectI ProgressBarRectForBounds(const RectI &bounds) const noexcept
    {
      return bounds;
    }

    KRYS_NODISCARD virtual SizeF MeterSizeForBounds(const RenderMeter &, const RectF &) const noexcept;

    KRYS_NODISCARD virtual bool SupportsMeter(css::computed::Appearance) const noexcept
    {
      return false;
    }

    // Returns the threshold distance for snapping to a slider tick mark.
    KRYS_NODISCARD virtual LayoutUnit SliderTickSnappingThreshold() const noexcept
    {
      return {};
    }

    // Returns size of one slider tick mark for a horizontal track.
    // For vertical tracks we rotate it and use it. i.e. Width is always length along the track.
    KRYS_NODISCARD virtual SizeI SliderTickSize() const noexcept
    {
      return {};
    }

    // Returns the distance of slider tick origin from the slider track center.
    KRYS_NODISCARD virtual int32 SliderTickOffsetFromTrackCenter() const noexcept
    {
      return 0;
    }

    KRYS_NODISCARD virtual bool ShouldHaveSpinButton(const web::HTMLInputElement &) const noexcept;

    KRYS_NODISCARD virtual bool ShouldHaveCapsLockIndicator(const web::HTMLInputElement &) const noexcept
    {
      return false;
    }

    virtual void CreateColorWellSwatchSubtree(web::HTMLElement &) noexcept
    {
    }

    virtual void SetColorWellSwatchBackground(web::HTMLElement &, Colour) noexcept;

    // Functions for <select> elements.
    KRYS_NODISCARD virtual bool DelegatesMenuListRendering() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool PopsMenuByArrowKeys() const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual bool PopsMenuBySpaceOrReturn() const noexcept
    {
      return false;
    }

    /// @brief What a file input shows when it has no files.
    KRYS_NODISCARD virtual utf8_string FileListDefaultLabel(bool multipleFilesAllowed) const noexcept;

    /// @brief What a file input shows for @p fileList, truncated to @p width in @p font.
    KRYS_NODISCARD virtual utf8_string FileListNameForWidth(const FileList *fileList, const FontCascade &font,
                                                            int32 width,
                                                            bool multipleFilesAllowed) const noexcept;

    KRYS_NODISCARD virtual InnerSpinButtonLayout
      GetInnerSpinButtonLayout(const css::ComputedStyle &) const noexcept
    {
      return InnerSpinButtonLayout::Vertical;
    }

    KRYS_NODISCARD EnumSet<ControlStyle::State>
      ExtractControlStyleStatesForRenderer(const RenderObject &) const noexcept;

    virtual void PaintPlatformResizer(const css::ComputedStyle &, GraphicsContext &,
                                      const LayoutRect &resizerCornerRect) noexcept;

    virtual void PaintPlatformResizerFrame(const css::ComputedStyle &, GraphicsContext &,
                                           const LayoutRect &resizerAbsRect) noexcept;

    // NOTE: This is just a legacy hard-coded list of elements that have some appearance value in html.css
    // FIXME: Remove when devolvable widgets are universally enabled.
    KRYS_NODISCARD static bool HasAppearanceForElementTypeFromUAStyle(const web::Element &) noexcept;

    virtual void AdjustTextControlInnerContainerStyle(css::ComputedStyle &, const css::ComputedStyle &,
                                                      const web::Element *) const noexcept
    {
    }

    virtual void AdjustTextControlInnerPlaceholderStyle(css::ComputedStyle &, const css::ComputedStyle &,
                                                        const web::Element *) const noexcept
    {
    }

    virtual void AdjustTextControlInnerTextStyle(css::ComputedStyle &, const css::ComputedStyle &,
                                                 const web::Element *) const noexcept
    {
    }

    KRYS_NODISCARD virtual bool MayNeedBleedAvoidance(const css::ComputedStyle &) const noexcept
    {
      return true;
    }

    KRYS_NODISCARD virtual float
      AdjustedMaximumLogicalWidthForControl(const css::ComputedStyle &, const web::Element &,
                                            float maximumLogicalWidth) const noexcept
    {
      return maximumLogicalWidth;
    }

    KRYS_NODISCARD static bool IsWindowActive(const web::Element &) noexcept;

    KRYS_NODISCARD static bool IsChecked(const web::Element &) noexcept;

    KRYS_NODISCARD static bool IsIndeterminate(const web::Element &) noexcept;

    KRYS_NODISCARD static bool IsEnabled(const web::Element &) noexcept;

    KRYS_NODISCARD static bool IsFocused(const web::Element &) noexcept;

    KRYS_NODISCARD static bool IsPressed(const web::Element &) noexcept;

    KRYS_NODISCARD static bool IsSpinUpButtonPartPressed(const web::Element &) noexcept;

    KRYS_NODISCARD static bool IsHovered(const web::Element &) noexcept;

    KRYS_NODISCARD static bool IsSpinUpButtonPartHovered(const web::Element &) noexcept;

    KRYS_NODISCARD static bool IsPresenting(const web::Element &) noexcept;

    KRYS_NODISCARD static bool IsReadOnlyControl(const web::Element &) noexcept;

    KRYS_NODISCARD static bool HasListButton(const web::Element &) noexcept;

    KRYS_NODISCARD static bool HasListButtonPressed(const web::Element &) noexcept;

  protected:
    /// @brief What the control @p element shows with @p style is drawn with.
    KRYS_NODISCARD ControlStyle ExtractControlStyle(const web::Element &element,
                                                    const css::ComputedStyle &style) const noexcept;

    KRYS_NODISCARD virtual bool CanPaint(const PaintInfo &, const Settings &,
                                         css::computed::Appearance) const noexcept
    {
      return true;
    }

    // The platform selection color.
    KRYS_NODISCARD virtual Colour PlatformActiveSelectionBackgroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour PlatformInactiveSelectionBackgroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour PlatformActiveSelectionForegroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour PlatformInactiveSelectionForegroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour
      PlatformActiveListBoxSelectionBackgroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour
      PlatformInactiveListBoxSelectionBackgroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour
      PlatformActiveListBoxSelectionForegroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour
      PlatformInactiveListBoxSelectionForegroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour PlatformTextSearchHighlightColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour
      PlatformAnnotationHighlightBackgroundColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour PlatformSpellingMarkerColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour PlatformDictationAlternativesMarkerColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour
      PlatformAutocorrectionReplacementMarkerColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour PlatformGrammarMarkerColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual bool SupportsSelectionForegroundColors(css::ColorOptions) const noexcept
    {
      return true;
    }

    KRYS_NODISCARD virtual bool SupportsListBoxSelectionForegroundColors(css::ColorOptions) const noexcept
    {
      return true;
    }

    // Methods for each appearance value.
    virtual void AdjustCheckboxStyle(css::ComputedStyle &, const web::Element *) const noexcept;

    virtual bool PaintCheckbox(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustRadioStyle(css::ComputedStyle &, const web::Element *) const noexcept;

    virtual bool PaintRadio(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustButtonStyle(css::ComputedStyle &, const web::Element *) const noexcept;

    virtual bool PaintButton(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustColorWellStyle(css::ComputedStyle &, const web::Element *) const noexcept;

    virtual bool PaintColorWell(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void PaintColorWellDecorations(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
    }

    virtual void AdjustColorWellSwatchStyle(css::ComputedStyle &, const web::Element *) const noexcept
    {
    }

    virtual void AdjustColorWellSwatchOverlayStyle(css::ComputedStyle &, const web::Element *) const noexcept
    {
    }

    virtual void AdjustColorWellSwatchWrapperStyle(css::ComputedStyle &, const web::Element *) const noexcept
    {
    }

    virtual bool PaintColorWellSwatch(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustInnerSpinButtonStyle(css::ComputedStyle &, const web::Element *) const noexcept;

    virtual bool PaintInnerSpinButton(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustTextFieldStyle(css::ComputedStyle &, const web::Element *) const noexcept
    {
    }

    virtual bool PaintTextField(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void PaintTextFieldDecorations(const RenderBox &, const PaintInfo &, const RectF &) noexcept
    {
    }

    virtual void AdjustTextAreaStyle(css::ComputedStyle &, const web::Element *) const noexcept
    {
    }

    virtual bool PaintTextArea(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void PaintTextAreaDecorations(const RenderBox &, const PaintInfo &, const RectF &) noexcept
    {
    }

    virtual void AdjustMenuListStyle(css::ComputedStyle &, const web::Element *) const noexcept;

    virtual bool PaintMenuList(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void PaintMenuListDecorations(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
    }

    virtual void AdjustMenuListButtonStyle(css::ComputedStyle &, const web::Element *) const noexcept
    {
    }

    virtual void PaintMenuListButtonDecorations(const RenderBox &, const PaintInfo &, const RectF &) noexcept
    {
    }

    virtual bool PaintMenuListButton(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustMeterStyle(css::ComputedStyle &, const web::Element *) const noexcept;

    virtual bool PaintMeter(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustListButtonStyle(css::ComputedStyle &, const web::Element *) const noexcept
    {
    }

    virtual bool PaintListButton(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustProgressBarStyle(css::ComputedStyle &, const web::Element *) const noexcept
    {
    }

    virtual bool PaintProgressBar(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustSliderTrackStyle(css::ComputedStyle &, const web::Element *) const noexcept
    {
    }

    virtual bool PaintSliderTrack(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustSliderThumbStyle(css::ComputedStyle &, const web::Element *) const noexcept;

    virtual bool PaintSliderThumb(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustSearchFieldStyle(css::ComputedStyle &, const web::Element *) const noexcept
    {
    }

    virtual bool PaintSearchField(const RenderElement &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void PaintSearchFieldDecorations(const RenderBox &, const PaintInfo &, const RectF &) noexcept
    {
    }

    virtual void AdjustSearchFieldCancelButtonStyle(css::ComputedStyle &, const web::Element *) const noexcept
    {
    }

    virtual bool PaintSearchFieldCancelButton(const RenderBox &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustSearchFieldDecorationPartStyle(css::ComputedStyle &,
                                                      const web::Element *) const noexcept
    {
    }

    virtual bool PaintSearchFieldDecorationPart(const RenderElement &, const PaintInfo &,
                                                const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustSearchFieldResultsDecorationPartStyle(css::ComputedStyle &,
                                                             const web::Element *) const noexcept
    {
    }

    virtual bool PaintSearchFieldResultsDecorationPart(const RenderBox &, const PaintInfo &,
                                                       const RectF &) noexcept
    {
      return true;
    }

    virtual void AdjustSearchFieldResultsButtonStyle(css::ComputedStyle &,
                                                     const web::Element *) const noexcept
    {
    }

    virtual bool PaintSearchFieldResultsButton(const RenderBox &, const PaintInfo &, const RectF &) noexcept
    {
      return true;
    }

    // The font description result should have a zoomed font size.
    KRYS_NODISCARD virtual Maybe<FontCascadeDescription>
      ControlFont(css::computed::Appearance, const FontCascade &, float) const noexcept;

    KRYS_NODISCARD virtual css::computed::PaddingBox ControlPadding(css::computed::Appearance,
                                                                    const css::computed::PaddingBox &,
                                                                    float zoomFactor) const noexcept;

    // The size here is in zoomed coordinates already. If a new size is returned, it also needs to be in
    // zoomed coordinates.
    KRYS_NODISCARD virtual css::computed::PreferredSizePair
      ControlSize(css::computed::Appearance, const FontCascade &, const css::computed::PreferredSizePair &,
                  float zoomFactor) const noexcept;

    // Returns the minimum size for a control in zoomed coordinates.
    KRYS_NODISCARD css::computed::MinimumSizePair MinimumControlSize(css::computed::Appearance,
                                                                     const FontCascade &,
                                                                     const css::computed::MinimumSizePair &,
                                                                     const css::computed::PreferredSizePair &,
                                                                     float zoomFactor) const noexcept;

    // Allows the theme to modify the existing border.
    KRYS_NODISCARD virtual css::computed::LineWidthBox
      ControlBorder(css::computed::Appearance, const FontCascade &,
                    const css::computed::LineWidthBox &zoomedBox, float zoomFactor,
                    const web::Element *) const noexcept;

    // Whether or not whitespace: pre should be forced on always.
    KRYS_NODISCARD virtual bool ControlRequiresPreWhiteSpace(css::computed::Appearance) const noexcept
    {
      return false;
    }

    KRYS_NODISCARD virtual ColorCache &GetColorCache(css::ColorOptions) const noexcept;

    KRYS_NODISCARD virtual Colour AutocorrectionReplacementMarkerColor(const RenderText &) const noexcept;

    KRYS_NODISCARD virtual css::computed::MinimumSizePair
      MinimumControlSize(css::computed::Appearance, const FontCascade &,
                         const css::computed::MinimumSizePair &, float zoomFactor) const noexcept;

  private:
    KRYS_NODISCARD EnumSet<ControlStyle::State>
      ExtractControlStyleStates(const web::Element &, const css::ComputedStyle &) const noexcept;

    /// @brief Draws @p part for the control @p element shows with @p style, with its border box at @p rect.
    void DrawControlPart(GraphicsContext &, ControlPart &part, const web::Element &element,
                         const css::ComputedStyle &style, const LayoutRect &rect) const noexcept;

    /// @brief Whether a control with a native @p appearance has its CSS borders painted.
    KRYS_NODISCARD static bool PaintsStyledBorder(css::computed::Appearance appearance) noexcept;

    void AdjustButtonOrCheckboxOrColorWellOrInnerSpinButtonOrRadioStyle(css::ComputedStyle &,
                                                                        const web::Element *) const noexcept;

    KRYS_NODISCARD static css::computed::Appearance AutoAppearanceForElement(css::ComputedStyle &,
                                                                             const web::Element *) noexcept;

    KRYS_NODISCARD static css::computed::Appearance
      AdjustAppearanceForElement(css::ComputedStyle &, const css::ComputedStyle &parentStyle,
                                 const web::Element *, css::computed::Appearance) noexcept;

    KRYS_NODISCARD Colour SpellingMarkerColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD Colour DictationAlternativesMarkerColor(css::ColorOptions) const noexcept;

    KRYS_NODISCARD Colour GrammarMarkerColor(css::ColorOptions) const noexcept;
  };
}
