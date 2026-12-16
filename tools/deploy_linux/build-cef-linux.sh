#!/usr/bin/env bash
# =============================================================================
# Build Cef.so (ELF32 / i386) untuk host produksi Linux (Pterodactyl SampRyzen)
# dari fork custom omp-cef `feat/kota-impian-custom` (mapping port 7022 -> 8022).
#
# Dijalankan DI DALAM WSL Ubuntu:
#   wsl -d Ubuntu -u root -- bash /mnt/d/SERVER_SAMP_CEF/tools/deploy_linux/build-cef-linux.sh
#
# PENTING — 2 tahap build:
#   [1] Build di Ubuntu 26.04 (glibc 2.41) -> menghasilkan biner yang BUTUH
#       GLIBC_2.38 (`__isoc23_strtoll`) => TIDAK PORTABEL, GAGAL load di host
#       produksi Debian 11/12.
#   [2] Build FINAL di chroot Debian 11 (glibc 2.31, GCC 9.3) -> hasil
#       GLIBC max 2.28 / GLIBCXX max 3.4.26 (SAMA dengan baseline produksi
#       omp-cef v1.4.1) => aman di host produksi.
#   Hasil yang dipakai & di-deploy adalah output tahap [2].
#
# Output:
#   - deploy_linux/components/Cef.so
#   - tools/deploy_linux/_dl/cef_custom_x86/components/Cef.so  (sumber perakitan)
# =============================================================================
set -euo pipefail

WIN_REPO="/mnt/d/SERVER_SAMP_CEF"
SRC_WINDOWS="${WIN_REPO}/D:/omp-cef-custom"   # /mnt/d/omp-cef-custom
SRC=/root/omp-cef-build
VCPKG=/root/vcpkg
CHROOT=/root/deb11
CMAKE_VER=3.28.6
TRIPLET=x86-linux
BUILD_TYPE=Release

log() { echo; echo "==== $* ===="; }

# -----------------------------------------------------------------------------
log "[1/8] Cek prasyarat: WSL distro & source"
# -----------------------------------------------------------------------------
if [ ! -d /mnt/d/omp-cef-custom ]; then
    echo "ERROR: /mnt/d/omp-cef-custom tidak ditemukan. Pastikan drive D: terlihat di WSL." >&2
    exit 1
fi
if [ ! -f /mnt/d/omp-cef-custom/src/shared/cef_port.hpp ]; then
    echo "ERROR: src/shared/cef_port.hpp tidak ada -> branch/cek out yang salah." >&2
    exit 1
fi
echo "OK source: /mnt/d/omp-cef-custom (cef_port.hpp ada)"

# -----------------------------------------------------------------------------
log "[2/8] Dependensi multilib 32-bit (Ubuntu host)"
# -----------------------------------------------------------------------------
export DEBIAN_FRONTEND=noninteractive
dpkg --add-architecture i386
apt-get update -qq
apt-get install -y --no-install-recommends \
    ca-certificates git build-essential ninja-build pkg-config \
    curl zip unzip tar python3 binutils patch file rsync \
    gcc-multilib g++-multilib libc6-dev-i386 \
    autoconf automake libtool m4 gettext debootstrap >/dev/null
gcc -m32 --version | head -1
g++ -m32 --version | head -1
dpkg --print-foreign-architectures

# -----------------------------------------------------------------------------
log "[3/8] Salin source ke filesystem native Linux (buang build/ & vcpkg_installed/)"
# -----------------------------------------------------------------------------
rm -rf "$SRC"
mkdir -p "$SRC"
# build/ (hasil build Windows) & vcpkg_installed/ (biner Windows) dibuang supaya
# tidak bentrok & proses kompilasi jauh lebih cepat. deps/cef (binary CEF Windows
# 730 MB) juga dilewati: hanya dipakai build client, bukan target ServerOmp.
( cd /mnt/d/omp-cef-custom && tar -cf - \
    --exclude=./build \
    --exclude=./vcpkg_installed \
    --exclude=./vcpkg \
    --exclude=./deps/cef \
    --exclude=./.git . ) | ( cd "$SRC" && tar -xf - )
du -sh "$SRC"
test -f "$SRC/src/shared/cef_port.hpp" && echo "OK cef_port.hpp tersalin"

# -----------------------------------------------------------------------------
log "[4/8] Toolchain CMake 32-bit (-m32) chainload"
# -----------------------------------------------------------------------------
mkdir -p "$SRC/cmake"
cat > "$SRC/cmake/linux-i386-toolchain.cmake" << 'EOF'
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86)

set(CMAKE_C_FLAGS   "-m32" CACHE STRING "" FORCE)
set(CMAKE_CXX_FLAGS "-m32" CACHE STRING "" FORCE)
set(CMAKE_EXE_LINKER_FLAGS    "-m32" CACHE STRING "" FORCE)
set(CMAKE_SHARED_LINKER_FLAGS "-m32" CACHE STRING "" FORCE)
EOF
cat "$SRC/cmake/linux-i386-toolchain.cmake"

# -----------------------------------------------------------------------------
log "[5/8] Chroot Debian 11 (glibc 2.31 + GCC 9.3) untuk build PORTABEL"
# -----------------------------------------------------------------------------
if [ ! -f "${CHROOT}/etc/debian_version" ]; then
    rm -rf "${CHROOT}"
    debootstrap --arch=amd64 --variant=minbase \
        --include=ca-certificates,apt-utils \
        bullseye "${CHROOT}" http://deb.debian.org/debian
fi
cp -f /etc/resolv.conf "${CHROOT}/etc/resolv.conf"
mkdir -p "${CHROOT}/proc" "${CHROOT}/sys" "${CHROOT}/dev" "${CHROOT}/dev/pts"
mountpoint -q "${CHROOT}/proc"    || mount -t proc proc "${CHROOT}/proc"
mountpoint -q "${CHROOT}/sys"     || mount --bind /sys "${CHROOT}/sys"
mountpoint -q "${CHROOT}/dev"     || mount --bind /dev "${CHROOT}/dev"
mountpoint -q "${CHROOT}/dev/pts" || mount --bind /dev/pts "${CHROOT}/dev/pts"

chroot_run() {
    chroot "$CHROOT" /usr/bin/env -i \
        PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin \
        HOME=/root DEBIAN_FRONTEND=noninteractive LC_ALL=C LANG=C \
        bash -c "$1"
}

chroot_run "
set -e
dpkg --add-architecture i386
apt-get update -qq
apt-get install -y --no-install-recommends \
    ca-certificates git build-essential \
    gcc-9 g++-9 gcc-9-multilib g++-9-multilib libc6-dev-i386 \
    gcc-multilib g++-multilib \
    ninja-build pkg-config curl zip unzip tar python3 \
    binutils patch file autoconf automake libtool m4 gettext rsync \
    >/dev/null
update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-9 100
update-alternatives --install /usr/bin/g++ g++ /usr/bin/g++-9 100
gcc-9 -m32 --version | head -1
"

# -----------------------------------------------------------------------------
log "[6/8] Copy source + vcpkg ke dalam chroot"
# -----------------------------------------------------------------------------
rm -rf "${CHROOT}/root/omp-cef-build"
mkdir -p "${CHROOT}/root/omp-cef-build"
( cd "$SRC" && tar -cf - --exclude=./build --exclude=./vcpkg_installed . ) \
    | ( cd "${CHROOT}/root/omp-cef-build" && tar -xf - )

chroot_run "
set -e
if [ ! -x /opt/cmake/bin/cmake ]; then
    cd /tmp
    curl -fsSL -o cmake.tar.gz \
      https://github.com/Kitware/CMake/releases/download/v${CMAKE_VER}/cmake-${CMAKE_VER}-linux-x86_64.tar.gz
    tar -xzf cmake.tar.gz -C /opt
    mv /opt/cmake-${CMAKE_VER}-linux-x86_64 /opt/cmake
    rm -f cmake.tar.gz
fi
/opt/cmake/bin/cmake --version | head -1
if [ ! -d /root/vcpkg/.git ]; then
    git clone https://github.com/microsoft/vcpkg.git /root/vcpkg
fi
cd /root/vcpkg
./bootstrap-vcpkg.sh -disableMetrics
"
# cache biner dari build host (glibc 2.41) TIDAK boleh dipakai -> bersihkan
chroot_run "rm -rf /root/.cache/vcpkg /root/vcpkg/installed /root/vcpkg/buildtrees /root/vcpkg/packages"

# -----------------------------------------------------------------------------
log "[7/8] vcpkg install (${TRIPLET}, feature=server) + cmake configure + build ${BUILD_TYPE}"
# -----------------------------------------------------------------------------
chroot_run "
set -e
cd /root/omp-cef-build
export VCPKG_ROOT=/root/vcpkg
export VCPKG_DISABLE_METRICS=1
export VCPKG_BINARY_SOURCES=clear
/root/vcpkg/vcpkg install \
    --triplet ${TRIPLET} \
    --feature-flags=manifests \
    --x-feature=server
"

chroot_run "
set -e
cd /root/omp-cef-build
export PATH=/opt/cmake/bin:/usr/local/bin:/usr/bin:/bin
cmake -B build -S . \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=${BUILD_TYPE} \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    -DCMAKE_C_COMPILER=gcc-9 \
    -DCMAKE_CXX_COMPILER=g++-9 \
    -DCMAKE_TOOLCHAIN_FILE=/root/vcpkg/scripts/buildsystems/vcpkg.cmake \
    -DVCPKG_TARGET_TRIPLET=${TRIPLET} \
    '-DVCPKG_FEATURE_FLAGS=manifests' \
    -DVCPKG_MANIFEST_FEATURES=server \
    -DVCPKG_CHAINLOAD_TOOLCHAIN_FILE=/root/omp-cef-build/cmake/linux-i386-toolchain.cmake \
    -DDEV_ALL_TARGETS=OFF \
    -DBUILD_CLIENT=OFF \
    -DBUILD_SERVER_OMP=ON \
    -DBUILD_SERVER_SAMP=OFF
cmake --build build --config ${BUILD_TYPE} --target ServerOmp --parallel
"

# -----------------------------------------------------------------------------
log "[8/8] Verifikasi + deploy"
# -----------------------------------------------------------------------------
TARGET="${CHROOT}/root/omp-cef-build/build/src/server/omp/Cef.so"
DST_DEPLOY="${WIN_REPO}/deploy_linux/components/Cef.so"
DST_DL="${WIN_REPO}/tools/deploy_linux/_dl/cef_custom_x86/components/Cef.so"

echo "---- file(1) ----"
file "$TARGET"
file "$TARGET" | grep -q "ELF 32-bit" || { echo "ERROR: bukan ELF 32-bit" >&2; exit 1; }

echo "---- simbol GLIBC / GLIBCXX yang dibutuhkan ----"
objdump -T "$TARGET" | grep -oE 'GLIBC_[0-9]+\.[0-9]+' | sort -Vu
objdump -T "$TARGET" | grep -oE 'GLIBCXX_[0-9]+\.[0-9]+\.[0-9]+' | sort -Vu | tail -3

MAX_GLIBC=$(objdump -T "$TARGET" | grep -oE 'GLIBC_[0-9]+\.[0-9]+' | sort -Vu | tail -1)
echo "MAX_GLIBC=${MAX_GLIBC}"
case "$MAX_GLIBC" in
    GLIBC_2.3[0-9]|GLIBC_2.[4-9][0-9]|GLIBC_[3-9].*)
        echo "ERROR: ${MAX_GLIBC} terlalu baru untuk host produksi (butuh <= GLIBC_2.28)." >&2
        exit 1 ;;
esac

echo "---- ComponentEntryPoint ----"
objdump -T "$TARGET" | grep -w ComponentEntryPoint

echo "---- SHA-256 ----"
sha256sum "$TARGET"

mkdir -p "$(dirname "$DST_DEPLOY")" "$(dirname "$DST_DL")"
cp -f "$TARGET" "$DST_DEPLOY"
cp -f "$TARGET" "$DST_DL"

echo "---- VERIFIKASI FILE TUJUAN ----"
file "$DST_DEPLOY"
sha256sum "$TARGET" "$DST_DEPLOY" "$DST_DL"
stat -c 'BYTES=%s' "$DST_DEPLOY"

echo
echo "==== BUILD CEF.LINUX SELESAI ===="
