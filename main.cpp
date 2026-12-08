#include "AppSession.h"
#include "MainWindow.h"
#include "PlatformUi.h"
#include "ProfileDialog.h"
#include "TutorialDialog.h"

#include <QApplication>
#include <QFont>
#include <QIcon>
#include <QTimer>
#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

#ifdef Q_OS_ANDROID
// Android не підіймає частоту до 120 Гц для застосунку, який сам про це не просить:
// просимо найвищу частоту оновлення для вікна активності.
static void requestHighRefreshRate()
{
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([] {
        QJniObject activity(QNativeInterface::QAndroidApplication::context());
        if (!activity.isValid())
            return;
        QJniObject window = activity.callObjectMethod("getWindow", "()Landroid/view/Window;");
        if (!window.isValid())
            return;
        QJniObject params = window.callObjectMethod("getAttributes",
                                                    "()Landroid/view/WindowManager$LayoutParams;");
        if (!params.isValid())
            return;
        params.setField<jfloat>("preferredRefreshRate", 120.0f);
        window.callMethod<void>("setAttributes", "(Landroid/view/WindowManager$LayoutParams;)V",
                                params.object());
    });
}
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ChoreQuest"));
    PlatformUi::installAndroidInputGuard(app); // Android: «Назад» у діалогах, розміри під палець

    const QIcon appIcon(QStringLiteral(":/images/logo.png"));
    if (appIcon.isNull())
        qWarning("ChoreQuest: logo not found in resources. Re-run CMake and rebuild the project.");
    app.setWindowIcon(appIcon);

#ifndef Q_OS_ANDROID
    // На Android лишаємо системний шрифт (Roboto): "Segoe UI" там немає.
    QFont font(QStringLiteral("Segoe UI"));
    font.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(font);
#else
    // Діалоги реєстрації/туторіалу йдуть до появи головного вікна: не виходимо, коли
    // закрилося «останнє» вікно. Повертаємо стандартну поведінку після show() нижче.
    app.setQuitOnLastWindowClosed(false);
#endif

#ifdef Q_OS_ANDROID
    requestHighRefreshRate();
#endif

    // AppSession сам завантажує збереження й застосовує тему (стилі з :/style.qss).
    AppSession session;

    // 1) Перший запуск: profile.json ще немає — екран вітання й створення профілю.
    //    Якщо його закрити без збереження, програма завершується.
    if (!session.hasProfile()) {
        ProfileDialog welcome(&session, ProfileDialog::Onboarding);
        if (welcome.exec() != QDialog::Accepted)
            return 0;
    }

    // 2) Туторіал показується один раз (tutorialCompleted у profile.json).
    if (!session.tutorialCompleted()) {
        TutorialDialog tutorial(&session);
        tutorial.exec();
    }

    MainWindow window(&session);
    PlatformUi::showMainWindow(&window); // Android: showFullScreen(), десктоп: show()
#ifdef Q_OS_ANDROID
    app.setQuitOnLastWindowClosed(true);
#endif

    // 3) Щоденна нагорода: після того, як головне вікно з'явилося.
    QTimer::singleShot(450, &window, [&window] { window.showDailyRewardIfAvailable(); });

    return app.exec();
}
