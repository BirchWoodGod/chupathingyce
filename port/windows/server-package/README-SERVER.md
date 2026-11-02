# Halo CE for PS Vita: dedicated server for Windows

This is the dedicated server of Halo CE for PS Vita, ready to run on Windows 10 or 11 (64-bit; the server
itself is a 32-bit program, which Windows runs as it is). It hosts online games that Vitas join by its code,
from the server browser, or on their LAN. It is a console program: a window with its messages, in which you
type commands. The full guide is `DEDICATED_SERVER.md`, next to this file (its "On Windows" section is this
file's longer form).

**No game data is included.** Copy the `maps` folder of your own Xbox copy of Halo: Combat Evolved
(`ui.map`, `bloodgulch.map` and the rest).

## Quick start

1. Unpack the zip anywhere you can write to, for example `C:\HaloServer\`. (Not "Program Files": the server
   writes its files next to its `init.txt`. Better, give it a folder of its own, step 2.)
2. Make the server's folder, with your maps and a configuration:

   ```
   mkdir C:\HaloServer\data
   xcopy /E /I "D:\your\xbox\game\maps" C:\HaloServer\data\maps
   copy init.txt.example C:\HaloServer\data\init.txt
   notepad C:\HaloServer\data\init.txt
   ```

   In `init.txt`, change `sv_name`, the map cycle (`sv_mapcycle_add`), and what else you like.
3. Start it: double-click `start-server.bat` (it runs `halo-server.exe -path data`), or from a Command Prompt:

   ```
   halo-server.exe -path C:\HaloServer\data
   ```

   It shows the code Vitas join with (`hosting; Vitas join with the code ABCD-EFGH`). Type `help` for the
   commands. `quit`, Ctrl+C or closing the window stops it and removes its game from the server browser.
4. Let Windows' firewall take its UDP port (2302, `sv_port`), as an administrator: right-click
   `allow-firewall.bat`, "Run as administrator", or in an administrator Command Prompt:

   ```
   netsh advfirewall firewall add rule name="Halo CE Vita server" dir=in action=allow protocol=UDP localport=2302 program="C:\HaloServer\halo-server.exe"
   ```

   (Windows may also ask the first time the server starts: allow it on "Private" and "Public" networks.)
5. Forward UDP port 2302 on your router to this PC (its "port forwarding" page: protocol UDP, external and
   internal port 2302, this PC's address). No other port is needed from the internet. If the router speaks
   UPnP, the server asks it itself, but a fixed forwarding is more reliable.

## Where files go

| File | What it is |
| --- | --- |
| `halo-server.exe`, `SDL3.dll` | The server. Keep them together. |
| `data\maps\` | The game data: your Xbox game's `maps` folder (`ui.map`, the multiplayer maps; custom maps too). |
| `data\init.txt` | The server's commands, run at the start: name, players, map cycle, port. |
| `data\config.toml`, `data\bans.txt`, `data\debug.txt` | Written by the server: settings, bans, the game's log. |
| `data\saves\` | The game's map cache: allow about 1 GB. |

`-path` gives the folder; without it the server uses the folder it was started from. `halo-server.exe -help`
lists the options (`-exec`, `-port`, `-gameport`).

## Several servers on one PC

Each server has its own folder and its own internet play port (`sv_port` 2302, 2303, ...): start one
`halo-server.exe -path FOLDER` for each, and add the firewall rule for each port
(`localport=2302-2305`). Windows has no shared map cache (`sv_map_cache` is for Linux): each server keeps its
own, about 1 GB.

## Run it as a console program, or as a service

- **Console:** `start-server.bat` as above. The server runs while the window is open. To start it when you log
  in, put a shortcut to `start-server.bat` in `shell:startup`.
- **At boot, with no one logged in** (a service, or the Task Scheduler). `halo-server.exe` is an ordinary
  console program, not a Windows service by itself, so run it through one of Windows' own ways:
  - *Task Scheduler:* a task "Halo CE Vita server", trigger "At startup", action `start-server.bat` with "Start
    in" the server's folder, "Run whether user is logged on or not", **not** "with highest privileges", and a
    user of its own (an ordinary account that can write to the server's folder only).
  - *A service wrapper* such as NSSM (<https://nssm.cc>, a separate, free program): `nssm install HaloServer
    C:\HaloServer\halo-server.exe` with the arguments `-path C:\HaloServer\data`, and its "Shutdown" tab left
    at "Generate Control-C": the server then closes its game in the server browser before it stops, as it does
    for Ctrl+C. Run the service as an unprivileged user.

## Security

- Never run the server as an administrator. An ordinary account with write access to the server's folder
  only is enough.
- Open only the server's UDP ports (2302, or one per server) in the firewall and on the router. The server
  needs nothing else from the internet: it connects out to the matchmaking brokers and STUN servers.
- The server takes commands only from `init.txt` and its own console. It has no remote console, and never
  runs a program or a script.
- Check the download against `SHA256SUMS` (`certutil -hashfile halo-server.exe SHA256`).

`DEDICATED_SERVER.md`, "Security", says what the server does against hostile traffic. Vitas play only Vitas:
PC builds of the game cannot join this server (see "Vitas only" in the guide).

## Licence

Halo CE for PS Vita's code is free software under the GNU General Public License version 3 only (`LICENSE`);
its source is at <https://github.com/BirchWoodGod/halo-ce-vita>. `licenses\` holds the notices of the libraries
built into the server. Halo and its data are Microsoft's; nothing of the game's data is in this package.
