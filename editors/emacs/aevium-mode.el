;;; aevium-mode.el --- Aevium files and the Aevium language server  -*- lexical-binding: t; -*-

;; A small major mode for Aevium (.av, .avw): highlighting, `//' comments, 4-space indent;
;; .avp pages open as HTML and .avs style sheets as CSS; the language server (`av lsp') through
;; eglot (built into Emacs 29) or lsp-mode. Not tested on a real install; see README.md.

;;; Code:

(defvar aevium-mode-keywords
  '("function" "let" "const" "var" "if" "else" "while" "for" "do" "in" "of" "return" "break"
    "continue" "switch" "case" "default" "class" "enum" "interface" "new" "static" "this" "super"
    "import" "export" "from" "as" "is" "keyof" "typeof" "using" "defer" "yield" "declare"
    "try" "catch" "finally" "throw" "private" "public" "protected"
    "extends" "implements" "value" "raw" "packed" "union" "volatile" "spawn" "ref" "operator" "type"
    "abstract" "override" "readonly" "get" "set" "comptime" "extern" "step"))

(defvar aevium-mode-types
  '("integer" "number" "string" "boolean" "any" "bigint" "void" "never"
    "u8" "u16" "u32" "u64" "i8" "i16" "i32" "i64" "f32" "f64" "usize" "ptr" "fnptr" "atomic"
    "Map" "Set" "Iterator" "Error" "Partial" "Readonly" "Pick" "Omit" "Record"))

(defvar aevium-mode-font-lock
  `((,(regexp-opt aevium-mode-keywords 'symbols) . font-lock-keyword-face)
    (,(regexp-opt aevium-mode-types 'symbols) . font-lock-type-face)
    (,(regexp-opt '("true" "false" "null" "this" "self") 'symbols) . font-lock-constant-face)
    ("\\_<[A-Z][A-Za-z0-9_]*\\_>" . font-lock-type-face)
    ("\\_<\\(?:function\\|fn\\)\\s-+\\([A-Za-z_][A-Za-z0-9_]*\\)" 1 font-lock-function-name-face)))

(defvar aevium-mode-syntax-table
  (let ((st (make-syntax-table)))
    (modify-syntax-entry ?/ ". 124b" st)
    (modify-syntax-entry ?* ". 23" st)
    (modify-syntax-entry ?\n "> b" st)
    (modify-syntax-entry ?_ "_" st)
    (modify-syntax-entry ?' "\"" st)
    (modify-syntax-entry ?` "\"" st)
    st))

;;;###autoload
(define-derived-mode aevium-mode prog-mode "Aevium"
  "Major mode for Aevium source files."
  :syntax-table aevium-mode-syntax-table
  (setq-local font-lock-defaults '(aevium-mode-font-lock))
  (setq-local comment-start "// ")
  (setq-local comment-end "")
  (setq-local indent-tabs-mode nil)
  (setq-local tab-width 4)
  (setq-local c-basic-offset 4))

;; The project files in control/ have their own modes, coloured as TOML.
(require 'conf-mode)

;;;###autoload
(define-derived-mode aevium-manifest-mode conf-toml-mode "Aevium-Manifest"
  "Major mode for control/package.avm (TOML-like).")

;;;###autoload
(define-derived-mode aevium-config-mode conf-toml-mode "Aevium-Config"
  "Major mode for control/config.avc (TOML-like).")

;;;###autoload
(progn
  (add-to-list 'auto-mode-alist '("\\.avw?\\'" . aevium-mode))
  (add-to-list 'auto-mode-alist '("\\.avp\\'" . mhtml-mode))
  (add-to-list 'auto-mode-alist '("\\.avs\\'" . css-mode))
  (add-to-list 'auto-mode-alist '("\\.avm\\'" . aevium-manifest-mode))
  (add-to-list 'auto-mode-alist '("\\.avc\\'" . aevium-config-mode)))

;; The language server: eglot (Emacs 29+) ...
(with-eval-after-load 'eglot
  (add-to-list 'eglot-server-programs '(aevium-mode . ("av" "lsp"))))

;; ... or lsp-mode.
(with-eval-after-load 'lsp-mode
  (add-to-list 'lsp-language-id-configuration '(aevium-mode . "aevium"))
  (lsp-register-client
   (make-lsp-client :new-connection (lsp-stdio-connection '("av" "lsp"))
                    :activation-fn (lsp-activate-on "aevium")
                    :server-id 'aevium)))

(provide 'aevium-mode)
;;; aevium-mode.el ends here
