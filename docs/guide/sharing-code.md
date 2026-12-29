# Sharing code: packages from git

A project can use code that someone else wrote and put on a git host such as GitHub, GitLab or
Codeberg. Such code is a **package**. This page shows how to use one, how to publish your own,
and what Aevium checks for you. (The full rules are in
[projects and settings](../reference/projects-and-settings.md#packages-from-git-the-lock-file-and-the-store).)

## Using a package

Inside your project (a folder made by `av new`), give `av install` the address of the package:

```sh
av install https://github.com/someone/colors
```

```text
Fetching colors 1.4.2 from https://github.com/someone/colors
Locked colors 1.4.2
Added colors 1.4.2: import { ... } from library.colors
```

Three things happened:

1. `control/package.avm` got a line under `[dependencies]`:

   ```text
   colors = { git = "https://github.com/someone/colors", version = "1.4.2" }
   ```

   `version = "1.4.2"` means "1.4.2 or any newer 1.x.y". Write `av install <address>@1.2` to ask for
   "1.2.0 or any newer 1.x.y" instead.
2. The package's files were fetched into the package store, a folder in your home folder that
   all your projects share.
3. `control/package.lock` was written. It says exactly which version was used, and holds a
   fingerprint (a hash) of the package's files.

Now your code can use it, like a package from a folder:

```text
import { mix } from library.colors
```

## Finding a package by its name

An address is long. A group of people (a team, a school, a community) can keep an **index**: a
git repository with one small file per package name. Say once which index is yours:

```sh
av index https://example.org/team/package-index
```

Then a name is enough:

```sh
av install colors          # or: av install colors@1.2
```

```text
colors is https://github.com/someone/colors (Shared colours), from the index https://example.org/team/package-index
Fetching colors 1.4.2 from https://github.com/someone/colors
...
Added colors 1.4.2: import { ... } from library.colors
```

`av install` says which address the name stood for, then does exactly what `av install <address>` does:
`package.avm` and the lock get the **address**, not the name. Nothing reads the index again
(`av fetch`, `av update` and every build use the lock), so an index that changes or disappears
cannot change your project. `av index` shows the index you use, `av index clear` removes it.
`av search color` lists the names of the index that contain the word (in any case), sorted, each
with the description line of its entry if it has one (`colors  Shared colours`); with no match
it says `Nothing found for ...` and still succeeds, and without an index it says how to set one
and fails.
There is no default index: without one, `av install colors` says so. (The index is a setting of
you, not of the project; it is kept in the package store folder.)

A bare name is always an Aevium package from the index, an address is an address, and
`av install npm:lodash` installs an npm package (for programs built to JavaScript).

**Making an index.** Make a git repository (any host that serves it over `https://`) and put in
it a file `names/<name>` for each package. The name is lower-case letters, digits and `_`, not
starting with a digit. The file has the package's address on its first line and, if you like, one
line of description on the second:

```text
https://github.com/someone/colors
Shared colours for text and charts
```

The newest commit of the repository (its `HEAD`) is the index. An entry that is larger than 1024
bytes, empty, has more than two lines, an address with spaces, `@` or more than 500 characters, an
address that is not `https://`, or a second line that holds an address, is refused with the
reason. An entry whose file name Aevium cannot write (such as `aux` or `con`, names Windows
keeps for devices) is left out, and the rest of the index works; asking for exactly that name
says why it cannot be added. Keep an index small: it is fetched whole, each time a name is looked up.

## Keep the lock file

Keep `control/package.lock` together with your code (commit it to git). Whoever builds your
project then gets exactly the same files: on another computer, `av run` fetches what the lock
says, and `av fetch` does only that (it is what a build server runs). If the files that arrive are
not exactly the ones in the lock, Aevium stops and says so instead of building with them.

A build never moves to a newer version by itself. When you want newer versions:

```sh
av update            # every package, to the newest version package.avm allows
av update colors     # only this one
```

`av remove colors` takes a package out again.

## Publishing your own package

A package is an ordinary Aevium project (`av new`) whose code starts at `src/lib.av`: what that
file exports is what `library.<name>` offers. To publish a version, put the project in a git
repository on a host that can be read over `https://`, and push a tag named `v` and the version:

```sh
git tag v1.0.0
git push origin v1.0.0
```

That is all: there is nothing to build or upload. Change the first number (`v2.0.0`) when a new
version is no longer compatible with code written for the old one; users who asked for
`version = "1"` keep getting 1.x.y versions.

## What Aevium checks

- A package is only data: fetching it never runs anything from it.
- An index is only data too: its entries are read as text and checked like an address you type
  (and `av install` prints what the name stood for before it changes anything). Trust an index as
  much as you trust the people who keep it: it decides which address a name gives.
- Only `https://` addresses are used. The connection is TLS 1.3, or TLS 1.2 for a host that
  has no TLS 1.3 (only its strong form: ECDHE with AES-GCM or ChaCha20-Poly1305 and the
  extended master secret; see [internal.tls](../reference/internal-tls.md#tls-12-client-side)).
  The host's certificate is checked the same way in both.
- Names that could reach outside the package (`..`, `/`, `\`) are refused, and so are packages
  that are too large. Links inside a package are left out.
- After the first fetch, the hash in the lock makes sure that every later fetch gets the same
  files. The first fetch trusts the host: read what you add before you rely on it.
