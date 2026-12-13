# Vendored PKControls

These widgets come from <https://codeberg.org/dehnhardt/PKControls.git>
(Holger Dehnhardt). The upstream repository does not ship an explicit
license file. Only the files actually used by
iConnConfig are included here: `PKDial`, `PKLevelMeter` and the `calc/`
helpers they depend on.

They are patched for Qt 6 compatibility and for the application's
palette-driven dark mode. Keeping the patched sources in-tree makes builds
reproducible and independent of network access or a sibling checkout.
