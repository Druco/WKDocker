# AGENTS.md
Guidance for coding agents working in `WKDocker`.

## Rule Sources
- No repository-specific Cursor rules were found in `.cursor/rules/`.
- No `.cursorrules` file was found.
- No GitHub Copilot instructions were found in `.github/copilot-instructions.md`.
- This file is therefore the primary agent guidance for the repo.

## Repository Shape
- `applet/` contains the Qt/KDE daemon binary `WKDockerApp`.
- `kwin_script/` contains the KWin JavaScript script package.
- The two components communicate over D-Bus using `org.andtru.wkdocker`.
- Several constants are duplicated across C++ and JavaScript and must stay aligned.
- There is no dedicated `tests/` directory, no `ctest` setup, and no lint config.

## Toolchain And Dependencies
- The daemon builds with CMake and C++17.
- `applet/CMakeLists.txt` requires Qt6 `Core`, `Widgets`, `Gui`, and `DBus`.
- `applet/CMakeLists.txt` also requires ECM and `KDEInstallDirs`.
- The KWin script packaging flow depends on `make`, `zip`, and `unzip`.
- The script only works on KDE/KWin.

## Build Commands
### Daemon (`applet/`)
- Configure: `cmake -S applet -B applet/build`
- Configure debug build: `cmake -S applet -B applet/build -DCMAKE_BUILD_TYPE=Debug`
- Build: `cmake --build applet/build`
- Parallel build: `cmake --build applet/build --parallel`
- Install: `cmake --install applet/build`
- README-documented install flow: `mkdir -p applet/build && cd applet/build && cmake .. && make && sudo make install`

### KWin Script (`kwin_script/`)
- Package script: `make -C kwin_script`
- Install packaged script: `sudo make -C kwin_script install`
- The package artifact is `kwin_script/Docker.kwinscript`.

### Full Local Build Pass
- Build daemon first: `cmake -S applet -B applet/build && cmake --build applet/build --parallel`
- Then package script: `make -C kwin_script`
- If install behavior changed, reinstall the affected component and re-enable or reload the KWin script manually in KDE settings.

## Lint, Format, And Static Analysis
- There is no in-repo lint command today.
- There is no configured formatter such as `.clang-format` or `.editorconfig`.
- There is no `clang-tidy`, `cpplint`, ESLint, or Prettier setup.
- Treat a successful build as the minimum validation bar.
- Keep formatting changes narrow and manual; do not reformat unrelated code.

## Test Commands
- There is no automated test suite checked into this repository right now.
- No CTest targets are registered in `applet/CMakeLists.txt`.
- No standalone test files were found for either the daemon or the KWin script.
- Current single-test command: not available, because no tests exist yet.
- If you add CTest coverage later, prefer: `ctest --test-dir applet/build --output-on-failure`
- Future single-test pattern if CTest is introduced: `ctest --test-dir applet/build -R <test_name> --output-on-failure`

## Recommended Verification After Changes
- For daemon-only changes, run `cmake --build applet/build --parallel`.
- For script-only changes, run `make -C kwin_script`.
- For cross-component protocol changes, run both commands.
- If behavior depends on KDE runtime integration, note that full validation is manual.
- If you cannot run KDE/KWin locally, say so explicitly in your handoff.

## Important Cross-File Contracts
- `applet/constants.h` and `kwin_script/WKDocker/contents/code/main.js` must agree on `NUM_SLOTS`, `ALREADY_DOCKED`, `SLOTS_FULL`, and `NOT_NORMAL_WINDOW`.
- `applet/dockerdaemon.h` command enum values must match the JavaScript command constants in `kwin_script/WKDocker/contents/code/main.js`.
- The D-Bus service name `org.andtru.wkdocker` appears in the daemon, the script, and `applet/dbus-service/org.andtru.wkdocker.service.in`; keep them in sync.
- The D-Bus object path `/docker` and interface `org.andtru.wkdocker.DockerDaemon` are also cross-component contracts.
- If you change install prefix behavior, revisit `applet/dbus-service/org.andtru.wkdocker.service.in` because it hardcodes `/usr/local/bin/WKDockerApp`.
- The KWin script install path is hardcoded in `kwin_script/Makefile` as `/usr/share/kwin/scripts`.

## Editing Priorities
- Prefer minimal, targeted diffs.
- Preserve existing public behavior unless the task requires a change.
- Avoid opportunistic refactors while fixing unrelated issues.
- Keep C++ and JavaScript protocol changes synchronized in one pass.
- Do not rename D-Bus methods, shortcuts, or configuration keys casually.

## Source File Conventions
- Existing C++ source and header files carry a GPL notice header; keep it in place.
- New substantial C++ or JavaScript source files should include the same license header style.
- Header files use include guards, not `#pragma once`; follow that convention.
- File names for C++ types are lowercase, e.g. `dockerdaemon.cpp`, `trayitem.h`.
- Resource references use Qt resource paths such as `:/images/about.png`.

## C++ Style
- Language level is C++17.
- Favor Qt/KDE idioms over STL-heavy rewrites in existing code paths.
- Use 4-space indentation.
- Function opening braces go on the next line.
- Control statements generally keep the opening brace on the same line.
- Keep one blank line between include groups and major logical blocks.
- Prefer small, readable functions and early returns for invalid state.
- Preserve existing Qt macro usage when touching legacy signal/slot code.

## Includes And Dependencies
- In headers, include project headers first when needed, then Qt headers.
- In `.cpp` files, keep include groups stable and avoid churn; matching the local file matters more than enforcing a new universal order.
- Use forward declarations to avoid unnecessary header coupling when practical.
- Include only what the file uses.
- Do not introduce new third-party dependencies unless the task requires them.

## Types And APIs
- Class names use `PascalCase`.
- Methods, slots, signals, and local variables use `camelCase`.
- Member fields use the `m_` prefix.
- Existing compile-time constants often use upper snake case macros; preserve public names when already established.
- For new non-macro constants, prefer the narrowest scope that fits the surrounding code.
- Prefer `nullptr` in new C++ code, but do not mass-convert untouched legacy `NULL` usages.
- Pass heavier Qt value types by `const &` in new internal APIs unless Qt or D-Bus integration requires a different signature.
- Preserve D-Bus-exposed method signatures unless you intentionally update all callers.

## Error Handling And User Feedback
- Validate slot indexes, pointers, and D-Bus availability early.
- Use early returns for invalid states rather than deeply nested conditionals.
- Use `qWarning` for runtime problems that are mainly diagnostic.
- Use `QMessageBox` only for user-facing failures that need immediate feedback.
- Wrap user-visible strings in `tr()` in C++ UI code.
- When a failure crosses the C++/script boundary, update both sides or document the mismatch clearly.

## Memory And Ownership
- This codebase uses raw pointers in several places.
- When editing existing ownership flows, be explicit about who creates and deletes objects.
- Prefer Qt parent-child ownership where it fits naturally.
- If you keep manual deletion, make lifecycle symmetry obvious.
- Do not introduce leaks while changing dock/undock flows.

## JavaScript / KWin Script Style
- The KWin script is plain script code, not a Node or browser module.
- Do not add `import`, `export`, bundler syntax, or npm-oriented tooling.
- Keep 4-space indentation and semicolons.
- Use `const` for true constants and preserve the existing script-friendly style for mutable state.
- Keep function declarations simple and readable; avoid overengineering for a small script runtime.
- Guard slot validity before touching `clientList` entries.
- Keep D-Bus calls, shortcut names, and callback wiring aligned with the daemon.

## Comments And Documentation
- Keep existing explanatory block comments that describe non-obvious KDE/KWin behavior.
- Add comments only when the code is not self-evident.
- Prefer comments that explain why a cross-process or compositor-specific choice exists.
- Do not add noisy comments for straightforward assignments or control flow.
- Update `README.md` when build, install, or usage behavior materially changes.

## Agent Checklist Before Handoff
- Confirm which component changed: `applet/`, `kwin_script/`, or both.
- Rebuild the affected component with the commands above.
- Mention clearly that no automated test suite currently exists, if relevant.
- Call out any manual KDE/KWin verification that still needs to happen.
- Highlight any cross-file constants or D-Bus contracts you updated.
