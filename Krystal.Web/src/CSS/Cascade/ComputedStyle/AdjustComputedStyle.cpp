#include "Krystal.Web/CSS/Cascade/ComputedStyle/AdjustComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Contain/Used/Contain.hpp"
#include "Krystal.Web/CSS/Contain/Used/ContentVisibility.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Display/Computed/DisplayQueries.hpp"
#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridQueries.hpp"
#include "Krystal.Web/CSS/PointerEvents/Used/TouchAction.hpp"
#include "Krystal.Web/CSS/Position/Computed/PositionQueries.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Selectors/UserAgentParts.hpp"
#include "Krystal.Web/CSS/TextDecoration/Used/TextDecorationLine.hpp"
#include "Krystal.Web/CSS/UI/Used/Inertness.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Math/MathLayout.hpp"
#include "Krystal.Web/MathML/Elements/MathMLMathElement.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include "Krystal.Web/Rendering/Style/LineBoxSizing.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGForeignObjectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTextElement.hpp"

namespace krys::web::css
{
  namespace
  {
    using computed::Display;

    /// @brief Where a style's box goes.
    struct Placement
    {
      bool IsDocumentElement {false};
      bool IsInTopLayer {false};
      bool IsFlexOrGridItem {false};

      /// @brief Whether math layout places the box: one in an `<mrow>`, say.
      bool IsMathItem {false};
    };

    KRYS_NODISCARD bool IsHtml(const Element *element, TagName tagName) noexcept
    {
      const auto *htmlElement = DynamicDowncast<HTMLElement>(element);
      return htmlElement && htmlElement->HasTagName(tagName);
    }

    KRYS_NODISCARD const ComputedStyle &ParentBoxStyle(const AdjustComputedStyleContext &context) noexcept
    {
      return context.ParentBoxStyle ? *context.ParentBoxStyle : context.ParentStyle;
    }

    /// @brief Whether @p element's box is laid out by its parent's math layout.
    KRYS_NODISCARD bool IsMathItem(const Element *element, const AdjustComputedStyleContext &context) noexcept
    {
      const auto *parent = element ? element->ParentElement() : nullptr;
      while (parent && context.ParentBoxStyle && parent->ExistingComputedStyle()
             && parent->ExistingComputedStyle()->Display() == Display::Contents)
      {
        parent = parent->ParentElement();
      }
      return layout::IsMathContainer(parent, ParentBoxStyle(context).Display());
    }

    // MARK: - Computed values

    /// @brief The display type that layout can give @p element in place of a ruby one: only `<ruby>` and
    /// `<rt>` can be ruby boxes. `display: inherit` gives other elements the type.
    KRYS_NODISCARD Display SupportedRubyDisplay(Display display, const Element *element) noexcept
    {
      auto isNamed = [&](TagName tagName)
      {
        return element && element->TagQualifiedName().TagName() == tagName;
      };
      switch (display)
      {
        case Display::Ruby:           return isNamed(TagName::ruby) ? display : Display::Inline;
        case Display::RubyBlock:      return isNamed(TagName::ruby) ? display : Display::Block;
        case Display::RubyAnnotation: return isNamed(TagName::rt) ? display : Display::Inline;
        default:                      return display;
      }
    }

    /// @brief Computes the type of the style's box, and the values that go with it.
    void ComputeBox(ComputedStyle &style, const AdjustComputedStyleContext &context,
                    const Placement &placement) noexcept
    {
      if (style.Display() == Display::Contents)
      {
        style.SetEffectiveDisplay(
          computed::DisplayForContents(style, context.Element, placement.IsDocumentElement));
      }
      if (!computed::GeneratesBox(style.Display()))
      {
        return;
      }

      if (placement.IsInTopLayer && !placement.IsDocumentElement)
      {
        style.SetPosition(computed::PositionInTopLayer(style.Position()));
      }

      auto display = SupportedRubyDisplay(style.Display(), context.Element);
      if (placement.IsFlexOrGridItem || placement.IsMathItem
          || computed::IsBlockified(style, placement.IsDocumentElement)
          || IsHtml(context.Element, TagName::legend))
      {
        display = computed::Blockify(display);
      }

      auto pseudoElement = style.GetPseudoElementType();
      if (pseudoElement == PseudoElementType::FirstLine)
      {
        display = Display::Inline;
      }
      else if (pseudoElement == PseudoElementType::FirstLetter)
      {
        display = style.Floating() == computed::Float::None ? Display::Inline : Display::Block;
      }
      style.SetEffectiveDisplay(display);

      if (computed::IsInlineBlockForWritingMode(style, context.ParentStyle))
      {
        style.SetEffectiveDisplay(Display::InlineBlock);
      }
      if (computed::IsInlinifiedByRuby(style, ParentBoxStyle(context)))
      {
        style.SetEffectiveDisplay(computed::Inlinify(style.Display()));
      }

      if (computed::IsRubyContainerOrInternalRubyBox(style.Display()))
      {
        style.SetUnicodeBidi(computed::IsolateForRuby(style.UnicodeBidi()));
      }
      style.SetGridAutoFlowDirection(computed::GridAutoFlowDirection(style));

      // `align` on an ancestor doesn't align what's in a table.
      if (IsHtml(context.Element, TagName::table) && computed::IsInternalTextAlign(style.TextAlign()))
      {
        style.SetTextAlign(computed::InitialTextAlign());
      }
    }

    void ComputeOverflow(ComputedStyle &style, const Element *element) noexcept
    {
      auto x = style.OverflowX();
      auto y = style.OverflowY();

      // A text area scrolls its text unless it's told otherwise.
      if (IsHtml(element, TagName::textarea))
      {
        x = x == computed::Overflow::Visible ? computed::Overflow::Auto : x;
        y = y == computed::Overflow::Visible ? computed::Overflow::Auto : y;
      }

      bool isTable = style.Display() == Display::Table || style.Display() == Display::InlineTable;
      bool isClipOrVisible = computed::IsVisibleOrClip(x) && computed::IsVisibleOrClip(y);
      if (isTable && !isClipOrVisible)
      {
        // A table can't scroll: it hides its overflow in both axes or in neither.
        // @see https://drafts.csswg.org/css2/#overflow
        bool isHidden = x == computed::Overflow::Hidden && y == computed::Overflow::Hidden;
        x = y = isHidden ? computed::Overflow::Hidden : computed::Overflow::Visible;
      }

      style.SetOverflowX(computed::ResolveOverflow(x, y));
      style.SetOverflowY(computed::ResolveOverflow(y, x));
    }

    /// @brief The values that some elements have whatever their declarations say, and what other code looks
    /// for on their styles.
    void ComputeElementValues(ComputedStyle &style, const Element &element) noexcept
    {
      if (const auto *input = DynamicDowncast<HTMLInputElement>(element); input && input->IsPasswordField())
      {
        bool isSecure = style.InputSecurity() == computed::InputSecurity::Auto;
        style.SetTextSecurity(isSecure ? computed::TextSecurity::Disc : computed::TextSecurity::None);
      }

      if (Is<MathMLMathElement>(element))
      {
        style.SetLineBoxSizing(LineBoxSizing::Math);
      }

      if (element.InvokedPopover())
      {
        style.SetIsPopoverInvoker();
      }

      const auto *htmlElement = DynamicDowncast<HTMLElement>(element);
      bool revealsWhenFound = htmlElement && htmlElement->IsHiddenUntilFound();
      if (element.IsInUserAgentShadowTree())
      {
        auto part = element.UserAgentPart();
        revealsWhenFound |= part == user_agent_parts::DetailsContent();

        // The parts of a control aren't editable just because what the control is in is. A slot passes the
        // value on to the page's own nodes.
        if (part != null && !Is<HTMLSlotElement>(element))
        {
          style.SetUserModify(computed::UserModify::ReadOnly);
        }
      }
      if (revealsWhenFound)
      {
        style.SetAutoRevealsWhenFound();
      }
    }

    /// @brief Lets the theme change the style of a control. A size the theme gives replaces `auto`, except
    /// where size containment takes it from `contain-intrinsic-size`.
    void ApplyTheme(ComputedStyle &style, const AdjustComputedStyleContext &context) noexcept
    {
      if (style.Appearance() == computed::Appearance::None
          || style.Appearance() == computed::Appearance::Base)
      {
        return;
      }

      bool isContained = used::Contain(style).Contains(computed::ContainValue::Size);
      bool hasIntrinsicWidth = isContained && !style.ContainIntrinsicWidth().IsNone();
      bool hasIntrinsicHeight = isContained && !style.ContainIntrinsicHeight().IsNone();
      bool keepsWidth = hasIntrinsicWidth && style.Width().IsAuto();
      bool keepsMinWidth = hasIntrinsicWidth && style.MinWidth().IsAuto();
      bool keepsHeight = hasIntrinsicHeight && style.Height().IsAuto();
      bool keepsMinHeight = hasIntrinsicHeight && style.MinHeight().IsAuto();

      RenderTheme::Singleton().AdjustStyle(style, context.ParentStyle, context.Element);

      if (keepsWidth)
      {
        style.SetWidth(keywords::Auto {});
      }
      if (keepsMinWidth)
      {
        style.SetMinWidth(keywords::Auto {});
      }
      if (keepsHeight)
      {
        style.SetHeight(keywords::Auto {});
      }
      if (keepsMinHeight)
      {
        style.SetMinHeight(keywords::Auto {});
      }
    }

    // MARK: - Layout's limits

    // What the render tree can't lay out, to be looked at again when it's rewritten.

    /// @brief Rows and columns, and groups of them, can't have their own writing mode.
    void LimitTableParts(ComputedStyle &style, const ComputedStyle &parentStyle) noexcept
    {
      auto display = style.Display();
      if (!computed::IsInternalTableBox(display) || display == Display::TableCell)
      {
        return;
      }

      // `writing-mode` doesn't apply to them, so they take the table's.
      // @see https://drafts.csswg.org/css-writing-modes-4/#block-flow
      style.SetWritingMode(parentStyle.GetWritingMode().ComputedWritingMode());
    }

    void LimitSvg(ComputedStyle &style, const SVGElement &element) noexcept
    {
      // Only an <svg> that's in a CSS box's contents is positioned.
      if (!element.IsOutermostSVGSVGElement())
      {
        style.SetPosition(computed::InitialPosition());
      }

      // The outermost <svg> applies the zoom to everything in it.
      bool isForeignObject = Is<SVGForeignObjectElement>(element);
      if (isForeignObject)
      {
        std::ignore = style.SetUsedZoom(ToUsed<float>(computed::InitialZoom()));
        // What's in it inherits its font, whose size is what it inherited, zoomed, or SVG's own.
        auto font = style.GetFontDescription();
        auto [size, zoom] = ComputedFontSizeFromSpecifiedSize(font.SpecifiedSize, font.IsAbsoluteSize, false,
                                                              style, element.NodeDocument());
        font.SetComputedSize(size, zoom);
        style.SetFontDescription(krys::move(font));
      }

      // These are laid out by block flows.
      if ((isForeignObject || Is<SVGTextElement>(element)) && computed::GeneratesBox(style.Display()))
      {
        style.SetEffectiveDisplay(Display::Block);
      }
    }

    // MARK: - Used values

    /// @brief Sets the used values, which the computed ones decide between them.
    void SetUsedValues(ComputedStyle &style, const AdjustComputedStyleContext &context,
                       const Placement &placement, bool isStackingContext) noexcept
    {
      const auto &parentStyle = context.ParentStyle;

      style.SetIgnoresFloat((placement.IsFlexOrGridItem || placement.IsMathItem)
                            && style.Floating() != computed::Float::None);
      style.SetUsedZIndex(
        used::ZIndex(style, placement.IsFlexOrGridItem,
                     isStackingContext || placement.IsDocumentElement || placement.IsInTopLayer));
      style.SetUsedTouchAction(used::TouchAction(style, parentStyle));
      style.SetEffectiveInert(used::IsInert(style, context.Element));
      style.SetUsedContentVisibility(used::ContentVisibility(style, parentStyle, context.Element));

      auto lines = style.TextDecorationLine();
      if (used::InheritsTextDecorationLines(style, context.Element))
      {
        style.AddToTextDecorationLineInEffect(lines);
      }
      else
      {
        style.SetTextDecorationLineInEffect(lines);
      }
    }

    void Adjust(ComputedStyle &style, const AdjustComputedStyleContext &context,
                bool isStackingContext) noexcept
    {
      const auto *element = context.Element;
      const Placement placement {
        .IsDocumentElement = element && element->NodeDocument().DocumentElement().get() == element,
        .IsInTopLayer = dom::IsInTopLayerOrBackdrop(style, element),
        .IsFlexOrGridItem = computed::IsFlexOrGridContainer(ParentBoxStyle(context).Display()),
        .IsMathItem = IsMathItem(element, context),
      };

      ComputeBox(style, context, placement);
      ComputeOverflow(style, element);
      style.SetJustifyItems(style.JustifyItems().ResolveLegacy(ParentBoxStyle(context).JustifyItems()));
      if (style.ContentVisibility() == computed::ContentVisibility::Auto)
      {
        style.ContainIntrinsicWidthAddAuto();
        style.ContainIntrinsicHeightAddAuto();
      }
      if (element)
      {
        ComputeElementValues(style, *element);
      }
      ApplyTheme(style, context);

      LimitTableParts(style, context.ParentStyle);
      if (const auto *svgElement = DynamicDowncast<SVGElement>(element))
      {
        LimitSvg(style, *svgElement);
      }

      // @see https://drafts.csswg.org/css-position-3/#position-property
      if (computed::IsOutOfFlow(style.Position()))
      {
        style.SetFloating(computed::Float::None);
      }

      SetUsedValues(style, context, placement, isStackingContext);
    }
  }

  void AdjustComputedStyle(ComputedStyle &style, const AdjustComputedStyleContext &context) noexcept
  {
    style.SetOverlay(computed::OverlayForElement(context.Element));
    Adjust(style, context, false);
  }

  void AdjustAnimatedComputedStyle(ComputedStyle &style, const AdjustComputedStyleContext &context,
                                   bool isStackingContext) noexcept
  {
    Adjust(style, context, isStackingContext);
  }
}
