/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/ArcCommand.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/CloseCommand.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/CurveCommand.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/HLineCommand.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/LineCommand.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/MoveCommand.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/SmoothCommand.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/VLineCommand.hpp"
#include "Krystal.Web/Css/Shapes/ShapeSerialisation.hpp"

namespace krys::web::css::computed
{
  // <shape-command> = <move-command> | <line-command> | <hv-line-command> | <curve-command> |
  // <smooth-command> | <arc-command> | close https://drafts.csswg.org/css-shapes-2/#typedef-shape-command
  using ShapeCommand =
    Variant<computed::MoveCommand, computed::LineCommand, computed::HLineCommand, computed::VLineCommand,
            computed::CurveCommand, SmoothCommand, computed::ArcCommand, computed::CloseCommand>;
}
