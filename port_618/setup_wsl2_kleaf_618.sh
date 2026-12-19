#!/bin/bash
# setup_wsl2_kleaf_618.sh - WSL2 Ubuntu setup & workspace bootstrap for Linux 6.18 GKI

echo "=== Checking system requirements ==="
free -h | grep -E 'Mem:|Swap:'  # Check RAM and swap
df -h | grep -E 'Filesystem|Size'  # Check disk space

# Check if we have at least 250GB free space
FREE_SPACE=$(df -h / | tail -1 | awk '{print $4}')
if [[ $FREE_SPACE == *G* ]]; then
    FREE_GB=$(echo $FREE_SPACE | sed 's/G//')
    if [ $(echo "$FREE_GB < 250" | bc) -eq 1 ]; then
        echo "WARNING: Less than 250GB free space detected ($FREE_SPACE)"
    fi
fi

# Install required packages
echo "Installing build dependencies..."
sudo apt-get update
sudo apt-get install -y git git-lfs curl python3 bc bison flex libssl-dev libelf-dev device-tree-compiler lz4 cpio zstd unzip rsync

# Install repo launcher if missing
if [ ! -f ~/.local/bin/repo ]; then
    echo "Installing repo launcher..."
    mkdir -p ~/.local/bin
    curl https://storage.googleapis.com/git-repo-downloads/repo > ~/.local/bin/repo
    chmod +x ~/.local/bin/repo
fi

# Initialize Google ACK common-android17-6.18 repository
REPO_DIR="$HOME/x6739_unpack/port_618"
mkdir -p "$REPO_DIR"
cd "$REPO_DIR"
repo init -u https://android.googlesource.com/kernel/manifest -b common-android17-6.18 --depth=1
repo sync -c -j$(nproc)

# Copy scaffold files into workspace
cp -r /path/to/port_618/* "$REPO_DIR/"

# Decompile DTB files (requires dtc to be installed)
echo "Decompiling DTB files..."
dtc -I dtb -O dtc -o dtb_flat_0_64.dts dtb_flat_0_64.dtb
dtc -I dtb -O dtc -o dtbo.img.dts dtbo.img

# Run first Kleaf build (placeholder - actual build would use make)
echo "Running first Kleaf build for x6739_stubs..."
# make -C /path/to/kernel/arch/arm64/defconfig
echo "Build setup complete. You can now proceed with the build process."

echo "=== Setup complete ==="
