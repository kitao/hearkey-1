# Building and testing

HearKey-1 is designed to run on the physical FM-1. The following build is a reference for the [instrument](#the-instrument). Verify physical operation separately after Web acceptance.

## Run it in a browser

You need Python 3.10 or later and the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html) 5.0.3 with `emcc` on the path.

```sh
python3 tools/build_web.py
```

This writes `build/hearkey-1.html`, the manufacturer's Workbench with the firmware and its sounds in it. It works without a network. Open it in a browser and press **PLAY**. The browser remembers your progress for each address, so always open the file from the same place.

## Test it

```sh
python3 tests/run.py
```

This uses a C compiler with AddressSanitizer and UndefinedBehaviorSanitizer. Each invocation runs every requested check. The runner reports build and test times separately. It reuses compiled files when the compiler version, options, sources, project headers, linked library and outputs still match. A fresh build directory starts from scratch. The tests run the real program without waiting for the music, press the keys and buttons of a simulated panel and read its display, its lamps and its memory. Give the names of tests to run only those, for example `python3 tests/run.py judge`. Include `curriculum/course.md` when checking a separate build directory. The lesson test reads the table directly.

```sh
python3 tests/page_test.py
```

This checks that the page is the Workbench as the manufacturer has published it. Chromium and WebKit each run two independent sessions in parallel. One tests the controls and the two tabs that share progress. The other follows both reference notes and the phone layout. The order of gestures in each route stays the same. The test measures the sound inside the page and reloads it in the middle of a lesson. It needs `pip install playwright` and `playwright install chromium webkit`. Nothing reaches the loudspeakers.

## The instrument

The program is made for the FM-1 and follows the structure of the [FM1 Open SDK](https://github.com/m-vave/fm1_open) at commit `4c7496daac04a95ff10d1afdcc8f9ead2dbabc41`. It adds `app/hearkey`, `web/hearkey`, `tests`, `tools/build_web.py` and `curriculum`. It replaces `app/screen.c`, mixes its cues in `app/audio_output.c`, reads quick strokes of the keys more carefully in `app/board`, and has a product number of its own in `app/version.h`.

`build.bat` is the SDK's own build for Windows. It needs the toolchain that the [README of the SDK](https://github.com/m-vave/fm1_open/blob/4c7496daac04a95ff10d1afdcc8f9ead2dbabc41/README.md) names. Where its messages point to README.md, they mean that one.

This version has not yet been built for the instrument or tried on it. That begins after the Web version has been accepted. Before a first installation, back up your projects and voices with the [manufacturer's Workbench](https://open.m-vave.com/fm1-workbench).
