#pragma once

// Platform seams of the desktop app. Linux keeps its original behaviour (setsid process groups, D-Bus
// notifications, XDG autostart, xdg-terminal-exec sign-in, a private runtime socket). Windows runs the
// Linux CodexBar CLI inside WSL, routes notifications to the tray, and uses the HKCU Run key.

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringList>
#include <QVariantMap>

#ifdef Q_OS_WIN
#include <QSettings>
#include <qt_windows.h>
#else
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <csignal>
#include <unistd.h>
#endif

namespace platform {

#ifdef Q_OS_WIN
inline QString appName() { return QStringLiteral("CodexBar"); }
inline QString configFileName() { return QStringLiteral("windows.json"); }

// Windows-only settings: an optional WSL distribution for the CLI (empty means the default one).
inline void addDefaults(QVariantMap &settings) { settings.insert("wslDistro", QString()); }
inline bool validate(QVariantMap &settings, QString &error) {
    const auto distro = settings.value("wslDistro").toString().trimmed();
    if (!distro.isEmpty() && !QRegularExpression("^[A-Za-z0-9._-]{1,64}$").match(distro).hasMatch()) {
        error = "Enter a WSL distribution name such as Ubuntu, or leave it empty for the default."; return false;
    }
    settings["wslDistro"] = distro;
    return true;
}

// wsl.exe arguments that run `command` inside WSL. A bare CLI name is resolved through a login shell so
// that ~/.local/bin from ~/.profile is on PATH; a path runs directly. Arguments are passed as argv, never
// joined into a shell string.
inline QStringList wslArguments(const QStringList &command, const QString &distro) {
    QStringList arguments;
    if (!distro.isEmpty()) arguments << "--distribution" << distro;
    arguments << "--exec";
    if (!command.first().contains('/')) arguments << "/bin/sh" << "-lc" << "exec \"$0\" \"$@\"";
    return arguments + command;
}

inline void hideConsole(QProcess &process) {
    process.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *arguments) {
        arguments->flags |= CREATE_NO_WINDOW;
    });
}

inline void startCli(QProcess &process, const QStringList &command, const QVariantMap &settings) {
    hideConsole(process);
    process.start("wsl.exe", wslArguments(command, settings.value("wslDistro").toString()));
}

inline void stop(QProcess &process) {
    if (process.state() == QProcess::NotRunning) return;
    process.kill();
    process.waitForFinished(1000);
}

// No D-Bus on Windows: the caller shows the message from the tray icon instead.
inline bool notify(const QString &, const QString &) { return false; }

inline const char *runKey() { return "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"; }

inline bool launchAtLogin() {
    return QSettings(runKey(), QSettings::NativeFormat).contains("CodexBar");
}

inline bool setLaunchAtLogin(bool enabled) {
    QSettings run(runKey(), QSettings::NativeFormat);
    if (enabled)
        run.setValue("CodexBar", QString("\"%1\" --background").arg(QDir::toNativeSeparators(QCoreApplication::applicationFilePath())));
    else run.remove("CodexBar");
    run.sync();
    return run.status() == QSettings::NoError && launchAtLogin() == enabled;
}

// Opens Windows Terminal (or a plain console) running the provider CLI inside WSL. The provider and action
// are fixed words checked by the caller, so the shell line contains no user input.
inline bool openSignIn(const QString &provider, const QString &action, const QVariantMap &settings, QString &error) {
    const auto line = provider + (provider == "claude" ? " auth " : " ") + action +
        "; echo; printf 'Press Enter to close. '; read _";
    QStringList wsl;
    const auto distro = settings.value("wslDistro").toString();
    if (!distro.isEmpty()) wsl << "--distribution" << distro;
    wsl << "--exec" << "/bin/sh" << "-lc" << line;
    const auto terminal = QStandardPaths::findExecutable("wt.exe");
    if (!terminal.isEmpty() && QProcess::startDetached(terminal, QStringList{"wsl.exe"} + wsl)) return true;
    QProcess console;
    console.setProgram("wsl.exe");
    console.setArguments(wsl);
    console.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *arguments) {
        arguments->flags |= CREATE_NEW_CONSOLE;
    });
    if (console.startDetached()) return true;
    error = "Could not start WSL. Install WSL and the provider CLI inside it to manage sign-in.";
    return false;
}

// Client and server agree on a per-user pipe name; the lock lives in the per-user temporary folder.
inline bool runtimePaths(QString &socket, QString &lock) {
    auto user = qEnvironmentVariable("USERNAME");
    user.remove(QRegularExpression("[^A-Za-z0-9._-]"));
    socket = "codexbar-desktop-" + (user.isEmpty() ? QStringLiteral("user") : user);
    const auto directory = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + "/codexbar-desktop";
    if (!QDir().mkpath(directory)) return false;
    lock = directory + "/desktop.lock";
    return true;
}

// A GUI-subsystem binary has no console: attach to the caller's so that --version and client commands print.
inline void attachConsole() {
    const bool noOutput = !GetStdHandle(STD_OUTPUT_HANDLE), noError = !GetStdHandle(STD_ERROR_HANDLE);
    const bool attached = AttachConsole(ATTACH_PARENT_PROCESS);
    // Started from a terminal or with redirected output: print --help/--version and parser errors there. Without
    // this, Qt shows them in a message box for a GUI-subsystem executable, which blocks a terminal or script call
    // until someone clicks OK. A plain double-click (no console, no handles) keeps Qt's message box.
    if (attached || !noOutput || !noError) qputenv("QT_COMMAND_LINE_PARSER_NO_GUI_MESSAGE_BOXES", "1");
    if (!attached) return;
    FILE *stream = nullptr;
    if (noOutput) freopen_s(&stream, "CONOUT$", "w", stdout);
    if (noError) freopen_s(&stream, "CONOUT$", "w", stderr);
}
#else
inline QString appName() { return QStringLiteral("codexbar-linux"); }
inline QString configFileName() { return QStringLiteral("linux.json"); }
inline void addDefaults(QVariantMap &) {}
inline bool validate(QVariantMap &, QString &) { return true; }

inline void startCli(QProcess &process, const QStringList &command, const QVariantMap &) {
    process.setChildProcessModifier([] { ::setsid(); });
    process.start(command.first(), command.mid(1));
}

inline void stop(QProcess &process) {
    if (process.state() == QProcess::NotRunning) return;
    const auto pid = process.processId();
    if (pid > 0) ::kill(-pid, SIGKILL);
    process.kill();
    process.waitForFinished(1000);
}

inline bool notify(const QString &title, const QString &body) {
    auto message = QDBusMessage::createMethodCall("org.freedesktop.Notifications", "/org/freedesktop/Notifications",
        "org.freedesktop.Notifications", "Notify");
    message.setArguments({"CodexBar", uint(0), "codexbar", title, body, QStringList(), QVariantMap(), 8000});
    QDBusConnection::sessionBus().asyncCall(message);
    return true;
}

inline QString autostartPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/autostart/com.steipete.CodexBar.desktop";
}

inline bool launchAtLogin() {
    QFile file(autostartPath());
    if (!file.open(QIODevice::ReadOnly)) return false;
    return !QString::fromUtf8(file.readAll()).contains(QRegularExpression("(^|\n)Hidden\\s*=\\s*true(\n|$)"));
}

inline bool setLaunchAtLogin(bool enabled) {
    const auto path = autostartPath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QString executable = QCoreApplication::applicationFilePath();
    if (executable.contains('\n') || executable.contains('\r')) return false;
    executable.replace("%", "%%");
    for (const auto &character : {QString("\\"), QString("\""), QString("`"), QString("$")})
        executable.replace(character, "\\" + character);
    const auto content = QString("[Desktop Entry]\nType=Application\nName=CodexBar\nExec=\"%1\" --background\nIcon=codexbar\nTerminal=false\nHidden=%2\n")
        .arg(executable, enabled ? "false" : "true").toUtf8();
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size() && file.commit();
}

inline bool openSignIn(const QString &provider, const QString &action, const QVariantMap &, QString &error) {
    const auto terminal = QStandardPaths::findExecutable("xdg-terminal-exec");
    const auto cli = QStandardPaths::findExecutable(provider);
    if (terminal.isEmpty() || cli.isEmpty()) {
        error = "Install xdg-terminal-exec and the provider CLI to manage sign-in."; return false;
    }
    QStringList arguments{"--hold", "--", cli};
    if (provider == "claude") arguments.append("auth");
    arguments.append(action);
    if (!QProcess::startDetached(terminal, arguments)) { error = "Could not open the sign-in terminal."; return false; }
    return true;
}

inline bool runtimePaths(QString &socket, QString &lock) {
    QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtime.isEmpty()) runtime = QDir::tempPath() + "/codexbar-" + QString::number(getuid());
    runtime += "/codexbar-linux";
    if (!QDir().mkpath(runtime) || QFileInfo(runtime).ownerId() != getuid() || QFileInfo(runtime).isSymLink()) return false;
    QFile::setPermissions(runtime, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    socket = runtime + "/desktop.sock";
    lock = runtime + "/desktop.lock";
    return true;
}

inline void attachConsole() {}
#endif

} // namespace platform
