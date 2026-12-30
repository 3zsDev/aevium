# Chapter 1: Your first program

In this chapter you will find out what a program is, get the `av` tool working, write and run
a program, and learn to read the messages Aevium shows you when something is wrong.

## What is a program?

A computer does exactly what it is told, one small step at a time. A **program** is a list of
those steps, written down as text in a **programming language**. A programming language is a
small, strict language that both people and computers can read. Aevium is one of them.

A program in Aevium is a plain text file whose name ends in `.av`, such as `hello.av`. To run
it, you hand the file to a tool called `av`. The tool reads your text, checks that it makes
sense, and then carries out the steps.

You will need two things:

1. **A text editor**, to write the file. Any editor that saves plain text works (Notepad will
   do). [VS Code](https://code.visualstudio.com/) is a good choice, because Aevium has an
   extension for it that colors your code and points at mistakes as you type (see
   [Installing the editor extension](#installing-the-editor-extension) below).
2. **A terminal**, to run the `av` tool.

## The terminal

A **terminal** (also called a command line, console or shell) is a window where you type
commands as text instead of clicking on things. You type a command, press Enter, and the
answer appears as text below it.

- **Windows:** open the Start menu and type `PowerShell` or `Terminal`.
- **macOS:** open the `Terminal` app (in Applications, then Utilities).
- **Linux:** look for `Terminal` in your applications.

Every terminal is "in" one folder at a time. The command `cd` (short for *change directory*;
a directory is the same thing as a folder) moves it to another folder:

```text
cd Documents
```

In this guide, a line you are meant to type into the terminal is shown in a gray box like the
one above. Do not type anything that is not shown there (some guides put a `$` or `>` in front
of commands; this one does not).

## Getting `av`

`av` is a single program file (`av.exe` on Windows). Download the one for your system from the
[releases page](https://github.com/3zsDev/aevium/releases):

| System | File |
|---|---|
| Windows | `av-windows-x86_64.exe` |
| Linux (Intel or AMD processor) | `av-linux-x86_64` |
| Linux (64-bit ARM, such as a Raspberry Pi) | `av-linux-arm64` |
| macOS (Apple Silicon) | `av-macos-arm64` |

Make a folder for it, for example `C:\aevium` or `~/aevium`, put the file there, and rename it to `av.exe`
on Windows or `av` on macOS and Linux. On macOS and Linux, also allow it to run:

```text
chmod +x ~/aevium/av
```

The file is not signed by a company your system knows, so the first start may be stopped. On Windows, choose
**More info** and then **Run anyway**. On macOS, run `xattr -d com.apple.quarantine ~/aevium/av` once.

(You can also build `av` from its source code; the
[README](../../README.md#install) says how.)

To be able to type just `av` from any folder, the folder that contains it must be on your
**PATH**, the list of folders your terminal searches for commands. (Search the web for "add a
folder to PATH" plus the name of your system; it is a one-time setup.) Check that it works:

```text
av version
```

It should answer with something like:

```text
aevium 0.10.1 (language 0.9)
```

If the terminal says it does not know the command `av`, the folder is not on your PATH yet.
You can still run it by typing its full location instead of `av`, for example
`C:\aevium\av.exe version`.

### Installing the editor extension

If you use VS Code, download the extension from the same
[releases page](https://github.com/3zsDev/aevium/releases): the file that ends in `.vsix`. In VS
Code, open the Extensions view, click the `...` menu at its top, choose **Install from VSIX...** and pick
the file.

The extension uses the `av` on your PATH.

## Hello, world!

It is a tradition that the first program in a new language prints `Hello, world!`. Make a new
folder for your Aevium programs and open it in your editor. Create a file named `hello.av`,
type in the one line shown below, and save it. Then, in the terminal, go to the same folder
with `cd` and run:

```text
av hello.av
```

Here is the program, and below it what it prints:

```aevium
print("Hello, world!")
```

```text
Hello, world!
```

Throughout this guide, a program is always followed by its output like this.

Congratulations: you have written and run a program. Let us look at what that line says.

- `print` is the name of a **function**: a ready-made piece of behavior you can use by name.
  `print` shows text in the terminal. (You will write your own functions in chapter 5.)
- The parentheses `( )` after `print` hold what you give to the function. Giving a function
  something and having it run is called **calling** the function.
- `"Hello, world!"` is a piece of text. The double quotes `"` mark where the text starts and
  ends; they are not part of the text, which is why they do not appear in the output.
  Programmers call a piece of text a **string** (a string of characters).

## More than one line

A program can have many lines. They run in order, from top to bottom:

```aevium
print("Hello, world!")
print("I am learning to program.")
print("This is line three.")
```

```text
Hello, world!
I am learning to program.
This is line three.
```

You can give `print` several things at once, separated by commas. It prints them on one line,
with a space between each. Numbers do not need quotes:

```aevium
print("I have", 3, "cats")
print("Two plus two is", 2 + 2)
```

```text
I have 3 cats
Two plus two is 4
```

Notice that `2 + 2` was worked out before it was printed. Inside quotes, though, nothing is
worked out: `"2 + 2"` is just the four characters `2`, ` `, `+`, ` `, `2`.

## A program with a `main` function

You will often see programs written inside a function called `main`. Chapter 5 explains
functions; for now, all you need to know is that Aevium runs `main` **for you**, once, after the
lines outside it:

```aevium
function main() {
    print("Hello from main!")
}
```

```text
Hello from main!
```

Do not call it yourself. If you add the line `main()` at the end of the file, the program runs
`main` a second time (once because you asked, once because Aevium always does) and prints
`Hello from main!` twice.

## Comments: notes for people

Anything after `//` on a line is a **comment**. The computer ignores it; it is there for the
people who read the code, including you next month. A comment can also go between `/*` and
`*/`, which lets it span several lines.

```aevium
// This program greets the reader.
print("Hello!")   // a comment can also follow some code

/* This comment
   spans two lines. */
print("Goodbye!")
```

```text
Hello!
Goodbye!
```

## When something goes wrong

Everybody makes mistakes when they program, including people who have done it for decades. The
important skill is reading what the computer tells you about the mistake. Aevium works hard to
make its messages helpful, so it pays to read them carefully.

Change `hello.av` so that `print` is misspelled:

```text
prnt("Hello, world!")
```

Run it again with `av hello.av`. This time you get:

```text
error[E0201]: cannot find `prnt` in this scope
  --> hello.av:1:1
   |
 1 | prnt("Hello, world!")
   | ^^^^ not found in this scope
   |
   = help: did you mean `print`?

error: could not compile `hello.av` due to 1 error
for more information about an error, try `av explain E0201`
```

Read it one line at a time:

1. `error[E0201]: cannot find `prnt` in this scope` says what is wrong. `prnt` is not a
   name Aevium knows. ("In this scope" means "at this place in the program".) `E0201` is the
   error's **code**, a short label you can look up.
2. `--> hello.av:1:1` says where: in the file `hello.av`, line 1, column 1 (the first
   character of the line).
3. The next lines show that line of your program, with `^^^^` under the exact part that is
   wrong.
4. `= help:` is a suggestion. Here it guesses, correctly, that you meant `print`.
5. The last two lines say the program was not run at all, and how to learn more.

That last point matters: Aevium checks the **whole** program before it runs any of it. Because
of the mistake on line 1, not even the correct lines would have run. This checking step is
called **compiling**, and an error found during it is a **compile error**.

To learn more about an error code, ask `av explain`:

```text
av explain E0201
```

```text
E0201: Unknown name

What happened:
  A name is used that is not a variable, function, type or built-in in this scope.

Why it's an error:
  Using an undefined name would crash at runtime; Aevium catches it before the program runs.

How to fix it:
  Check the spelling (the hint suggests close matches). Make sure the variable is declared before use and in the same or an outer block, or import it from the file that defines it.

Example:
    const total = 10;
    print(total);
```

Do not worry if words like "variable" or "import" mean nothing to you yet; they are coming.

Sometimes one mistake causes several messages. If you forget the closing quote,
`print("Hello, world!)`, Aevium reports the missing quote and then the missing `)` that the
quote swallowed:

```text
error[E0001]: unterminated string literal
  --> hello.av:1:7
   |
 1 | print("Hello, world!)
   |       ^ this string is never closed
   |
   = help: add a closing `"` before the end of the line (use backticks for multi-line strings)

error[E0102]: expected `)`, found end of file
  --> hello.av:1:22
   |
 1 | print("Hello, world!)
   |                      ^ expected `)` here
   |      - to close this `(`

error: could not compile `hello.av` due to 2 errors
for more information about an error, try `av explain E0001`
```

A good habit: **fix the first error first**, then run again. Later errors are often just
consequences of the first one.

### Errors while the program runs

Some problems can only be noticed while the program is running. Dividing by zero is one: there
is no answer to "12 divided by 0". Save this as `cookies.av`:

```text
print("Sharing cookies...")
print(12 / 0)
print("Done!")
```

and run it:

```text
Sharing cookies...

panic: attempt to divide by zero
 --> cookies.av:2:7
   |
 2 | print(12 / 0)
   |       ^

stack trace (most recent call first):
    0: <top level>      at cookies.av:2:7
```

This time the first line did run, and then the program stopped. This is a **runtime error**
(Aevium calls it a **panic**). It says what happened, shows the line, and ends with a **stack
trace**, a list of where the program was when it stopped. For now there is only one entry,
`<top level>`, meaning "the main part of the file". In chapter 8 you will see longer stack
traces and learn to catch errors like this one instead of stopping.

### Checking without running

`av check hello.av` does the checking step only and reports any errors, without running the
program. When there is nothing wrong, it prints nothing at all. This is handy for a big program
that takes a while to run, or one that does something you do not want to repeat, like writing
files.

## Exercises

1. Write a program that prints your name on one line and your favorite food on the next.
2. Write a program that prints the result of `7 * 6` with the words `seven times six is` in
   front of it, on one line. (`*` means multiplication.)
3. Write a program that draws this little house, one `print` per line:

   ```text
     /\
    /  \
   |    |
   |____|
   ```

   Hint: inside a string, a backslash `\` starts a special sequence (you will meet `\n` and
   `\"` in the next chapter). To get one real backslash, write two: `"\\"`.
4. Misspell `print` as `Print` (with a capital P). What does the error say? Is Aevium's
   suggestion right?

<details>
<summary>Solution to exercise 1</summary>

Any name and food will do:

```aevium
print("Ada")
print("pancakes")
```

```text
Ada
pancakes
```

</details>

<details>
<summary>Solution to exercise 2</summary>

Give `print` two things, separated by a comma:

```aevium
print("seven times six is", 7 * 6)
```

```text
seven times six is 42
```

</details>

<details>
<summary>Solution to exercise 3</summary>

Every `\` in the picture becomes `\\` in the program:

```aevium
print("  /\\")
print(" /  \\")
print("|    |")
print("|____|")
```

```text
  /\
 /  \
|    |
|____|
```

</details>

<details>
<summary>Solution to exercise 4</summary>

Names in Aevium are case-sensitive: `Print` and `print` are different names. The error
is `E0201` again, and the help line suggests `print`:

```text
error[E0201]: cannot find `Print` in this scope
  --> hello.av:1:1
   |
 1 | Print("Hello, world!")
   | ^^^^^ not found in this scope
   |
   = help: did you mean `print`?

error: could not compile `hello.av` due to 1 error
for more information about an error, try `av explain E0201`
```

</details>

Next: [Chapter 2: Values and variables](02-values-and-variables.md)
