#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilderLonghands.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilderCustom.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilderLonghandTraits.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/PropertyOrder.hpp"
#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/CSS/Properties/PropertyTraits.hpp"
#include "Krystal.Web/CSS/Values/Traits/ComputedStyleDependencies.hpp"
#include <utility>

namespace krys::web::css
{
  namespace
  {
    template <typename TLonghand>
    concept HasExplicitlySetFlag = requires { TLonghand::SetHasExplicitlySet; };

    /// @brief Sets the longhand's computed @p value in the style or the font description.
    template <typename TLonghand, typename TValue>
    void SetLonghandValue(ComputationContext &context, TValue &&value) noexcept
    {
      if constexpr (requires { TLonghand::IsHeldInFont; })
      {
        context.Font().Set(static_cast<typename TLonghand::Computed>(std::forward<TValue>(value)));
      }
      else if constexpr (requires { TLonghand::AffectsFont; })
      {
        auto set = [&]
        {
          return (context.Style().*TLonghand::Set)(std::forward<TValue>(value));
        };
        if constexpr (SameType<decltype(set()), bool>)
        {
          // The setter says whether the value changed.
          if (!set())
          {
            return;
          }
        }
        else
        {
          set();
        }
        context.Font().Invalidate();
      }
      else
      {
        (context.Style().*TLonghand::Set)(std::forward<TValue>(value));
      }
    }

    /// @brief What applying any kind of value does after setting it.
    template <typename TLonghand>
    void FinishApplyingLonghand(ComputationContext &context) noexcept
    {
      if constexpr (requires { TLonghand::DisallowsInheritanceFastPath; })
      {
        context.Style().SetDisallowsInheritanceFastPath();
      }
    }

    template <typename TLonghand>
    void ApplyInitialLonghand(ComputationContext &context) noexcept
    {
      if constexpr (requires { TLonghand::CustomApplyInitial; })
      {
        TLonghand::CustomApplyInitial(context);
        return;
      }
      else
      {
        if constexpr (requires { TLonghand::EnsureList; })
        {
          ApplyInitialCoordinatedValueListProperty<TLonghand::AccessorId, TLonghand::EnsureList,
                                                   typename TLonghand::List>(context);
        }
        else
        {
          SetLonghandValue<TLonghand>(context, TLonghand::Initial());
        }

        if constexpr (HasExplicitlySetFlag<TLonghand>)
        {
          if constexpr (!TLonghand::ExplicitlySetOnlyByValues)
          {
            (context.Style().*TLonghand::SetHasExplicitlySet)(false);
          }
        }
        FinishApplyingLonghand<TLonghand>(context);
      }
    }

    template <typename TLonghand>
    void ApplyInheritedLonghand(ComputationContext &context) noexcept
    {
      if constexpr (requires { TLonghand::CustomApplyInherit; })
      {
        TLonghand::CustomApplyInherit(context);
        return;
      }
      else
      {
        if constexpr (requires { TLonghand::EnsureList; })
        {
          ApplyInheritCoordinatedValueListProperty<TLonghand::AccessorId, TLonghand::EnsureList,
                                                   TLonghand::GetList, typename TLonghand::List>(context);
        }
        else
        {
          // A copy, as many setters take the value over.
          auto inherited = (context.ParentStyle().*TLonghand::Get)();
          SetLonghandValue<TLonghand>(context, krys::move(inherited));
        }

        if constexpr (HasExplicitlySetFlag<TLonghand>)
        {
          if constexpr (!TLonghand::ExplicitlySetOnlyByValues)
          {
            (context.Style()
             .*TLonghand::SetHasExplicitlySet)((context.ParentStyle().*TLonghand::HasExplicitlySet)());
          }
        }
        FinishApplyingLonghand<TLonghand>(context);
      }
    }

    template <typename TLonghand, typename TSpecified>
    void ApplySpecifiedLonghand(ComputationContext &context, const TSpecified &value) noexcept
    {
      if constexpr (requires { TLonghand::CustomApplyValue; })
      {
        TLonghand::CustomApplyValue(context, value);
        return;
      }
      else
      {
        if constexpr (requires { TLonghand::EnsureList; })
        {
          ApplyValueCoordinatedValueListProperty<TLonghand::AccessorId, TLonghand::EnsureList,
                                                 typename TLonghand::Item, typename TLonghand::List>(context,
                                                                                                     value);
        }
        else
        {
          if constexpr (requires { TLonghand::AffectsFont; })
          {
            // The font depends on `letter-spacing`, whose `em` in turn depends on the font. It isn't a cycle,
            // as spacing only turns font features off and no unit depends on those, so the font is brought up
            // to date for the units and again later for the spacing.
            // @see https://github.com/w3c/csswg-drafts/issues/5498
            auto dependencies = CollectDependencies(value);
            if (!dependencies.Properties.empty() || !dependencies.RootProperties.empty())
            {
              context.Font().Update();
            }
          }
          SetLonghandValue<TLonghand>(context, ToComputed<typename TLonghand::Computed>(value, context));
        }

        if constexpr (HasExplicitlySetFlag<TLonghand>)
        {
          (context.Style().*TLonghand::SetHasExplicitlySet)(true);
        }
        FinishApplyingLonghand<TLonghand>(context);
      }
    }

    template <PropertyId Id>
    void ApplyLonghandOf(ComputationContext &context, const Property &declaration,
                         ApplyValueType valueType) noexcept
    {
      using Longhand = ComputedStyleBuilderLonghand<Id>;

      if constexpr (DerivedFrom<Longhand, UnappliedLonghand>)
      {
        return;
      }
      else if constexpr (DerivedFrom<Longhand, UnexpectedLonghand>)
      {
        krys_debug_assert_msg(false, "shorthands are expanded and custom properties applied by the builder");
      }
      else
      {
        switch (valueType)
        {
          case ApplyValueType::Initial: ApplyInitialLonghand<Longhand>(context); break;
          case ApplyValueType::Inherit: ApplyInheritedLonghand<Longhand>(context); break;
          case ApplyValueType::Value:
            ApplySpecifiedLonghand<Longhand>(context, css::SpecifiedValue<Id>(declaration));
            break;
        }
      }
    }

    using ApplyLonghandFunction = void (*)(ComputationContext &, const Property &, ApplyValueType) noexcept;

    template <size_t... Ids>
    consteval Array<ApplyLonghandFunction, sizeof...(Ids)>
      MakeApplyLonghandTable(std::index_sequence<Ids...>) noexcept
    {
      return {&ApplyLonghandOf<static_cast<PropertyId>(Ids)>...};
    }

    /// @brief Whether the font depends on property @p Id.
    template <PropertyId Id>
    constexpr bool IsForFont = Id == PropertyId::FontSize || Id == PropertyId::Zoom || requires {
      ComputedStyleBuilderLonghand<Id>::IsHeldInFont;
    } || requires { ComputedStyleBuilderLonghand<Id>::AffectsFont; };

    template <size_t... Ids>
    consteval bool AreFontPropertiesOrdered(std::index_sequence<Ids...>) noexcept
    {
      return (
        (!IsForFont<static_cast<PropertyId>(Ids)> || property_order::IsOrdered(static_cast<PropertyId>(Ids)))
        && ...);
    }

    static_assert(AreFontPropertiesOrdered(std::make_index_sequence<TotalPropertyIdValues> {}),
                  "Add the property to property_order::Font");

    constexpr auto ApplyLonghandTable =
      MakeApplyLonghandTable(std::make_index_sequence<TotalPropertyIdValues> {});
  }

  void ApplyLonghand(PropertyId id, ComputationContext &context, const Property &declaration,
                     ApplyValueType valueType) noexcept
  {
    if (valueType == ApplyValueType::Value && declaration.IsSystemFont())
    {
      if (ComputedStyleBuilderCustom::ApplySystemFont(id, context, declaration.KeywordId()))
      {
        return;
      }
      valueType = ApplyValueType::Initial;
    }

    ApplyLonghandTable[ToUnderlying(id)](context, declaration, valueType);
  }
}
