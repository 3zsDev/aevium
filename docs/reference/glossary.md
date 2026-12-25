# Glossary

> **In short.** Short explanations of the words this reference uses, in alphabetical order, each
> with a link to where it is explained in full.

**Argument.** A value given to a function when calling it: in `add(2, 3)`, `2` and `3` are the
arguments. Compare *parameter*. [Functions](functions.md#parameters)

**Array.** A list of values in a fixed order, all of one type: `[1, 2, 3]`. [Arrays](arrays.md)

**Assignment.** Giving a variable (or an array item, or a field) a new value: `x = 5`.
[Variables](variables-and-constants.md#changing-a-variable-assignment)

**Block.** Code between `{` and `}`. Its variables exist only inside it; used as a value, it gives
the value of its last line. [Control flow](control-flow.md#blocks-as-values)

**Boolean.** The type of `true` and `false`. [Booleans](booleans-and-conditions.md)

**Built-in.** Part of the language itself, available without an import: `print`, `string`, `Math`.
[Built-in functions](builtins.md)

**Byte.** 8 bits: a whole number from 0 to 255, the type `u8`. Files and network data are made of
bytes. [Low level](low-level.md#bytes-and-sized-numbers)

**Catch.** Handling an error so the program continues: `try { ... } catch (e) { ... }`.
[Errors](errors.md#try-and-catch)

**Class.** A type that holds fields, a constructor and methods together. [Classes](classes.md)

**Closure.** A lambda that keeps using the variables around the place where it was made.
[Functions](functions.md#closures)

**Compile error.** A mistake the compiler finds before the program runs; the program does not
start. [Error codes](error-codes.md)

**Compiler.** The program (`av`) that reads Aevium code, checks it, and runs it or turns it into
another form (JavaScript, WebAssembly, machine code). [Tools](tools.md)

**Constant.** A name whose value cannot be replaced: `const`. [Variables](variables-and-constants.md)

**Constructor.** The part of a class that runs when `new ClassName(...)` makes an object.
[Classes](classes.md#constructors)

**Element, item.** One of the values in an array or set.

**Enum.** A type whose values are one of a fixed list of variants. [Enums](enums.md)

**Exit code.** The number a program gives back to whatever started it when it ends: 0 for
success. [Errors](errors.md#exit-codes)

**Expression.** Code that produces a value: `1 + 2`, `name.toUpperCase()`, `if (a) { 1 } else { 2 }`.
Compare *statement*.

**Field.** A named value inside an object: `p.x`. [Objects](objects-and-define.md)

**Floating point.** The way computers store numbers with a fraction (`number`, `f32`): very
large and very small numbers, but only about 15 (or 7) correct digits.
[Numbers](numbers.md#number-in-detail-precision-infinity-nan)

**Function.** A named piece of code that can be called with arguments and gives back a result.
[Functions](functions.md)

**Generic.** Code that works for many types, with type parameters such as `<T>`.
[Generics](generics.md)

**Import, export.** Taking names from another file, and offering names to other files.
[Modules](modules-and-imports.md)

**Index.** The position of an item in an array or a character in a string, counted from 0.
[Arrays](arrays.md#reading-and-changing-items)

**Interface.** A list of methods and fields a type must have to be used in a certain place.
[Interfaces](interfaces.md)

**Interpreter.** The target that runs a program directly, without building anything first.
[Targets](targets.md#interpreter)

**Lambda.** A function written as a value, without a name: `x => x * 2`.
[Functions](functions.md#lambdas)

**Literal.** A value written directly in the code: `42`, `"text"`, `[1, 2]`, `Point { x: 1.0 }`.

**Method.** A function that belongs to a value and is called with a dot: `xs.push(1)`.

**Module.** A file of Aevium code, or a part of the built-in library such as `internal.fs`.
[Modules](modules-and-imports.md)

**Null.** The value meaning "nothing here", allowed only by types that say `|| null`.
[Null](null.md)

**Object.** A value made from a `class` type, with fields. [Objects](objects-and-define.md)

**Operator.** A symbol that combines values: `+`, `==`, `&&`. [Operators](operators.md)

**Overflow, wrapping around.** What happens when a whole number gets too large for its type: it
continues from the other end of the range. [Numbers](numbers.md#integer-in-detail-range-and-overflow)

**Panic.** Stopping the program because of an error while it runs, with a message and a stack
trace. [Errors](errors.md)

**Parameter.** A name in a function's declaration that receives an argument:
`function add(a: integer, b: integer)` has the parameters `a` and `b`. [Functions](functions.md#parameters)

**Pattern.** What follows `case` in a `switch`, which says which values the case handles.
[Pattern matching](pattern-matching.md)

**Precedence.** Which operators are applied first: `*` before `+`. [Operators](operators.md#precedence-which-comes-first)

**Project.** A folder with `control/package.avm` and `control/config.avc`, source in `src/`, tests
in `tests/`. [Projects and settings](projects-and-settings.md)

**Reference.** A way to find a value stored elsewhere. Arrays, maps, sets and objects are held by
reference, so two names can refer to the same one. [Arrays](arrays.md#arrays-are-shared-not-copied)

**Runtime, "while the program runs".** The time when the program is running, as opposed to when
it is compiled. Some checks can only happen then (an index past the end, the contents of an `any`).

**Scope.** The part of the code where a name can be used: from its declaration to the end of its
block. [Variables](variables-and-constants.md#where-a-variable-can-be-used-scope)

**Short-circuit.** `&&` and `||` skip their right side when the left side already decides.
[Booleans](booleans-and-conditions.md#combining---)

**Signed, unsigned.** A signed number type (`i8`, `i32`, `integer`) holds negative and positive
values; an unsigned one (`u8`, `u32`) only zero and positive ones, but larger.
[Numbers](numbers.md#the-number-types)

**Stack trace.** The list of function calls that led to an error, printed with it, innermost
first. [Errors](errors.md#what-an-uncaught-error-prints)

**Standard input, output, error.** The three streams every program has: what it reads (keyboard
or a pipe), what it prints, and where its messages go. [internal.process](internal-process.md)

**Statement.** One instruction: `let x = 1`, `x += 2`, `if (...) { ... }`, `return x`.

**String.** Text. [Strings](strings.md)

**Target.** What `av` turns a program into or runs it with: the interpreter, JavaScript,
WebAssembly, native code, machine code for x86, ARM or RISC-V, or Python. [Targets](targets.md)

**Truthiness.** Treating values such as `0` or `""` as true or false in conditions. Aevium does
not do this. [Booleans](booleans-and-conditions.md#no-truthiness)

**Task.** A part of a program that runs while the rest goes on, started with `spawn`. Tasks do
not share data. [Concurrency](concurrency.md)

**Tuple.** A small fixed group of values of possibly different types: `("Ada", 36)`.
[Tuples](tuples.md)

**Type.** What kind of value something is: `integer`, `string`, `Point`, ... [Types](types.md)

**Type annotation.** A type written after a name: `const n: integer = 5`.
[Types](types.md#where-types-are-written)

**Type inference.** The compiler working out a type you did not write.
[Types](types.md#how-types-are-worked-out)

**UTF-8.** The usual way to store text as bytes; Aevium strings use it. One character takes 1 to
4 bytes. [internal.text](internal-text.md#bytes-and-encodings)

**Value type.** A type declared with `value class`: it is copied, not shared.
[Value types](value-types.md)

**Variable.** A name for a value. [Variables](variables-and-constants.md)

**Variant.** One of the possible values of an enum, possibly carrying data: `Shape.Circle(1.0)`.
[Enums](enums.md)

**WebAssembly (wasm).** A compact code format that browsers and Node run fast.
[Targets](targets.md#wasm)
