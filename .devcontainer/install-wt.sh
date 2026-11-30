#!/usr/bin/env bash
# This script installs the Wt toolkit in the Codespace. Ubuntu 24.04 doesn't have Wt as a
# package anymore so we have to download the source code from the Wt website (it's the same
# .tar.gz file from webtoolkit.eu/wt/download) and build it ourselves.
# It takes around 15 to 30 minutes the first time, but you only have to do it once per Codespace.

set -e

WT_VERSION=4.15.0

# if Wt is already installed we don't need to do anything
if ls /usr/local/lib/libwt.so* >/dev/null 2>&1; then
    echo "Wt is already installed, nothing to do."
    exit 0
fi

echo ">>> Installing the stuff Wt needs to build..."
sudo apt-get update
sudo apt-get install -y build-essential cmake curl libboost-all-dev libssl-dev zlib1g-dev

echo ">>> Downloading Wt ${WT_VERSION}..."
cd /tmp
curl -L -o wt.tar.gz "https://github.com/emweb/wt/archive/${WT_VERSION}.tar.gz"
rm -rf "wt-${WT_VERSION}"
tar xzf wt.tar.gz
cd "wt-${WT_VERSION}"

echo ">>> Building Wt (this is the slow part)..."
cmake -B build \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_EXAMPLES=OFF \
    -DBUILD_TESTS=OFF \
    -DENABLE_LIBWTTEST=OFF
cmake --build build -j"$(nproc)"

echo ">>> Installing Wt..."
sudo cmake --install build
sudo ldconfig

echo ">>> Done! Wt ${WT_VERSION} is installed."
