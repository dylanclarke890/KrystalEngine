#include "Krystal.Web/CSS/WritingModes/PrincipalWritingMode.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Contain/Used/Contain.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/Resolution/StyleUpdate.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"

namespace krys::web::css
{
  void PropagatePrincipalWritingMode(Document &document, StyleUpdate &update) noexcept
  {
    auto documentElement = document.DocumentElement();
    const auto *rootStyle = documentElement ? update.ElementStyle(*documentElement) : nullptr;
    if (!rootStyle)
    {
      return;
    }

    // "Additionally, when any containments are active on either the HTML <html> or <body> elements,
    // propagation of properties from the <body> element to the initial containing block, the viewport, or the
    // canvas background, is disabled."
    // @see https://drafts.csswg.org/css-contain-2/#contain-property
    auto body = document.Body();
    const auto *bodyStyle = body ? update.ElementStyle(*body) : nullptr;
    if (bodyStyle
        && (bodyStyle->Display() == computed::Display::None || !used::Contain(*rootStyle).IsNone()
            || !used::Contain(*bodyStyle).IsNone()))
    {
      bodyStyle = nullptr;
    }

    // The principal writing mode is the document element's, except that in HTML its <body> child's takes
    // over. Each property comes from whichever of the two set it.
    auto writingMode = computed::InitialWritingMode();
    if (bodyStyle && bodyStyle->HasExplicitlySetWritingMode())
    {
      writingMode = bodyStyle->GetWritingMode().ComputedWritingMode();
    }
    else if (rootStyle->HasExplicitlySetWritingMode())
    {
      writingMode = rootStyle->GetWritingMode().ComputedWritingMode();
    }
    auto direction = computed::InitialDirection();
    if (bodyStyle && bodyStyle->HasExplicitlySetDirection())
    {
      direction = bodyStyle->GetWritingMode().ComputedTextDirection();
    }
    else if (rootStyle->HasExplicitlySetDirection())
    {
      direction = rootStyle->GetWritingMode().ComputedTextDirection();
    }

    auto hasPrincipalWritingMode = [&](const ComputedStyle &style)
    {
      return style.GetWritingMode().ComputedWritingMode() == writingMode
             && style.GetWritingMode().ComputedTextDirection() == direction;
    };
    // The initial containing block and the document element (from which the rest inherit) take it.
    if (const auto &viewStyle = document.RenderViewStyle(); !hasPrincipalWritingMode(viewStyle))
    {
      auto style = ComputedStyle::ClonePtr(viewStyle);
      style->SetWritingMode(writingMode);
      style->SetDirection(direction);
      update.AddInitialContainingBlockUpdate(krys::move(style));
    }
    if (!hasPrincipalWritingMode(*rootStyle))
    {
      if (!update.GetElementUpdate(*documentElement))
      {
        update.AddElement(*documentElement, nullptr, {ComputedStyle::ClonePtr(*rootStyle)});
      }
      auto *rootUpdate = update.GetElementUpdate(*documentElement);
      rootUpdate->Style->SetWritingMode(writingMode);
      rootUpdate->Style->SetDirection(direction);
      rootUpdate->Changes.Add(StyleChange::Inherited);
    }
  }

  UniquePtr<ComputedStyle> StyleWithoutPropagatedWritingMode(const ComputedStyle &style) noexcept
  {
    auto writingMode = style.GetWritingMode();
    if (writingMode.ComputedWritingMode() == computed::InitialWritingMode()
        && writingMode.ComputedTextDirection() == computed::InitialDirection())
    {
      return {};
    }
    // Only what the document element didn't set itself came from propagation.
    auto result = ComputedStyle::ClonePtr(style);
    if (!style.HasExplicitlySetWritingMode())
    {
      result->SetWritingMode(computed::InitialWritingMode());
    }
    if (!style.HasExplicitlySetDirection())
    {
      result->SetDirection(computed::InitialDirection());
    }
    return result;
  }
}
