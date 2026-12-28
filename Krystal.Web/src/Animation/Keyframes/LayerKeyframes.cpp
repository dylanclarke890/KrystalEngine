#include "Krystal.Web/Animation/Keyframes/LayerKeyframes.hpp"
#include "Krystal.Web/Animation/Keyframes/BlendingKeyframes.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Rotate.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Scale.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Transform.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Translate.hpp"

namespace krys::web
{
  List<GraphicsLayerKeyframeValueList> LayerKeyframesOf(const BlendingKeyframes &keyframes,
                                                        const SizeF &referenceSize) noexcept
  {
    List<GraphicsLayerKeyframeValueList> lists;
    // @p valueIn gives a keyframe's value from its style, or null if a layer can't show it.
    const auto add = [&](css::PropertyId property, AnimatedProperty animated, const auto &valueIn)
    {
      if (!keyframes.ContainsProperty(property))
      {
        return;
      }
      auto list = GraphicsLayerKeyframeValueList(animated);
      for (const auto &keyframe : keyframes)
      {
        const auto *style = keyframe.Style();
        if (!style || !keyframe.AnimatesProperty(property))
        {
          continue;
        }
        auto value = valueIn(*style);
        if (!value)
        {
          return;
        }
        const auto *easing = keyframe.GetTimingFunction();
        list.Insert({keyframe.Offset(), krys::move(*value), easing ? Maybe<TimingFunction> {*easing} : null});
      }
      lists.push_back(krys::move(list));
    };
    // One that's `none` does nothing.
    const auto only = [](Maybe<TransformOperation> operation)
    {
      return Maybe<TransformOperations>(operation ? TransformOperations {krys::move(*operation)}
                                                  : TransformOperations {});
    };
    add(css::PropertyId::Translate, AnimatedProperty::Translate,
        [&](const css::ComputedStyle &style)
        {
          return only(css::ToPlatform<css::computed::Translate> {}(style.Translate(), referenceSize,
                                                                   style.UsedZoomForLength()));
        });
    add(css::PropertyId::Rotate, AnimatedProperty::Rotate, [&](const css::ComputedStyle &style)
        { return only(css::ToPlatform<css::computed::Rotate> {}(style.Rotate(), referenceSize)); });
    add(css::PropertyId::Scale, AnimatedProperty::Scale, [&](const css::ComputedStyle &style)
        { return only(css::ToPlatform<css::computed::Scale> {}(style.Scale(), referenceSize)); });
    add(css::PropertyId::Transform, AnimatedProperty::Transform,
        [&](const css::ComputedStyle &style)
        {
          return Maybe<TransformOperations>(css::ToPlatform<css::computed::Transform> {}(
            style.Transform(), referenceSize, style.UsedZoomForLength()));
        });
    add(css::PropertyId::Opacity, AnimatedProperty::Opacity,
        [](const css::ComputedStyle &style) { return Maybe<float>(style.Opacity().Value.Value); });
    const auto filtersOf = [](const css::computed::Filter &filter, const css::ComputedStyle &style)
    {
      return filter.HasFilterThatRequiresRepaintForCurrentColorChange()
               ? Maybe<List<krys::FilterFunction>> {}
               : css::ToFilterFunctions(filter, style);
    };
    add(css::PropertyId::Filter, AnimatedProperty::Filter,
        [&](const css::ComputedStyle &style) { return filtersOf(style.Filter(), style); });
    add(css::PropertyId::BackdropFilter, AnimatedProperty::BackdropFilter,
        [&](const css::ComputedStyle &style) { return filtersOf(style.BackdropFilter(), style); });
    return lists;
  }
}
