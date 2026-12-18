#ifndef SETTINGSNOTIFICATIONSVIEW_HPP
#define SETTINGSNOTIFICATIONSVIEW_HPP

#include <gui_generated/settingsnotifications_screen/SettingsNotificationsViewBase.hpp>
#include <gui/settingsnotifications_screen/SettingsNotificationsPresenter.hpp>

#include <array>
#include <string>

/**
 * @brief Settings > Notifications: quiet hours, then how phone notifications
 *        alert -- for apps with no rule of their own, then per app.
 *
 * The apps are the ones the watch has had a notification from, newest first.
 * R1 on an app (or on "Default") steps through the modes, and each
 * step is saved as it is made. R1 on "Quiet hours" opens its schedule; R1 on
 * "Lift to wake" switches whether a wrist tilt lights the screen in them.
 */
class SettingsNotificationsView : public SettingsNotificationsViewBase
{
public:
    SettingsNotificationsView();
    virtual ~SettingsNotificationsView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    void setPositionId(uint16_t id);
    uint16_t getPositionId();

    void setQuietHours(bool on, bool liftToWake);
    void setRules(const WatchNotificationRules &rules);

    enum Id : uint16_t {
        ID_QUIET = 0,
        ID_QUIET_LIFT,
        ID_OTHERS,
        ID_FIRST_APP,
    };

    static constexpr uint16_t kMaxApps = Menu::skMaxNumberOfItems - ID_FIRST_APP;

protected:
    struct Row {
        std::string app;
        NotificationMode mode = NotificationMode::Default;
    };

    bool mQuiet = false;
    bool mQuietLift = true;
    bool mLoaded = false;
    NotificationMode mOthers = NotificationMode::Default;
    std::array<Row, kMaxApps> mRows {};
    uint16_t mCount = 0;
    uint16_t mPosition = 0;

    void updateQuiet();
    void updateQuietLift();
    void updateOthers();
    void updateApp(uint16_t row);
    void updateItem(uint16_t id, const char *name, const char *tip, bool big);

    static NotificationMode nextMode(NotificationMode mode);
    static const char *modeLabel(NotificationMode mode);

    virtual void handleKeyEvent(uint8_t key) override;
};

#endif // SETTINGSNOTIFICATIONSVIEW_HPP
