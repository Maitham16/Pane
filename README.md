# Pane

A Windows-style desktop inside one Mac app, written in C++17 with Qt Widgets. It runs on macOS without a virtual machine. You can move and tile its built-in tools. It has no Windows kernel, emulator or support for running Windows executables.

![Pane running Paint on the Halo desktop](preview.jpg)

## Run on a Mac

Use Apple’s Command Line Tools and the open-source Qt 6 desktop kit. The build was tested with Qt 6.8.3 for macOS and Apple Clang on Apple Silicon. The editor in the video is VS Code.

1. Install the Command Line Tools with `xcode-select --install` if you do not already have them.
2. Install Qt Base for macOS using the [Qt open-source installer](https://www.qt.io/download-qt-installer-oss). Choose the macOS desktop kit.
3. Open Terminal in the extracted project directory. If qmake is on your PATH, skip the first command. Otherwise point QT_ROOT at your kit, adjusting the version as needed.

```sh
export QT_ROOT="$HOME/Qt/6.8.3/macos"
./build
./Pane
```

Use the same folder for main.cpp, Canvas.h, build and art. The build script invokes clang++, links the Qt Core, Gui and Widgets frameworks dynamically, and writes a local qt.conf. Keep the art directory next to the executable. The [starter ZIP](https://github.com/Maitham16/Pane/archive/refs/tags/starter.zip) contains the build setup. Create an empty main.cpp there to start from scratch. Create Canvas.h when the drawing section begins. Copy the art folder from the [finished project](https://github.com/Maitham16/Pane/archive/refs/heads/master.zip) when you reach the final visual pass.

## Try it

- Open **Notes**, type a line, click its X and bring it back from the taskbar. Quit Pane and relaunch to check the text again.
- Right-click the desktop for Paint, Notes, Orbit, Settings, tiling, cascading or hiding all windows. A taskbar button has its own right-click menu. Press Command-1 for Notes and Command-2 for Paint.
- **Paint** uses a fixed 1,200 × 750 canvas. Select Brush, Eraser, Line, Box, Oval or Fill. Change the width, click a color swatch or choose a custom color. Solid fills boxes and ovals. Right-click on the paper for the drawing commands.
- Use **Open** to place a PNG or JPEG on the sheet. It replaces the working image, with Undo available. Use **Export PNG** to keep named copies. Undo and redo retain up to 24 edits in memory per session. Clearing is reversible. The eraser paints white.
- **Files** shows the local project data folder. Double-click Painting.png to reopen Paint or Note.txt to bring Notes forward. Choose **Show folder in Finder** in Start for direct access.
- **Settings** switches between two skies painted in C++ and the original Halo render.
- Open **Orbit** and move the pointer. The app rotates a sphere of 780 points and projects them in depth order. Tile it beside Notes with **Start → Tile windows**.
- Click an active taskbar button to hide the window. Click again to restore it.

Paint automatically saves the current sheet as Painting.png on release. Notes is one plain-text scratchpad. It replaces its local Note.txt on each edit with QSaveFile. If the title shows a failed save, keep the app open and retry with Command-S. Avoid editing the file externally or running two copies at once. The last successful write wins. No cloud account is used.

## Regression test

Run `./test` with the same Qt kit. The test uses Qt's offscreen platform, checks Paint tools, resizing, cancellation, save failure, right-click menus and the taskbar after close and minimize, writes a UTF-8 note, and verifies that the file and wallpaper survive a fresh process. Its unique test folder is separate from the normal scratchpad.

## License

Pane source and original artwork are under the [MIT license](LICENSE). Qt is a separate dependency under its [own licensing terms](https://doc.qt.io/qt-6/licensing.html). This independent project has no affiliation with Microsoft or Apple.
