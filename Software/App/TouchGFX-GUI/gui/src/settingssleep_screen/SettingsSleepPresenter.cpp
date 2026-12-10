#include <gui/settingssleep_screen/SettingsSleepView.hpp>
#include <gui/settingssleep_screen/SettingsSleepPresenter.hpp>

SettingsSleepPresenter::SettingsSleepPresenter(SettingsSleepView& v)
    : view(v)
{

}

void SettingsSleepPresenter::activate()
{
    // Set current menu position
    view.setPositionId(model->getPosMenuSleep());

    // Reset idle timer
    model->resetIdleTimer();

    view.setQuiet(model->isScheduleEditQuiet());
    onLocalSettings(model->getLocalSettings());
}

void SettingsSleepPresenter::deactivate()
{
    model->setPosMenuSleep(view.getPositionId());
}

void SettingsSleepPresenter::onLocalSettings(const WatchSettingsLocal &sett)
{
    const WatchSettingsLocal::Sleep &s = model->isScheduleEditQuiet() ? sett.quiet : sett.sleep;
    view.setSchedule(s.schedule);
    view.setWindows(s, sett.clock.format == WatchSettingsLocal::Clock::FMT_12H);
}

void SettingsSleepPresenter::saveSchedule(bool on)
{
    WatchSettingsLocal sett = model->getLocalSettings();
    (model->isScheduleEditQuiet() ? sett.quiet : sett.sleep).schedule = on;
    model->saveLocalSettings(sett);
}
