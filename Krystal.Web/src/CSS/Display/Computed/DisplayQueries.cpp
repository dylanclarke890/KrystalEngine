#include "Krystal.Web/CSS/Display/Computed/DisplayQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"

namespace krys::web::css::computed
{
  namespace
  {
    /// @brief Whether @p element isn't just its box and contents, so it can't lose the box alone.
    /// @see https://drafts.csswg.org/css-display-4/#unbox
    KRYS_NODISCARD bool CannotBeUnboxed(const Element &element) noexcept
    {
      if (const auto *svgElement = DynamicDowncast<SVGElement>(element))
      {
        // FIXME: The specification lets `<switch>` be unboxed too, but its renderer is what picks the child.
        switch (element.TagQualifiedName().TagName())
        {
          case TagName::a:
          case TagName::g:
          case TagName::textPath:
          case TagName::tspan:
          case TagName::use:      return false;
          case TagName::svg:      return svgElement->IsOutermostSVGSVGElement();
          default:                return true;
        }
      }
      if (Is<MathMLElement>(element))
      {
        return true;
      }
      if (!Is<HTMLElement>(element))
      {
        return false;
      }

      switch (element.TagQualifiedName().TagName())
      {
        case TagName::applet:
        case TagName::audio:
        case TagName::br:
        case TagName::canvas:
        case TagName::embed:
        case TagName::frame:
        case TagName::frameset:
        case TagName::iframe:
        case TagName::img:
        case TagName::input:
        case TagName::meter:
        case TagName::object:
        case TagName::progress:
        case TagName::select:
        case TagName::textarea:
        case TagName::video:
        case TagName::wbr:      return true;
        default:                return false;
      }
    }
  }

  Display DisplayForContents(const ComputedStyle &style, const Element *element,
                             bool isDocumentElement) noexcept
  {
    if (isDocumentElement || dom::IsInTopLayerOrBackdrop(style, element))
    {
      return Display::Block;
    }

    bool canBeUnboxed = element ? !CannotBeUnboxed(*element)
                                : style.GetPseudoElementType() == PseudoElementType::Before
                                    || style.GetPseudoElementType() == PseudoElementType::After;
    return canBeUnboxed ? Display::Contents : Display::None;
  }

  bool IsBlockified(const ComputedStyle &style, bool isDocumentElement) noexcept
  {
    return isDocumentElement || IsOutOfFlow(style.Position()) || style.Floating() != Float::None;
  }

  bool IsInlinifiedByRuby(const ComputedStyle &style, const ComputedStyle &parentBoxStyle) noexcept
  {
    auto parent = parentBoxStyle.Display();
    return (parent == Display::RubyBlock || IsRubyContainerOrInternalRubyBox(parent))
           && !IsOutOfFlow(style.Position()) && style.Floating() == Float::None;
  }

  bool IsInlineBlockForWritingMode(const ComputedStyle &style, const ComputedStyle &parentStyle) noexcept
  {
    // FIXME: Pseudo-elements are left out, since it isn't clear what this means for `::first-letter` and
    // `::first-line`.
    return style.Display() == Display::Inline && !style.GetPseudoElementType()
           && style.GetWritingMode().ComputedWritingMode()
                != parentStyle.GetWritingMode().ComputedWritingMode();
  }
}
