-- The Aevium language server for Neovim 0.11+ (`vim.lsp.config` / `vim.lsp.enable`, the form
-- nvim-lspconfig itself now uses). With this file on the runtime path:
--   vim.lsp.enable("aevium")
-- `av` must be on PATH (or write its full path in `cmd`).
return {
  cmd = { "av", "lsp" },
  filetypes = { "aevium" },
  -- A project is the folder with `control/` (control/package.avm); else the git repository.
  root_markers = { "control", ".git" },
}
