# Schematrix Rain

A small arcade game for the Kode Dot. Green letters fall like the rain of an old terminal, and you catch the ten letters of SCHEMATRIX in order. Spell the whole word and the screen shows it off, one large letter at a time, each in a colour of its own.

<p align="center">
  <img src="docs/letters.png" alt="The ten large letters of SCHEMATRIX, each in its own colour on black" width="100%">
</p>

## What you need

- A **Kode Dot** with kodeOS.

Nothing else. No module, no card, no network.

## Using it

1. Start Schematrix Rain from Apps.
2. Press any button of the pad, or touch the glass, to begin.
3. Move the catcher with **Left** and **Right**, or slide a finger across the glass.
4. The word at the top shows what you have. The letter with the mark under it is the one to catch next.
5. Press the bottom button (BOT) at any time to go back to kodeOS.

## What it does

- **Catch in order.** The right letter lights up in the word, with a click and a green LED.
- **Three lives.** A wrong letter costs one, with a buzz and a red LED. A letter you let fall costs nothing.
- **Levels.** Every full word is a level. The letters fall faster and come more often.
- **The word screen.** A full word plays the ten letters as large as the glass takes, on the pure black of the AMOLED, then the whole word on navy with the colour strip of schematrix.com.tr. The LED follows the colour of each letter.

## Not there yet

- **No high score.** The score is gone when the app ends.
- **No sound.**

---

## Building

- ESP-IDF **v6.1**, active in the terminal.
- The kode SDK, pinned in `main/idf_component.yml` and fetched by the component manager on the first build. The app names two of its components, `kode` and `kode_screen`.

```bash
idf.py build
```

The image is `build/schematrix_rain.bin`.

## Installing a build

Connect the Kode Dot over USB-C, close any browser tab that holds its serial port, and flash.

```bash
idf.py flash
```

The image goes to the board's mailbox. kodeOS installs it and starts it. From an app that does not start, hold BOT and LEFT for about a second, which is a hardware reset back to kodeOS.

## How it is made

- **One file, one loop.** `main/app_main.c` runs the whole game in `app_main()` with the blocking calls of `kode.h`. It reads the pad and the touch panel, moves the letters and draws only what changed on a canvas the size of the glass.
- **No font on the board.** The falling letters are a 5 by 7 block font inside the source. The large letters are in `main/schematrix_art.h`, made on a computer from Tektur ExtraBold and stored as filled rectangles, so a letter is a few hundred `kode_fill_rect()` calls.

## Credits and licence

- Built on the [kode SDK](https://github.com/kodediy/kode-sdk) and started from the [kode app template](https://github.com/kodediy/kode-app-template), both by Kode. Kode, Kode Dot and kodeOS are their trademarks.
- The large letters are drawn from [Tektur](https://github.com/hyvyys/Tektur), Copyright 2023 The Tektur Project Authors, under the SIL Open Font License 1.1.

GPL-3.0-or-later. See `LICENSE` and `NOTICE.md`.
