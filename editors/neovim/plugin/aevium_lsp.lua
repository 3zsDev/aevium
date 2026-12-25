-- Starts the Aevium language server with plain `vim.lsp.start` (Neovim 0.10 or newer, no
-- plugins needed) whenever an Aevium buffer opens. Leave this file out if you use
-- `lsp/aevium.lua` with `vim.lsp.enable("aevium")` (Neovim 0.11+) or nvim-lspconfig instead.
if vim.g.aevium_lsp_manual then
  return
end

vim.api.nvim_create_autocmd("FileType", {
  pattern = "aevium",
  group = vim.api.nvim_create_augroup("aevium_lsp", { clear = true }),
  callback = function(args)
    if vim.fn.executable("av") ~= 1 then
      return
    end
    vim.lsp.start({
      name = "aevium",
      cmd = { "av", "lsp" },
      root_dir = vim.fs.root(args.buf, { "control", ".git" }) or vim.fs.dirname(vim.api.nvim_buf_get_name(args.buf)),
    })
  end,
})
