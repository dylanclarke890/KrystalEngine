#include "catch2/catch_test_case_info.hpp"
#include "catch2/reporters/catch_reporter_event_listener.hpp"
#include "catch2/reporters/catch_reporter_registrars.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include <cstdio>
#include <cstdlib>

namespace krys::boo::tests
{
  namespace
  {
    /// @brief Fails the run if a test leaves `Settings::UsesBoxLayout` changed: pages share their settings,
    /// so the tests after it would all use the other engine.
    // FIXME: Goes with the setting.
    class BoxLayoutSettingListener final : public Catch::EventListenerBase
    {
    private:
      bool _initial {false};

    public:
      using EventListenerBase::EventListenerBase;

      void testCaseStarting(const Catch::TestCaseInfo &) override
      {
        _initial = web::Settings::Default().UsesBoxLayout;
      }

      void testCaseEnded(const Catch::TestCaseStats &stats) override
      {
        if (web::Settings::Default().UsesBoxLayout != _initial)
        {
          std::printf("LEFT Settings::UsesBoxLayout CHANGED: %s\n", stats.testInfo->name.c_str());
          std::fflush(stdout);
          std::_Exit(1);
        }
      }
    };
  }

  CATCH_REGISTER_LISTENER(BoxLayoutSettingListener)
}
