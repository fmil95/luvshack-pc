# South Park: Chef's Luv Shack, PC port

A native Windows build of the PlayStation game (USA, SLUS-00997), made from its
[decompilation](https://github.com/fmil95/luvshack-decomp). The game's own C
is compiled for x86 and linked to a new implementation of the PlayStation
libraries (`psx.dll`). There is no PS1 CPU, GPU, GTE or memory map underneath.

You need your own disc image (`.cue` with its `.bin`): put it in the `disk` folder next
to the launcher, with any names. Nothing from the game is
included here.

## Building

Visual Studio 2022 (C++ desktop workload), CMake and Python 3. The decompilation
is a submodule in `decomp/`, on its `pc-port` branch, which has the port's changes.

    git clone https://github.com/fmil95/luvshack-pc
    cd luvshack-pc
    git submodule update --init
    cmake -S . -B build -A Win32
    cmake --build build --config Release

This gives `launcher.exe`, `luvshack.exe` and `psx.dll` in `build/bin/Release`.
Move your disc image to the empty `disk` folder there and start the launcher: it sets
the video options and starts the game. If there is no image in `disk`, it lets you
choose one elsewhere (`disc=` in `luvshack.ini`, a file or a folder). It is a 32-bit program because the game keeps pointers in
32-bit fields.

There are two builds:

| | |
| --- | --- |
| `--config Release` | optimized (`/O2`): the one to play |
| `--config Debug` | not optimized at all (`/Od`, what `-O0` is elsewhere), in `build/bin/Debug`: for stepping through the code |

Only Debug comes with `.pdb` and `.map` files, so only its crash reports in
`luvshack.log` have the names of the functions. The first line of the log says
which build ran. Both need the same C runtime.

## Controls

Set in the launcher, for up to four players: a second, third and fourth player are
there when their controller is on, or when they have been given keys.

| | Keyboard (player 1) | Controller |
| --- | --- | --- |
| Move | arrows | D-pad or left stick |
| Cross: accept, join | Z or Enter | A |
| Square: leave, back | S | X |
| Start: pause | V or Backspace | Start |

Enter or Space skips each of the logos when the game starts. Pressing Escape twice within a
second closes the game.

F12 saves a screenshot: the picture as large as the window shows it, without the black bars, as
a `.png` in the `screenshots` folder next to the game.

**Hide loading CD-ROM** in the launcher (on at first) takes away the disc that fills up in the corner while
the game loads; the last picture stays as it was.

## Smoothing

- **Scaling**: how the finished picture is fitted to the window. Nearest (at first)
  keeps the pixels hard; Bilinear evens out their sizes.
- **Filtering**: Bilinear smooths the drawings themselves, inside and along their outlines.
  Off at first, as the art is flat colors and sharp lines. It needs the Direct3D 11
  renderer and an Internal Reso above 1x.

## Widescreen

The picture is 4:3, with black bars where the screen is wider. With
`horplus=1` in `luvshack.ini` (there is no option for it in the launcher), the three
minigames whose world scrolls past the PS1's screen show more of it at the sides
instead: Stampede, Parachute and Pizza Patrol. Every other screen is a painting that ends where the PS1's screen does, so
those stay 4:3. Parachute goes no wider than its shore, which on screens wider than
16:9 or so leaves narrow bars.

`pillarbox=0` in `luvshack.ini` stretches the 4:3 picture to the whole screen.
