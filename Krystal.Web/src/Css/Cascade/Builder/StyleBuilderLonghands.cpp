#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderLonghands.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderCustom.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderLonghandTraits.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderStateInlines.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Properties/PropertySpecified.hpp"
#include <utility>

namespace krys::web::css
{
  namespace
  {
    template <typename TLonghand>
    concept HasExplicitlySetFlag = requires { TLonghand::SetHasExplicitlySet; };

    /// @brief Sets the longhand's computed @p value in the style or the font description.
    template <typename TLonghand, typename TValue>
    void SetLonghandValue(StyleBuilderState &state, TValue &&value) noexcept
    {
      if constexpr (requires { TLonghand::SetFontDescription; })
      {
        (state.*TLonghand::SetFontDescription)(std::forward<TValue>(value));
      }
      else
      {
        (state.Style().*TLonghand::Set)(std::forward<TValue>(value));
      }
    }

    /// @brief What applying any kind of value does after setting it.
    template <typename TLonghand>
    void FinishApplyingLonghand(StyleBuilderState &state) noexcept
    {
      if constexpr (requires { TLonghand::DisallowsFastPathInheritance; })
      {
        state.Style().SetDisallowsFastPathInheritance();
      }
    }

    template <typename TLonghand>
    void ApplyInitialLonghand(StyleBuilderState &state) noexcept
    {
      if constexpr (requires { TLonghand::CustomApplyInitial; })
      {
        TLonghand::CustomApplyInitial(state);
        return;
      }
      else
      {
        if constexpr (requires { TLonghand::EnsureList; })
        {
          ApplyInitialCoordinatedValueListProperty<TLonghand::AccessorId, TLonghand::EnsureList,
                                                   typename TLonghand::List>(state);
        }
        else if constexpr (requires { TLonghand::ZoomedInitial; })
        {
          SetLonghandValue<TLonghand>(state, ZoomedLineWidth(TLonghand::Initial(), state));
        }
        else
        {
          SetLonghandValue<TLonghand>(state, TLonghand::Initial());
        }

        if constexpr (HasExplicitlySetFlag<TLonghand>)
        {
          if constexpr (!TLonghand::ExplicitlySetOnlyByValues)
          {
            (state.Style().*TLonghand::SetHasExplicitlySet)(false);
          }
        }
        FinishApplyingLonghand<TLonghand>(state);
      }
    }

    template <typename TLonghand>
    void ApplyInheritedLonghand(StyleBuilderState &state) noexcept
    {
      if constexpr (requires { TLonghand::CustomApplyInherit; })
      {
        TLonghand::CustomApplyInherit(state);
        return;
      }
      else
      {
        if constexpr (requires { TLonghand::EnsureList; })
        {
          ApplyInheritCoordinatedValueListProperty<TLonghand::AccessorId, TLonghand::EnsureList,
                                                   TLonghand::GetList, typename TLonghand::List>(state);
        }
        else
        {
          // A copy, as many setters take the value over.
          auto inherited = (state.ParentStyle().*TLonghand::Get)();
          SetLonghandValue<TLonghand>(state, krys::move(inherited));
        }

        if constexpr (HasExplicitlySetFlag<TLonghand>)
        {
          if constexpr (!TLonghand::ExplicitlySetOnlyByValues)
          {
            (state.Style()
             .*TLonghand::SetHasExplicitlySet)((state.ParentStyle().*TLonghand::HasExplicitlySet)());
          }
        }
        FinishApplyingLonghand<TLonghand>(state);
      }
    }

    template <typename TLonghand, typename TSpecified>
    void ApplySpecifiedLonghand(StyleBuilderState &state, const TSpecified &value) noexcept
    {
      if constexpr (requires { TLonghand::CustomApplyValue; })
      {
        TLonghand::CustomApplyValue(state, value);
        return;
      }
      else
      {
        if constexpr (requires { TLonghand::EnsureList; })
        {
          ApplyValueCoordinatedValueListProperty<TLonghand::AccessorId, TLonghand::EnsureList,
                                                 typename TLonghand::Item, typename TLonghand::List>(state,
                                                                                                     value);
        }
        else
        {
          SetLonghandValue<TLonghand>(state, css::ToComputed<typename TLonghand::Computed>(value, state));
        }

        if constexpr (HasExplicitlySetFlag<TLonghand>)
        {
          (state.Style().*TLonghand::SetHasExplicitlySet)(true);
        }
        FinishApplyingLonghand<TLonghand>(state);
      }
    }

    template <PropertyId Id>
    void ApplyLonghandOf(StyleBuilderState &state, const Property &declaration,
                         ApplyValueType valueType) noexcept
    {
      using Longhand = StyleBuilderLonghand<Id>;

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
          case ApplyValueType::Initial: ApplyInitialLonghand<Longhand>(state); break;
          case ApplyValueType::Inherit: ApplyInheritedLonghand<Longhand>(state); break;
          case ApplyValueType::Value:
            ApplySpecifiedLonghand<Longhand>(state, css::SpecifiedValue<Id>(declaration));
            break;
        }
      }
    }

    using ApplyLonghandFunction = void (*)(StyleBuilderState &, const Property &, ApplyValueType) noexcept;

    template <size_t... Ids>
    consteval Array<ApplyLonghandFunction, sizeof...(Ids)>
      MakeApplyLonghandTable(std::index_sequence<Ids...>) noexcept
    {
      return {&ApplyLonghandOf<static_cast<PropertyId>(Ids)>...};
    }

    constexpr auto ApplyLonghandTable =
      MakeApplyLonghandTable(std::make_index_sequence<TotalPropertyIdValues> {});
  }

  void ApplyLonghand(PropertyId id, StyleBuilderState &state, const Property &declaration,
                     ApplyValueType valueType) noexcept
  {
    if (valueType == ApplyValueType::Value && declaration.IsSystemFont())
    {
      if (StyleBuilderCustom::ApplySystemFont(id, state, declaration.ValueId()))
      {
        return;
      }
      valueType = ApplyValueType::Initial;
    }

    ApplyLonghandTable[ToUnderlying(id)](state, declaration, valueType);
  }
}
