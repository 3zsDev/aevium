" A small syntax file for Aevium (.av, .avw): keywords, types, strings, numbers, comments.
" The language server adds exact coloring on top (semantic tokens) when it is attached.
if exists("b:current_syntax")
  finish
endif

syn keyword aeviumKeyword function let const var if else while for do in of return break continue switch case default
syn keyword aeviumKeyword class enum interface new static this self super import export from as is keyof typeof using defer yield declare
syn keyword aeviumKeyword try catch finally throw private public protected extends implements value raw packed union volatile
syn keyword aeviumKeyword spawn ref operator type abstract override readonly get set comptime extern step
syn keyword aeviumBoolean true false
syn keyword aeviumConstant null
syn keyword aeviumType integer number string boolean any bigint void never u8 u16 u32 u64 i8 i16 i32 i64 f32 f64 usize ptr fnptr atomic Map Set Iterator Error Partial Readonly Pick Omit Record

syn match aeviumNumber "\<\d[0-9_]*\(\.\d[0-9_]*\)\=\([eE][+-]\=\d\+\)\=\>"
syn match aeviumNumber "\<0[xX][0-9a-fA-F_]\+\>"
syn match aeviumNumber "\<0[bB][01_]\+\>"

syn region aeviumString start=+"+ skip=+\\\\\|\\"+ end=+"+ contains=aeviumEscape
syn region aeviumString start=+'+ skip=+\\\\\|\\'+ end=+'+ contains=aeviumEscape
syn region aeviumTemplate start=+`+ skip=+\\\\\|\\`+ end=+`+ contains=aeviumEscape,aeviumInterp
syn region aeviumInterp matchgroup=aeviumInterpDelim start=+\${+ end=+}+ contained contains=TOP
syn match aeviumEscape "\\." contained

syn keyword aeviumTodo TODO FIXME XXX NOTE contained
syn match aeviumDocComment "///.*$" contains=aeviumTodo
syn match aeviumDocComment "//!.*$" contains=aeviumTodo
syn match aeviumComment "//\([/!]\)\@!.*$" contains=aeviumTodo
syn region aeviumComment start="/\*" end="\*/" contains=aeviumTodo

hi def link aeviumKeyword Keyword
hi def link aeviumBoolean Boolean
hi def link aeviumConstant Constant
hi def link aeviumType Type
hi def link aeviumNumber Number
hi def link aeviumString String
hi def link aeviumTemplate String
hi def link aeviumEscape SpecialChar
hi def link aeviumInterpDelim Special
hi def link aeviumComment Comment
hi def link aeviumDocComment SpecialComment
hi def link aeviumTodo Todo

let b:current_syntax = "aevium"
