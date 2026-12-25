# Aevium in Sublime Text

> Not tested on a real install: the files follow the documented formats of Sublime Text 4
> (`.sublime-syntax`) and of the LSP package (`clients` settings) but nobody has run them yet.

1. Make sure `av` is on your `PATH` (`av version`).
2. **Highlighting**: copy `Aevium.sublime-syntax` into your `Packages/User` folder
   (Preferences > Browse Packages..., then `User`). `.av` and `.avw` files open as Aevium.
3. **Language server**: install the `LSP` package (Package Control: Install Package > `LSP`),
   then open Preferences > Package Settings > LSP > Settings and add the `"aevium"` entry of
   `LSP-aevium.sublime-settings` under `"clients"`. Open a `.av` file: the status bar shows
   `aevium` when the server runs. You get errors as you type, hover, go to definition,
   completion, rename, references, signature help and formatting (LSP: Format File).
4. **Project files** (optional): copy `AeviumManifest.sublime-syntax` and
   `AeviumConfig.sublime-syntax` into `Packages/User` too. `control/package.avm` opens as
   `Aevium Manifest` and `control/config.avc` as `Aevium Config`; both extend Sublime's own TOML
   syntax (`Packages/TOML/TOML.sublime-syntax`, built in from Sublime Text 4 build 4180; on older
   builds install the `TOML` package), so they are coloured as TOML.
5. **Pages and style sheets** (optional): to open `.avp` as HTML and `.avs` as CSS, open such a
   file and choose View > Syntax > Open all with current extension as... > HTML (or CSS).

The project root (the folder with `control/package.avm`) is the folder you open in Sublime.
