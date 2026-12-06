#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"

namespace krys::web::css::specified
{
  // <'content'> = normal | none | [ <content-replacement> | <content-list> ] [/ [ <string> | <counter> |
  //               <attr()> ]+ ]?
  // https://drafts.csswg.org/css-content-3/#propdef-content
  /// @brief `content`'s value when it has alt text; without, it's the content list alone.
  struct ContentWithAltText
  {
    // FIXME: Hold typed content items once they parse into them.
    Ref<ValueList> Content;
    Ref<ValueList> AltText;

    KRYS_NODISCARD bool operator==(const ContentWithAltText &other) const noexcept
    {
      return Content->Equals(*other.Content) && AltText->Equals(*other.AltText);
    }
  };
}

namespace krys::web::css
{
  template <>
  struct Serialiser<specified::ContentWithAltText>
  {
    void operator()(StringBuilder &builder, const SerialisationContext &context,
                    const specified::ContentWithAltText &value) noexcept;
  };

  template <>
  struct ComputedStyleDependenciesCollector<specified::ContentWithAltText>
  {
    void operator()(ComputedStyleDependencies &dependencies,
                    const specified::ContentWithAltText &value) noexcept
    {
      value.Content->CollectComputedStyleDependencies(dependencies);
      value.AltText->CollectComputedStyleDependencies(dependencies);
    }
  };

  template <>
  struct ValueChildrenVisitor<specified::ContentWithAltText>
  {
    IterationStatus operator()(KRYS_NOESCAPE const Func<IterationStatus(Value &)> &func,
                               const specified::ContentWithAltText &value) noexcept
    {
      if (func(*value.Content) == IterationStatus::Done)
      {
        return IterationStatus::Done;
      }
      return func(*value.AltText);
    }
  };

  // Instantiated in ContentWithAltText.cpp.
  extern template class TypedValue<specified::ContentWithAltText>;
}
