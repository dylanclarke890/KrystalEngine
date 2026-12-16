#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Masking/Computed/Clip.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipPath.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorder.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorderOutset.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorderRepeat.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorderSlice.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorderSource.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskBorderWidth.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskLayers.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskType.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Masking's properties that aren't inherited.
  struct MaskingNonInheritedData
  {
    computed::Clip Clip {InitialClip()};
    computed::ClipPath ClipPath {InitialClipPath()};
    computed::MaskLayers MaskLayers {keywords::None {}};
    computed::MaskBorder MaskBorder {InitialMaskBorderSource(), InitialMaskBorderSlice(),
                                     InitialMaskBorderWidth(), InitialMaskBorderOutset(),
                                     InitialMaskBorderRepeat()};
    computed::MaskType MaskType {InitialMaskType()};

    KRYS_NODISCARD bool operator==(const MaskingNonInheritedData &) const noexcept = default;
  };
}
