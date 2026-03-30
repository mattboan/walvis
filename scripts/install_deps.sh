#!/usr/bin/env bash
set -euo pipefail

echo "Installing dependencies..."

if command -v apt >/dev/null 2>&1; then
  sudo apt update
  sudo apt install -y build-essential libglfw3-dev libglew-dev libglm-dev pkg-config
  exit 0
fi

if command -v pacman >/dev/null 2>&1; then
  sudo pacman -S --noconfirm base-devel glfw glew glm pkgconf
  exit 0
fi

if command -v dnf >/dev/null 2>&1; then
  sudo dnf install -y @development-tools glfw-devel glew-devel glm-devel pkgconfig
  exit 0
fi

if command -v zypper >/dev/null 2>&1; then
  sudo zypper install -y gcc-c++ make glfw-devel glew-devel glm-devel pkg-config
  exit 0
fi

echo "Unsupported package manager. Please install: build-essential, libglfw3-dev, libglew-dev, libglm-dev, pkg-config" >&2
exit 1
