#include "Krystal.Web/Layout/LayoutTree/SVGTextBoxes.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Inline/Computed/BaselineShift.hpp"
#include "Krystal.Web/CSS/Inline/Computed/VerticalAlign.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/Rendering/AnonymousStyle.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace krys::web::layout
{
  namespace
  {
    using css::computed::AlignmentBaseline;

    /// @brief The baseline that text is aligned by, and how far it's raised from there.
    struct SVGTextAlignment
    {
      AlignmentBaseline Baseline;
      float Shift;
    };

    /// @brief The baseline a text content element styled @p style aligns what's in it by.
    /// @see https://drafts.csswg.org/css-inline-3/#dominant-baseline-property
    KRYS_NODISCARD AlignmentBaseline SVGDominantBaseline(const css::ComputedStyle &style) noexcept
    {
      using css::computed::DominantBaseline;
      switch (style.DominantBaseline())
      {
        // The central one in vertical text, however its glyphs are turned, but in the sideways writing modes.
        case DominantBaseline::Auto:
          return style.GetWritingMode().IsVerticalTypographic() ? AlignmentBaseline::Central
                                                                : AlignmentBaseline::Alphabetic;
        case DominantBaseline::Ideographic:  return AlignmentBaseline::Ideographic;
        case DominantBaseline::Alphabetic:   return AlignmentBaseline::Alphabetic;
        case DominantBaseline::Hanging:      return AlignmentBaseline::Hanging;
        case DominantBaseline::Mathematical: return AlignmentBaseline::Mathematical;
        case DominantBaseline::Central:      return AlignmentBaseline::Central;
        case DominantBaseline::Middle:       return AlignmentBaseline::Middle;
        case DominantBaseline::TextBottom:   return AlignmentBaseline::TextBottom;
        case DominantBaseline::TextTop:      return AlignmentBaseline::TextTop;
      }
      krys_unreachable();
    }

    /// @brief How far above the alphabetic baseline @p baseline is in @p style's font.
    /// @see https://drafts.csswg.org/css-inline-3/#baseline-synthesis-fonts
    KRYS_NODISCARD float SVGBaselineHeight(AlignmentBaseline baseline,
                                           const css::ComputedStyle &style) noexcept
    {
      const auto &metrics = style.MetricsOfPrimaryFont();
      auto central = (metrics.Ascent - metrics.Descent) / 2;
      switch (baseline)
      {
        case AlignmentBaseline::Baseline:
        case AlignmentBaseline::Alphabetic:  return 0.f;
        case AlignmentBaseline::TextTop:     return metrics.Ascent;
        case AlignmentBaseline::TextBottom:
        case AlignmentBaseline::Ideographic: return -metrics.Descent;
        case AlignmentBaseline::Central:     return central;
        case AlignmentBaseline::Middle:
          // Upright glyphs in vertical text have no x-height to speak of.
          return style.GetWritingMode().IsVerticalTypographic()
                     && style.GetWritingMode().IsUprightOrientation()
                   ? central
                   : metrics.XHeight.value_or(style.ComputedFontSize() / 2) / 2;
        case AlignmentBaseline::Hanging:      return metrics.Ascent * 0.8f;
        case AlignmentBaseline::Mathematical: return metrics.Ascent / 2;
      }
      krys_unreachable();
    }

    /// @brief How a text content element styled @p style, in one styled @p parentStyle, is aligned: by which
    /// baseline, its dominant one if by none of its own, and how far it's raised from there.
    KRYS_NODISCARD SVGTextAlignment SVGTextAlignmentOf(const css::ComputedStyle &style,
                                                       const css::ComputedStyle &parentStyle) noexcept
    {
      auto parentSize = parentStyle.ComputedFontSize() * style.UsedZoomForLength().Value
                        / parentStyle.UsedZoomForLength().Value;
      auto sub = -parentSize / 5;
      auto super = parentSize / 3;
      auto lengthOf = [&](const auto &length)
      {
        return css::ToUsed<float>(length, style.ComputedLineHeight(), style.UsedZoomForLength());
      };
      auto alignment =
        SVGTextAlignment {style.AlignmentBaseline(),
                          style.BaselineShift().SwitchOn(
                            [&](const css::keywords::Sub &) { return sub; }, [&](const css::keywords::Super &)
                            { return super; }, [&](const css::computed::BaselineShift::Length &length)
                            { return lengthOf(length); })};
      // `vertical-align` is a shorthand for both.
      // FIXME: It's a property of its own here, so it only counts when they're initial.
      if (alignment.Baseline == AlignmentBaseline::Baseline && !alignment.Shift)
      {
        const auto &align = style.VerticalAlign();
        if (align.IsTextTop())
        {
          alignment.Baseline = AlignmentBaseline::TextTop;
        }
        else if (align.IsTextBottom())
        {
          alignment.Baseline = AlignmentBaseline::TextBottom;
        }
        else if (align.IsMiddle())
        {
          alignment.Baseline = AlignmentBaseline::Middle;
        }
        else if (align.IsSub() || align.IsSuper())
        {
          alignment.Shift = align.IsSub() ? sub : super;
        }
        else if (auto length = align.TryLength())
        {
          alignment.Shift = lengthOf(*length);
        }
      }
      if (alignment.Baseline == AlignmentBaseline::Baseline)
      {
        alignment.Baseline = SVGDominantBaseline(style);
      }
      return alignment;
    }

    /// @brief How much larger to lay out the lines of @p box, a box in a `<text>`, than they are, so CSS
    /// rounding their heights to whole pixels doesn't show: more than 1 only for lines of small text that
    /// can be more than one.
    KRYS_NODISCARD float SVGTextZoom(const ElementBox &block) noexcept
    {
      constexpr auto smallestSize = 8.f;
      auto hasLines = IsSVGTextWrapped(block.Style());
      auto size = std::numeric_limits<float>::infinity();
      auto visit = [&](auto &self, const ElementBox &box) -> void
      {
        size = std::min({size, box.Style().ComputedFontSize(), box.FirstLineStyle().ComputedFontSize()});
        for (const auto *child = box.FirstChild(); child; child = child->NextSibling())
        {
          if (const auto *text = DynamicDowncast<InlineTextBox>(*child))
          {
            hasLines |= css::computed::PreservesNewlines(text->Style().WhiteSpaceCollapse())
                        && text->Content().contains(u8'\n');
          }
          else
          {
            self(self, Downcast<ElementBox>(*child));
          }
        }
      };
      visit(visit, block);
      return hasLines && size > 0 && size < smallestSize
               ? std::exp2(std::ceil(std::log2(smallestSize / size)))
               : 1.f;
    }

    void ZoomSVGTextStyle(css::ComputedStyle &style, float zoom) noexcept
    {
      style.SetUseSVGZoomRulesForLength(false);
      (void)style.SetUsedZoom(zoom);
      auto description = style.GetFontDescription();
      description.SetComputedSize(description.ComputedSize * zoom);
      style.SetFontDescription(krys::move(description));
      style.SynchronizeLetterSpacingWithFontCascade();
      style.SynchronizeWordSpacingWithFontCascade();
    }

    /// @brief Gives @p style, that of a text content element in one styled @p parentStyle, the baseline it's
    /// aligned by and the length it's raised by as used values.
    void AlignSVGTextStyle(css::ComputedStyle &style, const css::ComputedStyle &parentStyle) noexcept
    {
      auto [baseline, shift] = SVGTextAlignmentOf(style, parentStyle);
      style.SetAlignmentBaseline(baseline);
      style.SetBaselineShift(css::computed::BaselineShift::Length {
        css::computed::BaselineShift::Length::Dimension {shift / style.UsedZoomForLength().Value}});
      style.SetVerticalAlign(css::computed::InitialVerticalAlign());
    }

    /// @brief How far text styled @p style, which has used values, is raised.
    KRYS_NODISCARD float SVGBaselineShift(const css::ComputedStyle &style) noexcept
    {
      return css::ToUsed<float>(*style.BaselineShift().TryLength(), 0.f, style.UsedZoomForLength());
    }

    /// @brief How far below the text position the baseline that lines align text styled @p style by is, if
    /// it isn't raised.
    KRYS_NODISCARD float SVGLineBaselineOffset(const css::ComputedStyle &style) noexcept
    {
      auto lineBaseline = style.GetWritingMode().IsVerticalTypographic() ? AlignmentBaseline::Central
                                                                         : AlignmentBaseline::Alphabetic;
      return SVGBaselineHeight(style.AlignmentBaseline(), style) - SVGBaselineHeight(lineBaseline, style);
    }

    /// @brief The used values of @p style, that of a box in a `<text>`'s block box, inside one with
    /// @p parentStyle.
    void AdjustSVGTextStyle(css::ComputedStyle &style, const css::ComputedStyle &parentStyle, bool isText,
                            bool isWrapped, float zoom) noexcept
    {
      if (zoom != 1)
      {
        ZoomSVGTextStyle(style, zoom);
      }
      if (!isWrapped)
      {
        style.SetTextWrapMode(css::computed::TextWrapMode::NoWrap);
      }
      if (isText)
      {
        return;
      }
      style.SetEffectiveDisplay(css::computed::Display::Inline);
      style.SetPosition(css::computed::PositionType::Static);
      style.SetFloating(css::computed::Float::None);
      style.SetLineBoxSizing(LineBoxSizing::Normal);
      style.SetBorderTopStyle(css::computed::BorderStyle::None);
      style.SetBorderRightStyle(css::computed::BorderStyle::None);
      style.SetBorderBottomStyle(css::computed::BorderStyle::None);
      style.SetBorderLeftStyle(css::computed::BorderStyle::None);
      style.SetMarginTop(css::computed::MarginEdge::Fixed {0});
      style.SetMarginRight(css::computed::MarginEdge::Fixed {0});
      style.SetMarginBottom(css::computed::MarginEdge::Fixed {0});
      style.SetMarginLeft(css::computed::MarginEdge::Fixed {0});
      style.SetPaddingTop(css::computed::PaddingEdge::Fixed {0});
      style.SetPaddingRight(css::computed::PaddingEdge::Fixed {0});
      style.SetPaddingBottom(css::computed::PaddingEdge::Fixed {0});
      style.SetPaddingLeft(css::computed::PaddingEdge::Fixed {0});
      AlignSVGTextStyle(style, parentStyle);
      auto raise =
        SVGLineBaselineOffset(parentStyle) - SVGLineBaselineOffset(style) + SVGBaselineShift(style);
      style.SetVerticalAlign(css::computed::VerticalAlign::Length {
        css::computed::VerticalAlign::Length::Dimension {raise / style.UsedZoomForLength().Value}});
    }

    void AdjustSVGTextBoxesIn(ElementBox &parent, bool isWrapped, float zoom) noexcept
    {
      for (auto *child = parent.FirstChild(); child; child = child->NextSibling())
      {
        auto &box = const_cast<Box &>(*child);
        auto isText = Is<InlineTextBox>(box);
        auto firstLineStyle = &box.FirstLineStyle() != &box.Style()
                                ? css::ComputedStyle::ClonePtr(box.FirstLineStyle())
                                : UniquePtr<css::ComputedStyle> {};
        if (firstLineStyle)
        {
          AdjustSVGTextStyle(*firstLineStyle, parent.FirstLineStyle(), isText, isWrapped, zoom);
        }
        // A text box was given all it needs when it was made, but for the zoom.
        auto style = css::ComputedStyle::Clone(box.Style());
        AdjustSVGTextStyle(style, parent.Style(), isText, isWrapped, zoom);
        box.UpdateStyle(krys::move(style), krys::move(firstLineStyle));
        if (!isText)
        {
          AdjustSVGTextBoxesIn(Downcast<ElementBox>(box), isWrapped, zoom);
        }
      }
    }
  }

  bool IsSVGTextWrapped(const css::ComputedStyle &style) noexcept
  {
    return style.LogicalWidth().IsSpecified() && !style.LogicalWidth().IsKnownZero();
  }

  void CopySVGTextPaintStyle(css::ComputedStyle &boxStyle, const css::ComputedStyle &style) noexcept
  {
    boxStyle.SetTextDecorationLine(css::computed::TextDecorationLine {style.TextDecorationLine()});
    boxStyle.SetTextDecorationStyle(style.TextDecorationStyle());
    boxStyle.SetTextDecorationThickness(
      css::computed::TextDecorationThickness {style.TextDecorationThickness()});
    boxStyle.SetVectorEffect(style.VectorEffect());
  }

  css::ComputedStyle SVGTextBlockStyle(const css::ComputedStyle &style) noexcept
  {
    auto blockStyle = CreateAnonymousStyleWithDisplay(style, css::computed::Display::Block);
    blockStyle.SetUseSVGZoomRulesForLength(style.UseSVGZoomRulesForLength());
    blockStyle.SetTextAlign(css::computed::TextAlign::Start);
    blockStyle.SetTextAlignLast(css::computed::TextAlignLast::Auto);
    blockStyle.SetAlignmentBaseline(style.AlignmentBaseline());
    blockStyle.SetBaselineShift(css::computed::BaselineShift {style.BaselineShift()});
    blockStyle.SetVerticalAlign(css::computed::VerticalAlign {style.VerticalAlign()});
    CopySVGTextPaintStyle(blockStyle, style);
    if (style.HasPseudoStyle(css::PseudoElementType::FirstLetter))
    {
      blockStyle.SetHasPseudoStyles({css::PseudoElementType::FirstLetter});
    }
    if (!IsSVGTextWrapped(style))
    {
      blockStyle.SetTextWrapMode(css::computed::TextWrapMode::NoWrap);
      blockStyle.SetTextIndent(css::computed::InitialTextIndent());
      return blockStyle;
    }
    if (style.GetWritingMode().IsHorizontal())
    {
      blockStyle.SetWidth(css::computed::PreferredSize {style.LogicalWidth()});
    }
    else
    {
      blockStyle.SetHeight(css::computed::PreferredSize {style.LogicalWidth()});
    }
    // `text-overflow` counts whatever `overflow` is.
    // @see https://svgwg.org/svg2-draft/text.html#TextOverflowProperty
    if (style.TextOverflow() != css::computed::TextOverflow::Clip)
    {
      blockStyle.SetTextOverflow(style.TextOverflow());
      blockStyle.SetOverflowX(css::computed::Overflow::Hidden);
      blockStyle.SetOverflowY(css::computed::Overflow::Hidden);
    }
    return blockStyle;
  }

  void AdjustSVGTextBoxes(ElementBox &block) noexcept
  {
    auto isWrapped = IsSVGTextWrapped(block.Style());
    auto zoom = SVGTextZoom(block);
    // It's in an initial containing block of its own, in the `<text>`'s box.
    const auto &parentStyle = block.Parent().Parent().Parent().Style();
    auto adjust = [&](css::ComputedStyle &style)
    {
      if (zoom != 1)
      {
        ZoomSVGTextStyle(style, zoom);
      }
      AlignSVGTextStyle(style, parentStyle);
    };
    auto style = css::ComputedStyle::Clone(block.Style());
    auto firstLineStyle = UniquePtr<css::ComputedStyle> {};
    if (&block.FirstLineStyle() != &block.Style())
    {
      // Its first line is aligned as it is, by the first line's font.
      firstLineStyle = css::ComputedStyle::ClonePtr(block.FirstLineStyle());
      firstLineStyle->SetAlignmentBaseline(style.AlignmentBaseline());
      firstLineStyle->SetBaselineShift(css::computed::BaselineShift {style.BaselineShift()});
      firstLineStyle->SetVerticalAlign(css::computed::VerticalAlign {style.VerticalAlign()});
      adjust(*firstLineStyle);
    }
    adjust(style);
    block.UpdateStyle(krys::move(style), krys::move(firstLineStyle));
    AdjustSVGTextBoxesIn(block, isWrapped, zoom);
  }

  float SVGBaselineOffset(const ElementBox &box, bool isOnFirstLine) noexcept
  {
    auto styleOf = [&](const ElementBox &textBox) -> const css::ComputedStyle &
    {
      return isOnFirstLine ? textBox.FirstLineStyle() : textBox.Style();
    };
    auto offset = SVGBaselineHeight(styleOf(box).AlignmentBaseline(), styleOf(box));
    const auto *raised = &box;
    for (; raised->HasParent(); raised = &raised->Parent())
    {
      offset -= SVGBaselineShift(styleOf(*raised));
      if (raised->IsBlockContainer())
      {
        break;
      }
    }
    return offset;
  }
}
