# Aevium in Emacs

> Not tested on a real install: `aevium-mode.el` follows Emacs's documented forms
> (`define-derived-mode`, `eglot-server-programs`, `lsp-register-client`) but nobody has run it
> yet.

1. Make sure `av` is on your `PATH` (`av version`), or on Emacs's `exec-path`.
2. Copy `aevium-mode.el` somewhere on your `load-path` (for example `~/.emacs.d/lisp/`) and add
   to your init file:

   ```elisp
   (add-to-list 'load-path "~/.emacs.d/lisp/")
   (require 'aevium-mode)
   ;; the language server, with eglot (built into Emacs 29):
   (add-hook 'aevium-mode-hook #'eglot-ensure)
   ;; or with lsp-mode instead:
   ;; (add-hook 'aevium-mode-hook #'lsp-deferred)
   ```

What it sets up:

- `.av` and `.avw` open in `aevium-mode` (keywords, types, strings, `//` and `/* */` comments,
  4-space indent); `.avp` pages in `mhtml-mode`, `.avs` style sheets in `css-mode`, and the
  `control/` files `.avm` in `aevium-manifest-mode` and `.avc` in `aevium-config-mode` (both
  derived from `conf-toml-mode`, so coloured as TOML);
- the language server `av lsp` for eglot and for lsp-mode: errors as you type, hover, go to
  definition, completion, rename, references, signature help and formatting
  (`eglot-format-buffer`, `lsp-format-buffer`).

eglot and lsp-mode find the project root from the version control repository (or ask); a project
is the folder that holds `control/package.avm`.
