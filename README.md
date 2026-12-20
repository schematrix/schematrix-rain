# Hop and Rain

A three-level arcade game for the Kode Dot, made by Schematrix. A little microchip hops from box to box across a living sky and picks up the letters of KODE. Then its wings open, night falls, and it flies through a rain of meteors to pick up the ten letters of SCHEMATRIX. At dusk it comes down on its jet and lands on an island. The game ends on the beach, stretched out on a lounger with a drink, with both names side by side.

<p align="center">
  <img src="docs/screens.png" alt="Eight screens of the game, from the first screen through the three levels to the beach at the end" width="100%">
</p>

The picture comes from a simulation of the game on a computer.

## What you need

- A **Kode Dot** with kodeOS.

Nothing else. No module, no card, no network.

## Using it

1. Start Hop and Rain from Apps.
2. Press any button of the pad, or touch the glass, to begin.
3. **Level 1, Sky Hop.** Hold a button, or a finger on the glass, to charge. The bar at the bottom runs up and back down. Let go to jump, and the charge at that moment is the power of the jump.
4. **Level 2, Meteor Flight.** Fly with the four buttons of the pad, or put a finger on the glass and the hero flies to a place just above it. Keep clear of the meteors and fly into the letters.
5. **Level 3, Island Landing.** Hold **Up** or the top button to burn the jet, and steer with **Left** and **Right**. A finger on the glass burns the jet too, and the hero leans towards it. Land on the striped pad while its lamps are green.
6. Press the bottom button (BOT) at any time to go back to kodeOS.

## What it does

- **Sky Hop.** Eight hops over boxes that get narrower and further apart. Every second box is yellow and carries a letter, K, O, D and E. A fall costs a life and puts you back on the last box. Clouds drift past in two layers, birds cross the sky and dust rises where the hero lands.
- **Meteor Flight.** Stars stream past in three layers and meteors fall with tails of fire, more of them and faster with every letter. The letters of SCHEMATRIX come down one at a time, each in a colour of its own. A letter you miss comes again. A meteor costs a life, and the hero flickers for a moment while nothing can hit it.
- **Island Landing.** Three landings, each pad narrower than the last. The lamps at the ends of the pad are green when the hero is slow enough and blink red when it is not. A hard landing or a miss into the sea costs a life. The fuel left is added to the score.
- **Three lives a level.**
- **The beach.** A striped sun, light swaying on the sea, a palm, and the hero on a lounger in its sunglasses, sipping a drink. The two names come up in the same letters and the same colour, each line centred. After a few seconds a PLAY AGAIN button appears, and nothing starts until a button is pressed.
- **Haptics and the LED** follow the game, and the LED takes the colour of each letter picked up.
- **Rounds.** After the beach the three levels start again, harder.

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

- **One file, one loop.** `main/app_main.c` runs the whole game in `app_main()` with the blocking calls of `kode.h`. Each frame it paints the sky back where something moved, moves it and draws it again, on a canvas the size of the glass.
- **Pictures as rectangles.** The hero, the birds, the sun, the palm and the lettering are in `main/game_art.h`. Each is a small grid of pixels stored as the filled rectangles that cover it, so the app draws it at any whole scale with `kode_fill_rect()` and carries no image file and no font.
- **The lettering** is Tektur ExtraBold drawn nine pixels high, which gives both names the same blocky letters. Every word and the score on the glass use it, so the app never calls the board's text font.

## Credits and licence

Hop and Rain is an independent project by Schematrix.

- Built on the [kode SDK](https://github.com/kodediy/kode-sdk) and started from the [kode app template](https://github.com/kodediy/kode-app-template), both by Kode. Kode, Kode Dot and kodeOS are their trademarks.
- The lettering is drawn from [Tektur](https://github.com/hyvyys/Tektur), Copyright 2023 The Tektur Project Authors, under the SIL Open Font License 1.1.

GPL-3.0-or-later. See `LICENSE` and `NOTICE.md`.
