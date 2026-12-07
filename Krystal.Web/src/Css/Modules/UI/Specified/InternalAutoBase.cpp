#include "Krystal.Web/Css/Modules/UI/Specified/InternalAutoBase.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"

namespace krys::web::css
{
  void Serialiser<specified::InternalAutoBase>::operator()(StringBuilder &builder,
                                                           const SerialisationContext &context,
                                                           const specified::InternalAutoBase &value) noexcept
  {
    builder.Append(u8"-internal-auto-base(", value.Auto->CssText(context), u8", ",
                   value.Base->CssText(context), u8')');
  }

  void ComputedStyleDependenciesCollector<specified::InternalAutoBase>::operator()(
    ComputedStyleDependencies &dependencies, const specified::InternalAutoBase &value) noexcept
  {
    value.Auto->CollectComputedStyleDependencies(dependencies);
    value.Base->CollectComputedStyleDependencies(dependencies);
  }

  IterationStatus ValueChildrenVisitor<specified::InternalAutoBase>::operator()(
    KRYS_NOESCAPE const Func<IterationStatus(Value &)> &func,
    const specified::InternalAutoBase &value) noexcept
  {
    auto status = func(const_cast<Value &>(*value.Auto));
    return status == IterationStatus::Done ? status : func(const_cast<Value &>(*value.Base));
  }

  template class TypedValue<specified::InternalAutoBase>;
}
