#include "Krystal.Web/CSS/Lists/Computed/Counters.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/CSS/Lists/Specified/CounterIncrement.hpp"
#include "Krystal.Web/CSS/Lists/Specified/CounterReset.hpp"
#include "Krystal.Web/CSS/Lists/Specified/CounterSet.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include <algorithm>

namespace krys::web::css::computed
{
  namespace
  {
    KRYS_NODISCARD Maybe<int32> ValueOfCounter(const CounterDirectives &directives,
                                               CSSOMStringView name) noexcept
    {
      for (const auto &directive : directives)
      {
        if (directive.Name.View() == name)
        {
          return directive.Value;
        }
      }
      return null;
    }
  }

  CounterEffects Counters::EffectsOn(CSSOMStringView name) const noexcept
  {
    return {
      .Reset = ValueOfCounter(Reset.Value, name),
      .Increment = ValueOfCounter(Increment.Value, name),
      .Set = ValueOfCounter(Set.Value, name),
    };
  }

  List<CSSOMStringAtom> Counters::Names() const noexcept
  {
    List<CSSOMStringAtom> names;
    for (const auto *directives : {&Reset.Value, &Increment.Value, &Set.Value})
    {
      for (const auto &directive : *directives)
      {
        if (!std::ranges::contains(names, directive.Name))
        {
          names.push_back(directive.Name);
        }
      }
    }
    return names;
  }
}

namespace krys::web::css::traits
{
  namespace
  {
    /// @brief The counters of @p specified, each once.
    /// @param combine Makes the value of a counter that's named again from the value it has and the new one.
    template <typename TCombine>
    KRYS_NODISCARD computed::CounterDirectives
      ComputeDirectives(const specified::CounterDirectives &specified, const ComputationContext &context,
                        TCombine combine) noexcept
    {
      computed::CounterDirectives computed;
      const auto *directives =
        std::get_if<SpaceSeparated<SmallList<specified::CounterDirective, 0>>>(&specified);
      if (!directives)
      {
        return computed;
      }

      for (const auto &[identifier, integer] : *directives)
      {
        auto value = static_cast<int32>(css::ToComputed(integer, context).Value);
        auto same = std::ranges::find(computed, identifier.Value, &computed::CounterDirective::Name);
        if (same == computed.end())
        {
          computed.push_back({.Name = identifier.Value, .Value = value});
        }
        else
        {
          same->Value = combine(same->Value, value);
        }
      }
      return computed;
    }

    KRYS_NODISCARD int32 UseLast(int32, int32 last) noexcept
    {
      return last;
    }

    void SerialiseDirectives(StringBuilder &builder, const computed::CounterDirectives &directives,
                             const ComputedStyle &style) noexcept
    {
      if (directives.empty())
      {
        css::Serialise(builder, keywords::None {}, style);
        return;
      }

      CSSOMStringView separator = u8"";
      for (const auto &directive : directives)
      {
        builder.Append(std::exchange(separator, u8" "));
        css::Serialise(builder, CustomIdentifier {directive.Name}, style);
        builder.Append(u8' ');
        css::Serialise(builder, computed::Integer<> {directive.Value}, style);
      }
    }
  }

  computed::CounterIncrement
    ToComputed<computed::CounterIncrement>::operator()(const specified::CounterIncrement &value,
                                                       const ComputationContext &context) noexcept
  {
    return {ComputeDirectives(value.Value, context, SaturatedSum<int32>)};
  }

  void Serialise<computed::CounterIncrement>::operator()(StringBuilder &builder,
                                                         const computed::CounterIncrement &value,
                                                         const ComputedStyle &style) noexcept
  {
    SerialiseDirectives(builder, value.Value, style);
  }

  computed::CounterReset
    ToComputed<computed::CounterReset>::operator()(const specified::CounterReset &value,
                                                   const ComputationContext &context) noexcept
  {
    return {ComputeDirectives(value.Value, context, UseLast)};
  }

  void Serialise<computed::CounterReset>::operator()(StringBuilder &builder,
                                                     const computed::CounterReset &value,
                                                     const ComputedStyle &style) noexcept
  {
    SerialiseDirectives(builder, value.Value, style);
  }

  computed::CounterSet
    ToComputed<computed::CounterSet>::operator()(const specified::CounterSet &value,
                                                 const ComputationContext &context) noexcept
  {
    return {ComputeDirectives(value.Value, context, UseLast)};
  }

  void Serialise<computed::CounterSet>::operator()(StringBuilder &builder, const computed::CounterSet &value,
                                                   const ComputedStyle &style) noexcept
  {
    SerialiseDirectives(builder, value.Value, style);
  }
}
