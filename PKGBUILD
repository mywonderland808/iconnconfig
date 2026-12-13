# Maintainer: Marco <mywonderland808@users.noreply.github.com>
pkgname=iconnconfig
pkgver=0.5
pkgrel=1
pkgdesc="Configuration utility for iConnectivity MIDI interfaces (Qt6 fork)"
arch=("x86_64")
url="https://github.com/mywonderland808/iconnconfig"
license=("MIT")
depends=("qt6-base" "alsa-lib" "libusb")
makedepends=("qt6-tools" "git")
source=("git+https://github.com/mywonderland808/iconnconfig.git#branch=maint/qt6")
sha256sums=("SKIP")

prepare() {
    cd "$srcdir/iconnconfig"
    # Fetches the sibling PKControls dependency and applies the Qt6 patch.
    ./scripts/setup-pkcontrols.sh
}

build() {
    cd "$srcdir/iconnconfig"
    qmake6 iConnConfig.pro PREFIX=/usr
    make
}

package() {
    cd "$srcdir/iconnconfig"
    make INSTALL_ROOT="$pkgdir" install
}
