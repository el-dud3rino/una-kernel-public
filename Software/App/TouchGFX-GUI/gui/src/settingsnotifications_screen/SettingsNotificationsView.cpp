#include <gui/settingsnotifications_screen/SettingsNotificationsView.hpp>

#include <algorithm>
#include <cstdio>

// By relative path: the simulator does not carry Components/ on its include path.
#include "../../../../../Libs/Header/Components/Shared/NotificationAppLabel.hpp"

namespace
{

/// The order R1 steps through, loudest first.
constexpr NotificationMode kCycle[] = {
    NotificationMode::Default,
    NotificationMode::VibrateSound,
    NotificationMode::Vibrate,
    NotificationMode::Sound,
    NotificationMode::Display,
    NotificationMode::Silent,
    NotificationMode::Block,
};

constexpr uint16_t kTextSize = 32;

} // namespace

SettingsNotificationsView::SettingsNotificationsView()
{

}

void SettingsNotificationsView::setupScreen()
{
    SettingsNotificationsViewBase::setupScreen();

    menu.setTitle(T_TEXT_NOTIF_DOT_UC);     // "NOTIFICATIONS" is wider than the title

    menu.setNumberOfItems(ID_FIRST_APP);
    updateQuiet();
    updateQuietLift();
    updateOthers();
}

void SettingsNotificationsView::tearDownScreen()
{
    SettingsNotificationsViewBase::tearDownScreen();
}

void SettingsNotificationsView::setPositionId(uint16_t id)
{
    // Rows past the fixed ones exist only once the rules are in; until then
    // the position is kept and applied by setRules().
    mPosition = id;
    if (id < menu.getNumberOfItems()) {
        menu.selectItem(id);
    }
}

uint16_t SettingsNotificationsView::getPositionId()
{
    return menu.getSelectedItem();
}

void SettingsNotificationsView::setQuietHours(bool on, bool liftToWake)
{
    mQuiet = on;
    mQuietLift = liftToWake;
    updateQuiet();
    updateQuietLift();
}

void SettingsNotificationsView::setRules(const WatchNotificationRules &rules)
{
    mLoaded = true;
    mOthers = rules.defaultMode;

    // Newest first: the rules run oldest first.
    mCount = 0;
    for (auto it = rules.rules.rbegin(); it != rules.rules.rend() && mCount < kMaxApps; ++it) {
        if (it->app.empty()) {
            continue;
        }
        mRows[mCount].app = it->app;
        mRows[mCount].mode = it->mode;
        ++mCount;
    }

    menu.setNumberOfItems(static_cast<int16_t>(ID_FIRST_APP + mCount));
    updateOthers();
    for (uint16_t i = 0; i < mCount; ++i) {
        updateApp(i);
    }

    const uint16_t last = static_cast<uint16_t>(ID_FIRST_APP + mCount - 1);
    menu.selectItem(static_cast<int16_t>(std::min(mPosition, last)));
    menu.invalidate();
}

NotificationMode SettingsNotificationsView::nextMode(NotificationMode mode)
{
    constexpr size_t n = sizeof(kCycle) / sizeof(kCycle[0]);
    for (size_t i = 0; i < n; ++i) {
        if (kCycle[i] == mode) {
            return kCycle[(i + 1) % n];
        }
    }
    return kCycle[0];
}

const char *SettingsNotificationsView::modeLabel(NotificationMode mode)
{
    switch (mode) {
        case NotificationMode::Block:        return "Blocked";
        case NotificationMode::Silent:       return "Silent";
        case NotificationMode::Display:      return "Screen only";
        case NotificationMode::Vibrate:      return "Vibrate";
        case NotificationMode::Sound:        return "Sound";
        case NotificationMode::VibrateSound: return "Vibrate + sound";
        case NotificationMode::Default:
        default:                             return "Watch setting";
    }
}

void SettingsNotificationsView::updateItem(uint16_t id, const char *name, const char *tip, bool big)
{
    touchgfx::Unicode::UnicodeChar uName[kTextSize] {};
    touchgfx::Unicode::UnicodeChar uTip[kTextSize] {};
    touchgfx::Unicode::strncpy(uName, name, kTextSize - 1);
    touchgfx::Unicode::strncpy(uTip, tip, kTextSize - 1);

    MenuItemSelected *pS = menu.getSelectedItem(static_cast<int16_t>(id));
    MenuItemNotSelected *pN = menu.getNotSelectedItem(static_cast<int16_t>(id));
    if (pS == nullptr || pN == nullptr) {
        return;
    }

    pS->configTip(uName, uTip);
    if (!big) {
        pS->setMsgTypedTextId(T_TMP_SEMIBOLD_25);
    }
    pN->configTip(uName, uTip);
}

void SettingsNotificationsView::updateQuiet()
{
    updateItem(ID_QUIET, "Quiet hours", mQuiet ? "ON" : "OFF", false);
    menu.getNotSelectedItem(ID_QUIET)->setTipColor(
            mQuiet ? Gui::Config::Color::MENU_NOT_SELECTED_TIP_ON
                   : Gui::Config::Color::MENU_NOT_SELECTED_TIP_OFF);
    menu.invalidate();
}

void SettingsNotificationsView::updateQuietLift()
{
    // Whether a wrist tilt lights the screen during quiet hours.
    updateItem(ID_QUIET_LIFT, "Lift to wake", mQuietLift ? "ON in quiet hrs" : "OFF in quiet hrs", false);
    menu.getNotSelectedItem(ID_QUIET_LIFT)->setTipColor(
            mQuietLift ? Gui::Config::Color::MENU_NOT_SELECTED_TIP_ON
                       : Gui::Config::Color::MENU_NOT_SELECTED_TIP_OFF);
    menu.invalidate();
}

void SettingsNotificationsView::updateOthers()
{
    updateItem(ID_OTHERS, "Default", mLoaded ? modeLabel(mOthers) : "...", false);
    menu.invalidate();
}

void SettingsNotificationsView::updateApp(uint16_t row)
{
    if (row >= mCount) {
        return;
    }

    const Row &r = mRows[row];
    const std::string name = NotificationAppLabel::For(r.app, kTextSize - 1);

    char tip[kTextSize] {};
    if (r.mode == NotificationMode::Default) {
        // Follows the "Default" row, which shows what that comes to.
        std::snprintf(tip, sizeof(tip), "Default");
    } else {
        std::snprintf(tip, sizeof(tip), "%s", modeLabel(r.mode));
    }

    updateItem(static_cast<uint16_t>(ID_FIRST_APP + row), name.c_str(), tip, false);
}

void SettingsNotificationsView::handleKeyEvent(uint8_t key)
{
    if (key == Gui::Config::Button::L1) {
        menu.selectPrev();
    }

    if (key == Gui::Config::Button::L2) {
        menu.selectNext();
    }

    if (key == Gui::Config::Button::R1) {
        const uint16_t id = menu.getSelectedItem();

        if (id == ID_QUIET) {
            presenter->openQuietHours();
            application().gotoSettingsSleepScreenNoTransition();
        } else if (id == ID_QUIET_LIFT) {
            mQuietLift = !mQuietLift;
            presenter->setQuietLiftToWake(mQuietLift);
            updateQuietLift();
        } else if (id == ID_OTHERS) {
            if (mLoaded) {
                mOthers = nextMode(mOthers);
                presenter->setOthersMode(mOthers);
                updateOthers();
            }
        } else if (id >= ID_FIRST_APP && id < ID_FIRST_APP + mCount) {
            Row &r = mRows[id - ID_FIRST_APP];
            r.mode = nextMode(r.mode);
            presenter->setMode(r.app, r.mode);
            updateApp(static_cast<uint16_t>(id - ID_FIRST_APP));
            menu.invalidate();
        }
    }

    if (key == Gui::Config::Button::R2) {
        application().gotoSettingsScreenNoTransition();
    }
}
