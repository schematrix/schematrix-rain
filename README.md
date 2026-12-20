# Schematrix Rain

A two-level arcade game for the Kode Dot, made by Schematrix. In level 1 you hop from box to box across a blue sky and pick up the letters of KODE. In level 2 green letters fall like the rain of an old terminal, and you catch the ten letters of SCHEMATRIX in order. Finish both and the two names share one card.

<p align="center">
  <img src="docs/screens.png" alt="Nine screens of the game, from the first screen to the last card" width="100%">
</p>

The picture comes from a simulation of the game on a computer, so the small text is not in the board's own font.

<p align="center">
  <img src="docs/letters.png" alt="The ten large letters of SCHEMATRIX, each in its own colour on black" width="100%">
</p>

## What you need

- A **Kode Dot** with kodeOS.

Nothing else. No module, no card, no network.

## Using it

1. Start Schematrix Rain from Apps.
2. Press any button of the pad, or touch the glass, to begin.
3. **Level 1, Sky Hop.** Hold a button, or a finger on the glass, to charge. The bar at the bottom runs up and back down. Let go to jump, and the charge at that moment is the power of the jump.
4. **Level 2, Matrix Rain.** Move the catcher with **Left** and **Right**, or slide a finger across the glass. The letter with the mark under it is the one to catch next.
5. Press the bottom button (BOT) at any time to go back to kodeOS.

## What it does

- **Sky Hop.** Eight hops over boxes that get narrower and further apart. Every second box is yellow and carries a letter, K, O, D and E. A fall costs a life and puts you back on the last box.
- **Matrix Rain.** The right letter lights up in the word, with a click and a green LED. A wrong letter costs a life, with a buzz and a red LED. A letter you let fall costs nothing.
- **Three lives a level.**
- **A screen for each name.** After level 1 the letters of KODE fill the glass one by one in the colours of the Kode Dot's own palette. After level 2 the ten letters of SCHEMATRIX do the same on the pure black of the AMOLED, each in a colour of its own, and a last card puts both names together. The LED follows the colour of each letter.
- **Rounds.** After the last card the two levels start again, faster.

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

- **One file, one loop.** `main/app_main.c` runs the whole game in `app_main()` with the blocking calls of `kode.h`. It reads the buttons and the touch panel, moves what moves and draws only what changed on a canvas the size of the glass.
- **No font on the board.** The falling letters and the letters of KODE are a 5 by 7 block font inside the source. The large letters of SCHEMATRIX are in `main/schematrix_art.h`, made on a computer from Tektur ExtraBold and stored as filled rectangles, so a letter is a few hundred `kode_fill_rect()` calls.

## Credits and licence

Schematrix Rain is an independent project by Schematrix.

- Built on the [kode SDK](https://github.com/kodediy/kode-sdk) and started from the [kode app template](https://github.com/kodediy/kode-app-template), both by Kode. Kode, Kode Dot and kodeOS are their trademarks.
- The large letters are drawn from [Tektur](https://github.com/hyvyys/Tektur), Copyright 2023 The Tektur Project Authors, under the SIL Open Font License 1.1.

GPL-3.0-or-later. See `LICENSE` and `NOTICE.md`.
