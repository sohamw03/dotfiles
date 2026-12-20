#! /usr/bin/env bash

# Exit if run as root
if [ "$EUID" -eq 0 ]; then
  echo "Please do not run this script as root. Run it as a regular user with sudo privileges."
  exit 1
fi

# --- User Setup ---
# The following commands should be run as root to create a new user and install sudo.
# pacman -Syu --noconfirm sudo
# useradd -m soham
# echo "soham:soham" | chpasswd
# usermod -aG wheel soham
# sed -i '/%wheel ALL=(ALL:ALL) ALL/s/^# //g' /etc/sudoers
# sed -i '/NoProgressBar/s/^/#/g' /etc/pacman.conf
# pacman -Syu git --noconfirm
# cd /home/soham/ && git clone https://github.com/sohamw03/dotfiles

# This script installs the tools and configurations from the dotfiles.

DOTFILES_DIR="$HOME/dotfiles"
cd "$HOME"

# --- Install Paru (AUR Helper) ---
sudo pacman -S --needed --noconfirm base-devel git
if ! command -v paru >/dev/null 2>&1; then
  git clone https://aur.archlinux.org/paru.git
  (cd paru && makepkg -si --noconfirm)
  rm -rf paru
fi

# --- Package Manager Installations (with Paru) ---
paru -Syu --noconfirm --needed \
  base-devel \
  fzf \
  tmux \
  lazygit \
  uv \
  zoxide \
  ripgrep \
  unzip \
  lua \
  wget \
  git-delta \
  git-lfs \
  eza \
  mise \
  neovim \
  less \
  bun \
  git \
  fd \
  htop \
  btop \
  zsh \
  zsh-autosuggestions \
  yazi \
  vlc \
  vlc-plugins-all \
  github-cli \
  tlrc \
  ookla-speedtest-bin \
  zed \
  spotify-launcher \
  freedownloadmanager \
  localsend-bin \
  man-db \
  bat \
  starship \
  gnome-keyring \
  libsecret \
  seahorse \
  which \
  tailscale \
  rustup

# --- Locale Generation ---
echo "Generating en_US.UTF-8 locale..."
sudo sed -i '/^#en_US.UTF-8/s/^#//' /etc/locale.gen
sudo locale-gen

# --- Submodules (Noctalia shell fork) ---
echo "Initializing dotfiles submodules..."
git -C "$DOTFILES_DIR" submodule update --init --recursive

# --- Tmux Plugin Manager (TPM) ---
if [ ! -d "$HOME/.tmux/plugins/tpm" ]; then
  git clone https://github.com/tmux-plugins/tpm "$HOME/.tmux/plugins/tpm"
fi

# --- Neovim Configuration ---
echo "Installing Neovim configuration..."
if [ ! -d "$DOTFILES_DIR/arch.config/nvim/.git" ]; then
  rm -rf "$DOTFILES_DIR/arch.config/nvim"
  git clone https://github.com/sohamw03/neovim "$DOTFILES_DIR/arch.config/nvim"
fi

# --- Symlink Dotfiles ---
echo "Creating symlinks for dotfiles..."
cd "$HOME"
for f in .bashrc .zshrc .gitconfig .gitignore .inputrc .profile .selected_editor .tmux.conf; do
  ln -sfn "$DOTFILES_DIR/$f" "$HOME/$f"
done
rm -rf "$HOME/.oh-my-posh-themes"
ln -sfn "$DOTFILES_DIR/.oh-my-posh-themes" "$HOME/.oh-my-posh-themes"
/usr/bin/env bash "$DOTFILES_DIR/arch.config/link.sh"
/usr/bin/env bash "$DOTFILES_DIR/arch_local_share_applications/link.sh"
echo "Symlinks created."

# --- Enable user services ---
systemctl --user daemon-reload || true
systemctl --user enable --now tailreceive.service || true

# --- Runtimes & CLI tools (via mise config.toml) ---
mise install

# --- Build & install windows-font-lab LD_PRELOAD helper ---
if [ -f "$DOTFILES_DIR/windows-font-lab/Makefile" ]; then
  make -C "$DOTFILES_DIR/windows-font-lab" lib/libwinfont-lcd.so
  install -Dm755 "$DOTFILES_DIR/windows-font-lab/lib/libwinfont-lcd.so" "$HOME/.local/lib/winfont/libwinfont-lcd.so"
fi

mkdir -p "$HOME/CODE"
echo "Ensured $HOME/CODE"

# --- Switch to Zsh ---
echo "Switching shell to Zsh..."
sudo chsh -s "$(command -v zsh)" "$USER"
echo "Shell changed to Zsh. Please log out and log back in for the changes to take effect."

# --- Setup DNS ---
conf="/etc/systemd/resolved.conf"
sudo sed -i '/^DNS=/d;/^FallbackDNS=/d' "$conf"
if ! grep -q '^\[Resolve\]' "$conf"; then
  echo "[Resolve]" | sudo tee -a "$conf" >/dev/null
fi
sudo sed -i '/^\[Resolve\]/a DNS=1.1.1.1 1.0.0.1 8.8.8.8 8.8.4.4\nFallbackDNS=2606:4700:4700::1111 2606:4700:4700::1001 2001:4860:4860::8888 2001:4860:4860::8844' "$conf"
sudo systemctl restart systemd-resolved || true

# Set hardware to local time for dual boot setups
sudo timedatectl set-local-rtc 1 || true
