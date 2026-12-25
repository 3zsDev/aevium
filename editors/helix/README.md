# Aevium in Helix

> Not tested on a real install: `languages.toml` follows Helix's documented format
> (`[language-server.*]`, `[[language]]`) but nobody has run it yet.

1. Make sure `av` is on your `PATH` (`av version`).
2. Copy the entries of `languages.toml` into your own `languages.toml`:
   `~/.config/helix/languages.toml` (Linux, macOS) or `%AppData%\helix\languages.toml`
   (Windows). Create the file if there is none.
3. Run `hx --health aevium`: it should find the `av` language server.

You get the language server (`av lsp`) in `.av` and `.avw` files: errors as you type, hover, go
to definition, completion, rename, references, signature help; `:format` uses the server's
formatting (the same as `av fmt`; set `auto-format = true` to format on save).

There is no tree-sitter grammar for Aevium yet, so Aevium files have no syntax highlighting in
Helix. The optional `html` and `css` entries open `.avp` pages and `.avs`
style sheets as HTML and CSS; they replace Helix's own extension lists for those languages, so
check them against `hx --health html` if Helix adds more. `control/package.avm` and
`control/config.avc` are two languages of their own, `aevium-manifest` and `aevium-config`, that use Helix's `toml`
grammar (`grammar = "toml"`), so they are coloured as TOML. Highlight queries are looked up by language name, so if the
colours do not show, copy `runtime/queries/toml` to `queries/aevium-manifest` and `queries/aevium-config` in your Helix config folder.
