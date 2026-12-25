# Aevium in Neovim

> Not tested on a real install: these files follow Neovim's documented formats
> (`vim.filetype.add`, `vim.lsp.start`, `vim.lsp.config`) but nobody has run them yet. Reports
> welcome.

What you get: file types for `.av`, `.avw`, `.avm` (`aevium-manifest`), `.avc` (`aevium-config`; both are coloured as TOML) (and `.avp` as HTML, `.avs` as CSS),
simple highlighting, and the Aevium language server (`av lsp`): errors as you type, hover,
go to definition, completion, rename, references, signature help, formatting.

`av` must be on your `PATH` (check with `av version`).

## Install

Copy this folder's contents into your Neovim config folder (`~/.config/nvim` on Linux and macOS,
`%LOCALAPPDATA%\nvim` on Windows), keeping the subfolders:

| File | What it does |
|---|---|
| `ftdetect/aevium.lua` | file types by extension |
| `ftplugin/aevium.lua` | `//` comments, 4-space indent |
| `syntax/aevium.vim` | keywords, strings, numbers, comments |
| `plugin/aevium_lsp.lua` | starts `av lsp` with `vim.lsp.start` (Neovim 0.10+) |
| `lsp/aevium.lua` | the server for `vim.lsp.enable` (Neovim 0.11+) |

Or keep the folder anywhere and add it to the runtime path in `init.lua`:
`vim.opt.runtimepath:append("/path/to/AeviumScript/editors/neovim")`.

Use one way of starting the server, not two:

- **Plain Neovim 0.10+**: `plugin/aevium_lsp.lua` does it; nothing else to write.
- **Neovim 0.11+**: leave out `plugin/aevium_lsp.lua` (or set `vim.g.aevium_lsp_manual = true`
  before it loads), keep `lsp/aevium.lua`, and add `vim.lsp.enable("aevium")` to `init.lua`.
- **nvim-lspconfig** with its older `setup` API: set `vim.g.aevium_lsp_manual = true` and add

  ```lua
  local configs = require("lspconfig.configs")
  if not configs.aevium then
    configs.aevium = {
      default_config = {
        cmd = { "av", "lsp" },
        filetypes = { "aevium" },
        root_dir = require("lspconfig.util").root_pattern("control", ".git"),
      },
    }
  end
  require("lspconfig").aevium.setup({})
  ```

The project root is the folder that holds `control/` (with `control/package.avm`), else the git
repository.
