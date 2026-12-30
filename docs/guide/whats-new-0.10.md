# What's new in Aevium 0.10

Version 0.10 adds a tool that writes your types down, safer file calls, and ways to quiet the editor. The language
version stays 0.9: a project keeps `language = "0.9"`, and there is nothing to run after the update.

What changed in 0.9 is on [its own page](whats-new-0.9.md).

## Write every type down

`av fix --static` writes each type the compiler has worked out into your code and switches it to static typing:

```sh
av fix --static --dry-run        # list the types, change nothing
av fix --static                  # the project of this folder
```

It checks the program again afterwards and takes back a type that would change what the code does.
[All about it](../reference/tools.md#av-fix---static).

## Files

- `fs.makeTempDir("name")` makes a new, empty folder that only you can use, and gives its path.
- `fs.removeAll(path)` refuses the home folder, the shared temporary folder and the folders above them, as it
  already did for a root folder and the working folder. `fs.removeAll(path, true)` removes them anyway.

[The page of `internal.fs`](../reference/internal-fs.md) has both.

## The editor

- Any error or warning can be hidden in the editor: `// av-ignore E0301` on its line, `// av-ignore-file E0301`
  for the file, or the VS Code setting `aevium.hideProblems`. `av` itself still reports it.
  [All the ways](../reference/tools.md#hiding-errors-and-warnings-in-the-editor).
- Warning W0019 marks a forced `fs.removeAll`.

## Small changes in the language

- A `=>` function with a plain `return` in it gives nothing (`void`). Before, it gave the value of its last line,
  and not the same one on every target. If you used that value, write `return value`.
- Static typing no longer asks for types on names that are not in your code, such as those the compiler makes for
  `==` on arrays.
- In `const { x, y = 0, ...rest }: P = p` the default and the rest take their types from `P`.
- First-line settings such as `"use manual memory"` work in an imported file that uses numbers like `123n`.

## Faster programs

- A function that returns a tuple makes no object when the caller takes it apart at once (x86-64 and 64-bit ARM).
- `is` on a value that may be `null` is faster on x86.
- Freestanding programs contain less code that nothing uses.

## 0.10.1

- **Device registers (x86-64).** Two reads of the same address right after each other became one in optimized
  programs, though the [reference](../reference/low-level.md#volatile) says that each read is done. That holds again
  for `mem.read...`, for a `ptr<T>` and for `volatile` fields. A driver or a program with shared memory should be
  built again.
- **Faster calls.** On x86-64 and 64-bit ARM a call of a short function or method is replaced by what it does, and
  so are the operations of `atomic<T>`. Nothing to change in your code.
  `--debug` builds stay as they were.
