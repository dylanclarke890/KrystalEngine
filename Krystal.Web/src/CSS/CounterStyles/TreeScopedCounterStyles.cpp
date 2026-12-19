#include "Krystal.Web/CSS/CounterStyles/TreeScopedCounterStyles.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRegistry.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/TreeScopeRuleSets.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"

namespace krys::web::css
{
  Ref<CounterStyle> ResolvedCounterStyleFor(const Node &node, const CSSOMStringAtom &name) noexcept
  {
    for (const auto *shadowRoot = DynamicDowncast<ShadowRoot>(node.TreeScope().RootNode()); shadowRoot;)
    {
      auto *resolver = shadowRoot->TreeScopeStyle().ResolverIfExists();
      if (resolver && resolver->GetScopeType() == StyleResolver::ScopeType::ShadowTree)
      {
        auto &counterStyles = resolver->RuleSets().ShadowTreeCounterStyles();
        if (counterStyles.HasAuthorCounterStyle(name))
        {
          return counterStyles.ResolvedCounterStyle(name);
        }
      }
      auto *host = shadowRoot->Host();
      shadowRoot = host ? DynamicDowncast<ShadowRoot>(host->TreeScope().RootNode()) : nullptr;
    }
    return node.NodeDocument().TreeScopeStyle().GetCounterStyleRegistry().ResolvedCounterStyle(name);
  }
}
