# Changelog

## 1.1.0

- Added English and Russian localization with a persistent language preference.
- Added a new game command with confirmation. The existing save is preserved.
- Show purchase total and remaining cash before confirmation.
- Show part value, gross margin, missing-part costs and repair readiness.
- Improved repair and shift-end feedback.
- Added a console integration test covering language, purchase, save/load and reset.
- Added bilingual project documentation and real console output previews.
- Explicitly configured Visual Studio 2022 in the Windows CI job.

The original game rules, economy, order schedule and version 1 save format are unchanged.

## 1.0.0

Initial playable MVP: eight repair orders, six part types, five shifts, deadlines, win/lose conditions, save/load, automated core tests and CMake build.
