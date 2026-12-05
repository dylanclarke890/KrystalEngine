#include "Krystal.Web/Html/CustomElements/CustomElementRegistry.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Html/CustomElementTestUtils.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSStyleProperties.hpp"
#include "Krystal.Web/Dom/Events/Event.hpp"
#include "Krystal.Web/Dom/Events/EventListener.hpp"
#include "Krystal.Web/Dom/Nodes/Algorithms/ElementAlgorithms.hpp"
#include "Krystal.Web/Dom/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/Dom/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/Html/CustomElements/CustomElement.hpp"
#include "Krystal.Web/Html/CustomElements/CustomElementReactionQueue.hpp"
#include "Krystal.Web/Html/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLMaybeFormAssociatedCustomElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLUnknownElement.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Html/Parser/DocumentParser.hpp"
#include "Krystal.Web/Page/Frame.hpp"

namespace krys::web::html::tests
{
  TEST_CASE_METHOD(CustomElementFixture, "CustomElementRegistry defines elements",
                   "[HTML][CustomElement][html:valid-custom-element-name]"
                   "[html:dom-customelementregistry-define][html:dom-customelementregistry-get]"
                   "[html:dom-customelementregistry-getname][html:dom-customelementregistry-whendefined]")
  {
    SECTION("names must be valid custom element names")
    {
      auto factory = [](HTMLElement &)
      {
        return UniquePtr<CustomElement> {};
      };
      CHECK(Registry().Define(u8"div", factory).HasException());
      CHECK(Registry().Define(u8"Upper-case", factory).HasException());
      CHECK(Registry().Define(u8"font-face", factory).HasException());
      CHECK_FALSE(Registry().Define(u8"x-a", factory).HasException());
    }

    SECTION("a name is defined once")
    {
      Define(u8"x-a");
      auto again = Registry().Define(u8"x-a", [](HTMLElement &) { return UniquePtr<CustomElement> {}; });
      REQUIRE(again.HasException());
      CHECK(again.GetException().Code() == ExceptionCode::NotSupportedError);
    }

    SECTION("get and getName")
    {
      CHECK(Registry().Get(u8"x-a") == nullptr);
      Define(u8"x-a");
      auto *definition = Registry().Get(u8"x-a");
      REQUIRE(definition);
      CHECK(Registry().GetName(*definition) == u8"x-a");
      auto other = CustomElementRegistry::CreateScoped();
      CHECK(other->GetName(*definition) == null);
    }

    SECTION("whenDefined calls back in a microtask once the name is defined")
    {
      int32 calls = 0;
      REQUIRE_FALSE(
        Registry().WhenDefined(u8"x-a", [&](CustomElementInterface &) { ++calls; }).HasException());
      CHECK(Registry().WhenDefined(u8"nohyphen", [&](CustomElementInterface &) {}).HasException());
      Define(u8"x-a");
      CHECK(calls == 0);
      EventLoop::Current().PerformMicrotaskCheckpoint();
      CHECK(calls == 1);

      REQUIRE_FALSE(
        Registry().WhenDefined(u8"x-a", [&](CustomElementInterface &) { ++calls; }).HasException());
      EventLoop::Current().PerformMicrotaskCheckpoint();
      CHECK(calls == 2);
    }
  }

  TEST_CASE_METHOD(
    CustomElementFixture, "Custom elements are created by the parser and createElement",
    "[HTML][CustomElement][dom:concept-create-element][dom:concept-element-custom-element-definition]"
    "[html:look-up-a-custom-element-definition]")
  {
    Define(u8"x-widget", {u8"value"});

    SECTION("the parser constructs them synchronously, then sets their attributes and inserts them")
    {
      Parse(u8"<x-widget id=a value=1 other=2></x-widget>");
      auto &element = ById(u8"a");
      CHECK(Is<HTMLMaybeFormAssociatedCustomElement>(element));
      CHECK(element.IsDefinedCustomElement());
      CHECK(element.GetCustomElement() != nullptr);
      CHECK(element.Matches(u8":defined").ReleaseValue());
      CHECK(TakeCalls() == Log {u8"constructed", u8"attribute value null 1", u8"connected a"});
    }

    SECTION("createElement constructs them synchronously; connecting them calls back before the call returns")
    {
      auto element = Create(u8"x-widget");
      CHECK(element->IsDefinedCustomElement());
      CHECK(TakeCalls() == Log {u8"constructed"});

      (void)element->SetAttribute(u8"id", u8"b");
      (void)element->SetAttribute(u8"value", u8"3");
      CHECK(TakeCalls() == Log {u8"attribute value null 3"});

      REQUIRE_FALSE(Body().AppendChild(*element).HasException());
      CHECK(TakeCalls() == Log {u8"connected b"});

      REQUIRE_FALSE(Body().RemoveChild(*element).HasException());
      CHECK(TakeCalls() == Log {u8"disconnected b"});
    }

    SECTION("cloning upgrades the clone")
    {
      Parse(u8"<x-widget id=a value=1></x-widget>");
      (void)TakeCalls();
      auto clone = ById(u8"a").CloneNode(false);
      REQUIRE_FALSE(clone.HasException());
      auto &cloned = Downcast<Element>(*clone.Value());
      CHECK(cloned.IsDefinedCustomElement());
      CHECK(TakeCalls() == Log {u8"constructed", u8"attribute value null 1"});
    }

    SECTION("elements of other names aren't custom")
    {
      Parse(u8"<x-other id=a></x-other><div id=b></div>");
      CHECK(ById(u8"a").IsCustomElementUpgradeCandidate());
      CHECK_FALSE(ById(u8"a").Matches(u8":defined").ReleaseValue());
      CHECK(ById(u8"b").GetCustomElementState() == dom::CustomElementState::Uncustomized);
      CHECK(TakeCalls().empty());
    }
  }

  TEST_CASE_METHOD(CustomElementFixture, "Custom elements are upgraded when they're defined late",
                   "[HTML][CustomElement][html:upgrade-particular-elements-within-a-document]"
                   "[html:dom-customelementregistry-upgrade][html:concept-upgrade-an-element]"
                   "[html:concept-try-upgrade][html:enqueue-a-custom-element-upgrade-reaction]")
  {
    SECTION("defining a name upgrades the document's elements in tree order")
    {
      Parse(u8"<x-late id=a value=1><x-late id=b></x-late></x-late><div><x-late id=c></x-late></div>");
      Ref<Element> first = ShareRef(ById(u8"a"));
      CHECK(first->IsCustomElementUpgradeCandidate());
      CHECK_FALSE(first->Matches(u8":defined").ReleaseValue());

      Define(u8"x-late", {u8"value"});
      CHECK(TakeCalls()
            == Log {u8"constructed", u8"attribute value null 1", u8"connected a", u8"constructed",
                    u8"connected b", u8"constructed", u8"connected c"});
      CHECK(&ById(u8"a") == first.get());
      CHECK(first->IsDefinedCustomElement());
      CHECK(first->Matches(u8":defined").ReleaseValue());
    }

    SECTION("an element that isn't connected upgrades when it's inserted")
    {
      auto element = Create(u8"x-late");
      Define(u8"x-late");
      CHECK(element->IsCustomElementUpgradeCandidate());
      CHECK(TakeCalls().empty());

      REQUIRE_FALSE(Body().AppendChild(*element).HasException());
      CHECK(element->IsDefinedCustomElement());
      CHECK(TakeCalls() == Log {u8"constructed", u8"connected "});
    }

    SECTION("upgrade() upgrades a tree that isn't connected")
    {
      auto element = Create(u8"x-late");
      Define(u8"x-late");
      Registry().Upgrade(*element);
      CHECK(element->IsDefinedCustomElement());
      CHECK(TakeCalls() == Log {u8"constructed"});
    }

    SECTION("upgrade() only upgrades the elements of its own registry")
    {
      auto element = Create(u8"x-late");
      Define(u8"x-late");
      auto scoped = CustomElementRegistry::CreateScoped();
      scoped->Upgrade(*element);
      CHECK(element->IsCustomElementUpgradeCandidate());
      CHECK(TakeCalls().empty());
    }
  }

  TEST_CASE_METHOD(CustomElementFixture, "Custom elements fail when their factory gives no behaviour",
                   "[HTML][CustomElement][dom:concept-create-element][html:concept-upgrade-an-element]")
  {
    REQUIRE_FALSE(Registry()
                    .Define(u8"x-broken", [](HTMLElement &) { return UniquePtr<CustomElement> {}; })
                    .HasException());

    SECTION("created synchronously, they're unknown elements")
    {
      auto element = Create(u8"x-broken");
      CHECK(Is<HTMLUnknownElement>(element));
      CHECK(element->GetCustomElementState() == dom::CustomElementState::Failed);
      CHECK(element->LocalName() == u8"x-broken");
      CHECK_FALSE(element->Matches(u8":defined").ReleaseValue());
    }

    SECTION("upgraded, they fail")
    {
      auto registry = CustomElementRegistry::CreateScoped();
      auto element = Document->CreateElement(
        u8"x-broken", dom::ElementCreationOptions {.CustomElementRegistry = registry.get()});
      REQUIRE_FALSE(element.HasException());
      CHECK(element.Value()->IsCustomElementUpgradeCandidate());
      REQUIRE_FALSE(registry->Define(u8"x-broken", [](HTMLElement &) { return UniquePtr<CustomElement> {}; })
                      .HasException());
      registry->Upgrade(*element.Value());
      CHECK(element.Value()->GetCustomElementState() == dom::CustomElementState::Failed);
    }
  }

  TEST_CASE_METHOD(CustomElementFixture, "Custom element callbacks",
                   "[HTML][CustomElement][dom:handle-attribute-changes]"
                   "[html:enqueue-a-custom-element-callback-reaction]"
                   "[html:enqueue-an-element-on-the-appropriate-element-queue]"
                   "[html:invoke-custom-element-reactions][html:cereactions]"
                   "[html:concept-custom-element-reaction]")
  {
    Define(u8"x-widget", {u8"value", u8"style"});
    Parse(u8"<div id=parent><x-widget id=a></x-widget><p id=p></p></div>");
    (void)TakeCalls();
    auto &element = ById(u8"a");

    SECTION("only observed attributes are reported")
    {
      (void)element.SetAttribute(u8"value", u8"1");
      (void)element.SetAttribute(u8"title", u8"2");
      element.RemoveAttribute(u8"value");
      CHECK(TakeCalls() == Log {u8"attribute value null 1", u8"attribute value 1 null"});
    }

    SECTION("changes to the inline style through its CSSOM view are reported")
    {
      REQUIRE_FALSE(
        Downcast<HTMLElement>(element).Style().SetProperty(u8"color", u8"red", u8"").HasException());
      CHECK(TakeCalls() == Log {u8"attribute style null color: red;"});
    }

    SECTION("removing an ancestor disconnects the element")
    {
      REQUIRE_FALSE(Body().RemoveChild(ById(u8"parent")).HasException());
      CHECK(TakeCalls() == Log {u8"disconnected a"});
    }

    SECTION("moveBefore keeps it connected")
    {
      REQUIRE_FALSE(ById(u8"parent").MoveBefore(element, nullptr).HasException());
      CHECK(TakeCalls() == Log {u8"moved a"});
    }

    SECTION("adopting it into another document")
    {
      auto other = CreateRef<HTMLDocument>();
      REQUIRE_FALSE(other->AdoptNode(element).HasException());
      CHECK(TakeCalls() == Log {u8"disconnected a", u8"adopted a"});
    }

    SECTION("a callback's own changes call back before the methods it calls return")
    {
      Calls.clear();

      struct Reenter : EventListenerCallback
      {
        Element *Target {nullptr};
        Log *Calls {nullptr};

        void HandleEvent(Event &) noexcept override
        {
          (void)Target->SetAttribute(u8"value", u8"from-listener");
          Calls->emplace_back(u8"returned");
        }
      };

      auto listener = CreateRef<Reenter>();
      listener->Target = &element;
      listener->Calls = &Calls;
      element.AddEventListener(u8"custom", listener, false);
      auto event = CreateRef<Event>(u8"custom");
      (void)element.DispatchEvent(*event);
      CHECK(TakeCalls() == Log {u8"attribute value null from-listener", u8"returned"});
    }

    SECTION("changes made outside a reaction scope call back at the next microtask checkpoint")
    {
      dom::ElementAlgorithms::SetAttributeValue(element, u8"value", u8"1");
      CHECK(Calls.empty());
      EventLoop::Current().PerformMicrotaskCheckpoint();
      CHECK(TakeCalls() == Log {u8"attribute value null 1"});
    }

    SECTION("a reaction scope defers callbacks until it ends")
    {
      {
        CEReactionsScope scope;
        (void)element.SetAttribute(u8"value", u8"1");
        REQUIRE_FALSE(Body().RemoveChild(ById(u8"parent")).HasException());
        CHECK(Calls.empty());
      }
      CHECK(TakeCalls() == Log {u8"attribute value null 1", u8"disconnected a"});
    }
  }

  TEST_CASE_METHOD(CustomElementFixture, "Custom element definitions can disable shadow roots",
                   "[HTML][CustomElement][dom:concept-attach-a-shadow-root][html:concept-upgrade-an-element]")
  {
    REQUIRE_FALSE(Registry()
                    .Define(u8"x-closed", [this](HTMLElement &element)
                            { return CreateUnique<LoggingElement>(element, Calls); }, {.DisableShadow = true})
                    .HasException());
    auto element = Create(u8"x-closed");
    auto shadow = element->AttachShadow({});
    REQUIRE(shadow.HasException());
    CHECK(shadow.GetException().Code() == ExceptionCode::NotSupportedError);

    SECTION("an element with a shadow root fails to upgrade")
    {
      auto registry = CustomElementRegistry::CreateScoped();
      auto candidate = Document->CreateElement(
        u8"x-closed", dom::ElementCreationOptions {.CustomElementRegistry = registry.get()});
      REQUIRE_FALSE(candidate.HasException());
      REQUIRE_FALSE(candidate.Value()->AttachShadow({}).HasException());
      REQUIRE_FALSE(registry
                      ->Define(u8"x-closed", [this](HTMLElement &element)
                               { return CreateUnique<LoggingElement>(element, Calls); },
                               {.DisableShadow = true})
                      .HasException());
      registry->Upgrade(*candidate.Value());
      CHECK(candidate.Value()->GetCustomElementState() == dom::CustomElementState::Failed);
    }
  }

  TEST_CASE_METHOD(CustomElementFixture, "Scoped custom element registries",
                   "[HTML][CustomElement][html:dom-customelementregistry]"
                   "[html:look-up-a-custom-element-registry][html:dom-customelementregistry-initialize]")
  {
    auto scoped = CustomElementRegistry::CreateScoped();
    REQUIRE_FALSE(scoped
                    ->Define(u8"x-scoped", [this](HTMLElement &element)
                             { return CreateUnique<LoggingElement>(element, Calls); })
                    .HasException());

    auto inScope = Document->CreateElement(
      u8"x-scoped", dom::ElementCreationOptions {.CustomElementRegistry = scoped.get()});
    REQUIRE_FALSE(inScope.HasException());
    CHECK(inScope.Value()->IsDefinedCustomElement());

    auto global = Create(u8"x-scoped");
    CHECK(global->IsCustomElementUpgradeCandidate());

    SECTION("initialize() sets only the registries that are null, and a global registry only in its document")
    {
      auto initializeDocument = Registry().Initialize(*Document);
      REQUIRE(initializeDocument.HasException());
      CHECK(initializeDocument.GetException().Code() == ExceptionCode::NotSupportedError);

      REQUIRE_FALSE(scoped->Initialize(*global).HasException());
      CHECK(global->CustomElementRegistry() == &Registry());
      CHECK(global->IsCustomElementUpgradeCandidate());
    }

    SECTION("a definition added later upgrades the scope's connected elements")
    {
      auto later = Document->CreateElement(
        u8"x-later", dom::ElementCreationOptions {.CustomElementRegistry = scoped.get()});
      REQUIRE_FALSE(later.HasException());
      REQUIRE_FALSE(Body().AppendChild(*later.Value()).HasException());
      (void)TakeCalls();
      REQUIRE_FALSE(scoped
                      ->Define(u8"x-later", [this](HTMLElement &element)
                               { return CreateUnique<LoggingElement>(element, Calls); })
                      .HasException());
      CHECK(later.Value()->IsDefinedCustomElement());
      CHECK(TakeCalls() == Log {u8"constructed", u8"connected "});
    }
  }

  TEST_CASE_METHOD(
    CustomElementFixture,
    "Keep custom element registry null: a parsed customelementregistry attribute keeps a null "
    "registry null",
    "[HTML][CustomElement][dom:element-keep-custom-element-registry-null][dom:concept-node-clone]"
    "[dom:clone-a-single-node][dom:concept-node-adopt][html:dom-customelementregistry-initialize]")
  {
    Parse(u8"<div id=kept customelementregistry><p id=inner></p></div><div id=plain></div>");
    auto &kept = ById(u8"kept");
    CHECK(kept.CustomElementRegistry() == nullptr);
    CHECK(kept.KeepCustomElementRegistryNull());
    CHECK_FALSE(ById(u8"plain").KeepCustomElementRegistryNull());

    SECTION("cloning keeps it, and its children aren't given the fallback registry")
    {
      auto scoped = CustomElementRegistry::CreateScoped();
      auto copy = Document->ImportNode(kept, dom::ImportNodeOptions {.CustomElementRegistry = scoped.get()});
      REQUIRE_FALSE(copy.HasException());
      auto &keptCopy = Downcast<web::Element>(*copy.Value());
      CHECK(keptCopy.CustomElementRegistry() == nullptr);
      CHECK(keptCopy.KeepCustomElementRegistryNull());
      REQUIRE(keptCopy.FirstElementChild());
      CHECK(keptCopy.FirstElementChild()->CustomElementRegistry() == nullptr);
    }

    SECTION("adopting keeps it null, where another element is given the document's registry")
    {
      auto other = CreateRef<HTMLDocument>();
      auto otherRegistry = CustomElementRegistry::Create(*other);
      other->SetCustomElementRegistry(RefPtr<CustomElementRegistry>(otherRegistry));
      auto plain = Document->CreateElement(u8"div", dom::ElementCreationOptions {}).ReleaseValue();
      plain->SetCustomElementRegistry(nullptr);

      // Adopting removes it from its parent, so what it returns is what keeps it alive.
      auto adopted = other->AdoptNode(kept);
      REQUIRE_FALSE(adopted.HasException());
      REQUIRE_FALSE(other->AdoptNode(*plain).HasException());
      CHECK(Downcast<web::Element>(*adopted.Value()).CustomElementRegistry() == nullptr);
      CHECK(plain->CustomElementRegistry() == otherRegistry.get());
    }

    SECTION("initialize() gives it a registry, and stops keeping it null")
    {
      auto scoped = CustomElementRegistry::CreateScoped();
      REQUIRE_FALSE(scoped->Initialize(kept).HasException());
      CHECK(kept.CustomElementRegistry() == scoped.get());
      CHECK_FALSE(kept.KeepCustomElementRegistryNull());
    }
  }

  TEST_CASE_METHOD(CustomElementFixture,
                   "Serializing: an element whose registry isn't the one it would inherit gets a "
                   "customelementregistry attribute",
                   "[HTML][CustomElement][html:serialising-html-fragments]"
                   "[html:get-the-inherited-custom-element-registry]")
  {
    Parse(u8"<div id=kept customelementregistry></div>");
    auto &kept = ById(u8"kept");

    // While it has the attribute, the attribute is enough.
    CHECK(Body().InnerHTML().Value() == u8"<div id=\"kept\" customelementregistry=\"\"></div>");

    // Without it, its null registry differs from the document's, and is kept by one.
    kept.RemoveAttribute(u8"customelementregistry");
    CHECK(Body().InnerHTML().Value() == u8"<div id=\"kept\" customelementregistry=\"\"></div>");

    // An element with a scoped registry gets one; one with the document's doesn't.
    auto scoped = CustomElementRegistry::CreateScoped();
    auto inScope =
      Document->CreateElement(u8"span", dom::ElementCreationOptions {.CustomElementRegistry = scoped.get()});
    REQUIRE_FALSE(Body().AppendChild(*inScope.Value()).HasException());
    REQUIRE_FALSE(Body().AppendChild(*Document->CreateElement(u8"b").ReleaseValue()).HasException());
    CHECK(Body().InnerHTML().Value()
          == u8"<div id=\"kept\" customelementregistry=\"\"></div><span "
             u8"customelementregistry=\"\"></span><b></b>");
  }
}
