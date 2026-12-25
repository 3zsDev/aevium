# The library

The modules of Aevium that are written in Aevium. A program imports one by its name,
`import * as http from internal.http`; the folder it is in doesn't matter. They are built into `av`.

| Folder | What is in it |
| --- | --- |
| `audio/` | playing and recording sound |
| `crypto/` | hashes, ciphers, keys, certificates, random numbers |
| `data/` | big integers, collections, dates, and the formats csv, xml, config, zip and packed bytes |
| `db/` | SQLite and PostgreSQL |
| `graphics/` | pictures, fonts, vectors and the graphics card |
| `js/` | the JavaScript engine |
| `mcu/` | pins, timers and serial ports of microcontrollers |
| `net/` | HTTP, TLS, WebSocket, cookies, the web server |
| `system/` | command line, logging, the terminal, D-Bus |
| `text/` | strings, Unicode, right-to-left text |
| `web/` | HTML and CSS readers, the browser, tests of app pages |
| `ui/` | the engine of app pages (`.avp`, `.avs`, `.avw`), which programs don't import |

The engine has its own folders: `page/` (elements, events, fields), `style/` (CSS), `layout/`, `paint/`, and
`desktop/` (windows, menus, dialogs and gamepads of each system).

To work on a module without building `av` again: `AEVIUM_LIB_DIR=lib AEVIUM_UI_DIR=lib/ui bin/av run program.av`.
