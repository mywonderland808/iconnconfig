# Vendored PKControls

These widgets come from <https://codeberg.org/dehnhardt/PKControls.git>,
upstream commit `f49a010` (Holger Dehnhardt). The upstream repository does
not ship an explicit license file. Only the files actually used by
iConnConfig are included here: `PKDial`, `PKLevelMeter` and the `calc/`
helpers they depend on.

## Local modifications

Only `pkdial.cpp` differs from upstream; all other vendored files are
unchanged. The four changed lines are:

- `drawDefaultScale()`, `drawCustomScale()`, `drawScalecalcScale()`: use
  `palette().color(QPalette::ButtonText)` instead of the fixed
  `m_ColorMarker`, so the dial scale follows the application's light/dark
  palette.
- `wheelEvent()`: use `event->position().toPoint()` instead of the removed
  Qt 5 `event->pos()` API (Qt 6 compatibility).

`PKSlider` and `PKMixerButton` are not vendored: iConnConfig maintains its
own Qt 6 / theme-aware versions under `src/widgets/controls/`.

Keeping the patched sources in-tree makes builds reproducible and
independent of network access or a sibling checkout.
