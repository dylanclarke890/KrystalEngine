#include "Krystal.Web/SVG/SVGPreserveAspectRatio.hpp"

namespace krys::web
{
  ExceptionOr<void> SVGPreserveAspectRatio::SetAlign(uint16 value) noexcept
  {
    // 1. If the SVGPreserveAspectRatio is read only, then throw a NoModificationAllowedError.
    if (IsReadOnly())
    {
      return Exception {ExceptionCode::NoModificationAllowedError};
    }
    // 2. If value is SVG_PRESERVEASPECTRATIO_UNKNOWN or does not have a corresponding entry in the alignment
    //    keyword table above, then throw a TypeError.
    if (value < SVG_PRESERVEASPECTRATIO_NONE || value > SVG_PRESERVEASPECTRATIO_XMAXYMAX)
    {
      return Exception {ExceptionCode::TypeError};
    }
    // 3-7. Set the reflected attribute to the keyword for value, a space, and the keyword for the
    //      meet-or-slice value that would be returned from meetOrSlice.
    _value = {static_cast<svg::Alignment>(value - SVG_PRESERVEASPECTRATIO_NONE), _value.MeetOrSlice()};
    CommitChange();
    return {};
  }

  ExceptionOr<void> SVGPreserveAspectRatio::SetMeetOrSlice(uint16 value) noexcept
  {
    // 1. If the SVGPreserveAspectRatio is read only, then throw a NoModificationAllowedError.
    if (IsReadOnly())
    {
      return Exception {ExceptionCode::NoModificationAllowedError};
    }
    // 2. If value is SVG_MEETORSLICE_UNKNOWN or does not have a corresponding entry in the meet-or-slice
    //    keyword table above, then throw a TypeError.
    if (value < SVG_MEETORSLICE_MEET || value > SVG_MEETORSLICE_SLICE)
    {
      return Exception {ExceptionCode::TypeError};
    }
    // 3-6. Set the reflected attribute to the keyword for the alignment that would be returned from align, a
    //      space, and the keyword for value.
    _value = {_value.Align(), static_cast<svg::MeetOrSlice>(value - SVG_MEETORSLICE_MEET)};
    CommitChange();
    return {};
  }
}
