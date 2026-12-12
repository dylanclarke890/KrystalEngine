/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/MediaQueries/MediaQueryFeatures.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/MediaQueries/GenericMediaQueryEvaluator.hpp"
#include "Krystal.Web/Css/MediaQueries/MediaQuery.hpp"
#include "Krystal.Web/Css/Viewport/Used/Zoom.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"

namespace krys::web::css::mq::features
{
  using Dependency = MediaQueryDynamicDependency;
  using Dependencies = EnumSet<MediaQueryDynamicDependency>;

  struct BooleanSchema : public FeatureSchema
  {
    using ValueFunction = Func<bool(const FeatureEvaluationContext &)>;

    BooleanSchema(const CSSOMStringAtom &name, EnumSet<MediaQueryDynamicDependency> dependencies,
                  ValueFunction &&valueFunction) noexcept
        : FeatureSchema(name, FeatureSchema::Type::Discrete, FeatureSchema::ValueType::Integer, dependencies),
          _valueFunction(krys::move(valueFunction))
    {
    }

    // FeatureSchema conformance

    KRYS_NODISCARD EvaluationResult Evaluate(const Feature &feature,
                                             const FeatureEvaluationContext &context) const noexcept override
    {
      return EvaluateBooleanFeature(feature, _valueFunction(context), context.ConversionData);
    }

  private:
    ValueFunction _valueFunction;
  };

  struct IntegerSchema : public FeatureSchema
  {
    using ValueFunction = Func<int32(const FeatureEvaluationContext &)>;

    IntegerSchema(const CSSOMStringAtom &name, EnumSet<MediaQueryDynamicDependency> dependencies,
                  ValueFunction &&valueFunction) noexcept
        : FeatureSchema(name, FeatureSchema::Type::Range, FeatureSchema::ValueType::Integer, dependencies),
          _valueFunction(krys::move(valueFunction))
    {
    }

    // FeatureSchema conformance

    KRYS_NODISCARD EvaluationResult Evaluate(const Feature &feature,
                                             const FeatureEvaluationContext &context) const noexcept override
    {
      return EvaluateIntegerFeature(feature, _valueFunction(context), context.ConversionData);
    }

  private:
    ValueFunction _valueFunction;
  };

  struct LengthSchema : public FeatureSchema
  {
    using ValueFunction = Func<LayoutUnit(const FeatureEvaluationContext &)>;

    LengthSchema(const CSSOMStringAtom &name, EnumSet<MediaQueryDynamicDependency> dependencies,
                 ValueFunction &&valueFunction) noexcept
        : FeatureSchema(name, FeatureSchema::Type::Range, FeatureSchema::ValueType::Length, dependencies),
          _valueFunction(krys::move(valueFunction))
    {
    }

    // FeatureSchema conformance

    KRYS_NODISCARD EvaluationResult Evaluate(const Feature &feature,
                                             const FeatureEvaluationContext &context) const noexcept override
    {
      return EvaluateLengthFeature(feature, _valueFunction(context), context.ConversionData);
    }

  private:
    ValueFunction _valueFunction;
  };

  struct RatioSchema : public FeatureSchema
  {
    using ValueFunction = Func<SizeF(const FeatureEvaluationContext &)>;

    RatioSchema(const CSSOMStringAtom &name, EnumSet<MediaQueryDynamicDependency> dependencies,
                ValueFunction &&valueFunction) noexcept
        : FeatureSchema(name, FeatureSchema::Type::Range, FeatureSchema::ValueType::Ratio, dependencies),
          _valueFunction(krys::move(valueFunction))
    {
    }

    // FeatureSchema conformance

    KRYS_NODISCARD EvaluationResult Evaluate(const Feature &feature,
                                             const FeatureEvaluationContext &context) const noexcept override
    {
      return EvaluateRatioFeature(feature, _valueFunction(context), context.ConversionData);
    }

  private:
    ValueFunction _valueFunction;
  };

  struct ResolutionSchema : public FeatureSchema
  {
    using ValueFunction = Func<float(const FeatureEvaluationContext &)>;

    ResolutionSchema(const CSSOMStringAtom &name, EnumSet<MediaQueryDynamicDependency> dependencies,
                     ValueFunction &&valueFunction) noexcept
        : FeatureSchema(name, FeatureSchema::Type::Range, FeatureSchema::ValueType::Resolution, dependencies),
          _valueFunction(krys::move(valueFunction))
    {
    }

    // FeatureSchema conformance

    KRYS_NODISCARD EvaluationResult Evaluate(const Feature &feature,
                                             const FeatureEvaluationContext &context) const noexcept override
    {
      return EvaluateResolutionFeature(feature, _valueFunction(context), context.ConversionData);
    }

  private:
    ValueFunction _valueFunction;
  };

  using MatchingIdentifiers = SmallList<KeywordId, 1>;

  struct IdentifierSchema : public FeatureSchema
  {
    using ValueFunction = Func<MatchingIdentifiers(const FeatureEvaluationContext &)>;

    IdentifierSchema(const CSSOMStringAtom &name, FixedList<KeywordId> &&keywordIds,
                     EnumSet<MediaQueryDynamicDependency> dependencies,
                     ValueFunction &&valueFunction) noexcept
        : FeatureSchema(name, FeatureSchema::Type::Discrete, FeatureSchema::ValueType::Identifier,
                        dependencies, krys::move(keywordIds)),
          _valueFunction(krys::move(valueFunction))
    {
    }

    KRYS_NODISCARD EvaluationResult Evaluate(const Feature &feature,
                                             const FeatureEvaluationContext &context) const noexcept override
    {
      auto keywordIds = _valueFunction(context);
      for (auto keywordId : keywordIds)
      {
        krys_debug_assert(std::ranges::contains(KeywordIds, keywordId));
        if (EvaluateIdentifierFeature(feature, keywordId, context.ConversionData) == EvaluationResult::True)
        {
          return EvaluationResult::True;
        }
      }
      return EvaluationResult::False;
    }

  private:
    ValueFunction _valueFunction;
  };

  /// @brief The document's frame, if it's in one.
  KRYS_NODISCARD static const Frame *FrameOf(const FeatureEvaluationContext &context) noexcept
  {
    return context.Document->Frame();
  }

  /// @brief The Krystal.Web client of the document's frame, which answers for the screen, the pointing
  /// devices and the user's preferences; a document without a frame gets an empty Krystal.Web client's
  /// answers.
  KRYS_NODISCARD static const WebClient &WebClientOf(const FeatureEvaluationContext &context) noexcept
  {
    if (auto *frame = FrameOf(context))
    {
      return frame->GetWebClient();
    }
    static MainThreadNeverDestroyed<EmptyWebClient> emptyWebClient;
    return emptyWebClient;
  }

  KRYS_NODISCARD static const FrameView &ViewOf(const FeatureEvaluationContext &context) noexcept
  {
    auto *view = context.Document->View();
    krys_assert_msg(view, "media features are only evaluated for a document with a view");
    return *view;
  }

  KRYS_NODISCARD static float DeviceScaleFactor(const FeatureEvaluationContext &context) noexcept
  {
    auto &mediaType = ViewOf(context).MediaType();

    if (mediaType == ScreenAtom())
    {
      auto *frame = FrameOf(context);
      return frame ? frame->DeviceScaleFactor() : 1.f;
    }
    if (mediaType == PrintAtom())
    {
      // The resolution of images while printing should not depend on the dpi
      // of the screen. Until we support proper ways of querying this info
      // we use 300px which is considered minimum for current printers.
      return 3.125; // 300dpi / 96dpi;
    }
    return 0;
  }

  KRYS_NODISCARD static MatchingIdentifiers
    IdentifiersForPointerCharacteristics(PointerCharacteristics pointerCharacteristics) noexcept
  {
    MatchingIdentifiers identifiers;
    if (pointerCharacteristics.contains(PointerCharacteristic::Fine))
    {
      identifiers.push_back(KeywordId::Fine);
    }
    if (pointerCharacteristics.contains(PointerCharacteristic::Coarse))
    {
      identifiers.push_back(KeywordId::Coarse);
    }
    if (identifiers.empty())
    {
      identifiers.push_back(KeywordId::None);
    }
    return identifiers;
  }

  // MARK: - Singleton readonly instances of FeatureSchemas

  KRYS_NODISCARD static const IdentifierSchema &AnyHoverFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"any-hover", FixedList {KeywordId::None, KeywordId::Hover}, Dependencies {}, [](auto &context)
      {
        bool isSupported = WebClientOf(context).HoverSupportedByAnyAvailablePointingDevice();
        return MatchingIdentifiers {isSupported ? KeywordId::Hover : KeywordId::None};
      }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &AnyPointerFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"any-pointer", FixedList {KeywordId::None, KeywordId::Fine, KeywordId::Coarse}, Dependencies {},
      [](auto &context)
      { return IdentifiersForPointerCharacteristics(WebClientOf(context).AllAvailablePointingDevices()); }};
    return schema;
  }

  KRYS_NODISCARD static const RatioSchema &AspectRatioFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<RatioSchema> schema {
      u8"aspect-ratio", Dependency::Viewport, [](auto &context)
      {
        auto &view = ViewOf(context);
        return SizeF(static_cast<float>(view.LayoutWidth()), static_cast<float>(view.LayoutHeight()));
      }};
    return schema;
  }

  KRYS_NODISCARD static const IntegerSchema &ColorFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IntegerSchema> schema {
      u8"color", Dependencies {},
      [](auto &context) { return WebClientOf(context).ScreenDepthPerComponent(); }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &ColorGamutFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"color-gamut", FixedList {KeywordId::SRGB, KeywordId::P3, KeywordId::Rec2020}, Dependencies {},
      [](auto &context)
      {
        MatchingIdentifiers identifiers {KeywordId::SRGB};
        if (WebClientOf(context).ScreenSupportsExtendedColor())
        {
          identifiers.push_back(KeywordId::P3);
        }
        if (WebClientOf(context).ScreenSupportsRec2020Color())
        {
          identifiers.push_back(KeywordId::Rec2020);
        }
        return identifiers;
      }};
    return schema;
  }

  KRYS_NODISCARD static const IntegerSchema &ColorIndexFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IntegerSchema> schema {u8"color-index", Dependencies {},
                                                           [](auto &) { return 0; }};
    return schema;
  }

  KRYS_NODISCARD static const RatioSchema &DeviceAspectRatioFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<RatioSchema> schema {u8"device-aspect-ratio", Dependencies {},
                                                         [](auto &context)
                                                         { return WebClientOf(context).ScreenSize(); }};
    return schema;
  }

  KRYS_NODISCARD static const LengthSchema &DeviceHeightFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<LengthSchema> schema {
      u8"device-height", Dependencies {},
      [](auto &context) { return LayoutUnit {WebClientOf(context).ScreenSize().Height()}; }};
    return schema;
  }

  KRYS_NODISCARD static const LengthSchema &DeviceWidthFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<LengthSchema> schema {
      u8"device-width", Dependencies {},
      [](auto &context) { return LayoutUnit {WebClientOf(context).ScreenSize().Width()}; }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &DynamicRangeFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"dynamic-range", FixedList {KeywordId::Standard, KeywordId::High}, Dependencies {}, [](auto &context)
      {
        MatchingIdentifiers identifiers {KeywordId::Standard};
        if (WebClientOf(context).ScreenSupportsHighDynamicRange())
        {
          identifiers.push_back(KeywordId::High);
        }
        return identifiers;
      }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &ForcedColorsFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"forced-colors", FixedList {KeywordId::None, KeywordId::Active}, Dependencies {},
      [](auto &) { return MatchingIdentifiers {KeywordId::None}; }};
    return schema;
  }

  KRYS_NODISCARD static const BooleanSchema &GridFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<BooleanSchema> schema {u8"grid", Dependencies {},
                                                           [](auto &) { return false; }};
    return schema;
  }

  KRYS_NODISCARD static const LengthSchema &HeightFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<LengthSchema> schema {
      u8"height", Dependency::Viewport, [](auto &context)
      {
        auto height = ViewOf(context).LayoutHeight();
        if (auto *renderView = context.Document->GetRenderView())
        {
          height = css::used::AdjustForAbsoluteZoom(height, renderView->Style());
        }
        return LayoutUnit {height};
      }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &HoverFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"hover", FixedList {KeywordId::None, KeywordId::Hover}, Dependencies {}, [](auto &context)
      {
        bool isSupported = WebClientOf(context).HoverSupportedByPrimaryPointingDevice();
        return MatchingIdentifiers {isSupported ? KeywordId::Hover : KeywordId::None};
      }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &InvertedColorsFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"inverted-colors", FixedList {KeywordId::None, KeywordId::Inverted}, Dependency::Accessibility,
      [](auto &context)
      {
        bool isInverted = WebClientOf(context).ColorsAreInverted();
        return MatchingIdentifiers {isInverted ? KeywordId::Inverted : KeywordId::None};
      }};
    return schema;
  }

  KRYS_NODISCARD static const IntegerSchema &MonochromeFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IntegerSchema> schema {
      u8"monochrome", Dependency::Accessibility, [](auto &context)
      {
        auto &client = WebClientOf(context);
        return client.ScreenIsMonochrome() ? client.ScreenDepthPerComponent() : 0;
      }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &OrientationFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"orientation", FixedList {KeywordId::Landscape, KeywordId::Portrait}, Dependency::Viewport,
      [](auto &context)
      {
        auto layoutSize = ViewOf(context).GetLayoutSize();
        // Square viewport is portrait.
        bool isPortrait = layoutSize.Height() >= layoutSize.Width();
        return MatchingIdentifiers {isPortrait ? KeywordId::Portrait : KeywordId::Landscape};
      }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &PointerFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"pointer", FixedList {KeywordId::None, KeywordId::Fine, KeywordId::Coarse}, Dependencies {},
      [](auto &context)
      { return IdentifiersForPointerCharacteristics(WebClientOf(context).PrimaryPointingDevice()); }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &PrefersContrastFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"prefers-contrast",
      FixedList {KeywordId::NoPreference, KeywordId::More, KeywordId::Less, KeywordId::Custom},
      Dependency::Accessibility, [](auto &context)
      {
        bool userPrefersContrast = WebClientOf(context).UserPrefersContrast();
        return MatchingIdentifiers {userPrefersContrast ? KeywordId::More : KeywordId::NoPreference};
      }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &PrefersReducedMotionFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"prefers-reduced-motion", FixedList {KeywordId::NoPreference, KeywordId::Reduce},
      Dependency::Accessibility, [](auto &context)
      {
        bool userPrefersReducedMotion = WebClientOf(context).UserPrefersReducedMotion();
        return MatchingIdentifiers {userPrefersReducedMotion ? KeywordId::Reduce : KeywordId::NoPreference};
      }};
    return schema;
  }

  KRYS_NODISCARD static const ResolutionSchema &ResolutionFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<ResolutionSchema> schema {
      u8"resolution", Dependencies {}, [](auto &context) { return DeviceScaleFactor(context); }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &ScanFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"scan", FixedList {KeywordId::Interlace, KeywordId::Progressive}, Dependencies {},
      [](auto &) { return MatchingIdentifiers {}; }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &ScriptingFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"scripting", FixedList {KeywordId::None, KeywordId::InitialOnly, KeywordId::Enabled}, Dependencies {},
      [](auto &)
      {
        // Scripting is always enabled: the application plays the part of scripts.
        return MatchingIdentifiers {KeywordId::Enabled};
      }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &UpdateFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"update", FixedList {KeywordId::None, KeywordId::Slow, KeywordId::Fast}, Dependencies {},
      [](auto &context)
      {
        if (ViewOf(context).MediaType() == PrintAtom())
        {
          return MatchingIdentifiers {KeywordId::None};
        }

        // FIXME: Potentially add a hook for ports to change this value.
        return MatchingIdentifiers {KeywordId::Fast};
      }};
    return schema;
  }

  KRYS_NODISCARD static const LengthSchema &WidthFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<LengthSchema> schema {
      u8"width", Dependency::Viewport, [](auto &context)
      {
        auto width = ViewOf(context).LayoutWidth();
        if (auto *renderView = context.Document->GetRenderView())
        {
          width = css::used::AdjustForAbsoluteZoom(width, renderView->Style());
        }
        return LayoutUnit {width};
      }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &DisplayModeFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"display-mode",
      FixedList {KeywordId::Fullscreen, KeywordId::Standalone, KeywordId::MinimalUi, KeywordId::Browser},
      Dependencies {}, [](auto &context)
      {
        auto identifier = [&]
        {
          auto *frame = FrameOf(context);
          switch (frame ? frame->DisplayMode() : ApplicationDisplayMode::Browser)
          {
            case ApplicationDisplayMode::Fullscreen: return KeywordId::Fullscreen;
            case ApplicationDisplayMode::Standalone: return KeywordId::Standalone;
            case ApplicationDisplayMode::MinimalUI:  return KeywordId::MinimalUi;
            case ApplicationDisplayMode::Browser:    return KeywordId::Browser;
          }
          krys_unreachable();
        }();

        return MatchingIdentifiers {identifier};
      }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &OverflowBlockFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"overflow-block", FixedList {KeywordId::None, KeywordId::Scroll, KeywordId::Paged}, Dependencies {},
      [](auto &context)
      {
        // FIXME: Match none when scrollEnabled is set to false by UIKit.
        auto &view = ViewOf(context);
        return MatchingIdentifiers {view.MediaType() == PrintAtom() ? KeywordId::Paged : KeywordId::Scroll};
      }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &OverflowInlineFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"overflow-inline", FixedList {KeywordId::None, KeywordId::Scroll}, Dependencies {}, [](auto &)
      {
        // FIXME: Match none when scrollEnabled is set to false by UIKit.
        return MatchingIdentifiers {KeywordId::Scroll};
      }};
    return schema;
  }

  KRYS_NODISCARD static const IdentifierSchema &PrefersColorSchemeFeatureSchema() noexcept
  {
    static MainThreadNeverDestroyed<IdentifierSchema> schema {
      u8"prefers-color-scheme", FixedList {KeywordId::Light, KeywordId::Dark}, Dependency::Appearance,
      [](auto &context)
      {
        auto *frame = FrameOf(context);
        bool useDarkAppearance = frame && frame->UseDarkAppearance();
        return MatchingIdentifiers {useDarkAppearance ? KeywordId::Dark : KeywordId::Light};
      }};
    return schema;
  }

  // MARK: - Type erased exposed schemas

  const FeatureSchema &AnyHover() noexcept
  {
    return AnyHoverFeatureSchema();
  }

  const FeatureSchema &AnyPointer() noexcept
  {
    return AnyPointerFeatureSchema();
  }

  const FeatureSchema &AspectRatio() noexcept
  {
    return AspectRatioFeatureSchema();
  }

  const FeatureSchema &Color() noexcept
  {
    return ColorFeatureSchema();
  }

  const FeatureSchema &ColorGamut() noexcept
  {
    return ColorGamutFeatureSchema();
  }

  const FeatureSchema &ColorIndex() noexcept
  {
    return ColorIndexFeatureSchema();
  }

  const FeatureSchema &DeviceAspectRatio() noexcept
  {
    return DeviceAspectRatioFeatureSchema();
  }

  const FeatureSchema &DeviceHeight() noexcept
  {
    return DeviceHeightFeatureSchema();
  }

  const FeatureSchema &DeviceWidth() noexcept
  {
    return DeviceWidthFeatureSchema();
  }

  const FeatureSchema &DynamicRange() noexcept
  {
    return DynamicRangeFeatureSchema();
  }

  const FeatureSchema &ForcedColors() noexcept
  {
    return ForcedColorsFeatureSchema();
  }

  const FeatureSchema &Grid() noexcept
  {
    return GridFeatureSchema();
  }

  const FeatureSchema &Height() noexcept
  {
    return HeightFeatureSchema();
  }

  const FeatureSchema &Hover() noexcept
  {
    return HoverFeatureSchema();
  }

  const FeatureSchema &InvertedColors() noexcept
  {
    return InvertedColorsFeatureSchema();
  }

  const FeatureSchema &Monochrome() noexcept
  {
    return MonochromeFeatureSchema();
  }

  const FeatureSchema &Orientation() noexcept
  {
    return OrientationFeatureSchema();
  }

  const FeatureSchema &Pointer() noexcept
  {
    return PointerFeatureSchema();
  }

  const FeatureSchema &PrefersContrast() noexcept
  {
    return PrefersContrastFeatureSchema();
  }

  const FeatureSchema &PrefersReducedMotion() noexcept
  {
    return PrefersReducedMotionFeatureSchema();
  }

  const FeatureSchema &Resolution() noexcept
  {
    return ResolutionFeatureSchema();
  }

  const FeatureSchema &Scan() noexcept
  {
    return ScanFeatureSchema();
  }

  const FeatureSchema &Scripting() noexcept
  {
    return ScriptingFeatureSchema();
  }

  const FeatureSchema &Update() noexcept
  {
    return UpdateFeatureSchema();
  }

  const FeatureSchema &Width() noexcept
  {
    return WidthFeatureSchema();
  }

  const FeatureSchema &DisplayMode() noexcept
  {
    return DisplayModeFeatureSchema();
  }

  const FeatureSchema &OverflowBlock() noexcept
  {
    return OverflowBlockFeatureSchema();
  }

  const FeatureSchema &OverflowInline() noexcept
  {
    return OverflowInlineFeatureSchema();
  }

  const FeatureSchema &PrefersColorScheme() noexcept
  {
    return PrefersColorSchemeFeatureSchema();
  }

  List<const FeatureSchema *> AllSchemas() noexcept
  {
    return {
      &AnyHover(),
      &AnyPointer(),
      &AspectRatio(),
      &Color(),
      &ColorGamut(),
      &ColorIndex(),
      &DeviceAspectRatio(),
      &DeviceHeight(),
      &DeviceWidth(),
      &DynamicRange(),
      &ForcedColors(),
      &Grid(),
      &Height(),
      &Hover(),
      &InvertedColors(),
      &Monochrome(),
      &OverflowBlock(),
      &OverflowInline(),
      &Orientation(),
      &Pointer(),
      &PrefersContrast(),
      &PrefersReducedMotion(),
      &Resolution(),
      &Scan(),
      &Scripting(),
      &Update(),
      &Width(),
      &DisplayMode(),
      &PrefersColorScheme(),
    };
  }
}
