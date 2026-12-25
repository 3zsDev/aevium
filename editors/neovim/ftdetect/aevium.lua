-- Aevium file types (Neovim 0.8 or newer).
--   .av   Aevium source            -> aevium
--   .avw  Aevium web script        -> aevium (the language server reads these too)
--   .avm  control/package.avm      -> aevium-manifest (coloured as toml)
--   .avc  control/config.avc       -> aevium-config   (coloured as toml)
--   .avp  page (plain HTML)        -> html
--   .avs  style sheet (plain CSS)  -> css
-- The two project files have their own file types, coloured with the toml parser (tree-sitter)
-- and, without one, with Vim's toml syntax (needs Neovim 0.9 or newer for the parser mapping).
local ok = pcall(vim.treesitter.language.register, "toml", { "aevium-manifest", "aevium-config" })
if not ok then pcall(vim.treesitter.language.register, "toml", "aevium-manifest") end
vim.api.nvim_create_autocmd("FileType", {
  pattern = { "aevium-manifest", "aevium-config" },
  callback = function()
    vim.bo.commentstring = "// %s"
    if vim.bo.syntax == "" or vim.bo.syntax == vim.bo.filetype then vim.bo.syntax = "toml" end
    pcall(vim.treesitter.start)
  end,
})
vim.filetype.add({
  extension = {
    av = "aevium",
    avw = "aevium",
    avm = "aevium-manifest",
    avc = "aevium-config",
    avp = "html",
    avs = "css",
  },
})
