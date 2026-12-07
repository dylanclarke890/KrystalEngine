#pragma once

#include "Krystal.Web/Css/Values/TypedValue.hpp"

namespace krys::web::css::specified
{
  // -internal-auto-base() = -internal-auto-base( <auto value>, <base value> )
  /// @brief The values the UA style sheet gives a property for `appearance: auto`, and for its base
  /// appearances.
  struct InternalAutoBase
  {
    Ref<Value> Auto;
    Ref<Value> Base;

    KRYS_NODISCARD bool operator==(const InternalAutoBase &other) const noexcept
    {
      return Auto->Equals(*other.Auto) && Base->Equals(*other.Base);
    }
  };
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::InternalAutoBase>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::InternalAutoBase &value) noexcept;
  };

  template <>
  struct ComputedStyleDependenciesCollector<specified::InternalAutoBase>
  {
    void operator()(ComputedStyleDependencies &dependencies,
                    const specified::InternalAutoBase &value) noexcept;
  };

  template <>
  struct ValueChildrenVisitor<specified::InternalAutoBase>
  {
    KRYS_NODISCARD IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &func,
                                              const specified::InternalAutoBase &value) noexcept;
  };

  extern template class TypedValue<specified::InternalAutoBase>;
}
