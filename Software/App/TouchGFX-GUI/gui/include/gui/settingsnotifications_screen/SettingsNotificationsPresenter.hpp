#ifndef SETTINGSNOTIFICATIONSPRESENTER_HPP
#define SETTINGSNOTIFICATIONSPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class SettingsNotificationsView;

class SettingsNotificationsPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    SettingsNotificationsPresenter(SettingsNotificationsView& v);

    virtual void activate();
    virtual void deactivate();

    virtual ~SettingsNotificationsPresenter() {}

    virtual void onIdleTimeout() override { model->application().gotoHomeScreenNoTransition(); }

    virtual void onLocalSettings(const WatchSettingsLocal &sett) override;
    virtual void onNotificationRules(const std::shared_ptr<const WatchNotificationRules> &rules) override;

    void setMode(const std::string &app, NotificationMode mode) { model->notificationRuleSet(app, mode); }
    void setOthersMode(NotificationMode mode) { model->notificationRuleSetOthers(mode); }

    /// Whether a wrist tilt lights the screen during quiet hours.
    void setQuietLiftToWake(bool on);

    /// Open the quiet hours schedule (SettingsSleep in its quiet hours role).
    void openQuietHours();

private:
    SettingsNotificationsPresenter();

    SettingsNotificationsView& view;
};

#endif // SETTINGSNOTIFICATIONSPRESENTER_HPP
