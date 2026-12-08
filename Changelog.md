# ChoreQuest – Changelog (Android hardening release)

Target: Qt 6.12, Windows + Android. Save/profile file formats are unchanged.
`CMakeLists.txt` is byte-identical to the previous project: no build settings were touched.

Verification legend:
**PROVEN** = executed/measured here · **CHECKED** = verified by reading/analysis/API lookup ·
**NEEDS DEVICE** = can only be confirmed on a real Android build (see "Known risks").

## 2.0.3 – scrolling & first-screen fixes (NEEDS DEVICE)
- Scrolling: `QScroller` (capped at 60 fps, own position that desynced from the scrollbar at the end of a list)
  replaced by `TouchScroller` in `LayoutGuards.h`: frame timer follows the screen refresh rate, time-based
  physics, scrollbar is the single source of truth. Vertical scrollbar hidden on Android (its appearing changed
  the viewport width mid-scroll).
- `main.cpp`: asks Android for `preferredRefreshRate = 120`.
- `PlatformUi::FullScreenKeeper`: registration/tutorial dialogs are forced to the full screen geometry after show.

---

---

## P0 – Critical

### 1. Language selector changes language while scrolling the settings page
- **Cause:** the language list was a stock `QComboBox`. It changes its selection on every wheel
  event, and on Android it opens its popup at the moment of *touch-down* and selects the item
  under the finger on release, so a scroll gesture that started on it could pick a language.
- **Fix:** new `LanguageComboBox` (in `gui/LanguageBox.h`, used by Profile page and onboarding):
  - wheel events are ignored, so they reach the scroll area and scroll the page (all platforms);
  - Android: touch-down only records the position; the popup opens on release **only if it was a
    tap** (finger moved no more than the system drag distance and ended on the control).
  - Desktop mouse behaviour (click opens list) is unchanged.
- Status: CHECKED (logic, Qt overrides exist with matching signatures); NEEDS DEVICE for touch feel.

### 2. UI shifts horizontally to the right after completing several quests
- **Cause:** scroll pages hid the horizontal bar (`ScrollBarAlwaysOff`) but kept its range; any
  child whose minimum width exceeded the screen (quest cards with the XP chip + button in one row,
  non-wrapping section headings, user-typed quest titles) made the whole page wider than the
  screen, pushing buttons off the right edge. A leftover sideways offset also survived page
  switches because `QStackedWidget` keeps pages alive.
- **Fix (defence in depth):**
  - `PageScrollArea` (all 7 scroll areas) clamps the page content to the viewport width on every
    resize, so an oversized child is clipped instead of widening the page, and forces the
    horizontal offset to 0 on every change/show.
  - `QuestCard`: XP chip and button/✓ moved into a right-hand column; title/description/meta
    labels wrap and may shrink (`allowShrink`).
  - Shop rows, Rewards/Home/Profile/Quests/Room headings, room cards: labels wrap.
  - Debug builds log `[layout] <Page>: content needs N px more than the M px viewport` if a
    widget still does not fit.
- Status: CHECKED. Estimated minimum widths (Roboto metrics, ±10 %) now fit 320 dp and 360 dp in all
  5 languages. The exact original trigger could not be reproduced without a device (see risks).

### 3. Android launcher icon shows the default robot
- **Cause:** `AndroidManifest.xml` had no `android:icon`/`android:roundIcon` and there was no `res/` folder.
- **Fix:** added `android/res/` with legacy `ic_launcher.png` + `ic_launcher_round.png`
  (mdpi…xxxhdpi), adaptive-icon layers (`ic_launcher_background/foreground.png`, 108 dp) and
  `mipmap-anydpi-v26/ic_launcher(.round).xml`, generated from `gui/images/logo.png`;
  manifest now references `@mipmap/ic_launcher` / `@mipmap/ic_launcher_round`.
  `QT_ANDROID_PACKAGE_SOURCE_DIR` already points at `android/`, so no CMake change is needed.
- Status: PROVEN for resources (sizes, XML well-formed, preview rendered through circle/squircle/
  square masks); NEEDS DEVICE for the final launcher rendering (uninstall the old app first – launchers cache icons).

---

## P1 – High

### 4. Royal Frame shop icon appears distorted
- **Cause:** the royal ring was placed at `y = 0.16·w` with height `0.88·w`, so its bottom edge
  was at `1.04·w`, outside the widget. At the shop's 56 px size 2.2 px of a 5.4 px ring (≈40 %)
  was cut off, flattening the circle.
- **Fix:** `AvatarWidget`: crown band = top 18 %, ring circle fills the rest and sits exactly
  inside the widget. Same code path for every size.
- Status: PROVEN numerically (clipping before: 1.8/2.2/2.6/3.8/4.8 px at 44/56/64/96/120 px; after: 0 px at all sizes).

### 5. Android layouts on small phones
Measured every rigid element for 320 dp and 360 dp, in all 5 languages, from the real strings:
- Quest card: minimum width ≈ 186 px (icon + right column; the text column now shrinks and wraps) vs 274 px available at 320 dp (was 329–414 px).
- Room cards, bottom navigation (≤ 250 px of 320), shop rows, rewards rows: fit.
- **Found and fixed:** the Rewards "Milestones" heading (18 px, no wrap) needed 311–315 px in French/German
  and overflowed even a 360 dp phone; Ukrainian "edit profile" title overflowed at 320 dp; "Laundry Room" was 1 px
  too wide at 320 dp. All now wrap.
- Status: CHECKED (estimates, ±10 %).

### 6. Dialogs fit Android screens
- Purchase dialog had a hard-coded `setFixedWidth(380)` (wider than a phone) → now via `PlatformUi`.
- All dialogs (Celebration, Photo, CustomQuest, Purchase, Profile, Tutorial) are capped to
  `screen width − 32` on Android.
- Photo preview width adapts to the screen (was fixed 320 px).
- CustomQuest side margins are slightly narrower on Android (the German "Cancel | Create" row needed it at 320 dp).
- Button rows of every dialog measured at 320/360 dp: fit. Celebration height estimated 390–500 dp
  (fits 360×640 dp).
- Status: CHECKED.

---

## P2

### 7. Touch targets
- `PlatformUi::AndroidInputGuard` (installed in `main()` on Android only) gives every `QPushButton`,
  `QComboBox` and `QLineEdit` a minimum height of 44 px when it is created/polished – including buttons inside
  `QMessageBox`. Fixed-size small widgets are skipped; the 64 px nav buttons are unaffected.
  Explicit `touchTarget()` calls on quest/shop/profile/room/tutorial buttons remain.
- Status: CHECKED; NEEDS DEVICE for visual density.

### 8. Android Back button
- Back with a popup open closes the popup; with a dialog open it rejects the dialog (not while a
  photo check / AI estimate is running – `cqBusy` flag); otherwise `MainWindow` goes to the Home tab;
  on the Home tab Back leaves the app (Android default).
- Status: CHECKED by code reading (event filter + `MainWindow::keyPressEvent`); NEEDS DEVICE – I could not confirm on hardware how Qt/Android delivers the Back key to each widget.

### 9. Single-finger scrolling
- `PageScrollArea` installs a kinetic `QScroller` (left-mouse/touch-synthesised gesture) on every
  scrollable page on Android; overshoot disabled; horizontal axis stays pinned.
- Status: CHECKED; NEEDS DEVICE.

---

## Also included from the previous rounds (already in this project)
- Day rollover handling while the Android process stays alive; Back-key navigation; lazy refresh of hidden pages;
  no `QGraphicsDropShadowEffect` on Android; Flame animation paused in background; avatar cache and atomic avatar write;
  orphan photo cleanup; non-JPEG/PNG photo re-encoding; Cancel locked during synchronous checks;
  `Economy::purchase` refuses level-reward items; save loading hardened (saturating ints, level ceiling 10000, XP bounded);
  Gemini wait-loop hardening; first-round layout fixes (card layout, wrapped labels, `ElidedLabel`).

## Verification performed
- Non-GUI core (14 files): strict compile `-Wall -Wextra -Wpedantic -Wshadow -Wconversion` → 0 warnings; console target links.
- `tests/core_test.cpp` and `tests/save_test.cpp` pass under ASan + UBSan.
- **Real save file** from the previous Windows build loaded with old and new code and re-saved: byte-identical;
  save → load → save is stable. `profile.json` format untouched.
- Whole tree: balanced delimiters, include cross-check, every `.cpp` referenced by CMake, every `.qrc` entry exists,
  line endings match the originals, every new Qt API/override checked against the Qt libraries.

## Modified files (vs. the project you sent)
```
android/AndroidManifest.xml          icon + roundIcon
gui/AppSession.cpp/.h                day rollover, avatar cache, photo cleanup, save-failure log
gui/AvatarWidget.cpp                 Royal Frame geometry; atomic avatar save
gui/Celebration.cpp                  width cap, cheaper confetti on Android
gui/CustomQuestDialog.cpp/.h         Cancel lock, busy flag, Android margins, width cap
gui/FileImport.cpp                   re-encode non-JPEG/PNG photos
gui/FlameWidget.cpp                  pause animation in background (Android)
gui/GeminiPhotoAnalyzer.cpp          wait-loop + errorString hardening
gui/GeminiXpEstimator.cpp            wait-loop hardening
gui/HomePage.cpp                     lazy refresh, elided name/level, wrapped headings
gui/LanguageBox.h                    LanguageComboBox (scroll-safe)
gui/MainWindow.cpp/.h                Back key, new-day check
gui/PhotoDialog.cpp/.h               adaptive preview, Cancel lock, busy flag, width cap
gui/PlatformUi.h                     screenWidth/limitToScreenWidth/touchTarget, AndroidInputGuard
gui/ProfileDialog.cpp                PageScrollArea, wrapped title, touch targets, width cap
gui/ProfilePage.cpp                  PageScrollArea, lazy refresh, elided name, touch targets
gui/QuestCard.cpp                    right-hand column, shrinkable labels, touch target
gui/QuestsPage.cpp                   PageScrollArea, lazy refresh, wrapped caption
gui/RewardsPage.cpp                  PageScrollArea, lazy refresh, wrapped headings
gui/RoomCard.cpp                     wrapped title/count
gui/RoomQuestsPage.cpp/.h            PageScrollArea, scroll reset per room, wrapped labels
gui/ShopDialogs.cpp                  fixed width 380 → PlatformUi
gui/ShopPage.cpp                     PageScrollArea, lazy refresh, shrinkable labels, touch targets
gui/TutorialDialog.cpp               width cap, touch target
gui/UiFx.h                           no shadow effect on Android
main.cpp                             install AndroidInputGuard
src/Economy.cpp                      purchase() rejects non-purchasable items
src/Player.cpp                       sane level/XP limits on load
src/SaveManager.cpp                  saturating int conversion
```
Added: `gui/LayoutGuards.h`, `android/res/**` (22 files), `tests/core_test.cpp`, `tests/save_test.cpp`, `Changelog.md`.
Not included in the ZIP: stale `build/`, `build-release/`, `dist/` (≈540 MB of build output; `dist/` also holds a personal `gemini_config.json`).

## Known risks
1. **GUI code was not compiled here** (no Qt 6.12 headers available). Please do one Windows and one Android build.
   Every API used was checked to exist with the expected signature, but only your compiler is authoritative.
2. **Not tested on a device:** touch scrolling, language-selector tap behaviour, Back key, launcher icon rendering.
   `QScroller` delays mouse-press delivery slightly by default (~0.25 s) so a pressed-state flash on buttons may lag.
3. **Item 2 root cause is not reproduced**, only removed structurally (clamp + smaller minimum widths). If it still
   occurs, run a debug build and send the `[layout]` log lines from `adb logcat`.
4. **Clamp trade-off:** a widget that is still too wide is now clipped at the right edge instead of making the page pan.
5. **Global touch-size filter** changes heights of every button/field on Android (≥ 44 px); layouts that were tuned
   to ~34 px buttons become slightly taller.
6. **Back key:** from non-Home tabs Back goes to Home; from Home it leaves the app.
7. **Celebration dialog** is not scrollable: estimated 390–500 dp tall, fine on 640 dp phones, tight on very short screens.
   Its translucent frameless window on Android was not verified.
8. **Icon:** no monochrome (Android 13 themed) layer; launchers cache icons – uninstall before reinstalling.
9. **Text widths** are estimates (Roboto metrics, ±10 %); the Android system font or large "font size" accessibility
   settings can change them.
10. Gemini over HTTPS on Android still needs `-DANDROID_OPENSSL_DIR=...` (unchanged); HEIC photos still need a Qt image plugin.
