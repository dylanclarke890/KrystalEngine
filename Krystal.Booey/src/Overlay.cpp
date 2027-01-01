#include "Krystal.Booey/Overlay.hpp"
#include "Krystal.Booey/View.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Geometry/DOMRect.hpp"
#include <algorithm>

namespace krys::boo
{
  void Overlay::ReplaceDocument(View &view, utf8_string &&markup) noexcept
  {
    view.ReplaceDocument(krys::move(markup));
  }

  void Overlay::ShowIn(View &owner, Overlay &overlay) noexcept
  {
    owner.ShowOverlay(overlay);
  }

  void Overlay::HiddenFrom(View &owner, Overlay &overlay) noexcept
  {
    owner.OverlayHidden(overlay);
  }

  int32 Overlay::AlignedLeft(const RectI &controlRect, int32 width, int32 viewportWidth,
                             bool rightToLeft) noexcept
  {
    auto x = rightToLeft ? controlRect.MaxX() - width : controlRect.X();
    return std::clamp(x, 0, std::max(0, viewportWidth - width));
  }

  RectI Overlay::Place(const RectI &controlRect, const SizeI &size, const SizeI &viewportSize,
                       bool rightToLeft) noexcept
  {
    auto height = size.Height();
    auto spaceBelow = std::max(0, viewportSize.Height() - controlRect.MaxY());
    auto spaceAbove = std::max(0, controlRect.Y());
    int32 y = controlRect.MaxY();
    if (height > spaceBelow && spaceAbove > spaceBelow)
    {
      height = std::min(height, spaceAbove);
      y = controlRect.Y() - height;
    }
    else
    {
      height = std::min(height, std::max(spaceBelow, 1));
    }
    auto width = std::min(size.Width(), std::max(viewportSize.Width(), 1));
    auto x = AlignedLeft(controlRect, width, viewportSize.Width(), rightToLeft);
    return RectI(x, y, std::max(width, 1), std::max(height, 1));
  }

  SizeI Overlay::SizeOf(web::Element &element) noexcept
  {
    const auto rect = element.GetBoundingClientRect();
    return {static_cast<int32>(rect->Width()), static_cast<int32>(rect->Height())};
  }

  SizeI Overlay::ContentSizeOf(const View &view) noexcept
  {
    const auto root = view.Document().DocumentElement();
    return root ? SizeOf(*root) : SizeI {};
  }

  void Overlay::SizeContentView(View &view, const View &owner, const SizeI &size) noexcept
  {
    view.SetDeviceScaleFactor(owner.DeviceScaleFactor());
    view.ResizeToLayoutSize(size);
  }

  web::Element *Overlay::HitTest(View &view, const PointI &point) noexcept
  {
    return view.HitTestInPage(point);
  }

  bool Overlay::WheelView(View &view, const PointI &point, float notchesX, float notchesY) noexcept
  {
    return view.MouseWheelInPage(point, notchesX, notchesY, {}, pal::GetWheelScrollSettings());
  }

  web::Element *Overlay::ElementWithAttributeAt(View &view, const PointI &point,
                                                utf8_stringview name) noexcept
  {
    auto attribute = web::DOMStringAtom(name);
    for (auto *element = view.HitTestInPage(point); element; element = element->ParentElement())
    {
      if (element->HasAttribute(attribute))
      {
        return element;
      }
    }
    return nullptr;
  }

  void Overlay::SetClass(web::Element &element, utf8_stringview className, bool on) noexcept
  {
    auto classes = element.GetAttribute(u8"class").value_or(web::DOMString());
    utf8_string padded = u8" " + classes + u8" ";
    utf8_string token = u8" " + utf8_string(className) + u8" ";
    auto position = padded.find(token);
    bool has = position != utf8_string::npos;
    if (on == has)
    {
      return;
    }
    if (on)
    {
      classes += classes.empty() ? utf8_string(className) : u8" " + utf8_string(className);
    }
    else
    {
      padded.replace(position, token.size(), u8" ");
      auto first = padded.find_first_not_of(u8' ');
      auto last = padded.find_last_not_of(u8' ');
      classes = first == utf8_string::npos ? utf8_string() : padded.substr(first, last - first + 1);
    }
    (void)element.SetAttribute(u8"class", krys::move(classes));
  }

  void Overlay::AppendEscaped(utf8_string &html, utf8_stringview text) noexcept
  {
    for (auto c : text)
    {
      switch (c)
      {
        case u8'&': html += u8"&amp;"; break;
        case u8'<': html += u8"&lt;"; break;
        case u8'>': html += u8"&gt;"; break;
        case u8'"': html += u8"&quot;"; break;
        default:    html += c; break;
      }
    }
  }
}
