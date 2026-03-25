# WKDocker

WKDocker is a small system-tray docking utility: a daemon manages per-window
tray icons (TrayItem objects) and a KWin script running inside the compositor
coordinates user actions (pick window, toggle, undock) with the daemon over
D-Bus.

This README covers building and running the project, the testing seams that
were added to improve unit testability, and developer notes about the
injection-friendly interfaces.

Table of contents
- Overview
- Build and run
- Tests
- Developer notes: interfaces and injection
- Examples
- CI and next steps

Overview
--------
Components
- `WKDockerApp` — user-level daemon that manages TrayItem objects and
  exposes a small D-Bus object consumed by the KWin script.
- KWin script — runs inside the compositor and forwards user actions to
  the daemon.

The implementation currently supports up to 10 docked windows.

Build and run
-------------
Prerequisites (Debian/Ubuntu example):

```sh
sudo apt update
sudo apt install build-essential cmake qt6-base-dev qt6-base-dev-tools \
  qt6-dbus-dev dbus-user-session make zip unzip
```

Build the KWin script (packaging)

```sh
cd kwin_script
# Build the packaged KWin script archive
make
# Install the script into a chosen prefix. Use DESTDIR when creating a staged
# filesystem for package builders. Example (staged install into ./stage):
# DESTDIR="$PWD/stage" make install PREFIX=/usr/local/wkdocker-test
# Installed files will land under $DESTDIR$PREFIX/share/kwin/scripts/WKDocker
make install PREFIX=/usr/local/wkdocker-test
# the resulting package is kwin_script/Docker.kwinscript
```

Uninstall notes
---------------

You can uninstall components individually or use the root helper.

Applet uninstall (requires the same build dir used for install):

```sh
# from repo root - assumes applet/build was used for cmake
make uninstall-applet BUILD_DIR=applet/build
# or, using cmake directly in the build dir
DESTDIR="$PWD/stage" cmake --build applet/build --target uninstall
```

KWin script uninstall:

```sh
make -C kwin_script uninstall PREFIX=/usr DESTDIR="$PWD/stage"
```

Root uninstall (delegates to both components):

```sh
make uninstall BUILD_DIR=applet/build PREFIX=/usr DESTDIR="$PWD/stage"
```

Build the daemon (out-of-source)

```sh
cd applet
# Configure with a chosen install prefix
mkdir -p build && cd build
cmake .. -DBUILD_TESTING=ON -DCMAKE_INSTALL_PREFIX=/usr/local/wkdocker-test
cmake --build . --parallel
ctest --test-dir . --output-on-failure -V
# Staged install example for package builders:
# rm -rf stage && DESTDIR="$PWD/stage" cmake --install .
sudo cmake --install .
```

Enable the KWin script in System Settings → Window Management → KWin
Scripts for runtime integration with KWin.

Note: After changing the pick shortcut in System Settings → WKDocker,
the KWin script must be reloaded for the new shortcut to take effect.
To reload: open the KWin Scripts dialog, disable and re-enable
WKDocker, or restart the KWin compositor (Alt+Shift+Esc).

Tests
-----
C++ unit tests use QtTest and are located under `applet/tests/`. The
KWin script logic has small JS unit tests under `kwin_script/tests` that
run under Node's test runner.

Typical commands to build and run tests from repository root:

```sh
# Configure and build the C++ tests
cmake -S applet -B applet/build -DBUILD_TESTING=ON
cmake --build applet/build --parallel
ctest --test-dir applet/build --output-on-failure -V

# Run the JS tests
node --test kwin_script/tests/*.test.js
```

Developer notes: interfaces and injection
----------------------------------------
To improve testability without changing runtime behavior, two small
interfaces were introduced. `DockerDaemon` accepts optional
`std::unique_ptr` instances for these interfaces in its constructor; if
null is supplied the daemon uses the default runtime implementations.

1) ShortcutInvokerInterface (`applet/shortcutinvoker.h`)
- Purpose: abstract the notification sent to KWin that the daemon has a
  command available. Previously the daemon did a direct QDBus call.
- Methods:
  - `bool isValid() const;`
  - `void invokeShortcut(const QString &name);`
- Default implementation: `applet/defaultshortcutinvoker.cpp` (uses
  QDBusInterface to call the KWin global accelerator service).

2) TrayItemFactoryInterface (`applet/trayitemfactory.h`)
- Purpose: factory that constructs `TrayItem` objects. Tests can inject
  a fake factory to avoid creating `QSystemTrayIcon` or other GUI
  resources.
- Methods:
  - `TrayItem *create(int slotIndex, const QString &windowName, const QString &windowTitle, ConfigSettings *configFile);`
- Default implementation: `applet/defaulttrayitemfactory.cpp` (constructs a
  real `TrayItem`).

TrayItem construction notes
--------------------------
The `TrayItem` constructor now accepts an optional boolean parameter
`createGui` (defaults to `true`):

```cpp
TrayItem(int slotNumber, QString windowName, QString windowTitle, ConfigSettings *configFile, bool createGui = true);
```

When `createGui` is `false` the `TrayItem` will not create `QMenu`/
`QAction` objects, will not call `show()`, and will not open file
dialogs. This allows tests to exercise TrayItem logic without creating
GUI objects (useful for headless CI). The default behavior stays the
same at runtime.

DockerDaemon::addNewWindow behavior with factories
-------------------------------------------------
If a `TrayItemFactory` returns `nullptr` (indicating it chose not to
create a GUI object), `DockerDaemon::addNewWindow` will:

- delete any temporary `ConfigSettings` created for that slot,
- still enqueue a `SetupAvailable` command so the KWin script sees that
  a setup is available for that slot,
- and will not register a `DockedWindow` for that slot.

This makes it straightforward for tests to inject a factory that avoids
GUI construction while keeping the daemon's command queue behavior
intact.

Examples
--------
Replace the `ShortcutInvoker` in a C++ test:

```cpp
struct RecordingInvoker : public ShortcutInvokerInterface {
    bool isValid() const override { return true; }
    void invokeShortcut(const QString &name) override { ++count; last = name; }
    int count{0};
    QString last;
};

auto invOwned = std::make_unique<RecordingInvoker>();
RecordingInvoker *invPtr = invOwned.get();
DockerDaemon daemon(nullptr, nullptr, std::move(invOwned));
daemon.updateConfiguration(0);
QCOMPARE(invPtr->count, 1);
QCOMPARE(invPtr->last, QStringLiteral("dockerCommandAvailable"));
```

Inject a fake `TrayItemFactory` that returns a lightweight `TrayItem`:

```cpp
struct FakeFactory : public TrayItemFactoryInterface {
    TrayItem *create(int slot, const QString &name, const QString &title, ConfigSettings *cfg) override {
        // return a TrayItem with createGui=false to avoid heavy GUI setup
        return new TrayItem(slot, name, title, cfg, false);
    }
};

auto factory = std::make_unique<FakeFactory>();
auto inv = std::make_unique<RecordingInvoker>();
DockerDaemon d(nullptr, std::move(factory), std::move(inv));
d.addNewWindow(2, QStringLiteral("testapp"), QStringLiteral("Test App"));
// ... assertions ...
// ensure cleanup if necessary: d.onClientClosed(2);
```

CI and next steps
-----------------
- A GitHub Actions workflow is present at `.github/workflows/ci.yml`.
  Pushing changes will trigger the workflow.
- Suggested follow-ups:
  - Move interface headers to an `include/` directory if you want to
    expose the core library to external code.
  - Add a `FakeTrayItem` implementation (no GUI) and convert tests to
    use it for fully headless CI runs.
  - Add tests for `DefaultShortcutInvoker` (requires mocking
    `QDBusInterface` or isolating the call).

If you want, I can prepare a tidy series of commits (one commit per
logical change) and open a pull request. Tell me the branch name and
commit message style you prefer and I will prepare and push the PR.
