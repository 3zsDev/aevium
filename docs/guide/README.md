# Learn to program with Aevium

This is a course for people who have **never programmed before**. It teaches programming from the
very beginning, step by step, using the Aevium language. You do not need to know what a variable,
a function, a loop or even a terminal is: each idea is explained the first time it appears, one
at a time, with small programs you can run yourself.

If you already know another language and only want to learn Aevium, the
[language reference](../LANGUAGE.md) is faster.

## How the guide works

- Every chapter builds on the ones before it, so read them in order.
- Every program in the guide is shown together with exactly what it prints. These outputs are not
  written by hand: each program was run, and its real output pasted in (and the guide's examples
  are checked automatically, so they stay correct).
- When a mistake is likely, the guide shows the error message Aevium gives for it, and how to read
  it. Aevium's error messages are detailed and helpful; learning to read them is half the skill.
- Each chapter ends with exercises. Try them before you open the solutions, which are hidden in
  collapsible sections. There is usually more than one correct answer; if your program does the
  job, it is right.
- Type the examples in yourself rather than copying them. It is slower, but your fingers and eyes
  learn the shapes of the language that way, and you will make (and fix) small mistakes, which is
  how everyone learns.

## Chapters

1. [Your first program](01-first-program.md): what a program is, getting `av`, the terminal,
   running `Hello, world!`, and reading error messages.
2. [Values and variables](02-values-and-variables.md): numbers, text and `true`/`false`;
   arithmetic; naming values with `const` and `let`; types; template strings.
3. [Making decisions](03-decisions.md): comparisons, `if` and `else`, `&&` and `||`, blocks that
   have values, and `switch`.
4. [Repeating things](04-loops.md): `while` and `for` loops, ranges, `break` and `continue`.
5. [Functions](05-functions.md): parameters, return values, default and named arguments,
   recursion, and functions as values (lambdas).
6. [Lists, maps and sets](06-collections.md): arrays and their methods (`map`, `filter`, `sort`
   ...), a first look at `null`, `Map` and `Set`.
7. [Your own types](07-types.md): `class` with `declare` fields, methods and constructors, inheritance, and
   enums.
8. [When things go wrong](08-errors.md): `null` and `T || null`, throwing and catching errors,
   `finally`, reading stack traces, and finding bugs.
9. [Bigger programs](09-bigger-programs.md): several files with `import` and `export`, projects
   with `av new`, tests with `av test`, and the built-in library (files, JSON, random numbers,
   time).
10. [Where to go next](10-next-steps.md): the four ways to run a program (interpreter, JavaScript,
    WebAssembly, native), a gentle look at sized numbers and bytes, and where to read more.

After the course: [Sharing code](sharing-code.md): using packages from git hosts (`av install`), the
lock file, and publishing your own.

## What you need

- The `av` tool. [Chapter 1](01-first-program.md) explains how to get it and check that it works.
- A text editor. Any will do; [VS Code](https://code.visualstudio.com/) with the Aevium extension
  is the most comfortable.
- A terminal (also explained in chapter 1).

That is all. You do not need Node.js, a C compiler or anything else until chapter 10, and even
there it is optional.

## Coming from another language

- [Coming from TypeScript](coming-from-typescript.md): one table of the TypeScript forms that are
  spelled differently in Aevium (`replace` is `replaceAll`, `instanceof` is `is`, `7 / 2` is `3`, ...).

## Moving from an earlier version

- [What's new in 0.7](whats-new-0.7.md): for programmers who know TypeScript and used Aevium 0.6.
  How to run `av fix`, the removed spellings, and the new features.
- [What's new in 0.11](whats-new-0.11.md): contracts, functions that need no memory, tests of only what changed.
- [What's new in 0.10](whats-new-0.10.md): `av fix --static`, safer file calls, quieter editors.
- [What's new in 0.9](whats-new-0.9.md): `library.` for every library that is not the language's own;
  `internal.` names the language's libraries only.
- [What's new in 0.8](whats-new-0.8.md): TypeScript's names for everyday calls (`length`, `size`,
  `toUpperCase`, `includes`, ...) in place of `len()`, `upper()`, `contains()`, ...
