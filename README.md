# dotfiles

Personal Arch Linux + Hyprland + Noctalia (stock `quickshell`) dotfiles.

## Clone

```sh
git clone --recurse-submodules https://github.com/sohamw03/dotfiles.git ~/dotfiles
```

## Install (Arch Linux)

Run as a regular user with `sudo` privileges:

```sh
bash ~/dotfiles/install_arch.sh
bash ~/dotfiles/install_arch.hyprland.sh
```

`install_arch.sh` installs `paru`, core CLI tools, initializes the `shell` submodule (`sohamw03/noctalia-shell`), clones `sohamw03/neovim` into `arch.config/nvim/`, links root dotfiles, `arch.config/*`, and `arch_local_share_applications/*.desktop`, runs `mise install`, and builds `windows-font-lab` (`~/.local/lib/winfont/libwinfont-lcd.so`).

`install_arch.hyprland.sh` installs Hyprland, stock `quickshell`, SDDM, Ghostty, PipeWire/EasyEffects, fonts, and configures SDDM/Plymouth/GRUB.

## Manual / Host-Specific Extras

- **EasyEffects presets:** copy `audio/easyeffects/*` into `~/.local/share/easyeffects/`.
- **Fonts:** proprietary Segoe UI fonts are not committed; see `windows-font-lab/README.md`.
- **Optional themes:** `sddm-silent-cust/` and `etc_grub/`.
- **Custom Cargo CLIs:** `wifui`, `playpnp`, `streamcal` (used by `.desktop` files / `.zshrc` alias).

## License

Apache 2.0
