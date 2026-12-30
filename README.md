# Windhawk Mods

Custom lightweight Windows 11 [Windhawk](https://windhawk.net/) mods tuned for a unified translucent dark blur look (`#66000000`, `BlurAmount="8"`).

## Mods

- **`taskbar-styler-lite.wh.cpp`** (`explorer.exe`): Trimmed Windows 11 Taskbar Styler with `Surface + TranslucentTaskbar` (default) and `TranslucentTaskbar`, native XAML macOS-style Dock Animation (with dynamic background expansion, no PDB required), integrated Media Pill widget (single XAML TAP), `20×20` icons, and shadowless popups/menus.
- **`start-menu-styler-lite.wh.cpp`** (`StartMenuExperienceHost.exe`, `SearchHost.exe`, `SearchApp.exe`): Trimmed Windows 11 Start Menu Styler applying only the `#66000000` blur `8` background and removing drop shadows.
- **`notification-center-styler-lite.wh.cpp`** (`ShellExperienceHost.exe`, `ShellHost.exe`): Trimmed Windows 11 Notification Center Styler applying only the `#66000000` blur `8` background to Notifications, Calendar, Quick Settings, Jump Lists, and toasts without shadows.
- **`translucent-titlebar.wh.cpp`** (`*`, `x86` & `x86-64`): Applies Windows 11 DWM `SystemBackdrop` (`Acrylic` / `Mica` / `Mica Alt`) or custom solid caption color strictly to window title bars (pairs cleanly with DWMBlurGlass).
- **`media-pill-taskbar.wh.cpp`** (`explorer.exe`): Standalone Apple-style media controller pill embedded inside `SystemTrayFrameGrid` (SMTC + AIMP live progress). *(Do not enable simultaneously with `taskbar-styler-lite.wh.cpp` since Media Pill is already built into it.)*

## Install
1. Install [Windhawk](https://windhawk.net/).
2. Create a new local mod and paste the contents of the `.wh.cpp` file you want.
3. Compile (`Ctrl + B`) and exit editing mode.
