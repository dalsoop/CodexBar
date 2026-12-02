This file is written in English only.

# CodexBar for Windows

The Windows desktop is the Linux Qt desktop (`Integrations/Linux`) built with
MSVC: the same windows, tray menu, Quick View, hub accounts and settings. Like
on Linux, the desktop does no provider fetching itself. The Swift `codexbar` CLI
is not built for Windows, so the desktop runs the **Linux CLI inside WSL** and
reads its JSON output.

## Requirements

- Windows 10 or 11 (x86_64) with [WSL](https://learn.microsoft.com/windows/wsl/install)
  and a glibc distribution such as Ubuntu 24.04 (`wsl --install -d Ubuntu-24.04`).
- The CodexBar Linux CLI installed inside that distribution, and the provider
  CLIs (`codex`, `claude`) signed in inside WSL. Provider credentials live in
  WSL, not in Windows.
- Windows Terminal is optional; sign-in falls back to a plain console window.

## Install

1. Inside WSL, install the Linux CLI from the same release (the gujo
   prerelease `gujo-v<version>-<build>` or a CI artifact). Verify the checksum
   before extracting:

   ```sh
   cli=CodexBarCLI-v<version>-linux-x86_64.tar.gz
   sha256sum -c "$cli.sha256"
   cli_dir="$HOME/.local/lib/codexbar-cli"
   mkdir -p "$cli_dir" "$HOME/.local/bin"
   tar -xzf "$cli" -C "$cli_dir"
   ln -sfn "$cli_dir/codexbar" "$HOME/.local/bin/codexbar"
   "$HOME/.local/bin/codexbar" --version
   ```

   Ubuntu's `~/.profile` puts `~/.local/bin` on `PATH` when it exists, which is
   how the desktop finds `codexbar` by name.

2. On Windows, verify and unzip `CodexBarDesktop-v<version>-windows-x86_64.zip`
   (PowerShell):

   ```powershell
   (Get-FileHash .\CodexBarDesktop-v<version>-windows-x86_64.zip -Algorithm SHA256).Hash
   # Compare with the first field of the .sha256 file, then:
   Expand-Archive .\CodexBarDesktop-v<version>-windows-x86_64.zip "$env:LOCALAPPDATA\Programs"
   ```

3. Run `CodexBar.exe` from the extracted folder. It needs no installer; the
   folder carries the Qt and MSVC runtime DLLs. Use Settings → Enable start at
   login to start it in the background at sign-in.

To upgrade, quit CodexBar from the tray menu, replace the folder, and start it
again. To uninstall, disable start at login, quit, and delete the folder and
`%LOCALAPPDATA%\codexbar\windows.json`.

## How the CLI is run

Every CLI call becomes a hidden `wsl.exe` process (no console window flashes):

```text
wsl.exe [--distribution <wslDistro>] --exec /bin/sh -lc 'exec "$0" "$@"' codexbar <arguments>
wsl.exe [--distribution <wslDistro>] --exec /absolute/path/to/codexbar <arguments>
```

A bare name such as the default `codexbar` goes through a login shell so that
`PATH` from `~/.profile` applies; an executable containing `/` runs directly.
Arguments are passed as separate argv entries, never joined into a shell string.

Settings live in `%LOCALAPPDATA%\codexbar\windows.json` (Qt's generic config
location). Besides the Linux settings, Windows adds one key:

| Key | Default | Meaning |
| --- | --- | --- |
| `executable` | `codexbar` | The CLI path or name **inside WSL** |
| `wslDistro` | empty | WSL distribution to use; empty means the default distribution |

Change them while CodexBar runs, from a terminal in the app folder:

```powershell
.\CodexBar.exe --configure '{"wslDistro":"Ubuntu-24.04","executable":"/home/me/.local/bin/codexbar"}'
```

`--cli <path>` overrides `executable` for a new instance, as on Linux.

## Platform differences from Linux

- Notifications are tray balloons (`QSystemTrayIcon::showMessage`), so they need
  the tray icon enabled.
- Start at login is the `CodexBar` value under
  `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`
  (`"<path>\CodexBar.exe" --background`).
- Sign in and Sign out open `wt.exe wsl.exe … codex login` (or `claude auth
  login`), falling back to a new `wsl.exe` console. The window waits for Enter
  so you can read the result.
- Local IPC (`--snapshot`, `--refresh`, `--configure`, `--quit`) uses a per-user
  named pipe instead of a Unix socket.
- "Follow Omarchy theme colors" has no effect.

## Build

The CI workflow `.github/workflows/release-windows-desktop.yml` is the reference
build. With Qt 6.8 for MSVC 2022 (Base, Declarative, SVG) and a Visual Studio
developer prompt, from the repository root:

```powershell
mkdir .local\windows-build; cd .local\windows-build
qmake ..\..\Integrations\Linux\codexbar-linux.pro CONFIG-=debug_and_release CONFIG+=release DESTDIR=out
nmake
windeployqt --release --qmldir ..\..\Integrations\Linux\qml out\CodexBar.exe
```

Pull requests that touch the desktop upload the zip as the artifact
`payload-desktop-windows-x86_64`. Pushing a `gujo-linux-v<version>-<build>` tag
attaches it to the matching gujo prerelease with the Linux assets.
