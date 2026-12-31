# NotTooOld

Modules for **VCV Rack 2** and the **4ms MetaModule**, built from the same source code for both platforms.

They are designed for the MetaModule with its I/O expander, and to work well with MIDI mapping from a Novation Launch Control XL (any MIDI controller can be mapped).

**User guides (French and English): https://old-but-not-too-old.github.io/NotTooOld/**

## Install

Download the latest release from the [Releases](https://github.com/Old-But-Not-Too-Old/NotTooOld/releases) page:

- VCV Rack: `NotTooOld-<version>-win-x64.vcvplugin`, to copy into the `plugins-win-x64` folder of your Rack user folder.
- MetaModule: `NotTooOld-v<version>.mmplugin`, to copy onto the SD card or USB drive.

## Versions

The version is `<MetaModule SDK major.minor>.<release number>`: `2.4.1` is the first release built with MetaModule SDK 2.4. When the plugin moves to SDK 2.5, the version becomes `2.5.0`.

Built with VCV Rack SDK 2.6.6 and MetaModule SDK 2.4.

## Published and in-development modules

All modules live in this repository. Each one has a status in [`modules.json`](modules.json):

- `release`: delivered in the **NotTooOld** plugin, with its guide on the website;
- `dev`: only in the **NotTooOld_dev** plugin, used for testing. Its guide is a draft, visible with `mkdocs serve` but not on the website.

Publishing a module means changing its status to `release`, then running `python3 scripts/modules.py`. That regenerates the manifests (`plugin.json`, `plugin-mm.json`), the list of compiled sources and registered modules, the website navigation and the home page tables.

## Build

```
./build.sh release [rack|install|mm]   # NotTooOld: published modules
./build.sh dev     [rack|install|mm]   # NotTooOld_dev: modules in development
```

The packages are written to `dist/`. `install` copies the VCV Rack package into the Rack user folder. The two plugins can be installed side by side.

Paths to the SDKs and the ARM toolchain can be set with `RACK_DIR`, `METAMODULE_SDK_DIR` and `ARM_TOOLCHAIN`.

## License

GPL-3.0-or-later, see [LICENSE](LICENSE).
