#include <gui/settingsnotifications_screen/SettingsNotificationsView.hpp>
#include <gui/settingsnotifications_screen/SettingsNotificationsPresenter.hpp>

SettingsNotificationsPresenter::SettingsNotificationsPresenter(SettingsNotificationsView& v)
    : view(v)
{

}

void SettingsNotificationsPresenter::activate()
{
    model->resetIdleTimer();

    view.setPositionId(model->getPosMenuNotifications());
    onLocalSettings(model->getLocalSettings());

    // The app rows follow once the backend answers (onNotificationRules).
    model->notificationRulesRequest();
}

void SettingsNotificationsPresenter::deactivate()
{
    model->setPosMenuNotifications(view.getPositionId());
}

void SettingsNotificationsPresenter::onLocalSettings(const WatchSettingsLocal &sett)
{
    view.setQuietHours(sett.quiet.schedule, sett.quietLiftToWake);
}

void SettingsNotificationsPresenter::onNotificationRules(
        const std::shared_ptr<const WatchNotificationRules> &rules)
{
    view.setRules(*rules);
}

void SettingsNotificationsPresenter::setQuietLiftToWake(bool on)
{
    WatchSettingsLocal sett = model->getLocalSettings();
    sett.quietLiftToWake = on;
    model->saveLocalSettings(sett);
}

void SettingsNotificationsPresenter::openQuietHours()
{
    model->setScheduleEditQuiet(true);
    model->setPosMenuSleep(Gui::Config::Menu::Top::Settings::Backlight::Sleep::ID_DEFAULT);
}
