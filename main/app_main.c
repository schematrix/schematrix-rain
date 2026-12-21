/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file app_main.c
 * @brief Retro Owl: fifteen small arcade games with one owl, played as a story or one at a time.
 *
 * STORY plays the games as levels, one after another. Every level won is worth
 * one letter of KODE X SCHEMATRIX: the letter drops into the owl's bag, and the
 * owl dresses for the level that comes next. GAMES plays any one of them in
 * full: it goes on, harder and harder, until the lives run out, and its best
 * score is kept.
 *
 * Level 1, Sky Hop: hold a button to charge a jump, let go to hop from box to
 * box across a living sky, and pick up four golden feathers.
 * Level 2, Meteor Flight: the owl's wings open; fly through a rain of
 * meteors and pick up ten stars.
 * Level 3, Island Landing: come down on the jet and land softly on three
 * pads, each narrower than the last.
 * Level 4, Neon Run: strap the jet on and fly over a neon city at sunset; hold to rise, let
 * go to sink, keep clear of the laser gates and the rockets, and pick up
 * twelve power cells in three waves, each faster than the last.
 * Level 5, Ice Climb: run on the ice and jump from ledge to ledge up a tower
 * that sinks faster and faster; the faster the run the higher the jump, and
 * several floors in one jump start a combo.
 * Level 6, Owl Breaker: the owl carries a plank; keep the ball in play and
 * break the wall.
 * Level 7, Owl Parade: lead the owlets across the meadow; each one picked up
 * joins the line, and the line must not walk into itself.
 * Level 8, Gloom Owl: dark halls seen through the owl's own eyes; turn, walk,
 * and catch twelve ghosts in the lantern's beam before they reach the owl.
 * Level 9, Maze Owl: a garden of hedges, grown anew each time; eat every
 * firefly, keep away from the foxes, and after a moonberry chase them.
 * Level 10, Bouncy Owl: the owl rolls and bounces through a maze of bricks. A pump blows it up and a valve lets
 * its air out; big, it floats on water and fits only the large hoops, small, it sinks and slips through the
 * narrow ways. Rubber throws it higher bounce by bounce; every hoop collected opens the way out.
 * Level 11, Owl Stack: a crane swings a flat over the tower; let it go at the
 * right moment, floor on floor, while the tower starts to sway.
 * Level 12, Sling Owl: pull the sling back and let the owl fly at a fort of
 * crates; break the wood, mind the stone, and leave no fox standing.
 * Level 13, Owl Raid: the owl flies over the hills at night and shoots down what comes at it, wave after wave,
 * until the big one comes.
 * Level 14, Owl Drop: ledges rise up a shaft towards the thorns at its top; roll off each onto the next below,
 * and never be carried to the top.
 * Level 15, Mist Ferry: a hooded ferryman poles the owl's raft through the mist and asks riddles and hard
 * choices on the way; the far shore weighs what was taken against what was given.
 * The end: a beach at sunset, sunglasses on, and the letters won so far.
 *
 * The whole game runs in app_main()'s task with the blocking calls of kode.h:
 * a loop that reads the buttons and the touch panel, paints the ground back
 * where something moved, moves it and draws it again, on a canvas the size of
 * the glass.
 */
#include <math.h>
#include <setjmp.h>
#include <string.h>

#include "esp_heap_caps.h"

/* The game paints every pixel of every frame itself: built for speed whatever the project's setting is. */
#pragma GCC optimize ("O2")

#include "kode.h"

#include "game_art.h"

/* The name on the launcher's pill and its category. */
KODE_APP_MANIFEST("Retro Owl", "games");

/* ---- The glass ---- */

#define GLASS_W 410   /**< Width of the canvas, the whole glass. */
#define GLASS_H 502   /**< Height of the canvas. */

/* ---- Colours ---- */

#define COL_BLACK    0x000000U   /**< Black. */
#define COL_PEARL    0xF1EBDCU   /**< The pearl white of the lettering. */
#define COL_LIME     0xC6FF00U   /**< Lime. */
#define COL_PINK     0xFF95F2U   /**< Pink. */
#define COL_TOMATO   0xFF4930U   /**< Tomato. */
#define COL_SKYBLUE  0x8CCBFFU   /**< Sky blue. */
#define COL_SUN      0xFFD84DU   /**< Sun yellow. */
#define COL_VIOLET   0xB48CFFU   /**< Violet. */
#define COL_MINT     0x5CF2C0U   /**< Mint. */
#define COL_ORANGE   0xFF9A3CU   /**< Orange. */
#define COL_AQUA     0x2FD3E8U   /**< Aqua. */
#define COL_NAVY     0x151F45U   /**< Deep navy. */
#define COL_YELLOW   KODE_YELLOW       /**< The Kode Dot's Bold Yellow. */
#define COL_YELLOW_LOW 0xD08A00U       /**< That yellow in shade. */
#define COL_PAPER    KODE_LIGHT_GREY   /**< The Kode Dot's Light Grey. */
#define COL_GREY     KODE_GREY         /**< The Kode Dot's Medium Grey. */
#define COL_CLOUD_FAR 0xD6ECFAU  /**< A cloud far away. */
#define COL_HALO     0x7FCBF3U   /**< The glow round the day's sun. */
#define COL_DAYSUN   0xFFF2B0U   /**< The day's sun. */
#define COL_DIM_DAY  0x3D9BD6U   /**< A letter of KODE not picked up yet. */
#define COL_DIM_NIGHT 0x2E356AU  /**< A letter of SCHEMATRIX not picked up yet. */
#define COL_BAR_TRACK 0x0A5A8EU  /**< The power bar where it is empty. */
#define COL_ROCK     0x5A4636U   /**< A meteor. */
#define COL_ROCK_LIT 0x8E7258U   /**< Its lit side. */
#define COL_SEA      0x151F45U   /**< The sea at dusk. */
#define COL_SAND     0xF2D89CU   /**< The sand. */
#define COL_SAND_LIT 0xFFECC0U   /**< The sand's bright edge. */
#define COL_SAND_LOW 0xE0BE7AU   /**< A ripple in the sand. */
#define COL_PALM     0x0A0F26U   /**< The palm against the light. */

/* ---- Both levels ---- */

#define FRAME_MS     33U   /**< One frame. */
#define LIVES        3     /**< Lives of a level. */
#define BANDS        6     /**< Bands of colour of a sky, top to bottom. */
#define BAND_H       84    /**< Height of a band; the last one runs to the bottom. */
#define SKY_STEP     7     /**< Height of one step of the shading from a band's colour to the next. */
#define HUD_Y        98    /**< Top of the line with the lives and the score. */
#define HUD_H        26    /**< Its height, enough for the body font. */
#define FIELD_TOP    128   /**< Nothing that moves is drawn above this: the word and the line under it stay whole. */
#define LIFE_X       48    /**< Centre of the first life. */
#define LIFE_PITCH   22    /**< From one life to the next. */
#define LIFE_R       7     /**< Radius of a life. */
#define SCORE_X      372   /**< Right edge of the score. */
#define SCORE_W      150   /**< Width cleared before the score is drawn again. */
#define SCORE_SCALE  2     /**< Pixels of glass to one of the score's digits. */
#define SCORE_DROP   4     /**< How far under the line's top the score sits. */
#define LABEL_SCALE  2     /**< Pixels of glass to one of a small line of words. */
#define PRESS_Y      436   /**< Top of PRESS A BUTTON, where the glass is still wide. */
#define SPARKS       28    /**< Sparks alive at once. */
#define HERO_PX      16    /**< Width and height of the hero's picture, in its own pixels. */
#define HERO_SCALE   2     /**< Pixels of glass to one of the hero's in the levels. */
#define HERO_SIZE    (HERO_PX * HERO_SCALE)   /**< The hero on the glass. */
#define WING_PX      10    /**< Width of a wing's picture. */
#define BLINK_EVERY  96    /**< Frames between two blinks. */
#define BLINK_FRAMES 5     /**< Frames a blink lasts. */

/* ---- Level 1, Sky Hop ---- */

#define CLOUDS       5     /**< Clouds. */
#define CLOUD_H      14    /**< Height of a cloud's body. */
#define CLOUD_TOP    154   /**< The highest a cloud's body floats. */
#define CLOUD_LOW    268   /**< The lowest. */
#define BIRDS        2     /**< Birds. */
#define BIRD_SCALE   2     /**< Pixels of glass to one of a bird's. */
#define DAYSUN_X     322   /**< Centre of the day's sun. */
#define DAYSUN_Y     186   /**< Its centre's row. */
#define DAYSUN_R     22    /**< Its radius. */
#define DAYSUN_HALO  32    /**< Radius of its glow. */
#define HOP_BOXES    9     /**< Boxes of the level: the first and eight hops. */
#define KODE_LEN     4     /**< Letters of KODE, and feathers of level 1. */
#define BOX_H        28    /**< Height of a box. */
#define BOX_EDGE     4     /**< Height of a box's light top and of its shade. */
#define BOX_W_FIRST  84    /**< Width of the first box. */
#define BOX_W_STEP   5     /**< How much narrower each next box is. */
#define BOX_W_MIN    46    /**< The narrowest box. */
#define BOX_TOP_MIN  296   /**< The highest a box's top goes. */
#define BOX_TOP_MAX  388   /**< The lowest. */
#define BOX_TOP_STEP 56    /**< The most a box sits above or below the one before. */
#define BOX_ANCHOR_X 44    /**< Where the box the hero stands on sits on the glass. */
#define GAP_MIN      46    /**< The least gap between two boxes. */
#define GAP_BASE     100   /**< The widest gap of the first hop. */
#define GAP_STEP     8     /**< How much wider the gap may get each hop. */
#define GAP_MAX      160   /**< The widest gap. */
#define PRIZE_SCALE  3     /**< Pixels of glass to one of a letter over a box. */
#define PRIZE_RISE   54    /**< How far over the box the letter's top floats, at rest. */
#define PRIZE_BOB    8     /**< Steps of a letter's bobbing. */
#define SLIDE_FRAMES 10    /**< Frames the sky takes to slide to the next box. */
#define HOP_SQUASH   10    /**< How much shorter the hero gets at a full charge. */
#define LAND_SLACK   8     /**< How far past a box's edge the hero's middle may land. */
#define FALL_Y       430   /**< A hero whose top is under this has fallen. */
#define CHARGE_STEP  0.032f   /**< Charge gained a frame, of 1. */
#define POWER_MIN    0.15f    /**< The power of the shortest press, of 1. */
#define JUMP_VX_BASE 2.5f     /**< Pixels a frame forward at no power. */
#define JUMP_VX_GAIN 6.0f     /**< Added at full power. */
#define JUMP_VY_BASE 10.0f    /**< Pixels a frame up at no power. */
#define JUMP_VY_GAIN 5.0f     /**< Added at full power. */
#define GRAVITY      0.9f     /**< Pixels a frame, a frame. */
#define BAR_X        60    /**< Left edge of the power bar. */
#define BAR_Y        456   /**< Its top. */
#define BAR_W        290   /**< Its width. */
#define BAR_H        12    /**< Its height. */
#define HOPWORD_SCALE 5    /**< Pixels of glass to one of KODE at the top. */
#define HOPWORD_Y    40    /**< Its top. */
#define HINT_Y       426   /**< Top of the hint, over the power bar. */
#define POINTS_HOP   5U    /**< Points of a hop, times the round. */
#define POINTS_PRIZE 25U   /**< Points of a letter of KODE, times the round. */

/* ---- Level 2, Meteor Flight ---- */

#define WORD_LEN     10    /**< Letters of SCHEMATRIX, and stars of level 2. */
#define FLYWORD_SCALE 4    /**< Pixels of glass to one of SCHEMATRIX at the top. */
#define FLYWORD_Y    42    /**< Its top. */
#define FLYWORD_MARK_H 4   /**< Height of the mark under the next letter. */
#define STARS        34    /**< Stars streaming past. */
#define PLANET_X     104   /**< Column of the middle of the planet that drifts by. */
#define METEORS      5     /**< Meteors at once, at most. */
#define METEORS_BASE 2     /**< Meteors at once at the start. */
#define METEOR_TAIL  3     /**< Pieces of a meteor's tail. */
#define PICK_SCALE   4     /**< Pixels of glass to one of the letter to pick up. */
#define PICK_WAIT_MIN 22   /**< The least frames between a letter picked up and the next one. */
#define PICK_WAIT_MAX 44   /**< The most. */
#define FLY_SCALE    3     /**< Pixels of glass to one of the hero's in flight. */
#define FLY_SIZE     (HERO_PX * FLY_SCALE)   /**< The hero's body in flight. */
#define FLY_SPEED    6.5f  /**< Pixels a frame the hero flies with the pad. */
#define FLY_TOUCH    9.0f  /**< Pixels a frame, at most, towards a finger. */
#define FLY_MIN_X    44    /**< The body's left limit: the wing beside it stays on the glass. */
#define FLY_MAX_X    (GLASS_W - 44 - FLY_SIZE)    /**< Its right limit. */
#define FLY_MIN_Y    (FIELD_TOP + 8)              /**< Its upper limit. */
#define FLY_MAX_Y    (GLASS_H - 76 - FLY_SIZE)    /**< Its lower limit, clear of the round corners. */
#define HIT_INSET    13    /**< How far inside its picture the hero is hit: only its core counts. */
#define SHIELD_FRAMES 80   /**< Frames nothing can hit the hero after a hit. */
#define POINTS_LETTER 10U  /**< Points of a letter of SCHEMATRIX, times the round. */
#define POINTS_WORD  100U  /**< Points of the whole word, times the round. */

/* ---- Level 3, Island Landing ---- */

#define LAND_STAGES  3     /**< Landings of the level. */
#define PAD_TOP      416   /**< Top of the landing pad. */
#define PAD_H        8     /**< Its height. */
#define PAD_STRIPE   12    /**< Width of one of its stripes. */
#define PAD_W_FIRST  124   /**< Width of the first pad. */
#define PAD_W_STEP   24    /**< How much narrower each next pad is. */
#define PAD_W_MIN    66    /**< The narrowest pad. */
#define PAD_INSET    6     /**< How far inside the pad's ends the hero's middle must come down. */
#define ISLAND_H     16    /**< Height of the sand under the pad. */
#define ISLAND_SPAN  18    /**< How far the sand runs past each end of the pad. */
#define LAMP         8     /**< Side of a lamp at each end of the pad. */
#define SINK_DEPTH   18    /**< How far past the pad's top a hero that missed falls before it is lost. */
#define LAND_GRAVITY 0.10f /**< Pixels a frame, a frame, down. */
#define LAND_THRUST  0.26f /**< Pixels a frame, a frame, up, while the jet burns. */
#define LAND_SIDE    0.22f /**< Pixels a frame, a frame, sideways, while steered. */
#define LAND_DRAG    0.985f /**< What is left of the sideways speed each frame. */
#define LAND_VX_MAX  4.0f  /**< The fastest sideways. */
#define LAND_VY_MAX  7.0f  /**< The fastest down. */
#define LAND_VY_MIN  -4.0f /**< The fastest up. */
#define LAND_SAFE_VY 2.4f  /**< The fastest down a landing may be. */
#define LAND_SAFE_VX 2.6f  /**< The fastest sideways a landing may be. */
#define FUEL_FULL    100.0f /**< A full tank. */
#define FUEL_BURN    0.55f /**< Fuel a frame while the jet burns. */
#define FUEL_LESS    10.0f /**< Fuel less in the tank each round. */
#define FUEL_MIN     60.0f /**< The least a tank starts with. */
#define PIP_W        44    /**< Width of a mark at the top, one a landing. */
#define PIP_H        12    /**< Its height. */
#define PIP_GAP      14    /**< Between two marks. */
#define PIP_Y        54    /**< Their top. */
#define LAND_KINDS   6     /**< Kinds of landing, met in turn: each stage of the game brings other ones. */
#define LAND_WIND    1U    /**< A landing in a side wind. */
#define LAND_SLIDE   2U    /**< A landing on a pad that drifts along the sea. */
#define LAND_SPIRE   4U    /**< A landing with a rock standing in the way. */
#define SPIRE_W      34    /**< Width of that rock. */
#define POINTS_LAND  20U   /**< Points of a landing, times the round, before the fuel left is added. */

/* ---- Level 4, Neon Run ---- */

#define RUN_TOP      138   /**< Bottom of the ceiling's rail: the highest the hero's top goes. */
#define RUN_FLOOR    434   /**< Top of the floor's rail: the lowest the hero's feet go. */
#define RAIL_H       4     /**< Height of a rail. */
#define RUN_X        74    /**< The hero's left edge; it never moves sideways. */
#define PACK_PX      3     /**< Width of the jet on the hero's back, in the hero's pixels. */
#define RUN_SCALE    3     /**< Pixels of glass to one of the hero's in level 4. */
#define RUN_SIZE     (HERO_PX * RUN_SCALE)   /**< The hero on the glass there. */
#define RUN_HIT      10    /**< How far inside its picture the hero is hit. */
#define RUN_GRAVITY  0.60f /**< Pixels a frame, a frame, down. */
#define RUN_LIFT     1.30f /**< Pixels a frame, a frame, up, while the jet burns. */
#define RUN_VY_UP    (-8.5f) /**< The fastest up. */
#define RUN_VY_DOWN  9.5f  /**< The fastest down. */
#define RUN_PACE     3.6f  /**< Pixels a frame the tunnel runs past in the first wave. */
#define RUN_PACE_WAVE 0.8f /**< Added each wave. */
#define RUN_PACE_ROUND 0.5f /**< Added each round. */
#define RUN_PACE_MAX 7.5f  /**< The fastest the tunnel runs. */
#define RUN_WAVES    3     /**< Waves of the level. */
#define WAVE_CELLS   4     /**< Power cells of a wave. */
#define RUN_CELLS    (RUN_WAVES * WAVE_CELLS)   /**< Power cells of the level. */
#define GATES        4     /**< Laser gates at once, at most. */
#define GATE_T       12    /**< Thickness of a gate. */
#define GATE_NODE    10    /**< Length of the node at each end of a gate. */
#define GATE_MARGIN  76    /**< The least room between a floating gate and a rail. */
#define SLOT_FIRST   260.0f /**< Pixels of tunnel before the first thing comes, and after a wave. */
#define SLOT_GAP     210.0f /**< Pixels of tunnel from one thing to the next in the first wave. */
#define SLOT_GAP_WAVE 22.0f /**< Less each wave. */
#define ROCKETS      2     /**< Rockets at once, at most. */
#define ROCKET_W     30    /**< Length of a rocket, flame left out. */
#define ROCKET_H     10    /**< Its height. */
#define ROCKET_WARN  46    /**< Frames a rocket is announced at the right edge before it flies. */
#define ROCKET_LOCK  14    /**< The last of those frames, in which the mark no longer follows the hero. */
#define ROCKET_LEAD  6.5f  /**< Pixels a frame a rocket flies faster than the tunnel. */
#define ROCKET_MARK  16    /**< Side of the mark that announces a rocket. */
#define LIGHTS       8     /**< Lights of the traffic in the sky. */
#define CELL_W       14    /**< Width of a power cell. */
#define CELL_H       22    /**< Its height. */
#define CELL_REACH   10    /**< How far outside its picture a cell is picked up. */
#define CELLPIP_W    16    /**< Width of a mark at the top, one a cell. */
#define CELLPIP_H    10    /**< Its height. */
#define CELLPIP_GAP  4     /**< Between two marks of a wave. */
#define CELLPIP_WAVE 12    /**< Between two waves. */
#define CELLPIP_Y    56    /**< Their top. */
#define TICK_Y       (RUN_FLOOR + RAIL_H + 8)   /**< Top of the road's near dashes. */
#define TICK_PITCH   66    /**< From one dash to the next. */
#define TICK_W       22    /**< Length of a dash. */
#define LANE_Y       (RUN_FLOOR + RAIL_H + 26)  /**< Top of the road's nearer, faster dashes. */
#define LANE_PITCH   118   /**< From one of those to the next. */
#define LANE_W       44    /**< Length of one. */
#define CITY_FAR     8     /**< Towers of the far skyline. */
#define CITY_NEAR    6     /**< Towers of the near one. */
#define CITY_HORIZON (RUN_FLOOR - 50)   /**< Where the sky meets the haze the city stands in. */
#define CITY_SUN_TOP (CITY_HORIZON - BEACH_SUN_R)   /**< Top of the sun on that horizon. */
#define CITY_STARS   10    /**< Stars over the city. */
#define POINTS_CELL  15U   /**< Points of a power cell, times the round. */
#define POINTS_RUN   150U  /**< Points of the whole run, times the round. */
#define COL_TICK     0x5A2A7AU   /**< A dash under the floor. */
#define COL_LANE     0x9A3A9AU   /**< A nearer dash of the road. */
#define COL_CITY     0x120830U   /**< A tower of the near skyline. */

/* ---- Level 5, Ice Climb ---- */

#define CLIMB_WALL   22    /**< Width of each of the tower's walls. */
#define CLIMB_LEFT   CLIMB_WALL              /**< Left edge of the way up. */
#define CLIMB_RIGHT  (GLASS_W - CLIMB_WALL)  /**< Its right edge. */
#define CLIMB_BASE   470   /**< The row the ground floor is at when the level begins. */
#define CLIMB_LINE   236   /**< The hero's head never comes above this row: the tower sinks instead. */
#define FLOOR_GAP    58    /**< From one floor to the next. */
#define LEDGE_H      12    /**< Height of a ledge. */
#define ICICLE_H     8     /**< Length of its longest icicle. */
#define LEDGES       10    /**< Ledges kept at once: the ones in view and the next few. */
#define LEDGE_REACH  150   /**< The furthest the middle of a ledge is from the middle of the one below. */
#define LEDGE_SLACK  6     /**< How far past a ledge's end the hero's middle may be and still stand. */
#define CLIMB_FLOORS 36    /**< The top floor. */
#define CLIMB_ZONES  3     /**< Zones of the tower. */
#define ZONE_FLOORS  12    /**< Floors of a zone. */
#define CLIMB_PIP_FLOORS 3 /**< Floors to one mark at the top. */
#define CLIMB_FREE_FLOORS 4 /**< The tower sinks by itself once this floor is reached. */
#define CLIMB_ACCEL  0.55f /**< Pixels a frame, a frame, while running. */
#define CLIMB_VX_MAX 6.5f  /**< The fastest run. */
#define CLIMB_SLIDE  0.93f /**< What is left of the speed each frame on the ice with no button held. */
#define CLIMB_BOUNCE 0.85f /**< What is left of the speed after a wall. */
#define CLIMB_GRAVITY 0.72f /**< Pixels a frame, a frame, down. */
#define CLIMB_JUMP   10.6f /**< Pixels a frame up, for a jump from a standstill. */
#define CLIMB_JUMP_RUN 0.85f /**< Added for each pixel a frame of the run. */
#define CLIMB_VY_MAX 11.0f /**< The fastest fall. */
#define CLIMB_SPIN   4.5f  /**< A jump from a run this fast turns the hero over in the air. */
#define CLIMB_PACE   0.55f /**< Pixels a frame the tower sinks by itself in the first zone. */
#define CLIMB_PACE_ZONE 0.40f /**< Added each zone. */
#define CLIMB_PACE_ROUND 0.15f /**< Added each round. */
#define CLIMB_REST   60    /**< Frames the tower stands still after a fall. */
#define COMBO_FRAMES 100   /**< Frames a combo lasts without another jump of two floors or more. */
#define COMBO_MIN    4     /**< The least floors of a combo that is worth a bonus. */
#define COMBO_BAR_Y  (FIELD_TOP + 30)   /**< Top of the combo's clock on the left wall. */
#define COMBO_BAR_H  120   /**< Its height. */
#define FLAG_H       30    /**< Height of the flag on the top floor. */
#define WALL_COURSE  29    /**< From one course of the walls' stone to the next. */
#define SNOW         14    /**< Snowflakes. */
#define POINTS_FLOOR 5U    /**< Points of a floor, times the round. */
#define POINTS_COMBO 10U   /**< Points of each floor past the first in one jump, times the round. */
#define POINTS_CLIMB 150U  /**< Points of the whole climb, times the round. */
#define COL_WALL     0x16294FU   /**< The tower's walls. */
#define COL_MORTAR   0x223A6BU   /**< The courses of their stone. */

/* ---- Level 6, Owl Breaker ---- */

#define BRK_LEFT     18    /**< Left edge of the wall and of the plank's way. */
#define BRK_RIGHT    392   /**< Their right edge. */
#define BRK_TOP      150   /**< Top of the wall. */
#define BRK_COLS     8     /**< Bricks across. */
#define BRK_ROWS     7     /**< Rows of bricks, at most. */
#define BRK_PATTERNS 5     /**< Walls, one a stage, in turn. */
#define BRICK_W      44    /**< Width of a brick. */
#define BRICK_H      16    /**< Its height. */
#define BRICK_GAP    3     /**< Between two bricks. */
#define BRICK_NONE   0U    /**< No brick. */
#define BRICK_ONE    1U    /**< A brick one hit breaks. */
#define BRICK_TWO    2U    /**< A brick that takes two. */
#define PLANK_Y      412   /**< Top of the plank. */
#define PLANK_H      8     /**< Its height. */
#define PLANK_W      84    /**< Its width. */
#define PLANK_WIDE   124   /**< Its width after a feather. */
#define PLANK_SPEED  7.5f  /**< Pixels a frame it moves. */
#define BALL_SIZE    8     /**< Side of the ball. */
#define BALL_SPEED   5.3f  /**< Pixels a frame it flies in the first stage. */
#define BALL_SPEED_ROUND 0.5f /**< Added each stage. */
#define BALL_SPEED_MAX 8.0f /**< The fastest it flies. */
#define GIFT_SIZE    18    /**< Side of a gift. */
#define GIFT_FALL    2.4f  /**< Pixels a frame it falls. */
#define GIFT_FRAMES  420   /**< Frames a gift lasts. */
#define POINTS_BRICK 5U    /**< Points of a hit on a brick, times the stage. */
#define POINTS_GIFT  20U   /**< Points of a gift caught. */
#define POINTS_WALL  150U  /**< Points of the whole wall. */

/* ---- Level 7, Owl Parade ---- */

#define PAR_COLS     12    /**< Squares of the meadow across. */
#define PAR_ROWS     9     /**< Squares down. */
#define PAR_CELL     32    /**< Side of a square. */
#define PAR_LEFT     13    /**< Left edge of the meadow. */
#define PAR_TOP      140   /**< Its top. */
#define PAR_MAX      16    /**< The longest the parade gets. */
#define PAR_GOAL     12    /**< Owlets to pick up. */
#define PAR_ROCKS    8     /**< Rocks, at most. */
#define PAR_STEP     9     /**< Frames from one step to the next, at first. */
#define PAR_STEP_MIN 4     /**< The fewest. */
#define POINTS_OWLET 15U   /**< Points of an owlet, times the stage. */
#define POINTS_PARADE 150U /**< Points of the whole parade. */
#define COL_GRASS    0x4CA866U   /**< The meadow. */
#define COL_GRASS_LIT 0x58B572U  /**< Its lighter squares. */
#define COL_GRASS_LOW 0x2F7A4BU  /**< Its edge, and tufts. */
#define COL_CAP      0xE5482FU   /**< The owl's scout cap. */
#define COL_CAP_LOW  0xB02E1CU   /**< Its peak. */

/* ---- Level 8, Gloom Owl ---- */

#define MAZE_SIZE    16    /**< Squares along each side of the halls. */
#define VIEW_TOP     FIELD_TOP   /**< Top of the view. */
#define VIEW_H       300   /**< Its height. */
#define VIEW_MID     (VIEW_TOP + (VIEW_H / 2))   /**< The row the owl's eyes are at. */
#define RAY_W        5     /**< Width of a column of the view: one ray each. */
#define RAYS         (GLASS_W / RAY_W)   /**< Columns of the view. */
#define GHOSTS       6     /**< Ghosts about at once, at most. */
#define GHOST_HP     2     /**< Flashes of the lantern a ghost takes. */
#define GHOST_PACE   0.020f /**< Squares a frame a ghost drifts in the first stage. */
#define GHOST_PACE_ROUND 0.004f /**< Added each stage. */
#define GHOST_REACH  0.55f /**< A ghost this near has reached the owl. */
#define GHOST_WIDE   0.38f /**< How far to a side of the beam's middle a ghost is still in it. */
#define GLOOM_GOAL   12    /**< Ghosts to catch. */
#define GLOOM_MAZES  3     /**< Halls, one a stage, in turn. */
#define GLOOM_FOV    0.66f /**< How wide the owl sees: the view's half width at one square ahead. */
#define GLOOM_TURN   0.07f /**< Radians a frame the owl turns. */
#define GLOOM_WALK   0.08f /**< Squares a frame it walks. */
#define GLOOM_GIRTH  0.22f /**< Half the owl's width, in squares. */
#define GLOOM_COOL   9     /**< Frames from one flash of the lantern to the next. */
#define POINTS_GHOST 20U   /**< Points of a ghost, times the stage. */
#define POINTS_GLOOM 200U  /**< Points of all twelve. */
#define COL_GLOOM_CEIL  0x0E0B2EU   /**< The halls' ceiling. */
#define COL_GLOOM_FLOOR 0x1A1730U   /**< Their floor, far off. */
#define COL_GLOOM_NEAR  0x262244U   /**< Their floor, near. */

/* ---- Level 9, Maze Owl ---- */

#define MZ_COLS      11    /**< Squares of the garden across. */
#define MZ_ROWS      9     /**< Squares down. */
#define MZ_CELLS     (MZ_COLS * MZ_ROWS)   /**< Squares in all. */
#define MZ_CELL      34    /**< Side of a square. */
#define MZ_LEFT      18    /**< Left edge of the garden. */
#define MZ_TOP       134   /**< Its top. */
#define MZ_WALL_RIGHT 1U   /**< A hedge on a square's right side. */
#define MZ_WALL_DOWN 2U    /**< A hedge on its lower side. */
#define MZ_NONE      0U    /**< Nothing on a square. */
#define MZ_DOT       1U    /**< A firefly. */
#define MZ_BERRY     2U    /**< A moonberry. */
#define MZ_SEEN      0x80U /**< A mark used while the garden grows. */
#define MZ_EXTRA     8     /**< Hedges taken away at random once every square is reached. */
#define MZ_FOXES     4     /**< Foxes, at most. */
#define MZ_OWL_PACE  11    /**< Frames the owl takes from one square to the next. */
#define MZ_FOX_PACE  14    /**< Frames a fox takes, in the first stage. */
#define MZ_SCARE     240   /**< Frames the foxes run after a moonberry, in the first stage. */
#define MZ_DEN       120   /**< Frames a caught fox stays in its den. */
#define MZ_TOUCH     20    /**< A fox this near, in pixels, has met the owl. */
#define POINTS_FLY   2U    /**< Points of a firefly, times the stage. */
#define POINTS_BERRY 20U   /**< Points of a moonberry. */
#define POINTS_FOX   50U   /**< Points of a fox caught, times how many in a row. */
#define POINTS_GARDEN 200U /**< Points of the whole garden. */
#define COL_LAWN     0x123A2EU   /**< The garden's lawn. */
#define COL_HEDGE    0x2F8F4AU   /**< A hedge. */
#define COL_HEDGE_LIT 0x58C06EU  /**< Its lit edge. */

/* ---- Level 10, Bouncy Owl ---- */

#define BNC_COLS     64    /**< Squares of a course across. */
#define BNC_ROWS     20    /**< Squares down. */
#define BNC_TILE     32    /**< Side of a square. */
#define BNC_TOP      FIELD_TOP   /**< Top of the course's window on the glass. */
#define BNC_VIEW     (GLASS_H - BNC_TOP)   /**< Height of that window. */
#define BNC_COURSES  3     /**< Courses, one a stage, in turn. */
#define BNC_FOES     8     /**< Foes of a course, at most. */
#define BNC_WET      0x80U /**< The bit of a square that says it is under water. */
#define BNC_LETTER   0x7FU /**< The rest of it: its letter. */
#define BNC_INSET    4     /**< How far inside its picture the owl's body is. */
#define BNC_SMALL    24    /**< Side of the small owl's body. */
#define BNC_BIG      40    /**< Side of the big owl's. */
#define BNC_FAR      64    /**< Pitch of the marks on the wall far behind. */
#define BNC_ACCEL    0.45f /**< Pixels a frame, a frame, while rolling. */
#define BNC_ACCEL_FAST 0.70f /**< The same with speed. */
#define BNC_ROLL     0.90f /**< What is left of the speed each frame with no button held. */
#define BNC_VX_MAX   4.2f  /**< The fastest roll. */
#define BNC_VX_FAST  6.5f  /**< The fastest with speed. */
#define BNC_VX_WET   0.6f  /**< How much of it is left under water. */
#define BNC_JUMP     9.6f  /**< Pixels a frame up, for the small owl's jump. */
#define BNC_JUMP_BIG 9.0f  /**< For the big owl's. */
#define BNC_JUMP_HIGH 12.5f /**< For the higher jump. */
#define BNC_JUMP_WET 6.0f  /**< For the small owl's under water. */
#define BNC_GRAVITY  0.55f /**< Pixels a frame, a frame, down. */
#define BNC_VY_MAX   11.0f /**< The fastest fall. */
#define BNC_SINK_MAX 2.6f  /**< The fastest the small owl sinks. */
#define BNC_LIFT_BIG 1.8f  /**< How many times its weight the water lifts the big owl, when all of it is under. */
#define BNC_LIFT_SMALL 0.6f /**< The same for the small owl: it sinks. */
#define BNC_WET_DRAG 0.90f /**< What is left of the speed up or down each frame in water. */
#define BNC_BOUNCE   0.40f /**< What is left of the speed after a hard landing, upwards. */
#define BNC_BOUNCE_FROM 4.5f /**< A landing faster than this bounces. */
#define BNC_RUBBER_GAIN 1.25f /**< How much faster the owl leaves rubber than it came, with the jump held. */
#define BNC_RUBBER_KEEP 0.85f /**< The same without. */
#define BNC_RUBBER_MAX 16.5f /**< The fastest it leaves rubber. */
#define BNC_BOOST    240   /**< Frames speed, or the higher jump, lasts. */
#define BNC_POP      24    /**< Frames the owl is away after a pop. */
#define BNC_FOE_PACE 1.2f  /**< Pixels a frame a foe goes the first time round the courses. */
#define POINTS_CRYSTAL 10U /**< Points of a crystal. */
#define POINTS_SPARE_LIFE 50U /**< Points of a life found with none missing. */
#define COL_BNC_BRICK 0xB8483AU      /**< A brick. */
#define COL_BNC_BRICK_LOW 0x7C2B2BU  /**< The joints between bricks. */
#define COL_BNC_BRICK_LIT 0xE07A5AU  /**< The top of a brick with nothing on it. */
#define COL_BNC_FAR  0x1B4257U       /**< Marks on the wall far behind. */
#define COL_BNC_BACK 0x0B1E2AU       /**< The dark behind a shut way out. */
#define COL_BNC_WATER 0x1D5FA8U      /**< Water. */
#define COL_BNC_WATER_LIT 0x8FD0FFU  /**< Its top, a splash, a bubble. */
#define COL_BNC_RUBBER 0x22A890U     /**< Rubber. */
#define COL_BNC_RUBBER_LIT 0x7FE8CFU /**< Its top. */
#define COL_BNC_RUBBER_LOW 0x15806EU /**< Its ribs. */
#define COL_BNC_HOOP_LOW 0xC88A1AU   /**< The far half of a hoop. */
#define COL_BNC_HOOP_DEAD 0x56607AU  /**< The far half of a hoop already collected. */
#define COL_BNC_FEATHER 0xC98B4BU    /**< Feathers of a pop. */
#define POINTS_HOOP  20U   /**< Points of a hoop, times the stage. */
#define POINTS_COURSE 200U /**< Points of the whole course. */

/* ---- Level 11, Owl Stack ---- */

#define STK_W        96    /**< Width of a flat. */
#define STK_H        44    /**< Its height. */
#define STK_KEPT     8     /**< Floors kept: the ones in view. */
#define STK_REACH    120   /**< How far to each side the crane swings. */
#define STK_HOOK_Y   144   /**< The row of the crane's arm. */
#define STK_GROUND   440   /**< The row of the ground when the level begins. */
#define STK_ROOM     132   /**< How high above the ground's row the tower's top is kept. */
#define STK_CHEER    36    /**< Frames a flat right on top is cheered. */
#define STK_EXACT    6     /**< A flat this close to the one below counts as right on top. */
#define STK_WOBBLE_MAX 16.0f /**< The most the tower's top sways, in pixels. */
#define STK_SWING_PACE 0.056f /**< Radians a frame the crane swings at first. */
#define STK_GOAL     18    /**< Floors to build. */
#define STK_SWING    0U    /**< The flat hangs on the crane. */
#define STK_FALL     1U    /**< The flat is falling. */
#define POINTS_EXACT 10U   /**< Points of a flat right on top, times how many in a row. */
#define POINTS_FLOOR_BUILT 10U /**< Points of a floor. */
#define POINTS_TOWER 200U  /**< Points of the whole tower. */

/* ---- Level 12, Sling Owl ---- */

#define SLG_X        64    /**< Column of the sling's fork. */
#define SLG_Y        350   /**< Its row. */
#define SLG_GROUND   430   /**< The row of the ground. */
#define SLG_CELL     32    /**< Side of a crate. */
#define SLG_COLS     5     /**< Columns of the fort. */
#define SLG_ROWS     6     /**< Rows, at most. */
#define SLG_FORT_X   240   /**< Left edge of the fort. */
#define SLG_PLANS    4     /**< Forts, one a stage, in turn. */
#define SLG_SHOTS    4     /**< Owls to fly at a fort. */
#define SLG_NONE     0U    /**< Nothing. */
#define SLG_WOOD     1U    /**< A crate of wood. */
#define SLG_STONE    2U    /**< A crate of stone. */
#define SLG_FOX      3U    /**< A fox. */
#define SLG_AIM      0U    /**< The owl is in the sling. */
#define SLG_FLY      1U    /**< The owl is in flight. */
#define SLG_SETTLE   2U    /**< The fort settles after a flight. */
#define SLG_GRAVITY  0.22f /**< Pixels a frame, a frame, down. */
#define SLG_POWER_MIN 4.0f /**< The least speed the sling gives. */
#define SLG_POWER_MAX 12.5f /**< The most. */
#define SLG_STONE_SPEED 7.5f /**< Faster than this the owl breaks stone. */
#define POINTS_SLING_FOX 50U /**< Points of a fox, times the stage. */
#define POINTS_CRATE 5U    /**< Points of a crate. */
#define POINTS_FORT  150U  /**< Points of the whole fort. */
#define POINTS_SPARE 40U   /**< Points of each owl that did not have to fly. */

/* ---- Level 13, Owl Raid ---- */

#define RAID_SHOTS   10    /**< The owl's shots in flight, at most. */
#define RAID_FOES    10    /**< Foes in flight, at most. */
#define RAID_BOLTS   12    /**< Their bolts, at most. */
#define RAID_STARS   20    /**< Stars going by. */
#define RAID_FOE     28    /**< Side of a foe. */
#define RAID_SPEED   4.2f  /**< Pixels a frame the owl flies. */
#define RAID_SHOT_V  10.0f /**< Pixels a frame its shots fly. */
#define RAID_FIRE_GAP 7    /**< Frames from one shot to the next. */
#define RAID_KILLS   46    /**< Foes to shoot down in the first stage before the big one comes. */
#define RAID_BOSS_HP 44    /**< Hits the big one takes in the first stage. */
#define RAID_BOSS_W  72    /**< Its width. */
#define RAID_BOSS_H  84    /**< Its height. */
#define RAID_TRIPLE  300   /**< Frames the three-way shot lasts. */
#define RAID_LEFT    10    /**< The owl's left limit. */
#define RAID_RIGHT   250   /**< Its right limit. */
#define RAID_TOP     (FIELD_TOP + 24)             /**< Its upper limit. */
#define RAID_BOTTOM  (GLASS_H - 74 - HERO_SIZE)   /**< Its lower limit, over the hills. */
#define RAID_DART    0U    /**< A foe that flies straight. */
#define RAID_WEAVER  1U    /**< One that weaves. */
#define RAID_DIVER   2U    /**< One that comes for the owl. */
#define RAID_GUN     3U    /**< One that fires. */
#define POINTS_RAID_FOE 10U  /**< Points of a foe, times its kind and the stage. */
#define POINTS_RAID_HIT 2U   /**< Points of a hit on the big one. */
#define POINTS_RAID_BOSS 300U /**< Points of the big one. */
#define COL_RAID_FAR 0x1A2150U   /**< The far hills. */
#define COL_RAID_NEAR 0x0B0F2CU  /**< The near hills. */
#define COL_RAID_LIT 0x3B4690U   /**< Their moonlit tops. */
#define COL_RAID_BOSS 0x8E3FB0U  /**< The big one's hull. */
#define COL_RAID_BOSS_LOW 0x5A2478U /**< Its ribs. */

/* ---- Level 14, Owl Drop ---- */

#define DROP_PADS    9     /**< Ledges kept. */
#define DROP_PITCH   62    /**< From one ledge down to the next. */
#define DROP_PAD_H   10    /**< Thickness of a ledge. */
#define DROP_WALL    14    /**< Width of the shaft's walls. */
#define DROP_BODY    24    /**< Side of the owl's body. */
#define DROP_THORNS  14    /**< How far down the thorns at the top reach. */
#define DROP_HOME_Y  330   /**< The owl begins again on the ledge nearest this row. */
#define DROP_GOAL    45    /**< Ledges to leave above. */
#define DROP_RISE    1.4f  /**< Pixels a frame the ledges rise at first. */
#define DROP_RISE_MAX 3.4f /**< The fastest they rise. */
#define DROP_ACCEL   0.55f /**< Pixels a frame, a frame, while rolling. */
#define DROP_VX_MAX  5.0f  /**< The fastest roll. */
#define DROP_GRAVITY 0.5f  /**< Pixels a frame, a frame, down. */
#define DROP_VY_MAX  9.0f  /**< The fastest fall. */
#define DROP_SPRING  8.0f  /**< Pixels a frame up off a rubber ledge. */
#define DROP_CRUMB   16    /**< Frames a crumbling ledge holds. */
#define DROP_AWAY    22    /**< Frames the owl is away after a pop. */
#define PAD_PLAIN    0U    /**< A plain ledge. */
#define PAD_THORN    1U    /**< One with thorns on it. */
#define PAD_CRUMB    2U    /**< One that crumbles. */
#define PAD_SLIDE    3U    /**< One that slides to and fro. */
#define PAD_SPRING   4U    /**< One of rubber. */
#define POINTS_LEDGE 5U    /**< Points of a ledge left above, times the stage. */
#define POINTS_DROP_FEATHER 15U /**< Points of a feather. */
#define POINTS_SHAFT 200U  /**< Points of the whole shaft. */
#define COL_DROP_FAR 0x22357AU   /**< Marks on the wall behind. */
#define COL_DROP_WALL 0x0A0E2AU  /**< The shaft's walls. */
#define COL_DROP_WALL_LOW 0x1D2B70U /**< Their joints. */
#define COL_DROP_CRUMB 0xD9B36BU /**< A crumbling ledge. */
#define COL_DROP_CRUMB_LOW 0x8A6A34U /**< Its cracks. */

/* ---- Level 15, Mist Ferry ---- */

#define FERRY_RIDDLES 19   /**< Riddles the ferryman knows. */
#define FERRY_CHOICES 8    /**< Hard choices he knows. */
#define FERRY_STOPS  6     /**< Stops of a crossing: a riddle, a choice, and so on, two on each water. */
#define FERRY_FOG    8     /**< Banks of mist. */
#define FERRY_THINGS 4     /**< Rocks and lights on the water at once, at most. */
#define FERRY_CRACKS 3     /**< Rocks struck that cost a life. */
#define FERRY_WATER  280   /**< The row of the water. */
#define FERRY_BOX    312   /**< Top of the box the words are in. */
#define FERRY_RAFT_X 84    /**< Left edge of the raft. */
#define FERRY_RAFT_W 244   /**< Its width. */
#define FERRY_TEXT_X 18    /**< Left edge of what the ferryman says. */
#define FERRY_LINE   23    /**< From one line of it to the next. */
#define FERRY_SPACE  4     /**< Width of a space, in the letters' own pixels. */
#define FERRY_PICK_X 46    /**< Left edge of the answers. */
#define FERRY_PICK_Y 398   /**< Top of the first. */
#define FERRY_PICK_PITCH 29 /**< From one to the next. */
#define FERRY_CLOCK  660   /**< Frames the candle burns in the first stage. */
#define FERRY_REPLY_FRAMES 110 /**< Frames the ferryman's reply stays. */
#define FERRY_ROW_FRAMES 210   /**< Frames under way from one stop to the next. */
#define FERRY_ROW_PACE 3.0f    /**< Pixels a frame the rocks and lights come by in the first stage. */
#define FERRY_HOP    26    /**< Frames of a hop of the raft. */
#define FERRY_HOP_HIGH 46  /**< How high it hops. */
#define FERRY_LIGHT_HIGH 110 /**< How high over the water the lights drift. */
#define FERRY_TALK   0U    /**< The ferryman speaks; a press goes on. */
#define FERRY_ASK    1U    /**< A card is held up. */
#define FERRY_REPLY  2U    /**< He replies to the answer. */
#define FERRY_ROW    3U    /**< Under way to the next stop. */
#define FERRY_NONE   0U    /**< Nothing in a place on the water. */
#define FERRY_ROCK   1U    /**< A rock. */
#define FERRY_LIGHT  2U    /**< A light. */
#define POINTS_RIDDLE 50U  /**< Points of a riddle answered, times the stage. */
#define POINTS_MERCY 20U   /**< Points of a kind choice. */
#define POINTS_TAKEN 100U  /**< Points of a thing taken. */
#define POINTS_LIGHT 25U   /**< Points of a light caught. */
#define POINTS_SHORE 200U  /**< Points of the far shore. */
#define COL_FERRY_MOON 0x5A6680U  /**< The moon behind the mist, and the edge of the box. */
#define COL_FERRY_FAR 0x1B2432U   /**< Far things in a mist. */
#define COL_FERRY_FOG 0x3A4658U   /**< Mist. */
#define COL_FERRY_FOG_LOW 0x2B3545U /**< Thinner mist. */
#define COL_FERRY_WATER 0x0A111CU /**< Dark water. */
#define COL_FERRY_RIPPLE 0x1E2C40U /**< Ripples on it. */
#define COL_FERRY_GLOW 0x1F3F4AU  /**< The glow about a light. */
#define COL_FERRY_LOG 0x5A4630U   /**< The raft's logs. */
#define COL_FERRY_LOG_LIT 0x80684AU /**< Their tops. */
#define COL_FERRY_LOG_LOW 0x3A2C1EU /**< Their joints, the lantern's post, the scythe's shaft. */
#define COL_FERRY_ROBE 0x15101FU  /**< The ferryman's robe. */
#define COL_FERRY_ROBE_LIT 0x3B3058U /**< Its moonlit edge. */
#define COL_FERRY_VOID 0x05040AU  /**< The dark in his hood, and behind the words. */
#define COL_FERRY_BAR 0x1A2436U   /**< Behind the answer picked. */
#define COL_FERRY_INK 0x8E9AB4U   /**< The other answers. */
#define COL_FERRY_ROCK 0x7C8AA4U  /**< A rock in the water: pale, to be seen in the dark. */
#define COL_FERRY_ROCK_LIT 0xD4DEF0U /**< Its moonlit edges. */
#define COL_FERRY_ROCK_LOW 0x46526AU /**< Its shaded side. */
#define COL_MARSH_FAR 0x14241CU   /**< The marsh: dead trees. */
#define COL_MARSH_WATER 0x09140FU /**< Its water. */
#define COL_MARSH_RIPPLE 0x1E3A2CU /**< Ripples on it. */
#define COL_MARSH_FOG 0x2C4034U   /**< Its mist. */
#define COL_MARSH_FLY 0xD8FF7AU   /**< A firefly, a frog's eye. */
#define COL_MARSH_GLOW 0x2A4A20U  /**< The glow about a firefly. */
#define COL_MARSH_REED 0x3E5A34U  /**< Reeds. */
#define COL_CITY_FAR 0x0E1A3CU    /**< The drowned city: its towers. */
#define COL_CITY_LIT 0xFFD86AU    /**< A lit window. */
#define COL_CITY_WATER 0x070F24U  /**< Its water. */
#define COL_CITY_RIPPLE 0x1E3266U /**< Ripples on it. */
#define COL_CITY_FOG 0x26345AU    /**< Its mist. */
#define COL_CITY_DEEP 0x0E1A3AU   /**< What goes by under the raft. */
#define COL_STONE_FAR 0x241034U   /**< The garden of stone: its watchers. */
#define COL_STONE_EDGE 0x4A2A66U  /**< Their lit edge. */
#define COL_STONE_WATER 0x120A1EU /**< Its water. */
#define COL_STONE_RIPPLE 0x4A2A5AU /**< Ripples on it. */
#define COL_STONE_FOG 0x3E2C50U   /**< Its mist. */
#define COL_STONE_RIBBON 0x2E9A7AU /**< A ribbon of light in its sky. */
#define COL_STONE_RIBBON_LOW 0x5A3E9AU /**< A second, dimmer one. */
#define COL_STONE_DAWN 0xC8703AU  /**< The first light of the far shore. */
#define COL_STONE_DAWN_LOW 0x5A2E3AU /**< Its upper edge. */

/* ---- The nest, the rush, the first game ---- */

#define NEST_THINGS  8     /**< Things to buy for the nest. */
#define OLD_STARS    20    /**< Stars that open the first game. */
#define OLD_GAME     (GAMES + 1)   /**< Its number in the games' menu. */
#define OLD_TOP      110   /**< Top of its court. */
#define OLD_BOTTOM   470   /**< Bottom of its court. */
#define OLD_BAT_H    56    /**< Height of a bat. */
#define OLD_BAT_W    8     /**< Its width. */
#define OLD_BALL     8     /**< Side of the ball. */
#define OLD_POINTS   5     /**< Points that win a stage. */
#define STREAK_GAP   100U  /**< Frames within which the next score keeps a streak alive. */
#define COL_NEST_WOOD 0x3A2616U   /**< The hollow's edge. */
#define COL_NEST_WALL 0x5A3C22U   /**< Its wall. */
#define COL_NEST_FLOOR 0x4A3018U  /**< Its floor. */

/* ---- Atmosphere: what lies behind a level, what is heard under its music, and how the lamp on top glows ---- */

#define SCN_MAX      64    /**< Shapes of the land behind a level, at most. */
#define SCN_NONE     0U    /**< Nothing behind a level but its sky. */
#define SCN_MEADOW   1U    /**< Far mountains, two rows of hills, trees. */
#define SCN_NEBULA   2U    /**< Clouds of the night sky. */
#define SCN_ISLES    3U    /**< Islands on the line of the sea. */
#define SCN_PEAKS    4U    /**< Peaks of ice. */
#define SCN_HALL     5U    /**< Pillars and tall windows. */
#define SCN_TOWN     6U    /**< Roofs of a town. */
#define AMB_NONE     0U    /**< Nothing heard under the music. */
#define AMB_RAIN     1U    /**< Rain. */
#define AMB_WIND     2U    /**< Wind. */
#define AMB_NIGHT    3U    /**< Crickets. */
#define AMB_FIRE     4U    /**< A fire. */
#define AMB_WATER    5U    /**< Water lapping. */
#define GLOW_NONE    0U    /**< The lamp dark between flashes. */
#define GLOW_NIGHT   1U    /**< A slow dim blue. */
#define GLOW_RAIN    2U    /**< A dull grey blue. */
#define GLOW_FIRE    3U    /**< A fire's flicker. */
#define GLOW_SUNSET  4U    /**< Orange into pink. */
#define GLOW_MARSH   5U    /**< Fireflies. */
#define GLOW_CITY    6U    /**< Neon, pink and blue in turn. */
#define GLOW_STONE   7U    /**< A slow violet. */
#define GLOW_MARKET  8U    /**< Red, green and gold in turn. */
#define GLOW_SNOW    9U    /**< A pale cold white. */

/* ---- The opening film ---- */

#define FILM_TOP     60    /**< Bottom of the black above the picture. */
#define FILM_BOTTOM  400   /**< Top of the black below it, where the words are. */
#define FILM_FRAMES  790   /**< Frames of the whole film. */
#define FILM_LINES   6     /**< Lines of words under it. */
#define FILM_OWL     4     /**< Pixels of glass to one of the owl's in it. */
#define HOME_FRAMES  720   /**< Frames of the last scene, at home. */
#define HOME_THINGS  10    /**< Things lying about the room to clear away. */
#define HOME_LINES   5     /**< Lines of words under it. */
#define HOME_CLEAN_FROM 70 /**< The frame at which the owl reaches the first thing. */
#define HOME_SLOT    30    /**< Frames for each thing: the walk to it, and picking it up. */
#define HOME_REACH   20    /**< Frames of that walk. */
#define HOME_LAMP_AT 392   /**< The frame at which the lamp is switched on. */
#define HOME_WINDOW_AT 430 /**< The frame at which the window is wiped and the curtain drawn. */
#define HOME_SIT_AT  510   /**< The frame at which the owl sits down. */
#define HOME_BOX     0U    /**< A thing lying about: a pizza box, shut. */
#define HOME_PIZZA   1U    /**< A pizza box, open. */
#define HOME_BOTTLE  2U    /**< A bottle, standing. */
#define HOME_FLAT    3U    /**< A bottle, lying. */
#define HOME_PAN     4U    /**< The pan under the drip. */
#define HOME_CAN     5U    /**< Cans. */
#define HOME_PAPER   6U    /**< Paper. */
#define HOME_HEAP    7U    /**< A heap of clothes. */
#define MOOD_TIRED   0U    /**< The owl's face: worn out. */
#define MOOD_SHOCK   1U    /**< Startled. */
#define MOOD_WARY    2U    /**< Mistrustful. */
#define MOOD_LONGING 3U    /**< Thinking of her. */
#define MOOD_RESOLVED 4U   /**< Made up its mind. */
#define MARK_ALERT   0U    /**< A sign over a head: startled. */
#define MARK_ASK     1U    /**< Puzzled. */
#define MARK_TEAR    2U    /**< Sad. */
#define MARK_HEART   3U    /**< Fond. */
#define COL_FILM_FEATHER 0xA9713FU /**< The owl's own brown, for lids and ruffled feathers. */
#define COL_FILM_BAGS 0x6A3A8AU   /**< Under its eyes. */
#define COL_FILM_BOX 0xB8935AU    /**< A pizza box. */
#define COL_FILM_BOX_LIT 0xD8B87AU /**< Its edge. */
#define COL_ROOM_FLASH 0x5A7088U  /**< The wall in a flash of lightning. */
#define COL_ROOM_WALL 0x1C2A36U   /**< The room's wall in lamplight. */
#define COL_ROOM_WALL_LOW 0x0E161EU /**< The same with the lamp out. */
#define COL_ROOM_FLOOR 0x0C1016U  /**< Its floor. */
#define COL_ROOM_EDGE 0x2A3A48U   /**< Where wall and floor meet. */
#define COL_ROOM_NIGHT 0x14203CU  /**< The night in the window, and behind her picture. */
#define COL_ROOM_GLOW 0x5A5230U   /**< The lamp's light. */
#define COL_ROOM_SET 0x33333AU    /**< The old set's case. */
#define COL_ROOM_BOTTLE 0x6A4526U /**< A brown bottle. */
#define COL_ROOM_CHAIR 0x4A2A3AU  /**< The chair. */
#define COL_ROOM_CHAIR_LIT 0x633A4EU /**< Its arms. */
#define COL_ROOM_SMOKE 0x6A7080U  /**< Smoke. */
#define COL_ROOM_SMOKE_LOW 0x3A4250U /**< Smoke thinning out. */

/* ---- Between the levels of the story ---- */

#define CHASE_MARKS  17    /**< Signs that show over the owl's head in those scenes. */
#define CHASE_SCENES 14    /**< Scenes between the levels, one before each level from the second on. */
#define CHASE_FRAMES 196   /**< Frames of the story of a scene between two levels. */
#define CHASE_LEAD   44    /**< Frames the place is shown before anything moves in it. */
#define CHASE_TAIL   16    /**< Frames in which the scene closes. */
#define CHASE_SLOW_MS 12U  /**< What a frame of a scene lasts longer than a frame of a game. */
#define CHASE_SKIP_AFTER 60 /**< Frames before the top button may end a scene. */
#define CHASE_WORDS_Y 440  /**< Top of the words under a scene. */
#define CHASE_SECOND  104   /**< The frame of a scene's story at which its second line begins. */
#define REUNION_FRAMES 250 /**< Frames of the scene after the last level. */
#define CHASE_GROUND 400   /**< The row of the ground in those scenes. */
#define CHASE_SCALE  3     /**< Pixels of glass to one of the owls' in them. */
#define COL_STAR_DIM 0x2A3272U   /**< A star not won yet. */
#define COL_PALE     0xCFEFFFU   /**< The pale owl. */
#define COL_PALE_LOW 0xA4D8F4U   /**< The same, a breath dimmer. */
#define COL_PALE_EYE 0x26365AU   /**< Her eyes. */
#define COL_CHASE_GROUND 0x08060FU /**< The ground of the scenes. */
#define COL_CHASE_EDGE 0x2A2050U /**< Its moonlit edge. */
#define COL_CHASE_ROOF 0x181030U /**< Roofs, a hill, a house, shapes against the light. */
#define COL_CHASE_POND 0x123C5AU /**< A pond. */
#define COL_CHASE_LIGHT 0x35557AU /**< The light she stands in. */
#define COL_CHASE_WING 0x7A4E2BU /**< The owl's own wings, seen through its eyes. */
#define COL_CHASE_WING_LIT 0xA9733FU /**< Their tips. */

/* ---- Sound ---- */

#define SND_RATE     48000U   /**< Samples a second the speaker takes. */
#define SND_HZ_STEP  89478U   /**< What one Hz adds to a voice's phase each sample: 2^32 / SND_RATE. */
#define SND_GAIN     130      /**< A voice's loudness of 100 in the samples' own units, over 100. */
#define SND_AHEAD    5760U    /**< Samples kept ahead of the clock: 120 ms. */
#define SND_CHUNK    480U     /**< Samples worked out at a time. */
#define VOICES       4        /**< Voices: two for sounds, two for the music. */

/* ---- The menus ---- */

#define MENU_OWL_Y   70    /**< Top of the owl's canvas in the first menu. */
#define MENU_Y       282   /**< Top of the first menu's first line. */
#define MENU_PITCH   27    /**< From one line to the next. */
#define MENU_SCALE   2     /**< Pixels of glass to one of its lettering's. */
#define MENU_PHRASE_Y 420  /**< Top of the phrase under it. */
#define GAMES_X      24    /**< Left edge of a line of the games' menu. */
#define GAMES_Y      56    /**< Top of its first line. */
#define GAMES_PITCH  25    /**< From one line to the next. */
#define OVER_Y       350   /**< Top of the two buttons under a game's score. */

/* ---- The levels, the letters, and what is kept between visits ---- */

#define GAMES        15    /**< Games. */
#define LEVELS       GAMES /**< Levels of the story: every game, in order. */
#define PHRASE_LEN   15    /**< Letters of KODE X SCHEMATRIX: one a level won. */
#define PHRASE_GAP   5     /**< Between two words of the phrase, in the lettering's own pixels. */
#define PHRASE_X_W   8     /**< Width of the X between the names. */
#define PHRASE_W     (GLY_KODE_W + GLY_SCHEMATRIX_W + PHRASE_X_W + (2 * PHRASE_GAP))   /**< Width of the phrase in one line. */
#define PHRASE_Y     36    /**< Top of the phrase on the screen between two levels. */
#define PHRASE_SCALE 2     /**< Pixels of glass to one of its lettering's there. */
#define BIG_SCALE    6     /**< Pixels of glass to one of the large owl's. */
#define BIG_Y        160   /**< Top of the large owl's canvas. */
#define BAG_X        344   /**< Left edge of the bag. */
#define BAG_Y        352   /**< Its top. */
#define BAG_SCALE    4     /**< Pixels of glass to one of the bag's. */
#define DROP_Y       214   /**< Top of a letter just won, before it drops into the bag. */
#define DROP_SCALE   7     /**< Pixels of glass to one of that letter's. */
#define FEATHER_PX   9     /**< Width and height of a feather's and of a star's picture. */
#define STAR_SCALE   3     /**< Pixels of glass to one of a star's at the top of level 2. */
#define STAR_GAP     7     /**< Between two of those stars. */
#define SAVE_KEY     "retroowl"   /**< The setting that keeps the letters won, the sound's switch and the best scores. */
#define PICK_BOX     26    /**< Height of a level's box on the first screen. */
#define PICK_W       38    /**< Its width: room for two digits as large as one. */
#define PICK_GAP     6     /**< Between two boxes. */
#define PICK_PER_ROW 8     /**< Boxes in the upper of the two rows. */
#define PICK_ROW_Y   404   /**< Top of the upper row. */
#define PICK_PITCH_Y 32    /**< From one row to the next. */

/* ---- The last screen ---- */

#define BEACH_HORIZON 300  /**< Where the sky meets the sea. */
#define BEACH_SAND    372  /**< Where the sea meets the sand. */
#define BEACH_SUN_R   86   /**< Radius of the sun, the width of its picture halved. */
#define BEACH_HERO_SCALE 5 /**< Pixels of glass to one of the lounger's picture. */
#define BEACH_HERO_X  58   /**< Left edge of the lounger's picture. */
#define BEACH_HERO_Y  356  /**< Its top: the lounger's feet stand on the sand. */
#define BEACH_ARM_COL 19   /**< The picture's column the arm and the drink start at. */
#define BEACH_ARM_COLS 8   /**< Columns they take. */
#define BEACH_ARM_ROWS 9   /**< Rows they take, from the top. */
#define SIP_EVERY     64   /**< Frames from one sip to the next. */
#define SIP_FRAMES    18   /**< Frames a sip lasts. */
#define BEACH_REST_FRAMES 140U   /**< Frames the scene is left alone before the button comes: about four and a half seconds. */
#define AGAIN_W       212  /**< Width of the PLAY AGAIN button. */
#define AGAIN_H       32   /**< Its height. */
#define AGAIN_Y       458  /**< Its top. */
#define BEACH_TEXT_SCALE 4 /**< Pixels of glass to one of the lettering's. */
#define BEACH_KODE_Y  52   /**< Top of KODE. */
#define BEACH_CROSS_Y 100  /**< Top of the cross. */
#define CROSS_BLOCKS  5    /**< Blocks along each arm of the cross. */
#define CROSS_BLOCK   3    /**< Side of a block. */
#define BEACH_WORD_Y  130  /**< Top of SCHEMATRIX. */
#define BEACH_PALM_X  236  /**< Left edge of the palm's picture. */
#define BEACH_PALM_Y  226  /**< Its top. */
#define SHIMMERS      7    /**< Lines of light on the sea. */
#define SHIMMER_SWAY  16   /**< Steps of a line's sway. */

/** @brief A sky by day, top to bottom. */
static const kode_color_t s_day[BANDS] = { 0x0B74B8U, 0x1485C8U, 0x2296D6U, 0x38A7E2U, 0x55B8ECU, 0x78C9F4U };

/** @brief A sky by night. */
static const kode_color_t s_night[BANDS] = { 0x090D2AU, 0x0E1436U, 0x141B45U, 0x1B2356U, 0x252A68U, 0x33307AU };

/** @brief The sky of level 3 at dusk; its last band is the sea. */
static const kode_color_t s_dusk_sea[BANDS] = { 0x10183AU, 0x1E2A5EU, 0x3B2F7AU, 0x7A3E96U, 0xC94F9AU, COL_SEA };
/** @brief The same sea deep in the night, and at first light: the later stages of level 3. */
static const kode_color_t s_night_sea[BANDS] = { 0x04061AU, 0x080E2CU, 0x0E1840U, 0x162458U, 0x20306CU, COL_SEA };
static const kode_color_t s_dawn_sea[BANDS] = { 0x23346EU, 0x4A4E9AU, 0x9A5E9EU, 0xE88A78U, 0xFFC27AU, COL_SEA };

/** @brief The night round level 9's garden. */
static const kode_color_t s_marsh[BANDS] = { 0x0A1210U, 0x101C18U, 0x182A22U, 0x1F362AU, 0x172820U, 0x0A120EU };
static const kode_color_t s_drowned[BANDS] = { 0x070B1AU, 0x0C1430U, 0x122048U, 0x182C5CU, 0x101C40U, 0x060A16U };
static const kode_color_t s_stones[BANDS] = { 0x120818U, 0x1E0E2AU, 0x2E1440U, 0x441C50U, 0x2A1238U, 0x0E0614U };
static const kode_color_t s_mist[BANDS] = { 0x0B0F18U, 0x121925U, 0x1A2331U, 0x202B3AU, 0x18212EU, 0x0A0E16U };
static const kode_color_t s_cellar[BANDS] = { 0x0B1E2AU, 0x0D2431U, 0x102B39U, 0x123240U, 0x102B39U, 0x0D2431U };
static const kode_color_t s_garden[BANDS] = { 0x0B1E2AU, 0x0E2A30U, 0x123A2EU, 0x123A2EU, 0x123A2EU, 0x0E2A24U };

/** @brief What is round the view of level 8. */
static const kode_color_t s_gloom_sky[BANDS] = { 0x0A0718U, 0x100C28U, 0x161038U, 0x1A1244U, 0x161038U, 0x120830U };

/** @brief The hall of level 6. */
static const kode_color_t s_hall[BANDS] = { 0x0B1030U, 0x101844U, 0x16215AU, 0x1D2B70U, 0x243586U, 0x0A0E2AU };

/** @brief Level 7: a strip of sky over the meadow's green. */
static const kode_color_t s_meadow[BANDS] = { 0x1E6FB0U, 0x2A86C4U, 0x3D8F5AU, 0x3D8F5AU, 0x3D8F5AU, 0x2F7A4BU };

/** @brief The inside of level 5's tower. */
static const kode_color_t s_ice[BANDS] = { 0x0F2348U, 0x163260U, 0x1E4279U, 0x285592U, 0x336AABU, 0x3F7FC2U };

/** @brief The sky over level 4's city, wave by wave: sunset, dusk, night. The last band is the road. */
static const kode_color_t s_city[RUN_WAVES][BANDS] = {
    { 0x1A0B3FU, 0x3B1470U, 0x7A1F8AU, 0xC2318AU, 0xF0596EU, 0x0B0620U },
    { 0x0D0A33U, 0x1D1560U, 0x3A2390U, 0x6A3AAEU, 0xB04FB0U, 0x080518U },
    { 0x070616U, 0x0E0B2EU, 0x18154EU, 0x233070U, 0x2A7C9AU, 0x05040FU }
};

/** @brief Where the stars over the city are. */
static const int16_t s_city_stars[CITY_STARS][2] = {
    { 30, 150 }, { 96, 188 }, { 150, 142 }, { 214, 176 }, { 262, 150 }, { 318, 196 }, { 372, 158 }, { 58, 232 }, { 186, 226 }, { 340, 244 }
};

/** @brief The sky of the last screen, down to the horizon: where each band starts and its colour. */
static const int32_t s_dusk_y[BANDS + 1] = { 0, 70, 140, 190, 232, 264, 284 };
static const kode_color_t s_dusk[BANDS + 1] = { 0x10183AU, 0x1E2A5EU, 0x3B2F7AU, 0x7A3E96U, 0xC94F9AU, 0xFF6F7DU, 0xFF9A3CU };

/** @brief The colour of each letter of SCHEMATRIX: ten letters, ten colours, no two alike. */
static const kode_color_t s_word_colors[WORD_LEN] = {
    COL_LIME, COL_PINK, COL_SKYBLUE, COL_TOMATO, COL_SUN, COL_VIOLET, COL_MINT, COL_ORANGE, COL_PEARL, COL_AQUA
};

/** @brief How far a floating letter sits from its rest, step by step. */
static const int8_t s_bob[PRIZE_BOB] = { 0, 1, 3, 4, 4, 3, 1, 0 };

/** @brief How far a line of light on the sea sits from its rest, step by step. */
static const int8_t s_sway[SHIMMER_SWAY] = { 0, 2, 4, 6, 7, 8, 7, 6, 4, 2, 0, -2, -4, -5, -4, -2 };

/** @brief A line of light on the sea: its row, its ends at rest and its colour. */
typedef struct {
    int16_t      y;       /**< Top. */
    int16_t      x0;      /**< Left end. */
    int16_t      x1;      /**< Right end. */
    kode_color_t color;   /**< Colour. */
} shimmer_t;

/** @brief The lines of light on the sea, clear of the palm's trunk and, low down, of the lounger. */
static const shimmer_t s_shimmers[SHIMMERS] = {
    { 306, 152, 258, COL_ORANGE }, { 314, 122, 288, 0xFF6F7DU }, { 324, 170, 240, COL_PINK },
    { 334, 86, 186, COL_AQUA }, { 344, 214, 296, COL_AQUA }, { 352, 212, 290, COL_SKYBLUE }, { 362, 220, 298, 0x2D3E80U }
};

/** @brief A spark: a small square that flies and fades. */
typedef struct {
    float        x;       /**< Left edge. */
    float        y;       /**< Top. */
    float        vx;      /**< Pixels a frame right. */
    float        vy;      /**< Pixels a frame down. */
    int32_t      life;    /**< Frames left; 0 for none. */
    int32_t      size;    /**< Its side. */
    kode_color_t color;   /**< Its colour. */
} spark_t;

/** @brief A cloud of level 1. */
typedef struct {
    float   x;      /**< Left edge. */
    float   v;      /**< Pixels a frame left. */
    int32_t y;      /**< Top of its body. */
    int32_t w;      /**< Width. */
    bool    near;   /**< Near: white, larger and faster. */
} cloud_t;

/** @brief A bird of level 1. */
typedef struct {
    float   x;      /**< Left edge. */
    int32_t y;      /**< Top. */
    int32_t wait;   /**< Frames until it appears; 0 while it flies. */
} bird_t;

/** @brief A box of level 1. */
typedef struct {
    int32_t wx;      /**< Left edge, in the level's own coordinates. */
    int32_t w;       /**< Width. */
    int32_t top;     /**< Top. */
    int32_t prize;   /**< The feather over it, 0 to KODE_LEN - 1; -1 for none. */
    bool    taken;   /**< Whether the feather was picked up. */
} box_t;

/** @brief What the hero of level 1 is doing. */
typedef enum {
    HOP_IDLE = 0,   /**< Standing on a box. */
    HOP_CHARGING,   /**< A button is held: the charge runs up and down. */
    HOP_FLYING      /**< In the air. */
} hop_mode_t;

/** @brief Level 1. */
typedef struct {
    box_t      boxes[HOP_BOXES];   /**< The boxes, left to right. */
    cloud_t    clouds[CLOUDS];     /**< The clouds. */
    bird_t     birds[BIRDS];       /**< The birds. */
    int32_t    cam;                /**< The level's x at the glass's left edge. */
    int32_t    on;                 /**< The box the hero stands on, or last stood on. */
    int32_t    taken;              /**< Letters of KODE picked up. */
    float      x;                  /**< The hero's left edge, in the level's coordinates. */
    float      y;                  /**< The hero's top. */
    float      vx;                 /**< Pixels a frame forward. */
    float      vy;                 /**< Pixels a frame down. */
    float      charge;             /**< The charge, 0 to 1. */
    float      charge_dir;         /**< +1 while the charge runs up, -1 while it runs down. */
    hop_mode_t mode;               /**< What the hero is doing. */
    bool       armed;              /**< Whether the buttons were let go since the last landing. */
    bool       hint;               /**< Whether the hint is still on the glass. */
} hop_t;

/** @brief A star of level 2. */
typedef struct {
    float   y;       /**< Top. */
    int16_t x;       /**< Left edge. */
    uint8_t layer;   /**< 0 far and slow, 2 near and fast. */
} star_t;

/** @brief A meteor of level 2. */
typedef struct {
    float   x;      /**< The rock's left edge. */
    float   y;      /**< The rock's top. */
    float   vx;     /**< Pixels a frame right. */
    float   vy;     /**< Pixels a frame down. */
    int32_t size;   /**< The rock's side. */
    bool    live;   /**< Whether it is falling. */
} meteor_t;

/** @brief Level 2. */
typedef struct {
    star_t   stars[STARS];       /**< The stars. */
    meteor_t meteors[METEORS];   /**< The meteors. */
    float    x;                  /**< The hero's left edge. */
    float    y;                  /**< The hero's top. */
    float    pick_x;             /**< The letter to pick up: its left edge. */
    float    pick_y;             /**< Its top. */
    bool     pick_live;          /**< Whether one is on the glass. */
    int32_t  pick_wait;          /**< Frames until the next one appears. */
    int32_t  progress;           /**< Letters of SCHEMATRIX picked up. */
    int32_t  shield;             /**< Frames left in which nothing can hit the hero. */
    int32_t  spawn_wait;         /**< Frames until the next meteor may appear. */
    float    planet_y;           /**< Row of the middle of the planet that drifts by. */
} fly_t;

/** @brief Level 3. */
typedef struct {
    float   x;        /**< The hero's left edge. */
    float   y;        /**< The hero's top. */
    float   vx;       /**< Pixels a frame right. */
    float   vy;       /**< Pixels a frame down. */
    float   fuel;     /**< Fuel left. */
    int32_t stage;    /**< Landings made. */
    int32_t pad_x;    /**< Left edge of the pad. */
    int32_t pad_w;    /**< Its width. */
    float   pad_fx;   /**< The pad's left edge as it drifts. */
    float   pad_vx;   /**< Pixels a frame the pad drifts right; 0 for a pad that stays. */
    float   wind;     /**< Pixels a frame, a frame, the wind pushes right; 0 for still air. */
    int32_t spire_x;  /**< Left edge of the rock in the way. */
    int32_t spire_y;  /**< Its top; 0 for none. */
    uint8_t kind;     /**< LAND_WIND, LAND_SLIDE and LAND_SPIRE, added up. */
    bool    thrust;   /**< Whether the jet burns this frame. */
} land_t;

/** @brief A laser gate of level 4: a beam between two nodes. */
typedef struct {
    float   x;      /**< Left edge. */
    float   y;      /**< Top. */
    float   vy;     /**< Pixels a frame down; 0 for a gate that stays where it is. */
    int32_t w;      /**< Width. */
    int32_t h;      /**< Height. */
    bool    live;   /**< Whether it is in the tunnel. */
} gate_t;

/** @brief A rocket of level 4. */
typedef struct {
    float   x;      /**< Its nose, once it flies. */
    float   y;      /**< Top. */
    int32_t warn;   /**< Frames left of its mark at the right edge; 0 once it flies. */
    bool    live;   /**< Whether it is announced or flying. */
} rocket_t;

/** @brief A light of the traffic in level 4's sky. */
typedef struct {
    float   x;       /**< Left edge. */
    int16_t y;       /**< Top. */
    uint8_t layer;   /**< 0 far and slow, 2 near and fast. */
} light_t;

/** @brief A tower of level 4's skyline. */
typedef struct {
    float    x;      /**< Left edge. */
    int16_t  w;      /**< Width. */
    int16_t  h;      /**< Height. */
    uint16_t seed;   /**< What its windows, its sign and its mast are worked out from. */
} tower_t;

/** @brief Level 4. */
typedef struct {
    gate_t   gates[GATES];       /**< The laser gates. */
    tower_t  far[CITY_FAR];      /**< The far skyline. */
    tower_t  near[CITY_NEAR];    /**< The near skyline. */
    rocket_t rockets[ROCKETS];   /**< The rockets. */
    light_t  lights[LIGHTS];     /**< The lights on the wall. */
    float    y;                  /**< The hero's top. */
    float    vy;                 /**< Pixels a frame down. */
    float    cell_x;             /**< The power cell to pick up: its left edge. */
    float    cell_y;             /**< Its top, at rest. */
    float    to_slot;            /**< Pixels of tunnel until the next gate or cell comes. */
    float    ticks;              /**< How far the road's dashes have run, within one pitch. */
    float    lanes;              /**< How far its nearer dashes have run, within one pitch. */
    int32_t  cell_wait;          /**< Gates to come before the next cell. */
    int32_t  cells;              /**< Power cells picked up. */
    int32_t  shield;             /**< Frames left in which nothing can hit the hero. */
    int32_t  rocket_wait;        /**< Frames until the next rocket may be announced. */
    bool     cell_live;          /**< Whether a cell is in the tunnel. */
    bool     thrust;             /**< Whether the jet burns this frame. */
    bool     hold;               /**< Whether a rocket is due or about, so that no gate starts. */
} run_t;

/** @brief A ledge of level 5's tower. */
typedef struct {
    int32_t floor;   /**< Its floor, 0 for the ground; -1 for none. */
    int32_t x;       /**< Left edge. */
    int32_t w;       /**< Width. */
} ledge_t;

/** @brief A snowflake of level 5. */
typedef struct {
    float   x;       /**< Left edge. */
    float   y;       /**< Top. */
    uint8_t layer;   /**< 0 far and slow, 2 near and fast. */
} flake_t;

/** @brief Level 5. */
typedef struct {
    ledge_t ledges[LEDGES];   /**< The ledges. */
    flake_t snow[SNOW];       /**< The snow. */
    float   x;                /**< The hero's left edge. */
    float   h;                /**< Height of the hero's feet above the ground floor. */
    float   vx;               /**< Pixels a frame right. */
    float   vy;               /**< Pixels a frame up. */
    float   cam;              /**< How far the tower has sunk. */
    int32_t on;               /**< The ledge the hero stands on, a place among the ledges; -1 in the air. */
    int32_t air;              /**< Frames since the hero left a ledge. */
    int32_t top_floor;        /**< The highest floor built so far. */
    int32_t top_mid;          /**< Middle of that floor's ledge. */
    int32_t best;             /**< The highest floor stood on. */
    int32_t combo;            /**< Floors of the combo so far. */
    int32_t combo_left;       /**< Frames left of the combo. */
    int32_t shield;           /**< Frames left of the flicker after a fall. */
    int32_t wait;             /**< Frames left in which the tower stands still. */
    bool    spin;             /**< Whether this jump turns the hero over. */
} climb_t;

/** @brief Level 6. */
typedef struct {
    uint8_t bricks[BRK_ROWS][BRK_COLS];   /**< The wall: BRICK_NONE, BRICK_ONE or BRICK_TWO. */
    float   plank_x;     /**< Left edge of the plank. */
    float   ball_x;      /**< The ball's left edge. */
    float   ball_y;      /**< Its top. */
    float   ball_vx;     /**< Pixels a frame right. */
    float   ball_vy;     /**< Pixels a frame down. */
    float   gift_x;      /**< The gift that falls: its left edge. */
    float   gift_y;      /**< Its top. */
    int32_t left;        /**< Bricks left. */
    int32_t wide;        /**< Frames left of the wide plank. */
    int32_t slow;        /**< Frames left of the slow ball. */
    bool    held;        /**< Whether the ball waits on the plank. */
    bool    gift_live;   /**< Whether a gift is falling. */
    bool    gift_wide;   /**< true for a feather, the wide plank; false for a star, the slow ball. */
} brk_t;

/** @brief Level 7. */
typedef struct {
    uint8_t col[PAR_MAX];          /**< The parade's columns, head first. */
    uint8_t row[PAR_MAX];          /**< Its rows. */
    uint8_t rock_col[PAR_ROCKS];   /**< The rocks' columns. */
    uint8_t rock_row[PAR_ROCKS];   /**< Their rows. */
    int32_t len;        /**< How long the parade is. */
    int32_t got;        /**< Owlets picked up. */
    int32_t rocks;      /**< Rocks in the meadow. */
    int32_t dx;         /**< The way it walks: columns a step. */
    int32_t dy;         /**< Rows a step. */
    int32_t want_dx;    /**< The way it turns to at its next step. */
    int32_t want_dy;    /**< The same, rows. */
    int32_t wait;       /**< Frames until its next step. */
    int32_t food_col;   /**< The owlet that waits: its column. */
    int32_t food_row;   /**< Its row. */
} par_t;

/** @brief A ghost of level 8. */
typedef struct {
    float   x;      /**< Where it is, in squares. */
    float   y;      /**< The same, down the halls. */
    int32_t hp;     /**< Flashes it still takes. */
    int32_t hurt;   /**< Frames left of its flinch. */
    bool    live;   /**< Whether it is about. */
} ghost_t;

/** @brief Level 8. */
typedef struct {
    ghost_t     ghosts[GHOSTS];   /**< The ghosts. */
    float       depth[RAYS];      /**< How far each column's ray went: what is further is hidden. */
    uint8_t     steps[MAZE_SIZE * MAZE_SIZE];   /**< Steps from each open square to the owl's; 255 for none. */
    const char *maze;             /**< The halls: MAZE_SIZE rows of MAZE_SIZE squares. */
    float       x;                /**< Where the owl is, in squares. */
    float       y;                /**< The same, down the halls. */
    float       angle;            /**< The way it faces, in radians. */
    int32_t     caught;           /**< Ghosts caught. */
    int32_t     spawned;          /**< Ghosts brought in so far. */
    int32_t     cool;             /**< Frames until the lantern can flash again. */
    int32_t     flash;            /**< Frames left of the beam. */
    int32_t     pain;             /**< Frames left of the red edge. */
    int32_t     sway;             /**< Steps walked, for the lantern's sway. */
} gloom_t;

/** @brief Someone who walks the garden of level 9, square by square. */
typedef struct {
    int32_t col;    /**< The square it is leaving: its column. */
    int32_t row;    /**< Its row. */
    int32_t dx;     /**< The way it walks: columns a step. */
    int32_t dy;     /**< Rows a step. */
    int32_t t;      /**< Frames since it left the square. */
    int32_t pace;   /**< Frames from one square to the next. */
} walker_t;

/** @brief Level 9. */
typedef struct {
    uint8_t  walls[MZ_CELLS];   /**< The hedges on each square's right and lower sides. */
    uint8_t  dots[MZ_CELLS];    /**< What lies on each square. */
    walker_t owl;               /**< The owl. */
    walker_t fox[MZ_FOXES];     /**< The foxes. */
    int32_t  home[MZ_FOXES];    /**< Frames each fox still waits in its den. */
    int32_t  want_dx;           /**< The way the player wants: columns. */
    int32_t  want_dy;           /**< Rows. */
    int32_t  scare;             /**< Frames left in which the foxes run. */
    int32_t  chain;             /**< Foxes caught on this moonberry. */
    int32_t  left;              /**< Squares that still have something on them. */
    int32_t  foxes;             /**< Foxes in this garden. */
} maze_t;

/** @brief A shape of the land behind a level: a part of the sky, as far as painting goes. */
typedef struct {
    int16_t      x;       /**< Left edge. */
    int16_t      y;       /**< Top. */
    int16_t      w;       /**< Width. */
    int16_t      h;       /**< Height. */
    kode_color_t tint;    /**< The colour the sky is shaded towards there. */
    uint8_t      shade;   /**< How far, in eighths. */
} scn_t;

/** @brief Level 10. */
typedef struct {
    uint8_t tiles[BNC_ROWS][BNC_COLS];   /**< The course: a letter a square, and the bit BNC_WET for water. */
    float   foe_x[BNC_FOES];    /**< The foes: left edges, in the course's own pixels. */
    float   foe_y[BNC_FOES];    /**< Tops. */
    float   foe_v[BNC_FOES];    /**< Pixels a frame each goes. */
    bool    foe_down[BNC_FOES]; /**< Whether each goes up and down, not across. */
    float   x;         /**< The owl's body: left edge, in the course's own pixels. */
    float   y;         /**< Its top. */
    float   vx;        /**< Pixels a frame right. */
    float   vy;        /**< Pixels a frame down. */
    float   cam_x;     /**< The course's x at the glass's left edge. */
    float   cam_y;     /**< The course's y at the top of its window. */
    float   turn;      /**< How far the owl has rolled. */
    float   spring;    /**< How fast the owl left rubber the last time, while it keeps bouncing on it. */
    float   home_x;    /**< The square the owl begins again in: left edge. */
    float   home_y;    /**< Top. */
    int32_t hoops;     /**< Hoops of the course. */
    int32_t got;       /**< Hoops collected. */
    int32_t foes;      /**< Foes of the course. */
    int32_t shield;    /**< Frames left in which nothing can pop the owl. */
    int32_t fast;      /**< Frames of speed left. */
    int32_t high;      /**< Frames of the higher jump left. */
    int32_t pop;       /**< Frames the owl is still away after a pop. */
    bool    big;       /**< Whether the owl is blown up. */
    bool    home_big;  /**< Whether it was where it begins again. */
    bool    ground;    /**< Whether the owl is on something. */
    bool    wet;       /**< Whether any of it was in water the frame before. */
} bnc_t;

/** @brief Level 11. */
typedef struct {
    int32_t x[STK_KEPT];   /**< Left edges of the floors kept, the lowest first, as built. */
    float   phase;         /**< Where the crane is in its swing, in radians. */
    float   wobble;        /**< How much the tower's top sways, in pixels. */
    float   cam;           /**< How far the tower has sunk. */
    float   fall_x;        /**< The falling flat: left edge. */
    float   fall_y;        /**< Its top. */
    float   fall_vx;       /**< Pixels a frame right. */
    float   fall_vy;       /**< Pixels a frame down. */
    int32_t floors;        /**< Floors of the tower. */
    int32_t base;          /**< The lowest floor still kept. */
    int32_t built;         /**< Floors built in this stage. */
    int32_t streak;        /**< Flats right on top, in a row. */
    int32_t cheer;         /**< Frames left of the cheer for a flat right on top. */
    int32_t cheer_x;       /**< Its middle. */
    int32_t cheer_y;       /**< Its row. */
    uint8_t state;         /**< STK_SWING or STK_FALL. */
} stk_t;

/** @brief Level 12. */
typedef struct {
    uint8_t fort[SLG_COLS][SLG_ROWS];   /**< The fort: what is in each place, the lowest row first. */
    uint8_t drop[SLG_COLS][SLG_ROWS];   /**< How far above its place each thing still is, coming down. */
    float   x;        /**< The owl in flight: left edge. */
    float   y;        /**< Its top. */
    float   vx;       /**< Pixels a frame right. */
    float   vy;       /**< Pixels a frame down. */
    float   angle;    /**< The way the sling points, in radians above level. */
    float   power;    /**< The speed it will give. */
    int32_t foxes;    /**< Foxes left in the fort. */
    int32_t caught;   /**< Foxes gone in this stage. */
    int32_t shots;    /**< Owls left to fly. */
    int32_t air;      /**< Frames of this flight. */
    uint8_t state;    /**< SLG_AIM, SLG_FLY or SLG_SETTLE. */
    bool    pulled;   /**< Whether a finger is pulling the sling. */
    bool    armed;    /**< Whether the top button was let go since the last flight. */
} slg_t;

/** @brief A foe of level 13. */
typedef struct {
    float   x;      /**< Left edge. */
    float   y;      /**< Top. */
    int16_t age;    /**< Frames it has flown. */
    uint8_t kind;   /**< RAID_DART, RAID_WEAVER, RAID_DIVER or RAID_GUN. */
    uint8_t hp;     /**< Hits it still takes. */
    bool    live;   /**< Whether it flies. */
} raid_foe_t;

/** @brief A shot or a bolt of level 13. */
typedef struct {
    float x;     /**< Left edge. */
    float y;     /**< Top. */
    float vx;    /**< Pixels a frame right. */
    float vy;    /**< Pixels a frame down. */
    bool  live;  /**< Whether it flies. */
} raid_dot_t;

/** @brief Level 13. */
typedef struct {
    raid_foe_t foes[RAID_FOES];    /**< The foes. */
    raid_dot_t shots[RAID_SHOTS];  /**< The owl's shots. */
    raid_dot_t bolts[RAID_BOLTS];  /**< The foes' bolts. */
    uint16_t star_x[RAID_STARS];   /**< The stars: left edges. */
    uint16_t star_y[RAID_STARS];   /**< Tops. */
    float   x;          /**< The owl: left edge. */
    float   y;          /**< Top. */
    float   scroll;     /**< How far the hills have gone by. */
    float   boss_x;     /**< The big one: left edge. */
    float   boss_y;     /**< Top. */
    float   boss_vy;    /**< Pixels a frame down. */
    float   prize_x;    /**< The prize: left edge. */
    float   prize_y;    /**< Top. */
    int32_t kills;      /**< Foes shot down. */
    int32_t wait;       /**< Frames to the next foe. */
    int32_t fire;       /**< Frames to the owl's next shot. */
    int32_t shield;     /**< Frames left in which nothing can hit the owl. */
    int32_t triple;     /**< Frames of the three-way shot left. */
    int32_t boss_hp;    /**< Hits the big one still takes. */
    int32_t boss_max;   /**< Hits it took whole. */
    int32_t boss_fire;  /**< Frames to its next bolts. */
    int32_t boss_flash; /**< Frames it still shows a hit. */
    bool    boss;       /**< Whether the big one has come. */
    bool    prize;      /**< Whether a prize drifts. */
} raid_t;

/** @brief A ledge of level 14. */
typedef struct {
    float   x;        /**< Left edge. */
    float   y;        /**< Top. */
    float   vx;       /**< Pixels a frame it slides. */
    int16_t w;        /**< Width. */
    int16_t crumb;    /**< Frames until it crumbles, once stood on. */
    uint8_t kind;     /**< PAD_PLAIN and the others. */
    bool    prize;    /**< Whether a feather is on it. */
    bool    gone;     /**< Whether it has crumbled. */
    bool    counted;  /**< Whether the owl has left it above. */
} pad_t;

/** @brief Level 14. */
typedef struct {
    pad_t   pads[DROP_PADS];   /**< The ledges. */
    float   x;         /**< The owl's body: left edge. */
    float   y;         /**< Top. */
    float   vx;        /**< Pixels a frame right. */
    float   vy;        /**< Pixels a frame down. */
    float   turn;      /**< How far it has rolled. */
    float   scroll;    /**< How far the shaft has gone by. */
    int32_t on;        /**< The ledge it is on, or -1. */
    int32_t passed;    /**< Ledges left above. */
    int32_t shield;    /**< Frames left in which the thorns cannot pop it. */
    int32_t away;      /**< Frames it is still away after a pop. */
    bool    thorn_last; /**< Whether the ledge made last has thorns. */
} drop_t;

/** @brief A card the ferryman of level 15 holds up. */
typedef struct {
    const char *ask[3];    /**< What he says, in three lines. */
    const char *pick[3];   /**< The answers: of a riddle the first is right, of a choice the first is kind. */
} ferry_card_t;

/** @brief Level 15. */
typedef struct {
    const char *says[3];   /**< What the ferryman says now. */
    kode_color_t sky_from[BANDS];   /**< The sky the raft is leaving. */
    kode_color_t sky_to[BANDS];     /**< The sky it is coming under. */
    float   thing_x[FERRY_THINGS];  /**< Rocks and lights on the water: left edges. */
    float   drift;         /**< How far the raft has come. */
    int32_t letters;       /**< Letters of what he says. */
    int32_t shown;         /**< How many of them are written out. */
    int32_t stop;          /**< The stop of the crossing. */
    int32_t cursor;        /**< The answer the player is on. */
    int32_t clock;         /**< Frames the candle still burns. */
    int32_t clock_full;    /**< Frames it burns whole. */
    int32_t wait;          /**< Frames his reply still stays, or the raft is still under way. */
    int32_t mercy;         /**< Kind choices made. */
    int32_t weight;        /**< Things taken. */
    int32_t shake;         /**< Frames the raft still shakes. */
    int32_t hop;           /**< Frames of the raft's hop left. */
    int32_t spawn;         /**< Frames to the next rock or light. */
    int32_t cracks;        /**< Rocks struck since the last life lost to them. */
    int32_t lights;        /**< Lights caught, as far as the lantern shows them. */
    uint8_t thing[FERRY_THINGS];     /**< What each is: FERRY_NONE, FERRY_ROCK or FERRY_LIGHT. */
    uint8_t riddle[FERRY_RIDDLES];   /**< The riddles in the order of this crossing. */
    uint8_t choice[FERRY_CHOICES];   /**< The choices in the order of this crossing. */
    uint8_t turned;        /**< By how many places the answers are turned on the glass. */
    uint8_t phase;         /**< FERRY_TALK, FERRY_ASK, FERRY_REPLY or FERRY_ROW. */
} ferry_t;

/** @brief The shape of a voice's wave. */
typedef enum {
    WAVE_SQUARE = 0,   /**< Half up, half down. */
    WAVE_PULSE,        /**< A quarter up: thinner. */
    WAVE_NOISE         /**< Noise, its colour set by the pitch. */
} wave_t;

/** @brief One tone of a sound: a wave that slides from one pitch to another and fades. */
typedef struct {
    uint8_t  wave;   /**< A wave_t. */
    uint16_t from;   /**< Hz at its start. */
    uint16_t to;     /**< Hz at its end. */
    uint16_t ms;     /**< How long it lasts. */
    uint8_t  vol;    /**< How loud, 0 to 100. */
} tone_t;

/** @brief A voice of the sound. */
typedef struct {
    const tone_t *tones;   /**< The tones it plays, one after another. */
    tone_t   own;          /**< A tone of its own, for a note of the music. */
    uint32_t phase;        /**< Where its wave is. */
    uint32_t step;         /**< What each sample adds to the phase. */
    uint32_t left;         /**< Samples left of this tone; 0 when silent. */
    uint32_t total;        /**< Samples of this tone. */
    uint32_t lfsr;         /**< The noise's shift register. */
    int32_t  slide;        /**< What each sample adds to the step. */
    int32_t  vol;          /**< Its loudness at the tone's start. */
    uint8_t  count;        /**< Tones to play. */
    uint8_t  at;           /**< The tone it is at. */
    uint8_t  wave;         /**< A wave_t. */
} voice_t;

/** @brief A piece of music: two lines of notes of the same length, played round and round. */
typedef struct {
    uint16_t       step_ms;   /**< How long a step lasts. */
    uint16_t       len;       /**< Steps. */
    const uint8_t *lead;      /**< The tune, a MIDI number a step; 0 for none. */
    const uint8_t *bass;      /**< The bass, the same way. */
} track_t;

/** @brief The sound. */
typedef struct {
    voice_t        voice[VOICES];    /**< The voices. */
    int16_t        buf[SND_CHUNK];   /**< Samples on their way to the speaker. */
    const track_t *track;            /**< The music, or NULL. */
    uint32_t       start_ms;         /**< kode_uptime_ms() when the count of samples began. */
    uint32_t       written;          /**< Samples written since. */
    uint32_t       step_left;        /**< Samples left of the music's step. */
    uint16_t       at;               /**< The music's step. */
    uint32_t       amb_lfsr;         /**< Noise for what is heard under the music. */
    uint32_t       amb_clock;        /**< Samples of it so far. */
    int32_t        amb_low;          /**< That noise with its sharpness taken off. */
    int32_t        boom_low;         /**< The same for thunder. */
    uint32_t       boom;             /**< Samples of thunder left. */
    uint32_t       pop;              /**< Samples of a crackle left. */
    uint8_t        amb;              /**< What is heard under the music: an AMB_ value. */
    bool           open;             /**< Whether the speaker is open. */
} snd_t;

/** @brief The game's sounds. */
typedef enum {
    SFX_PICK = 0,   /**< Something picked up. */
    SFX_TICK,       /**< A small step. */
    SFX_HIT,        /**< A life lost. */
    SFX_WIN,        /**< A level won. */
    SFX_TWO,        /**< Two notes: go. */
    SFX_JUMP,       /**< A jump. */
    SFX_LAND,       /**< A landing. */
    SFX_OVER,       /**< The game is over. */
    SFX_WARN,       /**< A rocket is announced. */
    SFX_WHOOSH,     /**< A rocket flies. */
    SFX_BOUNCE,     /**< The ball off a wall. */
    SFX_BRICK,      /**< A brick breaks. */
    SFX_SHOOT,      /**< The lantern flashes. */
    SFX_POP,        /**< A ghost is caught. */
    SFX_LETTER      /**< A letter won. */
} sfx_t;

/** @brief The two ways to play. */
typedef enum {
    MODE_STORY = 0,   /**< Level after level. */
    MODE_ARCADE       /**< One game in full, from the menu. */
} play_mode_t;

/** @brief What the owl wears on the screen before a level, in the levels' order. */
typedef enum {
    LOOK_PLAIN = 0,   /**< As it is. */
    LOOK_WINGS,       /**< Wings of light and goggles on the brow. */
    LOOK_JET,         /**< A scarf, goggles on the brow and a jet under the feet. */
    LOOK_PACK,        /**< A jet on the back and goggles over the eyes. */
    LOOK_BEANIE,      /**< A beanie down to the eyes and a hoodie, wings in its pocket. */
    LOOK_HELMET,      /**< A hard hat. */
    LOOK_CAP,         /**< A scout's cap. */
    LOOK_HUNTER,      /**< Goggles over the eyes and a scarf: a ghost hunter. */
    LOOK_LAMP,        /**< A lamp on the brow. */
    LOOK_BAND,        /**< A red sweatband. */
    LOOK_BUILDER,     /**< A hard hat and a bright vest. */
    LOOK_BANDANA,     /**< A spotted bandana with a feather in it. */
    LOOK_SPACE,       /**< A glass helmet. */
    LOOK_MUFFS,       /**< Ear muffs and a scarf. */
    LOOK_GROOM        /**< A tall hat, a black coat and a red bow. */
} look_t;

/** @brief The whole game. */
typedef struct {
    kode_canvas_t canvas;           /**< The canvas, the size of the glass. */
    kode_color_t  band[BANDS];      /**< The sky now, band by band. */
    bool          daysun;           /**< Whether the day's sun is in the sky. */
    int32_t       clip_top;         /**< Nothing that moves is drawn above this row. */
    spark_t       sparks[SPARKS];   /**< The sparks. */
    hop_t         hop;              /**< Level 1. */
    fly_t         fly;              /**< Level 2. */
    land_t        land;             /**< Level 3. */
    kode_color_t  cloud_near;       /**< Colour of a near cloud in this sky. */
    kode_color_t  cloud_far;        /**< Colour of a far one. */
    int32_t       lives;            /**< Lives left in this level. */
    int32_t       round;            /**< How many times the levels were begun, from 1. */
    int32_t       level;            /**< The level being played, 1 to LEVELS. */
    int32_t       reached;          /**< The furthest level ever reached, 1 to LEVELS. */
    uint32_t      story_score;      /**< The story's score when that level was reached: kept, to go on from. */
    bool          just_saved;       /**< Whether the game was kept a moment ago, for the next screen to say so. */
    bool          seen_film;        /**< Whether the opening film was shown. */
    uint8_t       ferry_past;       /**< How the last crossing ended: 0 none yet, 1 nothing taken, 2 something taken. */
    uint32_t      feathers;         /**< Feathers earned and not yet spent. */
    uint32_t      old_best;         /**< The best score of the first game. */
    uint32_t      rush_best;        /**< The best score of a rush. */
    int32_t       nest;             /**< Things bought for the nest, 0 to NEST_THINGS. */
    int32_t       wear;             /**< The game whose outfit the owl wears at home, 0 to LEVELS - 1. */
    int32_t       streak;           /**< Scores in quick succession in the level being played. */
    uint32_t      streak_score;     /**< The score when the streak last grew. */
    uint32_t      streak_frame;     /**< The frame it last grew in. */
    bool          in_level;         /**< Whether a level is being played. */
    uint8_t       glow;             /**< How the lamp on top glows between flashes: a GLOW_ value. */
    kode_color_t  glow_now;         /**< The colour it was last set to. */
    int32_t       hurt_bar;         /**< Frames the top of the glass still shows a life lost. */
    int32_t       lives_seen;       /**< The lives a frame ago. */
    bool          keep_lives;       /**< Whether the next level begins with the lives that are left: a rush. */
    bool          her_eyes;         /**< Whether the story's scenes are seen through her eyes: its second time round. */
    int32_t       letters;          /**< Letters of the phrase won, one a level, 0 to LEVELS. */
    int32_t       last_game;        /**< The game last chosen in the games' menu. */
    uint32_t      best[GAMES];      /**< Each game's best score. */
    play_mode_t   mode;             /**< The way the game is played now. */
    bool          sound;            /**< Whether sound is wanted. */
    bool          at_menu;          /**< Whether the first menu is on the glass: the bottom button then leaves the app. */
    bool          touch_was;        /**< Whether a finger was on the glass at the last ask. */
    bool          boxes;            /**< Whether the story's first screen shows the levels' boxes. */
    uint32_t      score;            /**< The score. */
    uint32_t      level_score;      /**< The score when this level began: a game that ends goes on from it. */
    uint32_t      frame;            /**< Frames drawn, for everything that keeps time. */
    uint32_t      led_off_at;       /**< When to switch the LED off, in kode_uptime_ms(); 0 for never. */
} game_t;

static game_t s_game;   /**< The one game. */

/* The later levels keep their own state, so that no one static grows past what
 * ram_budget.txt allows without a line of its own. */
static run_t   s_run;     /**< Level 4. */
static climb_t s_climb;   /**< Level 5. */
static brk_t   s_brk;     /**< Level 6. */
static par_t   s_par;     /**< Level 7. */
static gloom_t s_gloom;   /**< Level 8. */
static maze_t  s_mz;      /**< Level 9. */
static scn_t   s_scn[SCN_MAX];   /**< The land behind the level being played. */
static int32_t s_scn_count;      /**< Shapes of it. */
static bnc_t   s_bnc;     /**< Level 10. */
static bool    s_brk_kept; /**< Level 6: whether the wall is kept as it is for the next try. */
static stk_t   s_stk;     /**< Level 11. */
static slg_t   s_slg;     /**< Level 12. */
static raid_t  s_raid;    /**< Level 13. */
static drop_t  s_drop;    /**< Level 14. */
static ferry_t s_fry;     /**< Level 15. */
static snd_t   s_snd;     /**< The sound. */
#define TILE_W       32    /**< Width of a tile of the glass: the frame is shown tile by tile. */
#define TILE_H       16    /**< Its height. */
#define TILES_X      13    /**< Tiles across the glass. */
#define TILES_Y      32    /**< Tiles down it. */
#define PAGE_TILES   (TILES_X * TILES_Y)   /**< Tiles of the glass. */
#define PAGE_CELLS   4096  /**< Rectangles a frame's list holds. */

/** @brief A rectangle of the frame being drawn, already cut to the glass. */
typedef struct {
    int16_t  x0;    /**< Left edge. */
    int16_t  y0;    /**< Top. */
    int16_t  x1;    /**< The column after its right edge. */
    int16_t  y1;    /**< The row after its bottom. */
    uint16_t ink;   /**< Its colour, 5-6-5. */
    uint8_t  tx0;   /**< The first column of tiles it touches. */
    uint8_t  tx1;   /**< The last. */
    uint8_t  ty0;   /**< The first row of tiles it touches. */
    uint8_t  ty1;   /**< The last. */
} cell_t;

/** @brief The page: what was drawn this frame, and a mark a tile of how it was drawn this frame and the one before. */
static struct {
    cell_t   *list;    /**< This frame's rectangles in the order drawn; NULL without memory for them. */
    uint32_t *now;     /**< A mark a tile, worked out from what was drawn in it this frame; 0 for nothing. */
    uint32_t *was;     /**< The same of the frame before. */
    int32_t   count;   /**< Rectangles in the list. */
    uint16_t *glass;   /**< The canvas's own pixels, 5-6-5, row after row; NULL when they could not be had. */
} s_page;

#if defined(ESP_PLATFORM) || defined(PAGE_GLASS)
/* The canvas's pixels, straight from the kit's screen component. kode.h has no call that takes a block of
 * pixels, and a frame sent as thousands of small kode_fill_rect() calls costs more time than a frame has:
 * each call takes the canvas's lock and checks its arguments, about 40 microseconds on the board, whatever
 * its size. These two are the calls kode_fill_rect() itself is built on. They are not part of kode.h, so
 * they are tied to the release of the kit pinned in idf_component.yml; without them the game falls back
 * on kode_fill_rect(). */
typedef struct {
    uint16_t *px;   /**< The pixels. */
    uint32_t  w;    /**< Width. */
    uint32_t  h;    /**< Height. */
} glass_view_t;
struct kode_canvasbuf;
extern struct kode_canvasbuf *kode_canvasbuf_get(uint32_t gen, uint32_t place);
extern glass_view_t kode_canvasbuf_view(const struct kode_canvasbuf *b);
#endif

static void page_show(void);   /* Further down, with the drawing. */


static jmp_buf s_back;    /**< Where the bottom button goes back to: the first menu. */

/** @brief The games' names, in the levels' order. */
static const px_shape_t * const s_names[GAMES] = {
    &s_txt_name1, &s_txt_name2, &s_txt_name3, &s_txt_name4, &s_txt_name5,
    &s_txt_name6, &s_txt_name7, &s_txt_name8, &s_txt_name9, &s_txt_name10,
    &s_txt_name11, &s_txt_name12, &s_txt_name13, &s_txt_name14, &s_txt_name15
};

/* The music: each piece thirty-two steps of tune and bass, as MIDI numbers. */
static const uint8_t s_mus_menu_lead[32] = { 69, 0, 72, 0, 76, 0, 72, 0, 67, 0, 71, 0, 74, 0, 71, 0,
                                             65, 0, 69, 0, 72, 0, 69, 0, 64, 0, 68, 0, 71, 0, 68, 0 };
static const uint8_t s_mus_menu_bass[32] = { 57, 0, 0, 0, 57, 0, 0, 0, 55, 0, 0, 0, 55, 0, 0, 0,
                                             53, 0, 0, 0, 53, 0, 0, 0, 52, 0, 0, 0, 52, 0, 0, 0 };
static const uint8_t s_mus_hop_lead[32] = { 72, 0, 76, 79, 0, 76, 72, 0, 74, 0, 77, 81, 0, 77, 74, 0,
                                            76, 0, 79, 84, 0, 79, 76, 0, 74, 72, 71, 0, 67, 0, 0, 0 };
static const uint8_t s_mus_hop_bass[32] = { 48, 0, 55, 0, 48, 0, 55, 0, 50, 0, 57, 0, 50, 0, 57, 0,
                                            52, 0, 59, 0, 52, 0, 59, 0, 55, 0, 50, 0, 55, 0, 59, 0 };
static const uint8_t s_mus_star_lead[32] = { 76, 0, 0, 79, 0, 78, 0, 76, 0, 0, 71, 0, 74, 0, 0, 0,
                                             72, 0, 0, 76, 0, 74, 0, 72, 0, 0, 69, 0, 71, 0, 0, 0 };
static const uint8_t s_mus_star_bass[32] = { 52, 52, 64, 52, 52, 52, 64, 52, 55, 55, 67, 55, 55, 55, 67, 55,
                                             48, 48, 60, 48, 48, 48, 60, 48, 50, 50, 62, 50, 47, 47, 59, 47 };
static const uint8_t s_mus_land_lead[32] = { 65, 0, 69, 0, 72, 0, 76, 0, 74, 0, 72, 0, 69, 0, 0, 0,
                                             64, 0, 67, 0, 71, 0, 74, 0, 72, 0, 71, 0, 67, 0, 0, 0 };
static const uint8_t s_mus_land_bass[32] = { 53, 0, 0, 0, 0, 0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0,
                                             48, 0, 0, 0, 0, 0, 0, 0, 55, 0, 0, 0, 0, 0, 0, 0 };
static const uint8_t s_mus_jet_lead[32] = { 69, 0, 76, 0, 72, 0, 76, 0, 69, 0, 77, 0, 72, 0, 77, 0,
                                            67, 0, 76, 0, 72, 0, 76, 0, 67, 0, 74, 0, 71, 0, 74, 79 };
static const uint8_t s_mus_jet_bass[32] = { 57, 57, 69, 57, 57, 57, 69, 57, 53, 53, 65, 53, 53, 53, 65, 53,
                                            48, 48, 60, 48, 48, 48, 60, 48, 55, 55, 67, 55, 55, 55, 67, 55 };
static const uint8_t s_mus_tower_lead[32] = { 74, 77, 81, 77, 74, 77, 81, 77, 70, 74, 77, 74, 70, 74, 77, 74,
                                              72, 76, 79, 76, 72, 76, 79, 76, 69, 73, 76, 73, 69, 73, 76, 81 };
static const uint8_t s_mus_tower_bass[32] = { 50, 0, 62, 0, 50, 0, 62, 0, 46, 0, 58, 0, 46, 0, 58, 0,
                                              48, 0, 60, 0, 48, 0, 60, 0, 45, 0, 57, 0, 45, 0, 57, 0 };
static const uint8_t s_mus_break_lead[32] = { 79, 0, 83, 86, 0, 83, 79, 0, 76, 0, 79, 83, 0, 79, 76, 0,
                                              72, 0, 76, 79, 0, 76, 72, 0, 74, 0, 78, 81, 0, 78, 81, 86 };
static const uint8_t s_mus_break_bass[32] = { 55, 0, 62, 0, 55, 0, 62, 0, 52, 0, 59, 0, 52, 0, 59, 0,
                                              48, 0, 55, 0, 48, 0, 55, 0, 50, 0, 57, 0, 50, 0, 57, 0 };
static const uint8_t s_mus_parade_lead[32] = { 72, 72, 76, 0, 79, 0, 76, 0, 69, 69, 72, 0, 76, 0, 72, 0,
                                               65, 65, 69, 0, 72, 0, 69, 0, 67, 67, 71, 0, 74, 0, 79, 0 };
static const uint8_t s_mus_parade_bass[32] = { 48, 0, 55, 0, 48, 0, 55, 0, 57, 0, 52, 0, 57, 0, 52, 0,
                                               53, 0, 48, 0, 53, 0, 48, 0, 55, 0, 50, 0, 55, 0, 59, 0 };

static const uint8_t s_mus_gloom_lead[32] = { 62, 0, 65, 0, 69, 0, 68, 0, 62, 0, 65, 0, 70, 0, 69, 0,
                                              60, 0, 63, 0, 67, 0, 66, 0, 62, 0, 0, 0, 57, 0, 0, 0 };
static const uint8_t s_mus_gloom_bass[32] = { 50, 0, 0, 50, 0, 0, 50, 0, 46, 0, 0, 46, 0, 0, 46, 0,
                                              48, 0, 0, 48, 0, 0, 48, 0, 45, 0, 0, 45, 0, 0, 50, 0 };

static const uint8_t s_mus_maze_lead[32] = { 72, 74, 76, 74, 72, 0, 67, 0, 72, 74, 76, 79, 76, 0, 72, 0,
                                             71, 72, 74, 72, 71, 0, 67, 0, 69, 71, 72, 74, 76, 0, 0, 0 };
static const uint8_t s_mus_maze_bass[32] = { 48, 0, 55, 0, 48, 0, 55, 0, 57, 0, 52, 0, 57, 0, 52, 0,
                                             55, 0, 50, 0, 55, 0, 50, 0, 53, 0, 48, 0, 55, 0, 59, 0 };
static const uint8_t s_mus_bounce_lead[32] = { 76, 0, 79, 0, 84, 0, 79, 0, 77, 0, 81, 0, 84, 0, 81, 0,
                                               76, 0, 79, 0, 83, 0, 79, 0, 74, 0, 77, 0, 79, 81, 83, 0 };
static const uint8_t s_mus_bounce_bass[32] = { 48, 0, 60, 0, 48, 0, 60, 0, 53, 0, 65, 0, 53, 0, 65, 0,
                                               52, 0, 64, 0, 52, 0, 64, 0, 55, 0, 67, 0, 55, 0, 59, 0 };

static const uint8_t s_mus_stack_lead[32] = { 67, 0, 71, 0, 74, 0, 71, 0, 69, 0, 72, 0, 76, 0, 72, 0,
                                              67, 0, 71, 0, 74, 0, 79, 0, 78, 0, 74, 0, 71, 0, 74, 0 };
static const uint8_t s_mus_stack_bass[32] = { 55, 0, 0, 0, 62, 0, 0, 0, 57, 0, 0, 0, 64, 0, 0, 0,
                                              55, 0, 0, 0, 62, 0, 0, 0, 50, 0, 0, 0, 57, 0, 54, 0 };
static const uint8_t s_mus_sling_lead[32] = { 72, 0, 0, 76, 0, 0, 79, 0, 77, 0, 0, 74, 0, 0, 71, 0,
                                              72, 0, 0, 76, 0, 0, 81, 0, 79, 0, 77, 0, 76, 0, 74, 0 };
static const uint8_t s_mus_sling_bass[32] = { 48, 0, 0, 0, 55, 0, 0, 0, 53, 0, 0, 0, 50, 0, 0, 0,
                                              48, 0, 0, 0, 57, 0, 0, 0, 55, 0, 0, 0, 55, 0, 59, 0 };

static const uint8_t s_mus_raid_lead[32] = { 69, 0, 69, 72, 0, 69, 76, 0, 74, 0, 72, 0, 71, 0, 67, 0,
                                             69, 0, 69, 72, 0, 76, 81, 0, 79, 0, 76, 0, 74, 72, 71, 0 };
static const uint8_t s_mus_raid_bass[32] = { 45, 45, 0, 45, 45, 0, 45, 0, 41, 41, 0, 41, 43, 43, 0, 43,
                                             45, 45, 0, 45, 45, 0, 45, 0, 48, 48, 0, 48, 43, 43, 40, 0 };
static const uint8_t s_mus_drop_lead[32] = { 79, 0, 76, 0, 72, 0, 76, 0, 77, 0, 74, 0, 71, 0, 74, 0,
                                             76, 0, 72, 0, 69, 0, 72, 0, 74, 0, 71, 0, 67, 0, 71, 0 };
static const uint8_t s_mus_drop_bass[32] = { 48, 0, 0, 55, 0, 0, 52, 0, 53, 0, 0, 50, 0, 0, 55, 0,
                                             45, 0, 0, 52, 0, 0, 48, 0, 43, 0, 0, 50, 0, 0, 47, 0 };

static const uint8_t s_mus_ferry_lead[32] = { 57, 0, 0, 0, 60, 0, 0, 0, 64, 0, 0, 0, 63, 0, 0, 0,
                                              57, 0, 0, 0, 60, 0, 0, 0, 59, 0, 0, 0, 56, 0, 0, 0 };
static const uint8_t s_mus_ferry_bass[32] = { 33, 0, 0, 0, 0, 0, 0, 0, 36, 0, 0, 0, 0, 0, 0, 0,
                                              29, 0, 0, 0, 0, 0, 0, 0, 28, 0, 0, 0, 0, 0, 0, 0 };

/* The scenes between the levels have music of their own: longing, dread, warmth, a waltz and hope. */
static const uint8_t s_mus_longing_lead[64] = { 76, 0, 0, 0, 74, 0, 72, 0, 71, 0, 0, 0, 69, 0, 0, 0,
                                                72, 0, 0, 0, 71, 0, 69, 0, 68, 0, 0, 0, 64, 0, 0, 0,
                                                69, 0, 0, 0, 72, 0, 76, 0, 77, 0, 0, 0, 76, 0, 74, 0,
                                                72, 0, 71, 0, 69, 0, 68, 0, 69, 0, 0, 0, 0, 0, 0, 0 };
static const uint8_t s_mus_longing_bass[64] = { 45, 0, 0, 0, 52, 0, 57, 0, 40, 0, 0, 0, 52, 0, 56, 0,
                                                41, 0, 0, 0, 48, 0, 53, 0, 40, 0, 0, 0, 47, 0, 52, 0,
                                                45, 0, 0, 0, 52, 0, 57, 0, 38, 0, 0, 0, 45, 0, 50, 0,
                                                40, 0, 0, 0, 47, 0, 52, 0, 45, 0, 0, 0, 52, 0, 45, 0 };
static const uint8_t s_mus_dread_lead[64] = { 0, 0, 0, 0, 74, 0, 0, 0, 0, 0, 73, 0, 0, 0, 0, 0,
                                              0, 0, 0, 0, 75, 0, 0, 0, 74, 0, 0, 0, 0, 0, 68, 0,
                                              0, 0, 0, 0, 77, 0, 0, 0, 0, 0, 76, 0, 0, 0, 75, 0,
                                              74, 0, 0, 80, 0, 0, 79, 0, 0, 0, 0, 0, 73, 0, 0, 0 };
static const uint8_t s_mus_dread_bass[64] = { 38, 0, 38, 0, 38, 0, 39, 0, 38, 0, 38, 0, 38, 0, 39, 0,
                                              38, 0, 38, 0, 38, 0, 39, 0, 38, 0, 38, 0, 41, 0, 39, 0,
                                              38, 0, 38, 0, 38, 0, 39, 0, 38, 0, 38, 0, 38, 0, 39, 0,
                                              38, 38, 0, 38, 38, 0, 39, 0, 38, 38, 0, 38, 37, 0, 37, 0 };
static const uint8_t s_mus_warm_lead[64] = { 72, 0, 76, 0, 79, 0, 76, 0, 77, 0, 76, 0, 74, 0, 72, 0,
                                             69, 0, 72, 0, 76, 0, 72, 0, 74, 0, 0, 0, 71, 0, 67, 0,
                                             72, 0, 76, 0, 79, 0, 84, 0, 81, 0, 79, 0, 77, 0, 76, 0,
                                             74, 0, 77, 0, 76, 0, 74, 0, 72, 0, 0, 0, 0, 0, 0, 0 };
static const uint8_t s_mus_warm_bass[64] = { 48, 0, 0, 0, 55, 0, 0, 0, 53, 0, 0, 0, 48, 0, 0, 0,
                                             45, 0, 0, 0, 52, 0, 0, 0, 55, 0, 0, 0, 50, 0, 0, 0,
                                             48, 0, 0, 0, 55, 0, 0, 0, 53, 0, 0, 0, 57, 0, 0, 0,
                                             50, 0, 0, 0, 55, 0, 0, 0, 48, 0, 0, 0, 55, 0, 48, 0 };
static const uint8_t s_mus_waltz_lead[48] = { 69, 0, 74, 0, 77, 0, 74, 0, 0, 0, 79, 0, 76, 0, 73, 0, 76, 0, 74, 0, 0, 0, 0, 0,
                                              77, 0, 74, 0, 70, 0, 67, 0, 70, 0, 74, 0, 73, 0, 76, 0, 81, 0, 74, 0, 0, 0, 69, 0 };
static const uint8_t s_mus_waltz_bass[48] = { 50, 0, 57, 0, 57, 0, 43, 0, 55, 0, 55, 0, 45, 0, 52, 0, 52, 0, 50, 0, 57, 0, 57, 0,
                                              46, 0, 53, 0, 53, 0, 43, 0, 55, 0, 55, 0, 45, 0, 52, 0, 52, 0, 50, 0, 57, 0, 57, 0 };
static const uint8_t s_mus_hope_lead[64] = { 65, 0, 69, 0, 72, 0, 77, 0, 76, 0, 0, 0, 72, 0, 0, 0,
                                             74, 0, 70, 0, 77, 0, 74, 0, 72, 0, 0, 0, 0, 0, 69, 0,
                                             65, 0, 69, 0, 72, 0, 77, 0, 81, 0, 0, 0, 79, 0, 77, 0,
                                             76, 0, 72, 0, 79, 0, 76, 0, 77, 0, 0, 0, 0, 0, 0, 0 };
static const uint8_t s_mus_hope_bass[64] = { 41, 0, 0, 0, 48, 0, 53, 0, 48, 0, 0, 0, 43, 0, 48, 0,
                                             46, 0, 0, 0, 53, 0, 50, 0, 41, 0, 0, 0, 48, 0, 53, 0,
                                             41, 0, 0, 0, 48, 0, 53, 0, 50, 0, 0, 0, 45, 0, 50, 0,
                                             48, 0, 0, 0, 55, 0, 52, 0, 41, 0, 0, 0, 48, 0, 41, 0 };
static const track_t s_trk_longing = { 230U, 64U, s_mus_longing_lead, s_mus_longing_bass }; /**< Scenes of missing her. */
static const track_t s_trk_dread = { 175U, 64U, s_mus_dread_lead, s_mus_dread_bass };       /**< Scenes where something is wrong. */
static const track_t s_trk_warm = { 240U, 64U, s_mus_warm_lead, s_mus_warm_bass };          /**< Scenes of how it was. */
static const track_t s_trk_waltz = { 190U, 48U, s_mus_waltz_lead, s_mus_waltz_bass };       /**< The dance. */
static const track_t s_trk_hope = { 215U, 64U, s_mus_hope_lead, s_mus_hope_bass };          /**< Scenes where she is near. */
static const track_t s_trk_ferry = { 96U, 32U, s_mus_ferry_lead, s_mus_ferry_bass };     /**< Mist Ferry. */
static const track_t s_trk_raid = { 170U, 32U, s_mus_raid_lead, s_mus_raid_bass };       /**< Owl Raid. */
static const track_t s_trk_drop = { 150U, 32U, s_mus_drop_lead, s_mus_drop_bass };       /**< Owl Drop. */
static const track_t s_trk_stack = { 160U, 32U, s_mus_stack_lead, s_mus_stack_bass };    /**< Owl Stack. */
static const track_t s_trk_sling = { 150U, 32U, s_mus_sling_lead, s_mus_sling_bass };    /**< Sling Owl. */
static const track_t s_trk_maze = { 150U, 32U, s_mus_maze_lead, s_mus_maze_bass };       /**< Maze Owl. */
static const track_t s_trk_bounce = { 135U, 32U, s_mus_bounce_lead, s_mus_bounce_bass }; /**< Bouncy Owl. */
static const track_t s_trk_gloom = { 190U, 32U, s_mus_gloom_lead, s_mus_gloom_bass };    /**< Gloom Owl. */
static const track_t s_trk_menu = { 230U, 32U, s_mus_menu_lead, s_mus_menu_bass };       /**< The menus. */
static const track_t s_trk_hop = { 150U, 32U, s_mus_hop_lead, s_mus_hop_bass };          /**< Sky Hop. */
static const track_t s_trk_star = { 130U, 32U, s_mus_star_lead, s_mus_star_bass };       /**< Star Storm. */
static const track_t s_trk_land = { 260U, 32U, s_mus_land_lead, s_mus_land_bass };       /**< Owl Lander, and the beach. */
static const track_t s_trk_jet = { 125U, 32U, s_mus_jet_lead, s_mus_jet_bass };          /**< Jet Owl. */
static const track_t s_trk_tower = { 112U, 32U, s_mus_tower_lead, s_mus_tower_bass };    /**< Owl Tower. */
static const track_t s_trk_break = { 140U, 32U, s_mus_break_lead, s_mus_break_bass };    /**< Owl Breaker. */
static const track_t s_trk_parade = { 170U, 32U, s_mus_parade_lead, s_mus_parade_bass }; /**< Owl Parade. */

/* ---- Drawing ---- */

/**
 * @brief Fill a rectangle.
 * @param x     Left edge.
 * @param y     Top.
 * @param w     Width.
 * @param h     Height.
 * @param color Colour.
 */
static void rect(int32_t x, int32_t y, int32_t w, int32_t h, kode_color_t color)
{
    int32_t x0 = x;
    int32_t y0 = y;
    int32_t x1 = x + w;
    int32_t y1 = y + h;

    if ( x0 < 0 )
    {
        x0 = 0;
    }
    if ( y0 < 0 )
    {
        y0 = 0;
    }
    if ( x1 > GLASS_W )
    {
        x1 = GLASS_W;
    }
    if ( y1 > GLASS_H )
    {
        y1 = GLASS_H;
    }
    if ( (x0 < x1) && (y0 < y1) )
    {
        if ( NULL == s_page.list )
        {
            (void)kode_fill_rect(s_game.canvas, x0, y0, x1 - x0, y1 - y0, color);
        }
        else
        {
            /* Noted for the frame, not drawn yet: the glass gets each tile whole, once, when the frame is shown. */
            cell_t *c;
            int32_t tx;
            int32_t ty;

            if ( s_page.count >= PAGE_CELLS )
            {
                /* More than a frame's list holds: what there is goes out now, and the frame goes on. */
                page_show();
                for ( tx = 0; tx < PAGE_TILES; tx++ )
                {
                    s_page.was[tx] = 0U;
                }
            }
            c = &s_page.list[s_page.count];
            c->x0 = (int16_t)x0;
            c->y0 = (int16_t)y0;
            c->x1 = (int16_t)x1;
            c->y1 = (int16_t)y1;
            c->ink = (uint16_t)(((color >> 8U) & 0xF800U) | ((color >> 5U) & 0x07E0U) | ((color >> 3U) & 0x001FU));
            c->tx0 = (uint8_t)(x0 / TILE_W);
            c->tx1 = (uint8_t)((x1 - 1) / TILE_W);
            c->ty0 = (uint8_t)(y0 / TILE_H);
            c->ty1 = (uint8_t)((y1 - 1) / TILE_H);
            s_page.count++;
            /* Each tile it touches remembers it, as far as it lies in that tile: a tile drawn the same way
             * two frames running is not sent again. */
            for ( ty = (int32_t)c->ty0; ty <= (int32_t)c->ty1; ty++ )
            {
                const int32_t top = ty * TILE_H;
                const uint32_t rows = (uint32_t)((y0 > top) ? (y0 - top) : 0)
                                      | ((uint32_t)(((y1 - top) < TILE_H) ? (y1 - top) : TILE_H) << 8U);

                for ( tx = (int32_t)c->tx0; tx <= (int32_t)c->tx1; tx++ )
                {
                    const int32_t left = tx * TILE_W;
                    const uint32_t cols = (uint32_t)((x0 > left) ? (x0 - left) : 0)
                                          | ((uint32_t)(((x1 - left) < TILE_W) ? (x1 - left) : TILE_W) << 8U);
                    uint32_t * const mark = &s_page.now[(ty * TILES_X) + tx];

                    uint32_t m = (*mark ^ (rows | (cols << 16U))) * 2654435761U;

                    /* Stirred well, high bits into low ones too: two frames that differ must not get the same mark. */
                    m ^= (m >> 15U);
                    m = (m + (uint32_t)c->ink + 1U) * 2246822519U;
                    m ^= (m >> 13U);
                    *mark = m;
                }
            }
        }
    }
}

/**
 * @brief Fill a disc: straight onto the glass, or row by row into the frame's list.
 * @param x     Its middle: column.
 * @param y     Row.
 * @param r     Its radius.
 * @param color Colour.
 */
static void disc(int32_t x, int32_t y, int32_t r, kode_color_t color)
{
    if ( NULL == s_page.list )
    {
        (void)kode_fill_circle(s_game.canvas, x, y, r, color);
    }
    else
    {
        int32_t row;
        int32_t half = 0;

        for ( row = -r; row <= r; row++ )
        {
            /* The widest half-row that is still inside the circle. */
            while ( ((half * half) + (row * row)) > (r * r) )
            {
                half--;
            }
            while ( (((half + 1) * (half + 1)) + (row * row)) <= (r * r) )
            {
                half++;
            }
            rect(x - half, y + row, (2 * half) + 1, 1, color);
        }
    }
}

/**
 * @brief Show the frame: every tile of the glass that was drawn otherwise than the frame before is put together
 *        in a small buffer and sent whole, each pixel once and in its last colour.
 *
 * The board shows the canvas while the game is still drawing on it. A scene drawn back to front straight onto it
 * would so be seen half drawn, and flicker. Put together tile by tile like this, nothing is ever seen in between,
 * and what did not change is not drawn at all.
 */
static void page_show(void)
{
    if ( NULL != s_page.list )
    {
        static uint16_t ink[TILE_H][TILE_W];
        uint32_t covered[TILE_H];
        bool touched = false;
        int32_t ty;
        int32_t tx;
        int32_t row;
        int32_t i;

        for ( ty = 0; ty < TILES_Y; ty++ )
        {
            for ( tx = 0; tx < TILES_X; tx++ )
            {
                const int32_t tile = (ty * TILES_X) + tx;

                if ( s_page.now[tile] != s_page.was[tile] )
                {
                    const int32_t left = tx * TILE_W;
                    const int32_t top = ty * TILE_H;

                    for ( row = 0; row < TILE_H; row++ )
                    {
                        covered[row] = 0U;
                    }
                    /* Everything of this frame that touches the tile, in the order it was drawn. */
                    for ( i = 0; i < s_page.count; i++ )
                    {
                        const cell_t * const c = &s_page.list[i];

                        if ( ((int32_t)c->tx0 <= tx) && ((int32_t)c->tx1 >= tx) && ((int32_t)c->ty0 <= ty) && ((int32_t)c->ty1 >= ty) )
                        {
                            const int32_t a = ((int32_t)c->x0 > left) ? ((int32_t)c->x0 - left) : 0;
                            const int32_t b = (((int32_t)c->x1 - left) < TILE_W) ? ((int32_t)c->x1 - left) : TILE_W;
                            const int32_t from = ((int32_t)c->y0 > top) ? ((int32_t)c->y0 - top) : 0;
                            const int32_t to = (((int32_t)c->y1 - top) < TILE_H) ? ((int32_t)c->y1 - top) : TILE_H;
                            const uint32_t bits = ((TILE_W == (b - a)) ? 0xFFFFFFFFU : ((1U << (uint32_t)(b - a)) - 1U)) << (uint32_t)a;
                            int32_t k;

                            for ( row = from; row < to; row++ )
                            {
                                covered[row] |= bits;
                                for ( k = a; k < b; k++ )
                                {
                                    ink[row][k] = c->ink;
                                }
                            }
                        }
                    }
                    if ( NULL != s_page.glass )
                    {
                        /* Straight into the canvas's pixels: whole rows where the tile is covered, else pixel by pixel. */
                        const int32_t wide = ((left + TILE_W) > GLASS_W) ? (GLASS_W - left) : TILE_W;
                        const uint32_t whole = (TILE_W == wide) ? 0xFFFFFFFFU : ((1U << (uint32_t)wide) - 1U);

                        for ( row = 0; (row < TILE_H) && ((top + row) < GLASS_H); row++ )
                        {
                            uint16_t * const line = &s_page.glass[((top + row) * GLASS_W) + left];

                            if ( whole == (covered[row] & whole) )
                            {
                                (void)memcpy(line, ink[row], (size_t)wide * sizeof(uint16_t));
                            }
                            else if ( 0U != covered[row] )
                            {
                                int32_t k;

                                for ( k = 0; k < wide; k++ )
                                {
                                    if ( 0U != (covered[row] & (1U << (uint32_t)k)) )
                                    {
                                        line[k] = ink[row][k];
                                    }
                                }
                            }
                            else
                            {
                                /* Nothing drawn in this row of the tile. */
                            }
                            covered[row] = 0U;
                        }
                        touched = true;
                    }
                    /* Sent as few rectangles as it takes: runs of one colour, and the rows under them that match. */
                    for ( row = 0; row < TILE_H; row++ )
                    {
                        int32_t k = 0;

                        while ( (0U != covered[row]) && (k < TILE_W) )
                        {
                            if ( 0U == (covered[row] & (1U << (uint32_t)k)) )
                            {
                                k++;
                            }
                            else
                            {
                                const uint16_t tone = ink[row][k];
                                const int32_t a = k;
                                uint32_t bits = 0U;
                                int32_t deep = 1;
                                bool more = true;

                                while ( (k < TILE_W) && (0U != (covered[row] & (1U << (uint32_t)k))) && (ink[row][k] == tone) )
                                {
                                    bits |= (1U << (uint32_t)k);
                                    k++;
                                }
                                covered[row] &= ~bits;
                                while ( more && ((row + deep) < TILE_H) )
                                {
                                    int32_t j;

                                    more = (bits == (covered[row + deep] & bits));
                                    for ( j = a; (j < k) && more; j++ )
                                    {
                                        more = (ink[row + deep][j] == tone);
                                    }
                                    if ( more )
                                    {
                                        covered[row + deep] &= ~bits;
                                        deep++;
                                    }
                                }
                                (void)kode_fill_rect(s_game.canvas, left + a, top + row, k - a, deep,
                                                     (((kode_color_t)tone & 0xF800U) << 8U) | (((kode_color_t)tone & 0xE000U) << 3U)
                                                     | (((kode_color_t)tone & 0x07E0U) << 5U) | (((kode_color_t)tone & 0x0600U) >> 1U)
                                                     | (((kode_color_t)tone & 0x001FU) << 3U) | (((kode_color_t)tone & 0x001CU) >> 2U));
                            }
                        }
                    }
                }
                s_page.was[tile] = s_page.now[tile];
                s_page.now[tile] = 0U;
            }
        }
        if ( touched )
        {
            /* One small call of kode.h tells the screen that the canvas changed: the first pixel, in its own colour. */
            const kode_color_t tone = (kode_color_t)s_page.glass[0];

            (void)kode_fill_rect(s_game.canvas, 0, 0, 1, 1,
                                 ((tone & 0xF800U) << 8U) | ((tone & 0xE000U) << 3U) | ((tone & 0x07E0U) << 5U) | ((tone & 0x0600U) >> 1U)
                                 | ((tone & 0x001FU) << 3U) | ((tone & 0x001CU) >> 2U));
        }
        s_page.count = 0;
    }
}

/**
 * @brief Get the memory for the frame's list, once. Without it the game still runs, drawing straight to the glass.
 */
static void page_open(void)
{
    s_page.list = (cell_t *)heap_caps_malloc((size_t)PAGE_CELLS * sizeof(cell_t), MALLOC_CAP_DEFAULT);
    s_page.now = (uint32_t *)heap_caps_malloc((size_t)PAGE_TILES * sizeof(uint32_t), MALLOC_CAP_DEFAULT);
    s_page.was = (uint32_t *)heap_caps_malloc((size_t)PAGE_TILES * sizeof(uint32_t), MALLOC_CAP_DEFAULT);
    if ( (NULL == s_page.list) || (NULL == s_page.now) || (NULL == s_page.was) )
    {
        heap_caps_free(s_page.list);
        heap_caps_free(s_page.now);
        heap_caps_free(s_page.was);
        s_page.list = NULL;
    }
    else
    {
        int32_t i;

        for ( i = 0; i < PAGE_TILES; i++ )
        {
            s_page.now[i] = 0U;
            s_page.was[i] = 0U;
        }
        s_page.count = 0;
#if defined(ESP_PLATFORM) || defined(PAGE_GLASS)
        {
            /* The canvas's number is its screen's count and its place on it, as the kit makes it. */
            const struct kode_canvasbuf * const b = kode_canvasbuf_get(s_game.canvas >> 8U, (s_game.canvas & 0xFFU) - 1U);

            if ( NULL != b )
            {
                const glass_view_t view = kode_canvasbuf_view(b);

                if ( (NULL != view.px) && ((uint32_t)GLASS_W == view.w) && ((uint32_t)GLASS_H == view.h) )
                {
                    s_page.glass = view.px;
                }
            }
            kode_print("owl: glass %s", (NULL != s_page.glass) ? "direct" : "by calls");
        }
#endif
    }
}

/**
 * @brief Fill a rectangle of something that moves: the part above the clip row is left out.
 * @param x     Left edge.
 * @param y     Top.
 * @param w     Width.
 * @param h     Height.
 * @param color Colour.
 */
static void mrect(int32_t x, int32_t y, int32_t w, int32_t h, kode_color_t color)
{
    int32_t top = y;

    if ( top < s_game.clip_top )
    {
        top = s_game.clip_top;
    }
    rect(x, top, w, (y + h) - top, color);
}

/**
 * @brief Draw a picture of game_art.h.
 * @param shape The picture.
 * @param x     Left edge.
 * @param y     Top.
 * @param scale Pixels of glass to one of the picture's.
 * @param tint  true to draw it all in @p color, false for its own colours.
 * @param color The colour when @p tint is true.
 */
static void draw_px(const px_shape_t *shape, int32_t x, int32_t y, int32_t scale, bool tint, kode_color_t color)
{
    uint32_t i;

    for ( i = 0U; i < (uint32_t)shape->n; i++ )
    {
        const px_rect_t * const r = &shape->r[i];
        kode_color_t c = color;

        if ( !tint )
        {
            c = s_art_palette[r->c];
        }
        mrect(x + ((int32_t)r->x * scale), y + ((int32_t)r->y * scale), (int32_t)r->w * scale, (int32_t)r->h * scale, c);
    }
}

/**
 * @brief Draw a picture pressed down from the top: its bottom stays, its height shrinks.
 * @param shape  The picture.
 * @param x      Left edge.
 * @param y      Top of the picture at rest.
 * @param scale  Pixels of glass to one of the picture's.
 * @param squash Pixels of glass it is shorter by.
 */
static void draw_px_squashed(const px_shape_t *shape, int32_t x, int32_t y, int32_t scale, int32_t squash)
{
    const int32_t full = (int32_t)shape->h * scale;
    const int32_t tall = full - squash;
    uint32_t i;

    for ( i = 0U; i < (uint32_t)shape->n; i++ )
    {
        const px_rect_t * const r = &shape->r[i];
        const int32_t top = (((int32_t)r->y * scale) * tall) / full;
        const int32_t bottom = ((((int32_t)r->y + (int32_t)r->h) * scale) * tall) / full;

        mrect(x + ((int32_t)r->x * scale), y + squash + top, (int32_t)r->w * scale, bottom - top, s_art_palette[r->c]);
    }
}

/**
 * @brief A colour part of the way from one to another.
 * @param from  The colour at step 0.
 * @param to    The colour at the last step.
 * @param step  The step.
 * @param steps The last step.
 * @return The colour between.
 */
static kode_color_t color_mix(kode_color_t from, kode_color_t to, int32_t step, int32_t steps)
{
    kode_color_t out = 0U;
    uint32_t shift;

    for ( shift = 0U; shift <= 16U; shift += 8U )
    {
        const int32_t a = (int32_t)((from >> shift) & 0xFFU);
        const int32_t b = (int32_t)((to >> shift) & 0xFFU);
        const int32_t mixed = a + (((b - a) * step) / steps);

        out |= ((kode_color_t)mixed & 0xFFU) << shift;
    }
    return out;
}

/**
 * @brief The sky's colour at a row: its bands run into one another in small steps, so the sky shades evenly from top to bottom.
 *
 * A sky whose last band is the sea keeps a sharp line where the sea begins.
 *
 * @param y The row.
 * @return The colour there.
 */
static kode_color_t sky_at(int32_t y)
{
    const int32_t pos = y - (BAND_H / 2);
    const bool sea = (COL_SEA == s_game.band[BANDS - 1]);
    kode_color_t color = s_game.band[0];

    if ( sea && (y >= ((BANDS - 1) * BAND_H)) )
    {
        color = s_game.band[BANDS - 1];
    }
    else if ( pos >= 0 )
    {
        int32_t band = pos / BAND_H;
        const int32_t last = sea ? (BANDS - 2) : (BANDS - 1);

        if ( band >= last )
        {
            color = s_game.band[last];
        }
        else
        {
            color = color_mix(s_game.band[band], s_game.band[band + 1], (pos % BAND_H) / SKY_STEP, BAND_H / SKY_STEP);
        }
    }
    else
    {
        /* Above the middle of the first band: its own colour. */
    }
    return color;
}

/**
 * @brief Paint the sky back over a rectangle.
 * @param x Left edge.
 * @param y Top.
 * @param w Width.
 * @param h Height.
 */
static void sky_fill(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t row;

    for ( row = (y / SKY_STEP) * SKY_STEP; row < (y + h); row += SKY_STEP )
    {
        const int32_t top = (row < y) ? y : row;
        const int32_t bottom = ((row + SKY_STEP) > (y + h)) ? (y + h) : (row + SKY_STEP);

        rect(x, top, w, bottom - top, sky_at(row));
    }
    /* The land behind the level belongs to the sky: whatever of it the rectangle touches is painted back too. */
    for ( row = 0; row < s_scn_count; row++ )
    {
        const scn_t * const p = &s_scn[row];
        const int32_t left = (x > (int32_t)p->x) ? x : (int32_t)p->x;
        const int32_t top = (y > (int32_t)p->y) ? y : (int32_t)p->y;
        const int32_t right = ((x + w) < ((int32_t)p->x + (int32_t)p->w)) ? (x + w) : ((int32_t)p->x + (int32_t)p->w);
        const int32_t bottom = ((y + h) < ((int32_t)p->y + (int32_t)p->h)) ? (y + h) : ((int32_t)p->y + (int32_t)p->h);

        if ( (right > left) && (bottom > top) )
        {
            rect(left, top, right - left, bottom - top, color_mix(sky_at((int32_t)p->y + ((int32_t)p->h / 2)), p->tint, (int32_t)p->shade, 8));
        }
    }
}

/**
 * @brief Add a shape to the land behind the level.
 * @param x     Left edge.
 * @param y     Top.
 * @param w     Width.
 * @param h     Height.
 * @param tint  The colour the sky is shaded towards there.
 * @param shade How far, in eighths.
 */
static void scn_add(int32_t x, int32_t y, int32_t w, int32_t h, kode_color_t tint, uint8_t shade)
{
    if ( (s_scn_count < SCN_MAX) && (w > 0) && (h > 0) )
    {
        scn_t * const p = &s_scn[s_scn_count];

        p->x = (int16_t)x;
        p->y = (int16_t)y;
        p->w = (int16_t)w;
        p->h = (int16_t)h;
        p->tint = tint;
        p->shade = shade;
        s_scn_count++;
    }
}

/**
 * @brief Add a row of hills to the land behind the level.
 * @param base  The row they stand on.
 * @param tall  Their height, at most.
 * @param phase Where along the row the glass begins.
 * @param tint  The colour the sky is shaded towards.
 * @param shade How far, in eighths.
 */
static void scn_hills(int32_t base, int32_t tall, float phase, kode_color_t tint, uint8_t shade)
{
    int32_t x;

    for ( x = 0; x < GLASS_W; x += 26 )
    {
        const int32_t h = (int32_t)((float)tall * (0.6f + (0.28f * sinf(((float)x * 0.019f) + phase)) + (0.12f * sinf(((float)x * 0.051f) + (phase * 2.0f)))));

        scn_add(x, base - h, 26, h, tint, shade);
    }
}

/**
 * @brief Lay out the land behind a level, and the plate its lives and score stand on.
 * @param kind A SCN_ value.
 */
static void scn_set(uint8_t kind)
{
    int32_t i;

    s_scn_count = 0;
    if ( SCN_MEADOW == kind )
    {
        scn_hills(GLASS_H, 190, 0.3f, KODE_WHITE, 2U);
        scn_hills(GLASS_H, 120, 1.9f, 0x2F8A4AU, 4U);
        for ( i = 0; i < 4; i++ )
        {
            const int32_t x = 30 + (i * 104) + ((i * 37) % 30);

            scn_add(x - 3, GLASS_H - 96, 6, 40, 0x3A2616U, 5U);
            scn_add(x - 20, GLASS_H - 128, 40, 36, 0x1F6A3AU, 5U);
            scn_add(x - 12, GLASS_H - 146, 24, 20, 0x1F6A3AU, 5U);
        }
        scn_hills(GLASS_H, 56, 3.4f, 0x1F6A3AU, 6U);
    }
    else if ( SCN_NEBULA == kind )
    {
        for ( i = 0; i < 9; i++ )
        {
            const int32_t x = (i * 97) % 340;
            const int32_t y = 150 + ((i * 131) % 300);

            scn_add(x, y, 110 - ((i * 13) % 50), 16, (0 == (i % 2)) ? 0x8A4AD8U : 0x2FA8C8U, 1U);
            scn_add(x + 14, y - 10, 70 - ((i * 13) % 40), 10, (0 == (i % 2)) ? 0x8A4AD8U : 0x2FA8C8U, 1U);
            scn_add(x + 20, y + 16, 60, 8, (0 == (i % 2)) ? 0x8A4AD8U : 0x2FA8C8U, 1U);
        }
    }
    else if ( SCN_ISLES == kind )
    {
        for ( i = 0; i < 3; i++ )
        {
            const int32_t x = 10 + (i * 150);

            scn_add(x, ((BANDS - 1) * BAND_H) - 14, 90 - (i * 14), 14, COL_BLACK, 4U);
            scn_add(x + 16, ((BANDS - 1) * BAND_H) - 26, 44 - (i * 8), 12, COL_BLACK, 4U);
            scn_add(x + 30, ((BANDS - 1) * BAND_H) - 46, 3, 22, COL_BLACK, 4U);
            scn_add(x + 22, ((BANDS - 1) * BAND_H) - 50, 20, 5, COL_BLACK, 4U);
        }
    }
    else if ( SCN_PEAKS == kind )
    {
        for ( i = 0; i < 4; i++ )
        {
            const int32_t x = (i * 118) - 30;
            const int32_t tall = 210 + ((i * 47) % 70);
            int32_t k;

            for ( k = 0; k < 6; k++ )
            {
                scn_add((x + 80) - (16 + (k * 13)), (GLASS_H - tall) + (k * (tall / 6)), 32 + (k * 26), (tall / 6) + 1, KODE_WHITE, (k < 2) ? 3U : 1U);
            }
        }
    }
    else if ( SCN_HALL == kind )
    {
        for ( i = 0; i < 4; i++ )
        {
            const int32_t x = 40 + (i * 100);

            scn_add(x, 170, 34, GLASS_H - 170, KODE_WHITE, 1U);
            scn_add(x - 6, 160, 46, 12, KODE_WHITE, 2U);
            scn_add(x + 44, 230, 40, 130, 0x8CCBFFU, 1U);
            scn_add(x + 52, 216, 24, 14, 0x8CCBFFU, 1U);
            scn_add(x + 62, 230, 3, 130, COL_BLACK, 2U);
        }
        scn_add(0, GLASS_H - 34, GLASS_W, 34, COL_BLACK, 2U);
    }
    else if ( SCN_TOWN == kind )
    {
        for ( i = 0; i < 9; i++ )
        {
            const int32_t x = (i * 48) - 8;
            const int32_t tall = 60 + ((i * 53) % 80);

            scn_add(x, GLASS_H - tall, 42, tall, 0x1A2A5AU, 3U);
            scn_add(x - 4, GLASS_H - tall - 8, 50, 8, 0xB8483AU, 3U);
            scn_add(x + 8, (GLASS_H - tall) + 14, 8, 10, COL_SUN, 3U);
            scn_add(x + 24, (GLASS_H - tall) + 14, 8, 10, COL_SUN, ((i % 2) == 0) ? 3U : 1U);
            scn_add(x + 8, (GLASS_H - tall) + 36, 8, 10, COL_SUN, ((i % 3) == 0) ? 3U : 1U);
        }
    }
    else
    {
        /* Sky alone. */
    }
    /* The plate the lives and the score stand on: a darker strip with a pale line under it. */
    scn_add(0, HUD_Y - 8, GLASS_W, HUD_H + 10, COL_BLACK, 2U);
    scn_add(0, HUD_Y + HUD_H + 2, GLASS_W, 2, KODE_WHITE, 2U);
}

/**
 * @brief Paint the sky back where something that moves was: never above the clip row.
 * @param x Left edge.
 * @param y Top.
 * @param w Width.
 * @param h Height.
 */
static void sky_erase(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t top = y;

    if ( top < s_game.clip_top )
    {
        top = s_game.clip_top;
    }
    if ( (y + h) > top )
    {
        sky_fill(x, top, w, (y + h) - top);
    }
}

/**
 * @brief Draw the day's sun: a glow and a disc.
 */
static void daysun_draw(void)
{
    if ( s_game.daysun )
    {
        disc(DAYSUN_X, DAYSUN_Y, DAYSUN_HALO, COL_HALO);
        disc(DAYSUN_X, DAYSUN_Y, DAYSUN_R, COL_DAYSUN);
    }
}

/**
 * @brief Make the whole sky one of the two skies and paint it.
 * @param sky The bands' colours.
 */
static void sky_set(const kode_color_t *sky)
{
    int32_t i;

    for ( i = 0; i < BANDS; i++ )
    {
        s_game.band[i] = sky[i];
    }
    sky_fill(0, 0, GLASS_W, GLASS_H);
}

/**
 * @brief Draw a word of game_art.h, each letter in its own colour.
 * @param glyphs The word's letters.
 * @param starts Where each starts, from the left of the word.
 * @param count  Letters.
 * @param x      Left edge of the word.
 * @param y      Top.
 * @param scale  Pixels of glass to one of the word's.
 * @param colors One colour, or one a letter.
 * @param each   true when @p colors holds one a letter.
 */
static void draw_word(const px_shape_t * const *glyphs, const uint8_t *starts, int32_t count, int32_t x, int32_t y,
                      int32_t scale, const kode_color_t *colors, bool each)
{
    int32_t i;

    for ( i = 0; i < count; i++ )
    {
        kode_color_t c = colors[0];

        if ( each )
        {
            c = colors[i];
        }
        draw_px(glyphs[i], x + ((int32_t)starts[i] * scale), y, scale, true, c);
    }
}

/**
 * @brief Draw the lives left, and the ground's colour where one was lost.
 * @param color  Colour of a life.
 * @param ground Colour where a life was lost.
 */
static void lives_draw(kode_color_t color, kode_color_t ground)
{
    int32_t i;

    for ( i = 0; i < LIVES; i++ )
    {
        (void)ground;
        sky_fill((LIFE_X + (i * LIFE_PITCH)) - LIFE_R - 1, (HUD_Y + (HUD_H / 2)) - LIFE_R - 1, (2 * LIFE_R) + 3, (2 * LIFE_R) + 3);
        if ( i < s_game.lives )
        {
            disc(LIFE_X + (i * LIFE_PITCH), HUD_Y + (HUD_H / 2), LIFE_R, color);
            disc((LIFE_X + (i * LIFE_PITCH)) - 2, (HUD_Y + (HUD_H / 2)) - 2, LIFE_R / 3, KODE_WHITE);
        }
        else
        {
            disc(LIFE_X + (i * LIFE_PITCH), HUD_Y + (HUD_H / 2), LIFE_R / 3, color_mix(sky_at(HUD_Y), COL_BLACK, 1, 3));
        }
    }
}

/**
 * @brief Draw something above the clip row: a word or a number of the top of the glass.
 * @param shape The picture.
 * @param x     Left edge.
 * @param y     Top.
 * @param scale Pixels of glass to one of the picture's.
 * @param color Its colour.
 */
static void draw_label(const px_shape_t *shape, int32_t x, int32_t y, int32_t scale, kode_color_t color)
{
    const int32_t clip = s_game.clip_top;

    s_game.clip_top = 0;
    draw_px(shape, x, y, scale, true, color);
    s_game.clip_top = clip;
}

/**
 * @brief Draw a picture of words with its middle on the glass's middle.
 * @param shape The picture.
 * @param y     Top.
 * @param scale Pixels of glass to one of the picture's.
 * @param color Its colour.
 */
static void draw_centred(const px_shape_t *shape, int32_t y, int32_t scale, kode_color_t color)
{
    draw_label(shape, (GLASS_W - ((int32_t)shape->w * scale)) / 2, y, scale, color);
}

/**
 * @brief Draw a number in the game's own digits, its last digit ending at a column.
 * @param value The number.
 * @param right The column its last digit ends at.
 * @param y     Top.
 * @param scale Pixels of glass to one of a digit's.
 * @param color Its colour.
 * @return The column its first digit starts at.
 */
static int32_t draw_number(uint32_t value, int32_t right, int32_t y, int32_t scale, kode_color_t color)
{
    uint32_t left_over = value;
    int32_t x = right;
    bool more = true;

    while ( more )
    {
        const px_shape_t * const digit = s_gly_digit[left_over % 10U];

        x -= (int32_t)digit->w * scale;
        draw_label(digit, x, y, scale, color);
        x -= scale;
        left_over /= 10U;
        if ( 0U == left_over )
        {
            more = false;
        }
    }
    return x + scale;
}

/**
 * @brief Draw the score again at the top right, on the sky.
 * @param color Its colour.
 */
static void score_draw(kode_color_t color)
{
    sky_fill(SCORE_X - SCORE_W, HUD_Y, SCORE_W, HUD_H);
    (void)draw_number(s_game.score, SCORE_X, HUD_Y + SCORE_DROP, SCORE_SCALE, color);
}

/* ---- Sparks ---- */

/**
 * @brief Forget every spark, without painting.
 */
static void sparks_reset(void)
{
    int32_t i;

    for ( i = 0; i < SPARKS; i++ )
    {
        s_game.sparks[i].life = 0;
    }
}

/**
 * @brief Start a spark, if a slot is free.
 * @param x     Left edge.
 * @param y     Top.
 * @param vx    Pixels a frame right.
 * @param vy    Pixels a frame down.
 * @param life  Frames it lasts.
 * @param size  Its side.
 * @param color Its colour.
 */
static void spark_add(float x, float y, float vx, float vy, int32_t life, int32_t size, kode_color_t color)
{
    bool placed = false;
    int32_t i;

    for ( i = 0; (i < SPARKS) && (!placed); i++ )
    {
        spark_t * const s = &s_game.sparks[i];

        if ( 0 == s->life )
        {
            s->x = x;
            s->y = y;
            s->vx = vx;
            s->vy = vy;
            s->life = life;
            s->size = size;
            s->color = color;
            placed = true;
        }
    }
}

/**
 * @brief A burst of sparks in every direction.
 * @param x     Centre.
 * @param y     Centre's row.
 * @param count How many.
 * @param speed Pixels a frame, at most, times ten.
 * @param color Their colour; every other one is white.
 */
static void sparks_burst(int32_t x, int32_t y, int32_t count, uint32_t speed, kode_color_t color)
{
    int32_t i;

    for ( i = 0; i < count; i++ )
    {
        const float vx = ((float)kode_random(0U, 2U * speed) - (float)speed) / 10.0f;
        const float vy = ((float)kode_random(0U, 2U * speed) - (float)speed) / 10.0f;
        kode_color_t c = color;

        if ( 1 == (i % 2) )
        {
            c = KODE_WHITE;
        }
        spark_add((float)x, (float)y, vx, vy, (int32_t)kode_random(8U, 16U), (int32_t)kode_random(2U, 4U), c);
    }
}

/**
 * @brief Paint the sky back where the sparks are.
 */
static void sparks_erase(void)
{
    int32_t i;

    for ( i = 0; i < SPARKS; i++ )
    {
        const spark_t * const s = &s_game.sparks[i];

        if ( s->life > 0 )
        {
            sky_erase((int32_t)s->x, (int32_t)s->y, s->size, s->size);
        }
    }
}

/**
 * @brief Move the sparks a frame.
 */
static void sparks_move(void)
{
    int32_t i;

    for ( i = 0; i < SPARKS; i++ )
    {
        spark_t * const s = &s_game.sparks[i];

        if ( s->life > 0 )
        {
            s->x += s->vx;
            s->y += s->vy;
            s->life--;
        }
    }
}

/**
 * @brief Draw the sparks.
 */
static void sparks_draw(void)
{
    int32_t i;

    for ( i = 0; i < SPARKS; i++ )
    {
        const spark_t * const s = &s_game.sparks[i];

        if ( s->life > 0 )
        {
            mrect((int32_t)s->x, (int32_t)s->y, s->size, s->size, s->color);
        }
    }
}

/* ---- The LED ---- */

/**
 * @brief Light the LED for a moment; the loop switches it off.
 * @param color The colour.
 * @param ms    For how long.
 */
static void led_flash(kode_color_t color, uint32_t ms)
{
    uint32_t off_at = kode_uptime_ms() + ms;

    if ( 0U == off_at )
    {
        off_at = 1U;
    }
    (void)kode_led_set_color(color);
    s_game.led_off_at = off_at;
}

/**
 * @brief Switch the LED off once its moment is over.
 */
static void led_service(void)
{
    if ( 0U != s_game.led_off_at )
    {
        /* Subtracted as uint32_t, so the count may wrap. */
        if ( (int32_t)(kode_uptime_ms() - s_game.led_off_at) >= 0 )
        {
            (void)kode_led_off();
            s_game.led_off_at = 0U;
            s_game.glow_now = 0U;
        }
    }
    else if ( GLOW_NONE != s_game.glow )
    {
        /* Between flashes the lamp glows the way the place does. */
        const uint32_t f = s_game.frame;
        int32_t wave = (int32_t)((f * 2U) % 256U);
        kode_color_t color = 0U;

        if ( wave > 127 )
        {
            wave = 255 - wave;
        }
        if ( GLOW_NIGHT == s_game.glow )
        {
            color = color_mix(0x000410U, 0x0A1E66U, wave, 127);
        }
        else if ( GLOW_RAIN == s_game.glow )
        {
            color = color_mix(0x060A14U, 0x1A2A44U, wave, 127);
        }
        else if ( GLOW_FIRE == s_game.glow )
        {
            color = color_mix(0x501400U, 0xFF7A10U, (int32_t)kode_random(30U, 127U), 127);
        }
        else if ( GLOW_SUNSET == s_game.glow )
        {
            color = color_mix(0x80300AU, 0x80103AU, wave, 127);
        }
        else if ( GLOW_MARSH == s_game.glow )
        {
            color = (0U == ((f / 22U) % 3U)) ? 0x284A08U : 0x061204U;
        }
        else if ( GLOW_CITY == s_game.glow )
        {
            color = color_mix(0x70104AU, 0x0A4A70U, wave, 127);
        }
        else if ( GLOW_STONE == s_game.glow )
        {
            color = color_mix(0x0C0418U, 0x4A1A7AU, wave, 127);
        }
        else if ( GLOW_MARKET == s_game.glow )
        {
            const uint32_t turn = (f / 16U) % 3U;

            color = (0U == turn) ? 0x801008U : ((1U == turn) ? 0x0A6A14U : 0x805A08U);
        }
        else
        {
            color = color_mix(0x101820U, 0x5A7088U, wave, 127);
        }
        if ( ((f % 3U) == 0U) && (color != s_game.glow_now) )
        {
            (void)kode_led_set_color(color);
            s_game.glow_now = color;
        }
    }
    else
    {
        /* Dark, and meant to be. */
    }
}

/**
 * @brief Choose how the lamp on top glows between flashes.
 * @param glow A GLOW_ value.
 */
static void led_glow(uint8_t glow)
{
    s_game.glow = glow;
    s_game.glow_now = 0U;
    if ( GLOW_NONE == glow )
    {
        (void)kode_led_off();
    }
}

/**
 * @brief Switch the LED off now.
 */
static void led_dark(void)
{
    (void)kode_led_off();
    s_game.led_off_at = 0U;
}

/* ---- Sound ---- */

/**
 * @brief Start a voice on the tone it is at.
 * @param v The voice.
 */
static void voice_tone(voice_t *v)
{
    const tone_t * const t = &v->tones[v->at];
    const uint32_t samples = ((uint32_t)t->ms * SND_RATE) / 1000U;
    const int32_t from = (int32_t)((uint32_t)t->from * SND_HZ_STEP);
    const int32_t to = (int32_t)((uint32_t)t->to * SND_HZ_STEP);

    v->wave = t->wave;
    v->vol = (int32_t)t->vol * SND_GAIN;
    v->step = (uint32_t)from;
    v->total = samples;
    v->left = samples;
    v->slide = 0;
    if ( samples > 0U )
    {
        v->slide = (to - from) / (int32_t)samples;
    }
}

/**
 * @brief Play a sound on one of the two voices kept for sounds; the older one gives way.
 * @param tones Its tones, one after another.
 * @param count How many.
 */
static void snd_play(const tone_t *tones, uint8_t count)
{
    if ( s_snd.open )
    {
        voice_t *v = &s_snd.voice[0];

        if ( (v->left > 0U) && (s_snd.voice[1].left <= v->left) )
        {
            v = &s_snd.voice[1];
        }
        v->tones = tones;
        v->count = count;
        v->at = 0U;
        voice_tone(v);
    }
}

/**
 * @brief Play one of the game's sounds.
 * @param which Which.
 */
static void sfx(sfx_t which)
{
    static const tone_t pick[2] = { { WAVE_SQUARE, 880U, 880U, 45U, 34U }, { WAVE_SQUARE, 1320U, 1320U, 90U, 34U } };
    static const tone_t tick[1] = { { WAVE_SQUARE, 700U, 700U, 22U, 26U } };
    static const tone_t hit[2] = { { WAVE_NOISE, 1400U, 300U, 180U, 50U }, { WAVE_SQUARE, 420U, 400U, 140U, 40U } };
    static const tone_t win[4] = { { WAVE_PULSE, 659U, 659U, 90U, 36U }, { WAVE_PULSE, 784U, 784U, 90U, 36U },
                                   { WAVE_PULSE, 1047U, 1047U, 90U, 36U }, { WAVE_PULSE, 1319U, 1319U, 220U, 36U } };
    static const tone_t two[2] = { { WAVE_PULSE, 784U, 784U, 70U, 32U }, { WAVE_PULSE, 1175U, 1175U, 120U, 32U } };
    static const tone_t jump[1] = { { WAVE_PULSE, 420U, 900U, 110U, 32U } };
    static const tone_t land[1] = { { WAVE_SQUARE, 520U, 400U, 45U, 28U } };
    static const tone_t over[3] = { { WAVE_PULSE, 660U, 660U, 160U, 38U }, { WAVE_PULSE, 520U, 520U, 160U, 38U },
                                    { WAVE_PULSE, 440U, 400U, 420U, 38U } };
    static const tone_t warn[1] = { { WAVE_SQUARE, 1480U, 1480U, 70U, 30U } };
    static const tone_t whoosh[1] = { { WAVE_NOISE, 3000U, 700U, 260U, 34U } };
    static const tone_t bounce[1] = { { WAVE_SQUARE, 600U, 640U, 35U, 30U } };
    static const tone_t brick[1] = { { WAVE_PULSE, 900U, 1300U, 50U, 30U } };
    static const tone_t shoot[1] = { { WAVE_PULSE, 1500U, 500U, 70U, 30U } };
    static const tone_t pop[2] = { { WAVE_NOISE, 2400U, 500U, 110U, 40U }, { WAVE_PULSE, 880U, 1760U, 120U, 34U } };
    static const tone_t letter[5] = { { WAVE_PULSE, 523U, 523U, 80U, 38U }, { WAVE_PULSE, 659U, 659U, 80U, 38U },
                                      { WAVE_PULSE, 784U, 784U, 80U, 38U }, { WAVE_PULSE, 1047U, 1047U, 80U, 38U },
                                      { WAVE_PULSE, 1568U, 1568U, 260U, 38U } };

    if ( SFX_PICK == which )
    {
        snd_play(pick, 2U);
    }
    else if ( SFX_TICK == which )
    {
        snd_play(tick, 1U);
    }
    else if ( SFX_HIT == which )
    {
        snd_play(hit, 2U);
    }
    else if ( SFX_WIN == which )
    {
        snd_play(win, 4U);
    }
    else if ( SFX_TWO == which )
    {
        snd_play(two, 2U);
    }
    else if ( SFX_JUMP == which )
    {
        snd_play(jump, 1U);
    }
    else if ( SFX_LAND == which )
    {
        snd_play(land, 1U);
    }
    else if ( SFX_OVER == which )
    {
        snd_play(over, 3U);
    }
    else if ( SFX_WARN == which )
    {
        snd_play(warn, 1U);
    }
    else if ( SFX_WHOOSH == which )
    {
        snd_play(whoosh, 1U);
    }
    else if ( SFX_BOUNCE == which )
    {
        snd_play(bounce, 1U);
    }
    else if ( SFX_BRICK == which )
    {
        snd_play(brick, 1U);
    }
    else if ( SFX_SHOOT == which )
    {
        snd_play(shoot, 1U);
    }
    else if ( SFX_POP == which )
    {
        snd_play(pop, 2U);
    }
    else
    {
        snd_play(letter, 5U);
    }
}

/**
 * @brief Play a vibration and the sound that goes with it.
 * @param profile The vibration: "click", "tick", "double", "success" or "error".
 */
static void buzz(const char *profile)
{
    (void)kode_haptic_play(profile);
    if ( 'c' == profile[0] )
    {
        sfx(SFX_PICK);
    }
    else if ( 't' == profile[0] )
    {
        sfx(SFX_TICK);
    }
    else if ( 'e' == profile[0] )
    {
        sfx(SFX_HIT);
    }
    else if ( 's' == profile[0] )
    {
        sfx(SFX_WIN);
    }
    else
    {
        sfx(SFX_TWO);
    }
}

/**
 * @brief The pitch of a note.
 * @param note The note as a MIDI number, 24 to 107.
 * @return Hz.
 */
static uint32_t note_hz(uint32_t note)
{
    /* The octave from C6 to B6; each octave below halves it. */
    static const uint16_t top[12] = { 1047U, 1109U, 1175U, 1245U, 1319U, 1397U, 1480U, 1568U, 1661U, 1760U, 1865U, 1976U };
    uint32_t hz = (uint32_t)top[note % 12U];
    uint32_t octave = note / 12U;

    while ( octave < 7U )
    {
        hz /= 2U;
        octave++;
    }
    while ( octave > 7U )
    {
        hz *= 2U;
        octave--;
    }
    return hz;
}

/**
 * @brief Choose the music; it starts at its first step. The music playing already goes on.
 * @param track The music, or NULL for none.
 */
static void snd_music(const track_t *track)
{
    if ( track != s_snd.track )
    {
        s_snd.track = track;
        s_snd.at = 0U;
        s_snd.step_left = 0U;
        s_snd.voice[2].left = 0U;
        s_snd.voice[3].left = 0U;
    }
}

/**
 * @brief The music's next step: start its two notes, if it has any there.
 */
static void music_step(void)
{
    const track_t * const k = s_snd.track;
    const uint32_t lead = (uint32_t)k->lead[s_snd.at];
    const uint32_t bass = (uint32_t)k->bass[s_snd.at];

    if ( lead > 0U )
    {
        voice_t * const v = &s_snd.voice[2];

        v->own.wave = WAVE_PULSE;
        v->own.from = (uint16_t)note_hz(lead);
        v->own.to = v->own.from;
        v->own.ms = (uint16_t)(((uint32_t)k->step_ms * 9U) / 5U);
        v->own.vol = 13U;
        v->tones = &v->own;
        v->count = 1U;
        v->at = 0U;
        voice_tone(v);
    }
    if ( bass > 0U )
    {
        voice_t * const v = &s_snd.voice[3];

        /* An octave up: the Dot's speaker says little below it. */
        v->own.wave = WAVE_SQUARE;
        v->own.from = (uint16_t)note_hz(bass + 12U);
        v->own.to = v->own.from;
        v->own.ms = (uint16_t)(((uint32_t)k->step_ms * 3U) / 2U);
        v->own.vol = 12U;
        v->tones = &v->own;
        v->count = 1U;
        v->at = 0U;
        voice_tone(v);
    }
    s_snd.at++;
    if ( s_snd.at >= k->len )
    {
        s_snd.at = 0U;
    }
    s_snd.step_left = ((uint32_t)k->step_ms * SND_RATE) / 1000U;
}

/**
 * @brief Work out the next samples into the buffer: the music's steps and every voice that sounds.
 * @param count How many, SND_CHUNK at most.
 */
static void snd_render(uint32_t count)
{
    uint32_t i;
    uint32_t n;

    for ( i = 0U; i < count; i++ )
    {
        int32_t mix = 0;

        if ( NULL != s_snd.track )
        {
            if ( 0U == s_snd.step_left )
            {
                music_step();
            }
            s_snd.step_left--;
        }
        if ( (AMB_NONE != s_snd.amb) || (s_snd.boom > 0U) )
        {
            /* What is heard under the music: rain, wind, crickets, a fire, water; and now and then thunder. */
            int32_t noise;
            int32_t swell;

            s_snd.amb_lfsr = (s_snd.amb_lfsr >> 1U) ^ ((0U - (s_snd.amb_lfsr & 1U)) & 0xD0000001U);
            noise = (int32_t)(s_snd.amb_lfsr & 0xFFU) - 128;
            s_snd.amb_clock++;
            swell = (int32_t)((s_snd.amb_clock >> 9U) & 0xFFU);
            if ( swell > 127 )
            {
                swell = 255 - swell;
            }
            s_snd.amb_low += ((noise * 64) - s_snd.amb_low) / 96;
            if ( AMB_RAIN == s_snd.amb )
            {
                mix += (noise * (9 + (swell / 32)));
            }
            else if ( AMB_WIND == s_snd.amb )
            {
                mix += (s_snd.amb_low * (10 + swell)) / 40;
            }
            else if ( AMB_NIGHT == s_snd.amb )
            {
                const uint32_t at = s_snd.amb_clock % 43000U;

                if ( (at < 9600U) && (0U == ((at / 1200U) % 2U)) )
                {
                    mix += (0U == ((s_snd.amb_clock / 5U) % 2U)) ? 420 : -420;
                }
                mix += s_snd.amb_low / 6;
            }
            else if ( AMB_FIRE == s_snd.amb )
            {
                if ( 0U == (s_snd.amb_lfsr & 0x3FFFU) )
                {
                    s_snd.pop = 160U;
                }
                if ( s_snd.pop > 0U )
                {
                    s_snd.pop--;
                    mix += noise * 22;
                }
                mix += s_snd.amb_low / 2;
            }
            else if ( AMB_WATER == s_snd.amb )
            {
                mix += (s_snd.amb_low * swell) / 70;
            }
            else
            {
                /* Only thunder. */
            }
            if ( s_snd.boom > 0U )
            {
                s_snd.boom_low += ((noise * 256) - s_snd.boom_low) / 220;
                mix += (s_snd.boom_low * (int32_t)(s_snd.boom / 256U)) / 110;
                s_snd.boom--;
            }
        }
        for ( n = 0U; n < (uint32_t)VOICES; n++ )
        {
            voice_t * const v = &s_snd.voice[n];

            if ( v->left > 0U )
            {
                /* Louder at its start than at its end: each tone is plucked. */
                const int32_t level = (v->vol * (int32_t)((v->left * 64U) / v->total)) / 64;
                const uint32_t was = v->phase;
                int32_t out = -level;

                v->phase += v->step;
                v->step = (uint32_t)((int32_t)v->step + v->slide);
                if ( WAVE_NOISE == v->wave )
                {
                    if ( v->phase < was )
                    {
                        /* A new bit of noise each time the phase comes round. */
                        v->lfsr = (v->lfsr >> 1U) ^ ((0U - (v->lfsr & 1U)) & 0xB400U);
                    }
                    if ( 0U != (v->lfsr & 1U) )
                    {
                        out = level;
                    }
                }
                else if ( WAVE_PULSE == v->wave )
                {
                    if ( v->phase < 0x40000000U )
                    {
                        out = level;
                    }
                }
                else
                {
                    if ( v->phase < 0x80000000U )
                    {
                        out = level;
                    }
                }
                mix += out;
                v->left--;
                if ( 0U == v->left )
                {
                    v->at++;
                    if ( v->at < v->count )
                    {
                        voice_tone(v);
                    }
                }
            }
        }
        if ( mix > 30000 )
        {
            mix = 30000;
        }
        if ( mix < -30000 )
        {
            mix = -30000;
        }
        s_snd.buf[i] = (int16_t)mix;
    }
}

/**
 * @brief Choose what is heard under the music.
 * @param kind An AMB_ value.
 */
static void snd_ambience(uint8_t kind)
{
    s_snd.amb = kind;
    if ( 0U == s_snd.amb_lfsr )
    {
        s_snd.amb_lfsr = 0x1234ABCDU;
    }
}

/**
 * @brief Thunder: a long low roll, and with it the lamp on top flashes white.
 */
static void snd_thunder(void)
{
    s_snd.boom = 62000U;
    if ( 0U == s_snd.amb_lfsr )
    {
        s_snd.amb_lfsr = 0x1234ABCDU;
    }
    led_flash(KODE_WHITE, 140U);
    buzz("double");
}

/**
 * @brief Keep the speaker fed: write as many samples as the time that passed asks for, a little ahead.
 */
static void snd_service(void)
{
    if ( s_snd.open )
    {
        const uint32_t now = kode_uptime_ms() - s_snd.start_ms;
        const uint32_t target = (now * (SND_RATE / 1000U)) + SND_AHEAD;
        uint32_t need = 0U;
        bool room = true;

        if ( target > s_snd.written )
        {
            need = target - s_snd.written;
        }
        if ( need > (2U * SND_AHEAD) )
        {
            /* Fell behind, after a long frame: skip what is lost instead of playing it late. */
            s_snd.written = target - SND_AHEAD;
            need = SND_AHEAD;
        }
        while ( (need > 0U) && room )
        {
            uint32_t count = need;
            uint32_t taken = 0U;

            if ( count > SND_CHUNK )
            {
                count = SND_CHUNK;
            }
            snd_render(count);
            (void)kode_audio_stream_write(s_snd.buf, count, 0U, &taken);
            s_snd.written += count;
            need -= count;
            if ( taken < count )
            {
                room = false;
            }
        }
        if ( now > 3600000U )
        {
            /* An hour on: count from now again, long before the numbers run out. */
            s_snd.start_ms = kode_uptime_ms();
            s_snd.written = SND_AHEAD;
        }
    }
}

/**
 * @brief Open the speaker for the game's sound, if sound is wanted.
 */
static void snd_open(void)
{
    uint32_t n;

    if ( s_game.sound && (!s_snd.open) )
    {
        for ( n = 0U; n < (uint32_t)VOICES; n++ )
        {
            s_snd.voice[n].left = 0U;
            s_snd.voice[n].lfsr = 0xACE1U;
        }
        s_snd.open = kode_audio_stream_open(1U);
        s_snd.start_ms = kode_uptime_ms();
        s_snd.written = 0U;
        s_snd.step_left = 0U;
    }
}

/**
 * @brief Give the speaker back.
 */
static void snd_close(void)
{
    if ( s_snd.open )
    {
        s_snd.open = false;
        (void)kode_audio_stream_close();
    }
}

/**
 * @brief Wait, and keep the sound going meanwhile.
 * @param ms How long.
 */
static void hold(uint32_t ms)
{
    const uint32_t show_start = kode_uptime_ms();
    uint32_t left = ms;
    uint32_t shown;

    /* Before any wait, what was painted is shown; the time that takes comes off the wait, so that a frame
     * with much to show lasts no longer than one with little. */
    page_show();
    shown = kode_uptime_ms() - show_start;
    if ( left > shown )
    {
        left -= shown;
    }
    else if ( left > 0U )
    {
        /* Never no wait at all: the rest of the board needs its turn. */
        left = 1U;
    }
    else
    {
        /* No wait was asked for. */
    }
    while ( left > 0U )
    {
        uint32_t slice = left;

        if ( slice > 16U )
        {
            slice = 16U;
        }
        kode_delay(slice);
        snd_service();
        left -= slice;
    }
}

/* ---- The buttons ---- */

/**
 * @brief Forget the presses made so far, so an old one does not count as an answer.
 */
static void buttons_flush(void)
{
    (void)kode_button_was_pressed("top");
    (void)kode_button_was_pressed("bottom");
    (void)kode_button_was_pressed("up");
    (void)kode_button_was_pressed("down");
    (void)kode_button_was_pressed("left");
    (void)kode_button_was_pressed("right");
}

/**
 * @brief The bottom button: out of a game back to the first menu, out of the first menu back to kodeOS.
 */
static void exit_if_asked(void)
{
    if ( kode_button_was_pressed("bottom") )
    {
        led_dark();
        if ( s_game.at_menu )
        {
            snd_close();
            kode_exit();
        }
        else
        {
            longjmp(s_back, 1);
        }
    }
}

/**
 * @brief The lives a level begins with: all of them in the story and in a game's first stage, one more in a later stage.
 */
static void lives_begin(void)
{
    if ( s_game.keep_lives )
    {
        /* A rush: the lives that are left go on into the next game. */
    }
    else if ( (MODE_STORY == s_game.mode) || (1 == s_game.round) )
    {
        s_game.lives = LIVES;
    }
    else if ( s_game.lives < LIVES )
    {
        s_game.lives++;
    }
    else
    {
        /* Full already. */
    }
}

/**
 * @brief Whether the player asked to go on: any button but the bottom one, or a finger on the glass.
 * @return true when asked.
 */
static bool go_on_pressed(void)
{
    bool go = false;

    if ( kode_button_was_pressed("top") || kode_button_was_pressed("up") || kode_button_was_pressed("down")
         || kode_button_was_pressed("left") || kode_button_was_pressed("right") )
    {
        go = true;
    }
    if ( kode_touch_read(NULL, NULL) )
    {
        go = true;
    }
    return go;
}

/**
 * @brief Whether a button of the pad or the top button is down, or a finger is on the glass.
 * @return true while held.
 */
static bool any_held(void)
{
    const kode_buttons_t pad = kode_button_read_all();
    bool held = false;

    if ( pad.up || pad.down || pad.left || pad.right || pad.top )
    {
        held = true;
    }
    if ( kode_touch_read(NULL, NULL) )
    {
        held = true;
    }
    return held;
}

/**
 * @brief Sleep what is left of a frame, and count it.
 * @param frame_start kode_uptime_ms() when the frame began.
 */
static void frame_end(uint32_t frame_start)
{
    static int32_t late;   /* What the waits of the frames before lasted longer than asked, still to be made up. */
    const uint32_t before = kode_uptime_ms();
    const uint32_t spent = before - frame_start;
    const int32_t want = (spent < FRAME_MS) ? (int32_t)(FRAME_MS - spent) : 1;
    int32_t ask = want - late;

    /* The board's clock ticks in steps, so a wait often lasts a little longer than asked, and showing a frame
     * takes time too. What one frame ran over, the next ones wait less: on average a frame lasts what it should. */
    if ( ask < 1 )
    {
        ask = 1;
    }
    hold((uint32_t)ask);
    late += (int32_t)(kode_uptime_ms() - before) - want;
    if ( late < 0 )
    {
        late = 0;
    }
    if ( late > 40 )
    {
        late = 40;
    }
    if ( s_game.in_level )
    {
        /* A life lost is seen along the whole top of the glass for a moment. */
        if ( s_game.lives < s_game.lives_seen )
        {
            s_game.hurt_bar = 14;
        }
        if ( s_game.hurt_bar > 0 )
        {
            s_game.hurt_bar--;
            rect(0, 0, GLASS_W, 8, (0 == ((s_game.hurt_bar / 2) % 2)) ? COL_TOMATO : KODE_WHITE);
            if ( 0 == s_game.hurt_bar )
            {
                sky_fill(0, 0, GLASS_W, 8);
            }
        }
    }
    s_game.lives_seen = s_game.lives;
    led_service();
    if ( s_game.in_level )
    {
        /* Scores in quick succession make a streak: a bar grows along the top of the glass, and every fifth is felt. */
        if ( s_game.score > s_game.streak_score )
        {
            s_game.streak = ((s_game.frame - s_game.streak_frame) < STREAK_GAP) ? (s_game.streak + 1) : 1;
            s_game.streak_frame = s_game.frame;
            if ( (s_game.streak >= 5) && (0 == (s_game.streak % 5)) )
            {
                sfx(SFX_TWO);
                buzz("click");
                led_flash((s_game.streak >= 15) ? COL_PINK : ((s_game.streak >= 10) ? COL_SUN : COL_AQUA), 240U);
            }
        }
        else if ( (s_game.streak > 0) && ((s_game.frame - s_game.streak_frame) >= STREAK_GAP) )
        {
            s_game.streak = 0;
            rect(0, 0, GLASS_W, 4, sky_at(0));
        }
        else
        {
            /* The streak stands. */
        }
        s_game.streak_score = s_game.score;
        if ( s_game.streak >= 3 )
        {
            const int32_t full = (s_game.streak > 20) ? 20 : s_game.streak;

            rect(0, 0, (GLASS_W * full) / 20, 4, (s_game.streak >= 15) ? COL_PINK : ((s_game.streak >= 10) ? COL_SUN : COL_AQUA));
        }
    }
    s_game.frame++;
}

/* ---- The hero ---- */

/**
 * @brief The hero's picture for this frame: eyes open, or shut for a blink now and then.
 * @return The picture.
 */
static const px_shape_t *hero_shape(void)
{
    const px_shape_t *shape = &s_spr_owl;

    if ( (s_game.frame % (uint32_t)BLINK_EVERY) < (uint32_t)BLINK_FRAMES )
    {
        shape = &s_spr_owl_blink;
    }
    return shape;
}

/**
 * @brief Draw the hero with its wings, raised or lowered by the frame.
 * @param x     The body's left edge.
 * @param y     The body's top.
 * @param scale Pixels of glass to one of the hero's.
 * @param flame true to draw the jet under it.
 */
static void hero_winged_draw(int32_t x, int32_t y, int32_t scale, bool flame)
{
    const bool up = (0U == ((s_game.frame / 5U) % 2U));

    if ( up )
    {
        draw_px(&s_spr_wing_up_l, x - (WING_PX * scale), y, scale, false, 0U);
        draw_px(&s_spr_wing_up_r, x + (HERO_PX * scale), y, scale, false, 0U);
    }
    else
    {
        draw_px(&s_spr_wing_dn_l, x - (WING_PX * scale), y, scale, false, 0U);
        draw_px(&s_spr_wing_dn_r, x + (HERO_PX * scale), y, scale, false, 0U);
    }
    draw_px(hero_shape(), x, y, scale, false, 0U);
    if ( flame )
    {
        const int32_t tall = (2 + (int32_t)(s_game.frame % 3U)) * scale;

        mrect(x + (6 * scale), y + (HERO_PX * scale), 4 * scale, tall, COL_ORANGE);
        mrect(x + (7 * scale), y + (HERO_PX * scale), 2 * scale, tall + scale, COL_SUN);
    }
}

/* ---- Level 1, Sky Hop: the clouds and the birds ---- */

/**
 * @brief Give a cloud a new place.
 * @param c     The cloud.
 * @param first true to put it anywhere across the glass, false to bring it in from the right.
 */
static void cloud_place(cloud_t *c, bool first)
{
    c->w = (int32_t)kode_random(54U, 84U);
    c->v = 0.22f + ((float)kode_random(0U, 12U) / 100.0f);
    if ( c->near )
    {
        c->w = (int32_t)kode_random(84U, 116U);
        c->v = 0.55f + ((float)kode_random(0U, 30U) / 100.0f);
    }
    c->y = (int32_t)kode_random((uint32_t)CLOUD_TOP, (uint32_t)CLOUD_LOW);
    c->x = (float)(GLASS_W + (int32_t)kode_random(0U, 80U));
    if ( first )
    {
        c->x = (float)kode_random(0U, (uint32_t)GLASS_W);
    }
}

/**
 * @brief Draw a cloud: a body and two bumps.
 * @param c The cloud.
 */
static void cloud_draw(const cloud_t *c)
{
    const int32_t x = (int32_t)c->x;
    kode_color_t color = s_game.cloud_far;

    if ( c->near )
    {
        color = s_game.cloud_near;
    }
    mrect(x, c->y, c->w, CLOUD_H, color);
    mrect(x + 12, c->y - 10, (c->w * 45) / 100, 10, color);
    mrect(x + (c->w / 2), c->y - 5, (c->w * 32) / 100, 5, color);
}

/**
 * @brief Paint the sky back where the clouds and the birds are.
 */
static void ambient_erase(void)
{
    int32_t i;

    for ( i = 0; i < CLOUDS; i++ )
    {
        const cloud_t * const c = &s_game.hop.clouds[i];

        sky_erase((int32_t)c->x - 1, c->y - 11, c->w + 3, CLOUD_H + 12);
    }
    for ( i = 0; i < BIRDS; i++ )
    {
        const bird_t * const b = &s_game.hop.birds[i];

        if ( 0 == b->wait )
        {
            sky_erase((int32_t)b->x - 1, b->y - 1, ((int32_t)s_spr_bird_a.w * BIRD_SCALE) + 4,
                      ((int32_t)s_spr_bird_a.h * BIRD_SCALE) + 2);
        }
    }
}

/**
 * @brief Move the clouds and the birds a frame.
 */
static void ambient_move(void)
{
    int32_t i;

    for ( i = 0; i < CLOUDS; i++ )
    {
        cloud_t * const c = &s_game.hop.clouds[i];

        c->x -= c->v;
        if ( (c->x + (float)c->w) < 0.0f )
        {
            cloud_place(c, false);
        }
    }
    for ( i = 0; i < BIRDS; i++ )
    {
        bird_t * const b = &s_game.hop.birds[i];

        if ( b->wait > 0 )
        {
            b->wait--;
            if ( 0 == b->wait )
            {
                b->x = (float)(GLASS_W + 4);
                b->y = (int32_t)kode_random(140U, 236U);
            }
        }
        else
        {
            b->x -= 2.2f;
            if ( b->x < -20.0f )
            {
                b->wait = (int32_t)kode_random(90U, 260U);
            }
        }
    }
}

/**
 * @brief Draw the sun, the clouds and the birds: the far clouds first.
 */
static void ambient_draw(void)
{
    int32_t i;

    daysun_draw();
    for ( i = 0; i < CLOUDS; i++ )
    {
        if ( !s_game.hop.clouds[i].near )
        {
            cloud_draw(&s_game.hop.clouds[i]);
        }
    }
    for ( i = 0; i < CLOUDS; i++ )
    {
        if ( s_game.hop.clouds[i].near )
        {
            cloud_draw(&s_game.hop.clouds[i]);
        }
    }
    for ( i = 0; i < BIRDS; i++ )
    {
        const bird_t * const b = &s_game.hop.birds[i];

        if ( 0 == b->wait )
        {
            const px_shape_t *shape = &s_spr_bird_a;

            if ( 0U != ((s_game.frame / 6U) % 2U) )
            {
                shape = &s_spr_bird_b;
            }
            draw_px(shape, (int32_t)b->x, b->y, BIRD_SCALE, false, 0U);
        }
    }
}

/* ---- Level 1: the boxes ---- */

/**
 * @brief Top of the letter over a box in this frame: it bobs.
 * @param b The box.
 * @return The row.
 */
static int32_t prize_top(const box_t *b)
{
    const uint32_t step = ((s_game.frame / 4U) + (uint32_t)b->prize) % (uint32_t)PRIZE_BOB;

    return (b->top - PRIZE_RISE) - (int32_t)s_bob[step];
}

/**
 * @brief Whether a box is on the glass.
 * @param b The box.
 * @return true when any of it shows.
 */
static bool box_shows(const box_t *b)
{
    const int32_t x = b->wx - s_game.hop.cam;

    return ((x + b->w) > 0) && (x < GLASS_W);
}

/**
 * @brief Draw a box, and its letter over it if it still has one.
 * @param b The box.
 */
static void box_draw(const box_t *b)
{
    const int32_t x = b->wx - s_game.hop.cam;

    if ( box_shows(b) )
    {
        kode_color_t body = COL_PAPER;
        kode_color_t shade = COL_GREY;

        if ( b->prize >= 0 )
        {
            body = COL_YELLOW;
            shade = COL_YELLOW_LOW;
        }
        rect(x, b->top, b->w, BOX_EDGE, KODE_WHITE);
        rect(x, b->top + BOX_EDGE, b->w, BOX_H - (2 * BOX_EDGE), body);
        rect(x, (b->top + BOX_H) - BOX_EDGE, b->w, BOX_EDGE, shade);
        if ( (b->prize >= 0) && (!b->taken) )
        {
            draw_px(&s_spr_feather, (x + (b->w / 2)) - ((FEATHER_PX * PRIZE_SCALE) / 2), prize_top(b), PRIZE_SCALE, false, 0U);
        }
    }
}

/**
 * @brief Paint the sky back over the letter above a box.
 * @param b The box.
 */
static void prize_erase(const box_t *b)
{
    if ( box_shows(b) && (b->prize >= 0) )
    {
        sky_erase(b->wx - s_game.hop.cam, (b->top - PRIZE_RISE) - 6, b->w, (FEATHER_PX * PRIZE_SCALE) + 8);
    }
}

/**
 * @brief Paint the sky back over a box and its letter.
 * @param b The box.
 */
static void box_erase(const box_t *b)
{
    if ( box_shows(b) )
    {
        prize_erase(b);
        sky_erase(b->wx - s_game.hop.cam, b->top, b->w, BOX_H);
    }
}

/**
 * @brief Lay the boxes of a level out: each a hop away from the last, narrower as they go.
 */
static void boxes_make(void)
{
    int32_t i;

    for ( i = 0; i < HOP_BOXES; i++ )
    {
        box_t * const b = &s_game.hop.boxes[i];

        b->w = BOX_W_FIRST - (i * BOX_W_STEP);
        if ( b->w < BOX_W_MIN )
        {
            b->w = BOX_W_MIN;
        }
        b->prize = -1;
        b->taken = false;
        if ( 0 == i )
        {
            b->wx = BOX_ANCHOR_X;
            b->top = (BOX_TOP_MIN + BOX_TOP_MAX) / 2;
        }
        else
        {
            const box_t * const prev = &s_game.hop.boxes[i - 1];
            int32_t gap_max = GAP_BASE + (i * GAP_STEP) + ((s_game.round - 1) * GAP_STEP);
            int32_t top;

            if ( gap_max > GAP_MAX )
            {
                gap_max = GAP_MAX;
            }
            b->wx = prev->wx + prev->w + (int32_t)kode_random((uint32_t)GAP_MIN, (uint32_t)gap_max);
            top = (prev->top - BOX_TOP_STEP) + (int32_t)kode_random(0U, (uint32_t)(2 * BOX_TOP_STEP));
            if ( top < BOX_TOP_MIN )
            {
                top = BOX_TOP_MIN;
            }
            if ( top > BOX_TOP_MAX )
            {
                top = BOX_TOP_MAX;
            }
            b->top = top;
            /* Every second box carries a letter: K, O, D, E. */
            if ( 0 == (i % 2) )
            {
                b->prize = (i / 2) - 1;
            }
        }
    }
}

/* ---- Level 1: the word, the bar and the hero ---- */

/**
 * @brief Draw the feathers at the top: the ones picked up golden, the rest a shade over the sky.
 */
static void hopword_draw(void)
{
    const int32_t side = FEATHER_PX * HOPWORD_SCALE;
    const int32_t pitch = side + 16;
    const int32_t x = (GLASS_W - ((KODE_LEN * side) + ((KODE_LEN - 1) * 16))) / 2;
    int32_t i;

    /* Above the clip row, so drawn without it. */
    s_game.clip_top = 0;
    for ( i = 0; i < KODE_LEN; i++ )
    {
        draw_px(&s_spr_feather, x + (i * pitch), HOPWORD_Y, HOPWORD_SCALE, (i >= s_game.hop.taken), COL_DIM_DAY);
    }
    s_game.clip_top = FIELD_TOP;
}

/**
 * @brief Draw the power bar: yellow as far as the charge, the track beyond.
 */
static void bar_draw(void)
{
    int32_t lit = (int32_t)(s_game.hop.charge * (float)BAR_W);

    if ( lit < 0 )
    {
        lit = 0;
    }
    if ( lit > BAR_W )
    {
        lit = BAR_W;
    }
    rect(BAR_X, BAR_Y, lit, BAR_H, COL_YELLOW);
    rect(BAR_X + lit, BAR_Y, BAR_W - lit, BAR_H, COL_BAR_TRACK);
}

/**
 * @brief Draw the hero of level 1, pressed down the more it is charged.
 */
static void hopper_draw(void)
{
    const int32_t x = (int32_t)s_game.hop.x - s_game.hop.cam;
    int32_t squash = 0;

    if ( HOP_CHARGING == s_game.hop.mode )
    {
        squash = (int32_t)(s_game.hop.charge * (float)HOP_SQUASH);
    }
    draw_px_squashed(hero_shape(), x, (int32_t)s_game.hop.y, HERO_SCALE, squash);
}

/**
 * @brief Paint the sky back where the hero of level 1 is.
 */
static void hopper_erase(void)
{
    sky_erase(((int32_t)s_game.hop.x - s_game.hop.cam) - 1, (int32_t)s_game.hop.y - 1, HERO_SIZE + 2, HERO_SIZE + 2);
}

/**
 * @brief Stand the hero in the middle of the box it is on.
 */
static void hopper_stand(void)
{
    const box_t * const b = &s_game.hop.boxes[s_game.hop.on];

    s_game.hop.x = (float)(b->wx + ((b->w - HERO_SIZE) / 2));
    s_game.hop.y = (float)(b->top - HERO_SIZE);
    s_game.hop.vx = 0.0f;
    s_game.hop.vy = 0.0f;
    s_game.hop.charge = 0.0f;
    s_game.hop.charge_dir = 1.0f;
    s_game.hop.mode = HOP_IDLE;
    s_game.hop.armed = false;
}

/**
 * @brief Paint the sky back under everything of level 1 that moves by itself.
 * @param boxes true to take the boxes off too: the sky is sliding.
 */
static void hop_erase(bool boxes)
{
    int32_t i;

    ambient_erase();
    sparks_erase();
    hopper_erase();
    for ( i = 0; i < HOP_BOXES; i++ )
    {
        if ( boxes )
        {
            box_erase(&s_game.hop.boxes[i]);
        }
        else if ( !s_game.hop.boxes[i].taken )
        {
            prize_erase(&s_game.hop.boxes[i]);
        }
        else
        {
            /* Nothing over this box moves. */
        }
    }
}

/**
 * @brief Draw a frame of level 1, back to front.
 */
static void hop_draw(void)
{
    int32_t i;

    ambient_draw();
    for ( i = 0; i < HOP_BOXES; i++ )
    {
        box_draw(&s_game.hop.boxes[i]);
    }
    hopper_draw();
    sparks_draw();
    bar_draw();
}

/**
 * @brief Slide the sky until the box the hero is on sits at the anchor.
 */
static void hop_slide(void)
{
    const int32_t target = s_game.hop.boxes[s_game.hop.on].wx - BOX_ANCHOR_X;
    int32_t left;

    for ( left = SLIDE_FRAMES; left > 0; left-- )
    {
        const uint32_t frame_start = kode_uptime_ms();

        hop_erase(true);
        ambient_move();
        sparks_move();
        /* What is left, split over the frames that are left: it ends exactly on the target. */
        s_game.hop.cam += (target - s_game.hop.cam) / left;
        hop_draw();
        frame_end(frame_start);
    }
}

/**
 * @brief Set level 1 up and draw its first frame.
 */
static void hop_reset(void)
{
    int32_t i;

    lives_begin();
    s_game.daysun = true;
    s_game.cloud_near = KODE_WHITE;
    s_game.cloud_far = COL_CLOUD_FAR;
    s_game.clip_top = FIELD_TOP;
    s_game.hop.cam = 0;
    s_game.hop.on = 0;
    s_game.hop.taken = 0;
    s_game.hop.hint = true;
    for ( i = 0; i < CLOUDS; i++ )
    {
        s_game.hop.clouds[i].near = (i >= 3);
        cloud_place(&s_game.hop.clouds[i], true);
    }
    for ( i = 0; i < BIRDS; i++ )
    {
        s_game.hop.birds[i].x = 0.0f;
        s_game.hop.birds[i].y = 0;
        s_game.hop.birds[i].wait = (int32_t)kode_random(40U, 200U);
    }
    sparks_reset();
    boxes_make();
    hopper_stand();
    led_dark();

    sky_set(s_day);
    hopword_draw();
    lives_draw(COL_LIME, s_day[1]);
    score_draw(KODE_WHITE);
    draw_centred(&s_txt_hold, HINT_Y, LABEL_SCALE, COL_NAVY);
    hop_draw();
}

/**
 * @brief The hero came down on the box after the one it was on.
 * @return true when that was the last box: the level is done.
 */
static bool hop_landed_ahead(void)
{
    box_t * const b = &s_game.hop.boxes[s_game.hop.on];
    const int32_t x = b->wx - s_game.hop.cam;
    bool done = false;

    s_game.score += POINTS_HOP * (uint32_t)s_game.round;
    if ( (b->prize >= 0) && (!b->taken) )
    {
        prize_erase(b);
        b->taken = true;
        s_game.hop.taken++;
        s_game.score += POINTS_PRIZE * (uint32_t)s_game.round;
        hopword_draw();
        sparks_burst(x + (b->w / 2), b->top - 40, 14, 34U, COL_YELLOW);
        buzz("click");
        led_flash(COL_YELLOW, 200U);
    }
    else
    {
        buzz("tick");
    }
    score_draw(KODE_WHITE);
    if ( (HOP_BOXES - 1) == s_game.hop.on )
    {
        done = true;
    }
    else
    {
        hop_slide();
    }
    return done;
}

/**
 * @brief One frame of the hero in the air: move, then land on a box or fall.
 * @return true when the level is done.
 */
static bool hop_fly(void)
{
    hop_t * const h = &s_game.hop;
    const float old_bottom = h->y + (float)HERO_SIZE;
    float bottom;
    float middle;
    bool done = false;
    int32_t i;

    h->vy += GRAVITY;
    h->x += h->vx;
    h->y += h->vy;
    bottom = h->y + (float)HERO_SIZE;
    middle = h->x + ((float)HERO_SIZE / 2.0f);

    /* Coming down through a box's top, with the hero's middle over the box: a landing. */
    for ( i = h->on; (i < HOP_BOXES) && (i <= (h->on + 1)) && (HOP_FLYING == h->mode); i++ )
    {
        const box_t * const b = &h->boxes[i];
        const float top = (float)b->top;

        if ( (h->vy > 0.0f) && (old_bottom <= top) && (bottom >= top)
             && (middle >= (float)(b->wx - LAND_SLACK)) && (middle <= (float)(b->wx + b->w + LAND_SLACK)) )
        {
            const bool ahead = (i > h->on);
            const int32_t feet_x = (int32_t)middle - h->cam;

            h->on = i;
            h->y = top - (float)HERO_SIZE;
            h->vx = 0.0f;
            h->vy = 0.0f;
            h->charge = 0.0f;
            h->charge_dir = 1.0f;
            h->mode = HOP_IDLE;
            h->armed = false;
            /* A little dust at the feet. */
            spark_add((float)(feet_x - 10), top - 4.0f, -1.6f, -0.9f, 8, 3, KODE_WHITE);
            spark_add((float)(feet_x + 8), top - 4.0f, 1.6f, -0.9f, 8, 3, KODE_WHITE);
            spark_add((float)(feet_x - 4), top - 5.0f, -0.6f, -1.5f, 7, 2, KODE_WHITE);
            spark_add((float)(feet_x + 3), top - 5.0f, 0.6f, -1.5f, 7, 2, KODE_WHITE);
            if ( ahead )
            {
                done = hop_landed_ahead();
            }
        }
    }

    if ( (HOP_FLYING == h->mode) && (h->y > (float)FALL_Y) )
    {
        s_game.lives--;
        buzz("error");
        led_flash(KODE_RED, 250U);
        lives_draw(COL_LIME, s_day[1]);
        hopper_stand();
    }
    return done;
}

/**
 * @brief Play level 1 until KODE is whole or the lives run out.
 * @return true when the last box was reached.
 */
static bool hop_play(void)
{
    hop_t * const h = &s_game.hop;
    bool done = false;

    snd_music(&s_trk_hop);
    hop_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && (!done) )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const bool held = any_held();

        exit_if_asked();
        hop_erase(false);
        ambient_move();
        sparks_move();

        if ( HOP_IDLE == h->mode )
        {
            if ( !held )
            {
                h->armed = true;
            }
            else if ( h->armed )
            {
                h->mode = HOP_CHARGING;
                if ( h->hint )
                {
                    sky_fill(0, HINT_Y - 2, GLASS_W, (GLY_KODE_H * LABEL_SCALE) + 4);
                    h->hint = false;
                }
            }
            else
            {
                /* Still held from before the landing: wait for the fingers to lift. */
            }
        }
        else if ( HOP_CHARGING == h->mode )
        {
            if ( held )
            {
                /* The charge runs up to full and back down, so the moment to let go has to be chosen. */
                h->charge += h->charge_dir * CHARGE_STEP;
                if ( h->charge >= 1.0f )
                {
                    h->charge = 1.0f;
                    h->charge_dir = -1.0f;
                }
                if ( h->charge <= 0.0f )
                {
                    h->charge = 0.0f;
                    h->charge_dir = 1.0f;
                }
            }
            else
            {
                const float power = POWER_MIN + ((1.0f - POWER_MIN) * h->charge);

                h->vx = JUMP_VX_BASE + (JUMP_VX_GAIN * power);
                h->vy = -(JUMP_VY_BASE + (JUMP_VY_GAIN * power));
                h->charge = 0.0f;
                h->charge_dir = 1.0f;
                h->mode = HOP_FLYING;
                sfx(SFX_JUMP);
            }
        }
        else
        {
            done = hop_fly();
        }

        hop_draw();
        led_service();
        frame_end(frame_start);
    }
    return done;
}

/* ---- Level 2, Meteor Flight ---- */

/**
 * @brief Draw the stars at the top: the ones picked up each in its colour, the rest dim, a mark under the next.
 */
static void flyword_draw(void)
{
    const int32_t side = FEATHER_PX * STAR_SCALE;
    const int32_t x = (GLASS_W - ((WORD_LEN * side) + ((WORD_LEN - 1) * STAR_GAP))) / 2;
    const int32_t mark_y = FLYWORD_Y + side + 5;
    int32_t i;

    s_game.clip_top = 0;
    for ( i = 0; i < WORD_LEN; i++ )
    {
        const int32_t gx = x + (i * (side + STAR_GAP));
        kode_color_t color = COL_DIM_NIGHT;

        if ( i < s_game.fly.progress )
        {
            color = s_word_colors[i];
        }
        draw_px(&s_spr_star, gx, FLYWORD_Y, STAR_SCALE, true, color);
        if ( i == s_game.fly.progress )
        {
            rect(gx, mark_y, side, FLYWORD_MARK_H, COL_PEARL);
        }
        else
        {
            sky_fill(gx, mark_y, side, FLYWORD_MARK_H);
        }
    }
    s_game.clip_top = FIELD_TOP;
}

/**
 * @brief Put a star at the top, or anywhere down the glass.
 * @param s     The star.
 * @param first true for anywhere.
 */
static void star_place(star_t *s, bool first)
{
    s->x = (int16_t)kode_random(8U, (uint32_t)(GLASS_W - 10));
    s->layer = (uint8_t)kode_random(0U, 2U);
    s->y = (float)FIELD_TOP;
    if ( first )
    {
        s->y = (float)kode_random((uint32_t)FIELD_TOP, (uint32_t)(GLASS_H - 4));
    }
}

/**
 * @brief Height of a star: the near ones streak.
 * @param s The star.
 * @return Its height.
 */
static int32_t star_h(const star_t *s)
{
    return 2 + (2 * (int32_t)s->layer);
}

/**
 * @brief Paint the sky back where the stars are, move them and draw them.
 */
static void stars_step(void)
{
    static const kode_color_t colors[3] = { 0x5A6296U, 0xA9B2DCU, COL_PEARL };
    int32_t i;

    for ( i = 0; i < STARS; i++ )
    {
        star_t * const s = &s_game.fly.stars[i];

        sky_erase((int32_t)s->x, (int32_t)s->y, 2, star_h(s));
        s->y += 1.2f + (1.6f * (float)s->layer);
        if ( s->y > (float)GLASS_H )
        {
            star_place(s, false);
        }
        mrect((int32_t)s->x, (int32_t)s->y, 2, star_h(s), colors[s->layer]);
    }
}

/**
 * @brief Paint the night back where the planet and its moon were, let them drift down, and draw them.
 */
static void space_step(void)
{
    fly_t * const f = &s_game.fly;
    const int32_t was = (int32_t)f->planet_y;
    int32_t y;

    sky_erase(PLANET_X - 62, was - 40, 124, 80);
    sky_erase(PLANET_X + 96, (was / 2) + 150, 26, 26);
    f->planet_y += 0.18f;
    if ( f->planet_y > (float)(GLASS_H + 60) )
    {
        f->planet_y = (float)(FIELD_TOP - 60);
    }
    y = (int32_t)f->planet_y;
    if ( (y + 40) > FIELD_TOP )
    {
        /* The ring behind, the planet, its bands, and the ring in front. */
        mrect(PLANET_X - 60, y - 4, 120, 6, 0x6A5AC0U);
        if ( (y - 34) >= FIELD_TOP )
        {
            disc(PLANET_X, y, 34, 0x4B3F9EU);
            disc(PLANET_X - 6, y - 6, 26, 0x5A4DB4U);
        }
        mrect(PLANET_X - 30, y - 16, 56, 4, 0x7466CCU);
        mrect(PLANET_X - 33, y + 10, 62, 5, 0x3D3388U);
        mrect(PLANET_X - 60, y + 2, 120, 4, 0x8C7EE0U);
        mrect(PLANET_X - 22, y - 4, 44, 6, 0x5A4DB4U);
    }
    /* A small moon further off drifts at half the pace. */
    mrect(PLANET_X + 100, (y / 2) + 154, 18, 18, 0x9AA2D8U);
    mrect(PLANET_X + 104, (y / 2) + 158, 6, 6, 0x7C84BCU);
    mrect(PLANET_X + 110, (y / 2) + 166, 4, 4, 0x7C84BCU);
}

/**
 * @brief Start a meteor above the field, falling to the left.
 * @param m The meteor.
 */
static void meteor_start(meteor_t *m)
{
    const float pace = 2.5f + (0.11f * (float)s_game.fly.progress) + (0.6f * (float)(s_game.round - 1));

    m->size = (int32_t)kode_random(14U, 24U);
    m->x = (float)kode_random(60U, (uint32_t)(GLASS_W + 110));
    m->y = (float)(FIELD_TOP - m->size);
    m->vy = pace + ((float)kode_random(0U, 12U) / 10.0f);
    m->vx = -(0.8f + ((float)kode_random(0U, 16U) / 10.0f));
    m->live = true;
}

/**
 * @brief Paint the sky back where a meteor and its tail are.
 * @param m The meteor.
 */
static void meteor_erase(const meteor_t *m)
{
    const int32_t reach = (METEOR_TAIL * m->size) + 4;

    /* The tail points up and to the right of the rock: against the way it falls. */
    sky_erase((int32_t)m->x - 2, ((int32_t)m->y - reach) - 2, m->size + reach + 4, m->size + reach + 4);
}

/**
 * @brief Draw a meteor: a tail of fire that thins and reddens, then the rock.
 * @param m The meteor.
 */
static void meteor_draw(const meteor_t *m)
{
    static const kode_color_t fire[METEOR_TAIL] = { COL_SUN, COL_ORANGE, COL_TOMATO };
    const int32_t x = (int32_t)m->x;
    const int32_t y = (int32_t)m->y;
    int32_t i;

    for ( i = METEOR_TAIL; i >= 1; i-- )
    {
        const int32_t side = m->size - (i * 4);
        const int32_t off = (i * m->size * 7) / 10;

        if ( side > 1 )
        {
            mrect(x + ((m->size - side) / 2) + ((off * 4) / 10), (y + ((m->size - side) / 2)) - off, side, side,
                  fire[i - 1]);
        }
    }
    mrect(x, y, m->size, m->size, COL_ROCK);
    mrect(x + 2, y + 2, m->size / 2, m->size / 3, COL_ROCK_LIT);
    mrect((x + m->size) - 5, (y + m->size) - 6, 3, 3, COL_BLACK);
}

/**
 * @brief How many meteors may fall at once now.
 * @return The count.
 */
static int32_t meteors_wanted(void)
{
    int32_t count = METEORS_BASE + (s_game.fly.progress / 4) + (s_game.round - 1);

    if ( count > METEORS )
    {
        count = METEORS;
    }
    return count;
}

/**
 * @brief Put the letter to pick up at the top of the field.
 */
static void pick_start(void)
{
    s_game.fly.pick_x = (float)kode_random(56U, (uint32_t)(GLASS_W - 56 - (12 * PICK_SCALE)));
    s_game.fly.pick_y = (float)FIELD_TOP;
    s_game.fly.pick_live = true;
}

/**
 * @brief The picture of the star to pick up.
 * @return The star's picture.
 */
static const px_shape_t *pick_shape(void)
{
    return &s_spr_star;
}

/**
 * @brief Paint the sky back under everything of level 2 that moves, but the stars.
 */
static void fly_erase(void)
{
    const fly_t * const f = &s_game.fly;
    int32_t i;

    for ( i = 0; i < METEORS; i++ )
    {
        if ( f->meteors[i].live )
        {
            meteor_erase(&f->meteors[i]);
        }
    }
    if ( f->pick_live )
    {
        sky_erase((int32_t)f->pick_x - 2, (int32_t)f->pick_y - 2, ((int32_t)pick_shape()->w * PICK_SCALE) + 4,
                  (GLY_SCHEMATRIX_H * PICK_SCALE) + 4);
    }
    sparks_erase();
    sky_erase(((int32_t)f->x - (WING_PX * FLY_SCALE)) - 1, (int32_t)f->y - 1,
              ((HERO_PX + (2 * WING_PX)) * FLY_SCALE) + 2, FLY_SIZE + (5 * FLY_SCALE) + 2);
}

/**
 * @brief Draw a frame of level 2 over the stars.
 */
static void fly_draw(void)
{
    const fly_t * const f = &s_game.fly;
    int32_t i;

    if ( f->pick_live )
    {
        draw_px(pick_shape(), (int32_t)f->pick_x, (int32_t)f->pick_y, PICK_SCALE, true, s_word_colors[f->progress]);
    }
    for ( i = 0; i < METEORS; i++ )
    {
        if ( f->meteors[i].live )
        {
            meteor_draw(&f->meteors[i]);
        }
    }
    /* After a hit the hero flickers for as long as nothing can hit it. */
    if ( (0 == f->shield) || (0U == ((s_game.frame / 3U) % 2U)) )
    {
        hero_winged_draw((int32_t)f->x, (int32_t)f->y, FLY_SCALE, true);
    }
    sparks_draw();
}

/**
 * @brief Whether a rectangle touches the hero's body.
 * @param x Left edge.
 * @param y Top.
 * @param w Width.
 * @param h Height.
 * @return true when they overlap.
 */
static bool hero_touches(float x, float y, float w, float h)
{
    const float hx = s_game.fly.x + (float)HIT_INSET;
    const float hy = s_game.fly.y + (float)HIT_INSET;
    const float hs = (float)(FLY_SIZE - (2 * HIT_INSET));

    return (x < (hx + hs)) && ((x + w) > hx) && (y < (hy + hs)) && ((y + h) > hy);
}

/**
 * @brief Move the hero with the pad, or towards a finger on the glass.
 */
static void fly_steer(void)
{
    const kode_buttons_t pad = kode_button_read_all();
    fly_t * const f = &s_game.fly;
    int16_t touch_x = 0;
    int16_t touch_y = 0;

    if ( kode_touch_read(&touch_x, &touch_y) )
    {
        /* The hero flies to a place above the finger, so the finger does not hide it. */
        float dx = ((float)touch_x - ((float)FLY_SIZE / 2.0f)) - f->x;
        float dy = ((float)touch_y - 90.0f) - f->y;

        if ( dx > FLY_TOUCH )
        {
            dx = FLY_TOUCH;
        }
        if ( dx < -FLY_TOUCH )
        {
            dx = -FLY_TOUCH;
        }
        if ( dy > FLY_TOUCH )
        {
            dy = FLY_TOUCH;
        }
        if ( dy < -FLY_TOUCH )
        {
            dy = -FLY_TOUCH;
        }
        f->x += dx;
        f->y += dy;
    }
    if ( pad.left )
    {
        f->x -= FLY_SPEED;
    }
    if ( pad.right )
    {
        f->x += FLY_SPEED;
    }
    if ( pad.up )
    {
        f->y -= FLY_SPEED;
    }
    if ( pad.down )
    {
        f->y += FLY_SPEED;
    }
    if ( f->x < (float)FLY_MIN_X )
    {
        f->x = (float)FLY_MIN_X;
    }
    if ( f->x > (float)FLY_MAX_X )
    {
        f->x = (float)FLY_MAX_X;
    }
    if ( f->y < (float)FLY_MIN_Y )
    {
        f->y = (float)FLY_MIN_Y;
    }
    if ( f->y > (float)FLY_MAX_Y )
    {
        f->y = (float)FLY_MAX_Y;
    }
}

/**
 * @brief Move the meteors a frame, start new ones, and see whether one hit the hero.
 */
static void meteors_step(void)
{
    fly_t * const f = &s_game.fly;
    int32_t falling = 0;
    int32_t i;

    for ( i = 0; i < METEORS; i++ )
    {
        meteor_t * const m = &f->meteors[i];

        if ( m->live )
        {
            m->x += m->vx;
            m->y += m->vy;
            if ( (m->y > (float)GLASS_H) || ((m->x + (float)m->size) < 0.0f) )
            {
                m->live = false;
            }
            else if ( (0 == f->shield) && hero_touches(m->x, m->y, (float)m->size, (float)m->size) )
            {
                m->live = false;
                f->shield = SHIELD_FRAMES;
                s_game.lives--;
                sparks_burst((int32_t)m->x + (m->size / 2), (int32_t)m->y + (m->size / 2), 14, 42U, COL_ORANGE);
                buzz("error");
                led_flash(KODE_RED, 300U);
                lives_draw(COL_TOMATO, s_night[1]);
            }
            else
            {
                falling++;
            }
        }
    }

    if ( f->spawn_wait > 0 )
    {
        f->spawn_wait--;
    }
    if ( (falling < meteors_wanted()) && (0 == f->spawn_wait) )
    {
        bool started = false;

        for ( i = 0; (i < METEORS) && (!started); i++ )
        {
            if ( !f->meteors[i].live )
            {
                meteor_start(&f->meteors[i]);
                started = true;
            }
        }
        f->spawn_wait = (int32_t)kode_random(16U, 36U);
    }
}

/**
 * @brief Move the letter to pick up, and pick it up when the hero touches it.
 */
static void pick_step(void)
{
    fly_t * const f = &s_game.fly;

    if ( !f->pick_live )
    {
        /* A breath between two letters: the meteors have the sky to themselves. */
        if ( f->pick_wait > 0 )
        {
            f->pick_wait--;
        }
        else
        {
            pick_start();
        }
    }
    else
    {
        const float w = (float)((int32_t)pick_shape()->w * PICK_SCALE);
        const float h = (float)(GLY_SCHEMATRIX_H * PICK_SCALE);

        f->pick_y += 1.7f + (0.25f * (float)(s_game.round - 1));
        if ( hero_touches(f->pick_x - 16.0f, f->pick_y - 16.0f, w + 32.0f, h + 32.0f) )
        {
            const kode_color_t color = s_word_colors[f->progress];

            sparks_burst((int32_t)(f->pick_x + (w / 2.0f)), (int32_t)(f->pick_y + (h / 2.0f)), 16, 40U, color);
            f->pick_live = false;
            f->pick_wait = (int32_t)kode_random((uint32_t)PICK_WAIT_MIN, (uint32_t)PICK_WAIT_MAX);
            f->progress++;
            s_game.score += POINTS_LETTER * (uint32_t)s_game.round;
            buzz("click");
            led_flash(color, 220U);
            flyword_draw();
            score_draw(COL_PEARL);
        }
        else if ( f->pick_y > (float)(GLASS_H - 40) )
        {
            /* Missed: the same letter comes again from the top. */
            f->pick_live = false;
        }
        else if ( 0U == (s_game.frame % 7U) )
        {
            /* It glitters as it falls. */
            spark_add(f->pick_x + (float)kode_random(0U, (uint32_t)w), f->pick_y + (float)kode_random(0U, (uint32_t)h),
                      0.0f, -0.6f, 6, 2, KODE_WHITE);
        }
        else
        {
            /* Still falling. */
        }
    }
}

/**
 * @brief Set level 2 up and draw its first frame.
 */
static void fly_reset(void)
{
    fly_t * const f = &s_game.fly;
    int32_t i;

    lives_begin();
    s_game.daysun = false;
    s_game.clip_top = FIELD_TOP;
    f->x = (float)((GLASS_W - FLY_SIZE) / 2);
    f->y = (float)(FLY_MAX_Y - 40);
    f->pick_live = false;
    f->pick_wait = PICK_WAIT_MAX;
    f->progress = 0;
    f->shield = 0;
    f->spawn_wait = 30;
    f->planet_y = (float)(FIELD_TOP + 90);
    for ( i = 0; i < METEORS; i++ )
    {
        f->meteors[i].live = false;
    }
    for ( i = 0; i < STARS; i++ )
    {
        star_place(&f->stars[i], true);
    }
    sparks_reset();
    led_dark();

    sky_set(s_night);
    flyword_draw();
    lives_draw(COL_TOMATO, s_night[1]);
    score_draw(COL_PEARL);
}

/**
 * @brief Play level 2 until SCHEMATRIX is whole or the lives run out.
 * @return true when the word is whole.
 */
static bool fly_play(void)
{
    fly_t * const f = &s_game.fly;

    snd_music(&s_trk_star);
    fly_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && (f->progress < WORD_LEN) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        fly_erase();
        space_step();
        stars_step();
        sparks_move();
        fly_steer();
        if ( f->shield > 0 )
        {
            f->shield--;
        }
        meteors_step();
        if ( f->progress < WORD_LEN )
        {
            pick_step();
        }
        fly_draw();
        led_service();
        frame_end(frame_start);
    }
    if ( f->progress >= WORD_LEN )
    {
        s_game.score += POINTS_WORD * (uint32_t)s_game.round;
        buzz("success");
        hold(500U);
    }
    led_dark();
    return (f->progress >= WORD_LEN);
}

/* ---- Level 3, Island Landing ---- */

/**
 * @brief Whether the hero is slow enough to land.
 * @return true when a touch-down now would be soft.
 */
static bool land_is_safe(void)
{
    const land_t * const l = &s_game.land;

    return (l->vy <= LAND_SAFE_VY) && (l->vx <= LAND_SAFE_VX) && (l->vx >= -LAND_SAFE_VX);
}

/**
 * @brief Draw the marks at the top: one a landing, made, next or to come.
 */
static void pips_draw(void)
{
    const int32_t total = (LAND_STAGES * PIP_W) + ((LAND_STAGES - 1) * PIP_GAP);
    int32_t i;

    for ( i = 0; i < LAND_STAGES; i++ )
    {
        kode_color_t color = COL_DIM_NIGHT;

        if ( i < s_game.land.stage )
        {
            color = COL_SUN;
        }
        else if ( i == s_game.land.stage )
        {
            color = COL_PEARL;
        }
        else
        {
            /* Still to come. */
        }
        rect(((GLASS_W - total) / 2) + (i * (PIP_W + PIP_GAP)), PIP_Y, PIP_W, PIP_H, color);
    }
}

/**
 * @brief Draw the island and its pad: sand, stripes, and a lamp at each end that says whether the hero is slow enough.
 */
static void pad_draw(void)
{
    const land_t * const l = &s_game.land;
    kode_color_t lamp = COL_LIME;
    int32_t x;

    if ( !land_is_safe() )
    {
        lamp = COL_TOMATO;
        if ( 0U != ((s_game.frame / 4U) % 2U) )
        {
            lamp = 0x7A1E12U;
        }
    }
    rect(l->pad_x - ISLAND_SPAN, PAD_TOP + PAD_H, l->pad_w + (2 * ISLAND_SPAN), ISLAND_H, COL_SAND);
    rect(l->pad_x - ISLAND_SPAN, PAD_TOP + PAD_H, l->pad_w + (2 * ISLAND_SPAN), 3, COL_SAND_LIT);
    for ( x = 0; x < l->pad_w; x += PAD_STRIPE )
    {
        kode_color_t color = COL_TOMATO;
        int32_t w = PAD_STRIPE;

        if ( 0 != ((x / PAD_STRIPE) % 2) )
        {
            color = COL_PEARL;
        }
        if ( (x + w) > l->pad_w )
        {
            w = l->pad_w - x;
        }
        rect(l->pad_x + x, PAD_TOP, w, PAD_H, color);
    }
    rect(l->pad_x - LAMP - 2, PAD_TOP - LAMP, LAMP, LAMP, lamp);
    rect(l->pad_x + l->pad_w + 2, PAD_TOP - LAMP, LAMP, LAMP, lamp);
    if ( 0U != (l->kind & LAND_WIND) )
    {
        /* A sock on a pole shows which way the wind blows, and flutters in it. */
        const int32_t pole = l->pad_x + l->pad_w + 5;
        const int32_t flap = (int32_t)((s_game.frame / 3U) % 3U);
        const int32_t way = (l->wind > 0.0f) ? 1 : -1;

        rect(pole, PAD_TOP - LAMP - 22, 2, 22, COL_PEARL);
        rect((way > 0) ? (pole + 2) : (pole - 16), (PAD_TOP - LAMP - 22) + flap, 16, 4, COL_ORANGE);
        rect((way > 0) ? (pole + 2) : (pole - 10), (PAD_TOP - LAMP - 18) + flap, 10, 3, KODE_WHITE);
    }
}

/**
 * @brief Draw the fuel left: orange as far as the tank is full, the track beyond.
 */
static void fuel_draw(void)
{
    int32_t lit = (int32_t)((s_game.land.fuel * (float)BAR_W) / FUEL_FULL);

    if ( lit < 0 )
    {
        lit = 0;
    }
    if ( lit > BAR_W )
    {
        lit = BAR_W;
    }
    rect(BAR_X, BAR_Y, lit, BAR_H, COL_ORANGE);
    rect(BAR_X + lit, BAR_Y, BAR_W - lit, BAR_H, 0x2D3E80U);
}

/**
 * @brief Paint the sky back under everything of level 3 that moves.
 */
static void land_erase(void)
{
    const land_t * const l = &s_game.land;

    ambient_erase();
    sparks_erase();
    sky_erase(((int32_t)l->x - (WING_PX * FLY_SCALE)) - 1, (int32_t)l->y - 1, ((HERO_PX + (2 * WING_PX)) * FLY_SCALE) + 2,
              FLY_SIZE + (5 * FLY_SCALE) + 2);
}

/**
 * @brief Draw a frame of level 3, back to front.
 */
static void land_draw(void)
{
    static const int16_t stars[8][2] = { { 40, 146 }, { 112, 170 }, { 168, 138 }, { 236, 160 }, { 300, 142 }, { 366, 176 },
                                         { 76, 204 }, { 330, 214 } };
    const land_t * const l = &s_game.land;
    int32_t i;

    /* Behind everything: a few stars, the sun going down into the sea, and its light on the water. */
    for ( i = 0; i < 8; i++ )
    {
        kode_color_t color = COL_PEARL;

        if ( 0U == (((s_game.frame / 20U) + (uint32_t)i) % 3U) )
        {
            color = 0x7A6AB4U;
        }
        mrect((int32_t)stars[i][0], (int32_t)stars[i][1], 2, 2, color);
    }
    if ( 1 == ((s_game.round - 1) % 3) )
    {
        /* Deep in the night: a moon instead of the sun going down. */
        disc(300, 190, 26, COL_PEARL);
        disc(290, 184, 22, s_game.band[2]);
    }
    else
    {
        draw_px(&s_spr_sun, (GLASS_W / 2) - BEACH_SUN_R, (5 * BAND_H) - BEACH_SUN_R, 1, false, 0U);
    }
    for ( i = 0; i < SHIMMERS; i++ )
    {
        const shimmer_t * const m = &s_shimmers[i];
        const int32_t y = (5 * BAND_H) + 30 + (i * 7);
        const int32_t sway = (int32_t)s_sway[((s_game.frame / 3U) + ((uint32_t)i * 3U)) % (uint32_t)SHIMMER_SWAY];

        rect(0, y, GLASS_W, 3, COL_SEA);
        rect(((int32_t)m->x0 + sway) - 20, y, ((int32_t)m->x1 - (int32_t)m->x0) + 40, 3, m->color);
    }
    ambient_draw();
    if ( l->spire_y > 0 )
    {
        /* A rock standing out of the sea, in the way: dark, with a lit edge, a lamp on top and foam at its foot. */
        rect(l->spire_x, l->spire_y, SPIRE_W, (PAD_TOP + PAD_H + ISLAND_H) - l->spire_y, 0x2A2440U);
        rect(l->spire_x + 6, l->spire_y - 14, SPIRE_W - 14, 14, 0x2A2440U);
        rect(l->spire_x, l->spire_y, 4, (PAD_TOP + PAD_H + ISLAND_H) - l->spire_y, 0x6A5A96U);
        rect(l->spire_x + 6, l->spire_y - 14, 4, 14, 0x6A5A96U);
        rect(l->spire_x + SPIRE_W - 8, l->spire_y + 30, 8, 60, 0x1A1630U);
        rect(l->spire_x + 12, l->spire_y - 20, 6, 6, (0U == ((s_game.frame / 8U) % 2U)) ? COL_TOMATO : 0x7A1E12U);
        rect(l->spire_x - 8, PAD_TOP + PAD_H + ISLAND_H - 3, SPIRE_W + 16, 3, KODE_WHITE);
    }
    pad_draw();
    hero_winged_draw((int32_t)l->x, (int32_t)l->y, FLY_SCALE, l->thrust);
    sparks_draw();
    fuel_draw();
}

/**
 * @brief Put the hero back at the top, on the side away from the pad, with a full tank.
 */
static void land_hero_start(void)
{
    land_t * const l = &s_game.land;
    float fuel = FUEL_FULL - (FUEL_LESS * (float)(s_game.round - 1));

    if ( fuel < FUEL_MIN )
    {
        fuel = FUEL_MIN;
    }
    l->x = (float)FLY_MIN_X + 10.0f;
    if ( (l->pad_x + (l->pad_w / 2)) < (GLASS_W / 2) )
    {
        l->x = (float)FLY_MAX_X - 10.0f;
    }
    l->y = (float)(FIELD_TOP + 10);
    l->vx = 0.0f;
    l->vy = 0.0f;
    l->fuel = fuel;
    l->thrust = false;
}

/**
 * @brief Set a landing up: a new pad, narrower than the last, and the whole glass drawn again.
 */
static void land_stage_start(void)
{
    land_t * const l = &s_game.land;

    l->pad_w = (PAD_W_FIRST - (l->stage * PAD_W_STEP)) - ((s_game.round - 1) * 8);
    if ( l->pad_w < PAD_W_MIN )
    {
        l->pad_w = PAD_W_MIN;
    }
    l->pad_x = (int32_t)kode_random(56U, (uint32_t)((GLASS_W - 56) - l->pad_w));
    {
        /* No two landings alike: still air, a side wind, a drifting pad, a rock in the way, and these together;
         * and each time round, each of them is stronger. The stages of the game pass from dusk to night to dawn. */
        static const uint8_t kinds[LAND_KINDS] = { 0U, LAND_WIND, LAND_SLIDE, LAND_SPIRE, LAND_WIND | LAND_SLIDE, LAND_WIND | LAND_SPIRE };
        static const kode_color_t * const skies[3] = { s_dusk_sea, s_night_sea, s_dawn_sea };
        const int32_t n = ((s_game.round - 1) * LAND_STAGES) + l->stage;
        const int32_t tier = n / LAND_KINDS;
        const int32_t hour = (s_game.round - 1) % 3;
        const bool pad_left = ((l->pad_x + (l->pad_w / 2)) < (GLASS_W / 2));

        l->kind = kinds[n % LAND_KINDS];
        l->wind = 0.0f;
        l->pad_vx = 0.0f;
        l->spire_y = 0;
        l->pad_fx = (float)l->pad_x;
        if ( 0U != (l->kind & LAND_WIND) )
        {
            l->wind = (0.030f + (0.008f * (float)tier)) * ((0U == kode_random(0U, 1U)) ? 1.0f : -1.0f);
            if ( l->wind > 0.062f )
            {
                l->wind = 0.062f;
            }
            if ( l->wind < -0.062f )
            {
                l->wind = -0.062f;
            }
        }
        if ( 0U != (l->kind & LAND_SLIDE) )
        {
            l->pad_vx = (0.8f + (0.25f * (float)tier)) * (pad_left ? 1.0f : -1.0f);
            if ( l->pad_vx > 1.8f )
            {
                l->pad_vx = 1.8f;
            }
            if ( l->pad_vx < -1.8f )
            {
                l->pad_vx = -1.8f;
            }
        }
        if ( 0U != (l->kind & LAND_SPIRE) )
        {
            int32_t tall = 120 + (22 * tier);

            if ( tall > 190 )
            {
                tall = 190;
            }
            /* The rock stands between the pad and the side the owl comes from. */
            l->spire_x = pad_left ? (l->pad_x + l->pad_w + 40) : (l->pad_x - 40 - SPIRE_W);
            l->spire_y = PAD_TOP - tall;
        }
        snd_ambience((0U != (l->kind & LAND_WIND)) ? AMB_WIND : AMB_WATER);
        s_game.cloud_near = (1 == hour) ? 0x4A5A9AU : ((2 == hour) ? 0xFFE0C0U : 0xF2B4D2U);
        s_game.cloud_far = (1 == hour) ? 0x2A3670U : ((2 == hour) ? 0xE8A0A0U : 0x9A6AB4U);
        land_hero_start();
        sparks_reset();
        sky_set(skies[hour]);
    }
    pips_draw();
    lives_draw(COL_TOMATO, s_game.band[1]);
    score_draw(COL_PEARL);
    land_draw();
}

/**
 * @brief What makes a landing its own, a frame of it: the wind pushes and is seen, the pad drifts, the rock is struck.
 * @return true when the hero flew into the rock.
 */
static bool land_stage_step(void)
{
    land_t * const l = &s_game.land;
    bool struck = false;

    if ( 0U != (l->kind & LAND_WIND) )
    {
        l->vx += l->wind;
        if ( 0U == (s_game.frame % 3U) )
        {
            /* Streaks in the air, going the wind's way. */
            spark_add((l->wind > 0.0f) ? 0.0f : (float)GLASS_W, (float)kode_random((uint32_t)FIELD_TOP + 10U, (uint32_t)PAD_TOP - 30U),
                      l->wind * 170.0f, 0.2f, 40, 2, COL_PEARL);
        }
    }
    if ( 0U != (l->kind & LAND_SLIDE) )
    {
        /* The sea is painted back where the pad and its island were, and the pad goes on. */
        sky_fill((l->pad_x - ISLAND_SPAN) - 20, PAD_TOP - LAMP - 24, l->pad_w + (2 * ISLAND_SPAN) + 44, LAMP + 24 + PAD_H + ISLAND_H);
        l->pad_fx += l->pad_vx;
        if ( (l->pad_fx < 44.0f) || (l->pad_fx > (float)((GLASS_W - 44) - l->pad_w)) )
        {
            l->pad_vx = -l->pad_vx;
            l->pad_fx += l->pad_vx;
        }
        l->pad_x = (int32_t)l->pad_fx;
    }
    if ( (l->spire_y > 0) && ((l->x + (float)FLY_SIZE) > (float)(l->spire_x + 3)) && (l->x < (float)((l->spire_x + SPIRE_W) - 3))
         && ((l->y + (float)FLY_SIZE) > (float)(l->spire_y - 10)) )
    {
        struck = true;
    }
    return struck;
}

/**
 * @brief Read the player: the jet, and which way to lean.
 * @param side Set to -1, 0 or +1: lean left, not at all, or right.
 * @return true while the jet is asked for.
 */
static bool land_read(int32_t *side)
{
    const kode_buttons_t pad = kode_button_read_all();
    const land_t * const l = &s_game.land;
    bool jet = false;
    int16_t touch_x = 0;
    int16_t touch_y = 0;

    *side = 0;
    if ( pad.up || pad.top )
    {
        jet = true;
    }
    if ( pad.left )
    {
        *side = -1;
    }
    if ( pad.right )
    {
        *side = 1;
    }
    /* A finger on the glass burns the jet, and the hero leans towards it. */
    if ( kode_touch_read(&touch_x, &touch_y) )
    {
        const float middle = l->x + ((float)FLY_SIZE / 2.0f);

        jet = true;
        if ( (float)touch_x < (middle - 24.0f) )
        {
            *side = -1;
        }
        if ( (float)touch_x > (middle + 24.0f) )
        {
            *side = 1;
        }
    }
    return jet;
}

/**
 * @brief Move the hero of level 3 a frame.
 */
static void land_move(void)
{
    land_t * const l = &s_game.land;
    int32_t side = 0;
    const bool jet = land_read(&side);

    l->thrust = jet && (l->fuel > 0.0f);
    l->vy += LAND_GRAVITY;
    if ( l->thrust )
    {
        l->vy -= LAND_THRUST;
        l->fuel -= FUEL_BURN;
    }
    l->vx = (l->vx + ((float)side * LAND_SIDE)) * LAND_DRAG;
    if ( l->vx > LAND_VX_MAX )
    {
        l->vx = LAND_VX_MAX;
    }
    if ( l->vx < -LAND_VX_MAX )
    {
        l->vx = -LAND_VX_MAX;
    }
    if ( l->vy > LAND_VY_MAX )
    {
        l->vy = LAND_VY_MAX;
    }
    if ( l->vy < LAND_VY_MIN )
    {
        l->vy = LAND_VY_MIN;
    }
    l->x += l->vx;
    l->y += l->vy;
    if ( l->x < (float)FLY_MIN_X )
    {
        l->x = (float)FLY_MIN_X;
        l->vx = 0.0f;
    }
    if ( l->x > (float)FLY_MAX_X )
    {
        l->x = (float)FLY_MAX_X;
        l->vx = 0.0f;
    }
    if ( l->y < (float)FLY_MIN_Y )
    {
        l->y = (float)FLY_MIN_Y;
        if ( l->vy < 0.0f )
        {
            l->vy = 0.0f;
        }
    }
}

/**
 * @brief Play level 3 until every landing is made or the lives run out.
 * @return true when the last landing was made.
 */
static bool land_play(void)
{
    land_t * const l = &s_game.land;
    int32_t i;

    lives_begin();
    s_game.daysun = false;
    s_game.cloud_near = 0xF2B4D2U;
    s_game.cloud_far = 0x9A6AB4U;
    s_game.clip_top = FIELD_TOP;
    l->stage = 0;
    for ( i = 0; i < CLOUDS; i++ )
    {
        s_game.hop.clouds[i].near = (i >= 3);
        cloud_place(&s_game.hop.clouds[i], true);
    }
    for ( i = 0; i < BIRDS; i++ )
    {
        s_game.hop.birds[i].wait = (int32_t)kode_random(60U, 220U);
    }
    led_dark();
    snd_music(&s_trk_land);
    land_stage_start();
    buttons_flush();

    while ( (s_game.lives > 0) && (l->stage < LAND_STAGES) )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const int32_t middle_was = (int32_t)l->x + (FLY_SIZE / 2);
        bool over_pad;

        exit_if_asked();
        land_erase();
        ambient_move();
        sparks_move();
        land_move();
        if ( land_stage_step() )
        {
            /* Into the rock: a life less, and back to the top. */
            s_game.lives--;
            sparks_burst((int32_t)l->x + (FLY_SIZE / 2), (int32_t)l->y + (FLY_SIZE / 2), 18, 46U, COL_ORANGE);
            buzz("error");
            led_flash(KODE_RED, 300U);
            lives_draw(COL_TOMATO, s_game.band[1]);
            land_erase();
            land_hero_start();
        }
        over_pad = (((int32_t)l->x + (FLY_SIZE / 2)) >= (l->pad_x + PAD_INSET))
                   && (((int32_t)l->x + (FLY_SIZE / 2)) <= ((l->pad_x + l->pad_w) - PAD_INSET));
        if ( over_pad && ((l->y + (float)FLY_SIZE) >= (float)PAD_TOP) )
        {
            if ( land_is_safe() )
            {
                /* Down, and softly: the landing counts. */
                l->y = (float)(PAD_TOP - FLY_SIZE);
                l->vx = 0.0f;
                l->vy = 0.0f;
                l->thrust = false;
                s_game.score += (POINTS_LAND * (uint32_t)s_game.round) + ((uint32_t)l->fuel / 4U);
                l->stage++;
                pips_draw();
                score_draw(COL_PEARL);
                sparks_burst(middle_was, PAD_TOP - 10, 16, 36U, COL_LIME);
                buzz("click");
                led_flash(COL_LIME, 300U);
                for ( i = 0; i < 26; i++ )
                {
                    const uint32_t rest_start = kode_uptime_ms();

                    land_erase();
                    ambient_move();
                    sparks_move();
                    land_draw();
                    led_service();
                    frame_end(rest_start);
                }
                if ( l->stage < LAND_STAGES )
                {
                    land_stage_start();
                }
            }
            else
            {
                /* Too fast: the hero is thrown back to the top. */
                s_game.lives--;
                sparks_burst(middle_was, PAD_TOP - 6, 18, 46U, COL_ORANGE);
                buzz("error");
                led_flash(KODE_RED, 300U);
                lives_draw(COL_TOMATO, s_game.band[1]);
                land_hero_start();
            }
        }
        else if ( (l->y + (float)FLY_SIZE) >= (float)(PAD_TOP + SINK_DEPTH) )
        {
            /* Missed the pad: into the sea. */
            s_game.lives--;
            sparks_burst(middle_was, PAD_TOP + 4, 18, 40U, COL_SKYBLUE);
            buzz("error");
            led_flash(KODE_RED, 300U);
            lives_draw(COL_TOMATO, s_game.band[1]);
            land_hero_start();
        }
        else
        {
            /* Still in the air. */
        }

        if ( (s_game.lives > 0) && (l->stage < LAND_STAGES) )
        {
            land_draw();
        }
        led_service();
        frame_end(frame_start);
    }
    led_dark();
    return (l->stage >= LAND_STAGES);
}

/* ---- Level 4, Neon Run ---- */

/**
 * @brief The wave being played.
 * @return 0 to RUN_WAVES - 1.
 */
static int32_t run_wave(void)
{
    int32_t wave = s_run.cells / WAVE_CELLS;
    int32_t most = RUN_WAVES - 1;

    /* From the menu the game has no end: the waves go on, a few more of them faster. */
    if ( MODE_ARCADE == s_game.mode )
    {
        most = RUN_WAVES + 2;
    }
    if ( wave > most )
    {
        wave = most;
    }
    return wave;
}

/**
 * @brief How fast the tunnel runs past now.
 * @return Pixels a frame.
 */
static float run_pace(void)
{
    float pace = RUN_PACE + (RUN_PACE_WAVE * (float)run_wave()) + (RUN_PACE_ROUND * (float)(s_game.round - 1));

    if ( pace > RUN_PACE_MAX )
    {
        pace = RUN_PACE_MAX;
    }
    return pace;
}

/**
 * @brief Draw twelve marks at the top in three groups of four: the ones made, the rest of this group, the groups to come.
 * @param lit   Marks made.
 * @param group The group being played, 0 to 2.
 * @param color Colour of a mark made.
 */
static void pips_row_draw(int32_t lit, int32_t group, kode_color_t color)
{
    const int32_t total = (RUN_CELLS * CELLPIP_W) + ((RUN_CELLS - RUN_WAVES) * CELLPIP_GAP)
                          + ((RUN_WAVES - 1) * CELLPIP_WAVE);
    const kode_color_t next = color_mix(s_game.band[0], COL_PEARL, 3, 8);
    int32_t x = (GLASS_W - total) / 2;
    int32_t i;

    for ( i = 0; i < RUN_CELLS; i++ )
    {
        kode_color_t c = color_mix(s_game.band[0], COL_PEARL, 1, 8);

        if ( i < lit )
        {
            c = color;
        }
        else if ( (i / WAVE_CELLS) == group )
        {
            c = next;
        }
        else
        {
            /* A group still to come. */
        }
        rect(x, CELLPIP_Y, CELLPIP_W - 2, CELLPIP_H, c);
        rect((x + CELLPIP_W) - 2, CELLPIP_Y + 3, 2, CELLPIP_H - 6, c);
        x += CELLPIP_W + CELLPIP_GAP;
        if ( (WAVE_CELLS - 1) == (i % WAVE_CELLS) )
        {
            x += CELLPIP_WAVE - CELLPIP_GAP;
        }
    }
}

/**
 * @brief Draw the marks at the top of level 4: one a power cell, in three waves.
 */
static void cellpips_draw(void)
{
    pips_row_draw(s_run.cells % RUN_CELLS, (s_run.cells % RUN_CELLS) / WAVE_CELLS, COL_LIME);
}

/**
 * @brief Draw the road the city stands on: a bright edge, and two rows of dashes that run past, the nearer one faster.
 */
static void road_draw(void)
{
    int32_t x;

    rect(0, RUN_FLOOR, GLASS_W, 2, KODE_WHITE);
    rect(0, RUN_FLOOR + 2, GLASS_W, RAIL_H - 1, COL_PINK);
    sky_fill(0, TICK_Y, GLASS_W, 4);
    for ( x = -(int32_t)s_run.ticks; x < GLASS_W; x += TICK_PITCH )
    {
        rect(x, TICK_Y, TICK_W, 4, COL_TICK);
    }
    sky_fill(0, LANE_Y, GLASS_W, 6);
    for ( x = -(int32_t)s_run.lanes; x < GLASS_W; x += LANE_PITCH )
    {
        rect(x, LANE_Y, LANE_W, 6, COL_LANE);
    }
}

/**
 * @brief Give a tower its size and what its lights are worked out from.
 * @param t    The tower.
 * @param near true for the near skyline: wider and taller.
 * @param x    Its left edge.
 * @return The left edge for the tower after it.
 */
static float tower_place(tower_t *t, bool near, float x)
{
    float next;

    t->x = x;
    t->seed = (uint16_t)kode_random(1U, 65535U);
    if ( near )
    {
        t->w = (int16_t)kode_random(52U, 92U);
        t->h = (int16_t)kode_random(56U, 150U);
        next = x + (float)t->w + (float)kode_random(14U, 54U);
    }
    else
    {
        t->w = (int16_t)kode_random(30U, 58U);
        t->h = (int16_t)kode_random(70U, 136U);
        next = x + (float)t->w + (float)kode_random(4U, 22U);
    }
    return next;
}

/**
 * @brief Move one skyline a frame: paint the sky back where its towers were, and bring a tower that left back in at the far end.
 * @param towers The skyline's towers.
 * @param count  How many.
 * @param near   true for the near skyline.
 * @param step   Pixels it moves.
 */
static void skyline_step(tower_t *towers, int32_t count, bool near, float step)
{
    float end = 0.0f;
    int32_t i;

    for ( i = 0; i < count; i++ )
    {
        const tower_t * const t = &towers[i];
        const int32_t right = (int32_t)t->x + (int32_t)t->w;

        if ( (float)right > end )
        {
            end = (float)right;
        }
        /* What a tower uncovers as it moves, and its mast. */
        sky_erase(right - 4, (RUN_FLOOR - (int32_t)t->h) - 1, 6, (int32_t)t->h + 1);
        if ( near )
        {
            sky_erase(((int32_t)t->x + ((int32_t)t->w / 2)) - 2, (RUN_FLOOR - (int32_t)t->h) - 20, 10, 20);
        }
    }
    for ( i = 0; i < count; i++ )
    {
        tower_t * const t = &towers[i];

        t->x -= step;
        if ( (t->x + (float)t->w) < 0.0f )
        {
            float gap = (float)kode_random(4U, 22U);

            if ( near )
            {
                gap = (float)kode_random(14U, 54U);
            }
            if ( end < (float)GLASS_W )
            {
                end = (float)GLASS_W;
            }
            (void)tower_place(t, near, end + gap);
            end = t->x + (float)t->w;
        }
    }
}

/**
 * @brief Draw a tower: a dark shape with lit windows; the near ones carry a neon sign or a mast with a lamp.
 * @param t    The tower.
 * @param near true for the near skyline.
 * @param body Its colour.
 */
static void tower_draw(const tower_t *t, bool near, kode_color_t body)
{
    static const kode_color_t lit[4] = { COL_SUN, COL_PINK, COL_AQUA, COL_PEARL };
    const int32_t x = (int32_t)t->x;
    const int32_t w = (int32_t)t->w;
    const int32_t h = (int32_t)t->h;
    const int32_t top = RUN_FLOOR - h;
    uint32_t seed = (uint32_t)t->seed;
    int32_t windows = 5;
    int32_t side = 3;
    int32_t i;

    if ( (x < GLASS_W) && ((x + w) > 0) )
    {
        if ( near )
        {
            windows = 9;
            side = 4;
        }
        mrect(x, top, w, h, body);
        for ( i = 0; i < windows; i++ )
        {
            int32_t wx;
            int32_t wy;

            seed = ((seed * 25173U) + 13849U) & 0xFFFFU;
            wx = x + 5 + ((int32_t)((seed >> 2) % (uint32_t)((w - 8) / 8)) * 8);
            wy = top + 8 + ((int32_t)((seed >> 7) % (uint32_t)((h - 10) / 10)) * 10);
            /* Now and then a window is dark for a while. */
            if ( 0U != (((seed >> 4) + (s_game.frame / 40U)) % 7U) )
            {
                mrect(wx, wy, side, side + 1, lit[(seed >> 10) % 4U]);
            }
        }
        if ( near )
        {
            if ( 0U == ((uint32_t)t->seed % 2U) )
            {
                /* A mast, and a lamp on it that blinks. */
                mrect(x + (w / 2), top - 14, 2, 14, body);
                if ( 0U == (((s_game.frame / 14U) + (uint32_t)t->seed) % 2U) )
                {
                    mrect((x + (w / 2)) - 1, top - 18, 4, 4, COL_TOMATO);
                }
            }
            else
            {
                /* A sign across the top that changes colour. */
                kode_color_t sign = COL_PINK;

                if ( 0U == (((s_game.frame / 24U) + (uint32_t)t->seed) % 3U) )
                {
                    sign = COL_AQUA;
                }
                mrect(x + 6, top + 6, w - 12, 6, sign);
                mrect(x + 6, top + 14, (w - 12) / 2, 2, sign);
            }
            mrect(x, top, w, 2, COL_TICK);
        }
    }
}

/**
 * @brief Draw the city behind everything: stars, the sun on the horizon, the far skyline and the near one.
 */
static void city_draw(void)
{
    const kode_color_t far = color_mix(s_game.band[3], COL_BLACK, 4, 8);
    int32_t i;

    for ( i = 0; i < CITY_STARS; i++ )
    {
        kode_color_t color = COL_PEARL;

        if ( 0U == (((s_game.frame / 18U) + (uint32_t)i) % 3U) )
        {
            color = 0x8A7AC8U;
        }
        mrect((int32_t)s_city_stars[i][0], (int32_t)s_city_stars[i][1], 2, 2, color);
    }
    draw_px(&s_spr_sun, (GLASS_W / 2) - BEACH_SUN_R, CITY_SUN_TOP, 1, false, 0U);
    mrect(0, CITY_HORIZON, GLASS_W, RUN_FLOOR - CITY_HORIZON, color_mix(s_game.band[4], COL_BLACK, 3, 8));
    for ( i = 0; i < CITY_FAR; i++ )
    {
        tower_draw(&s_run.far[i], false, far);
    }
    for ( i = 0; i < CITY_NEAR; i++ )
    {
        tower_draw(&s_run.near[i], true, COL_CITY);
    }
}

/**
 * @brief Put a light of the sky's traffic at the right edge, or anywhere across the sky.
 * @param l     The light.
 * @param first true for anywhere.
 */
static void light_place(light_t *l, bool first)
{
    l->layer = (uint8_t)kode_random(0U, 2U);
    l->y = (int16_t)kode_random((uint32_t)(RUN_TOP + 6), (uint32_t)(RUN_FLOOR - 190));
    l->x = (float)(GLASS_W + (int32_t)kode_random(0U, 40U));
    if ( first )
    {
        l->x = (float)kode_random(0U, (uint32_t)GLASS_W);
    }
}

/**
 * @brief Length of a light: the near ones streak.
 * @param l The light.
 * @return Its length.
 */
static int32_t light_w(const light_t *l)
{
    return 3 + (6 * (int32_t)l->layer);
}

/**
 * @brief Paint the sky back where its traffic is, move it and draw it.
 * @param pace Pixels a frame the city runs past.
 */
static void lights_step(float pace)
{
    static const kode_color_t colors[3] = { 0x8A7AC8U, COL_PINK, COL_SUN };
    int32_t i;

    for ( i = 0; i < LIGHTS; i++ )
    {
        light_t * const l = &s_run.lights[i];

        sky_erase((int32_t)l->x, (int32_t)l->y, light_w(l), 2);
        l->x -= pace * (0.2f + (0.25f * (float)l->layer));
        if ( (l->x + (float)light_w(l)) < 0.0f )
        {
            light_place(l, false);
        }
        mrect((int32_t)l->x, (int32_t)l->y, light_w(l), 2, colors[l->layer]);
    }
}

/**
 * @brief Draw the hero with the jet on its back.
 * @param x     The body's left edge.
 * @param y     The body's top.
 * @param scale Pixels of glass to one of the hero's.
 * @param flame true to draw the jet's fire.
 */
static void run_hero_draw(int32_t x, int32_t y, int32_t scale, bool flame)
{
    const int32_t pack_x = x - (PACK_PX * scale);

    mrect(pack_x, y + (4 * scale), PACK_PX * scale, 8 * scale, COL_GREY);
    mrect(pack_x, y + (4 * scale), PACK_PX * scale, scale, COL_PEARL);
    mrect(pack_x, y + (8 * scale), PACK_PX * scale, scale, COL_AQUA);
    if ( flame )
    {
        const int32_t tall = (2 + (int32_t)(s_game.frame % 3U)) * scale;

        mrect(pack_x, y + (12 * scale), PACK_PX * scale, tall, COL_ORANGE);
        mrect(pack_x + scale, y + (12 * scale), scale, tall + scale, COL_SUN);
    }
    draw_px(hero_shape(), x, y, scale, false, 0U);
}

/**
 * @brief Paint the wall back where the hero and its jet are.
 * @param x     The body's left edge.
 * @param y     The body's top.
 * @param scale Pixels of glass to one of the hero's.
 */
static void run_hero_erase(int32_t x, int32_t y, int32_t scale)
{
    sky_erase((x - (PACK_PX * scale)) - 1, y - 1, ((HERO_PX + PACK_PX) * scale) + 2, (17 * scale) + 2);
}

/**
 * @brief Whether a rectangle touches the hero's body in level 4.
 * @param x Left edge.
 * @param y Top.
 * @param w Width.
 * @param h Height.
 * @return true when they overlap.
 */
static bool run_touches(float x, float y, float w, float h)
{
    const float hx = (float)(RUN_X + RUN_HIT);
    const float hy = s_run.y + (float)RUN_HIT;
    const float hs = (float)(RUN_SIZE - (2 * RUN_HIT));

    return (x < (hx + hs)) && ((x + w) > hx) && (y < (hy + hs)) && ((y + h) > hy);
}

/**
 * @brief The hero was hit: a life less, and a moment in which nothing can hit it.
 */
static void run_hit(void)
{
    run_t * const r = &s_run;

    r->shield = SHIELD_FRAMES;
    s_game.lives--;
    sparks_burst(RUN_X + (RUN_SIZE / 2), (int32_t)r->y + (RUN_SIZE / 2), 14, 42U, COL_PINK);
    buzz("error");
    led_flash(KODE_RED, 300U);
    lives_draw(COL_TOMATO, s_game.band[1]);
}

/**
 * @brief Start a gate at the right edge: its kind by chance, the moving kind only in the last wave.
 * @param g The gate.
 */
static void gate_start(gate_t *g)
{
    const int32_t field = RUN_FLOOR - RUN_TOP;
    uint32_t kinds = 3U;
    uint32_t kind;

    if ( run_wave() >= (RUN_WAVES - 1) )
    {
        kinds = 4U;
    }
    kind = kode_random(0U, kinds);
    g->x = (float)(GLASS_W + 4);
    g->vy = 0.0f;
    g->w = GATE_T;
    g->live = true;
    if ( 0U == kind )
    {
        /* Down from the ceiling. */
        g->h = (int32_t)kode_random(80U, 140U);
        g->y = (float)RUN_TOP;
    }
    else if ( 1U == kind )
    {
        /* Up from the floor. */
        g->h = (int32_t)kode_random(80U, 140U);
        g->y = (float)(RUN_FLOOR - g->h);
    }
    else if ( 2U == kind )
    {
        /* Upright, in the open. */
        g->h = (int32_t)kode_random(70U, 110U);
        g->y = (float)(RUN_TOP + GATE_MARGIN + (int32_t)kode_random(0U, (uint32_t)((field - (2 * GATE_MARGIN)) - g->h)));
    }
    else if ( 3U == kind )
    {
        /* Lying across the way. */
        g->w = (int32_t)kode_random(90U, 130U);
        g->h = GATE_T;
        g->y = (float)(RUN_TOP + 64 + (int32_t)kode_random(0U, (uint32_t)((field - 128) - GATE_T)));
    }
    else
    {
        /* Upright, and sliding from rail to rail. */
        g->h = 96;
        g->y = (float)(RUN_TOP + (int32_t)kode_random(0U, (uint32_t)(field - g->h)));
        g->vy = 1.6f + (0.3f * (float)(s_game.round - 1));
        if ( 0U == kode_random(0U, 1U) )
        {
            g->vy = -g->vy;
        }
    }
}

/**
 * @brief Draw a gate: a beam that flickers between two nodes.
 * @param g The gate.
 */
static void gate_draw(const gate_t *g)
{
    const int32_t x = (int32_t)g->x;
    const int32_t y = (int32_t)g->y;
    kode_color_t beam = COL_PINK;

    if ( (g->vy > 0.0f) || (g->vy < 0.0f) )
    {
        beam = COL_AQUA;
    }
    if ( 0U == ((s_game.frame / 2U) % 4U) )
    {
        beam = COL_PEARL;
    }
    if ( g->h > g->w )
    {
        mrect(x - 2, y + GATE_NODE, g->w + 4, g->h - (2 * GATE_NODE), COL_TICK);
        mrect(x + 2, y, g->w - 4, g->h, beam);
        mrect(x + 5, y, 2, g->h, KODE_WHITE);
        mrect(x, y, g->w, GATE_NODE, COL_SUN);
        mrect(x + 3, y + 3, g->w - 6, GATE_NODE - 6, COL_NAVY);
        mrect(x, (y + g->h) - GATE_NODE, g->w, GATE_NODE, COL_SUN);
        mrect(x + 3, (y + g->h) - (GATE_NODE - 3), g->w - 6, GATE_NODE - 6, COL_NAVY);
    }
    else
    {
        mrect(x + GATE_NODE, y - 2, g->w - (2 * GATE_NODE), g->h + 4, COL_TICK);
        mrect(x, y + 2, g->w, g->h - 4, beam);
        mrect(x, y + 5, g->w, 2, KODE_WHITE);
        mrect(x, y, GATE_NODE, g->h, COL_SUN);
        mrect(x + 3, y + 3, GATE_NODE - 6, g->h - 6, COL_NAVY);
        mrect((x + g->w) - GATE_NODE, y, GATE_NODE, g->h, COL_SUN);
        mrect((x + g->w) - (GATE_NODE - 3), y + 3, GATE_NODE - 6, g->h - 6, COL_NAVY);
    }
}

/**
 * @brief Move the gates a frame and see whether one hit the hero.
 * @param pace Pixels a frame the tunnel runs.
 */
static void gates_step(float pace)
{
    run_t * const r = &s_run;
    int32_t i;

    for ( i = 0; i < GATES; i++ )
    {
        gate_t * const g = &r->gates[i];

        if ( g->live )
        {
            g->x -= pace;
            g->y += g->vy;
            if ( g->y < (float)RUN_TOP )
            {
                g->y = (float)RUN_TOP;
                g->vy = -g->vy;
            }
            if ( (g->y + (float)g->h) > (float)RUN_FLOOR )
            {
                g->y = (float)(RUN_FLOOR - g->h);
                g->vy = -g->vy;
            }
            if ( (g->x + (float)g->w) < 0.0f )
            {
                g->live = false;
            }
            else if ( (0 == r->shield) && run_touches(g->x + 1.0f, g->y + 1.0f, (float)(g->w - 2), (float)(g->h - 2)) )
            {
                run_hit();
            }
            else
            {
                /* Still ahead, or already past. */
            }
        }
    }
}

/**
 * @brief Whether a gate is still ahead of the hero.
 * @return true when one is.
 */
static bool gates_ahead(void)
{
    bool ahead = false;
    int32_t i;

    for ( i = 0; i < GATES; i++ )
    {
        const gate_t * const g = &s_run.gates[i];

        if ( g->live && ((g->x + (float)g->w) > (float)RUN_X) )
        {
            ahead = true;
        }
    }
    return ahead;
}

/**
 * @brief How many rockets may be about at once now.
 * @return The count: none in the first wave.
 */
static int32_t rockets_wanted(void)
{
    int32_t count = run_wave();

    if ( (count > 0) && (s_game.round > 1) )
    {
        count++;
    }
    if ( count > ROCKETS )
    {
        count = ROCKETS;
    }
    return count;
}

/**
 * @brief Paint the wall back where a rocket, or its mark, is.
 * @param k The rocket.
 */
static void rocket_erase(const rocket_t *k)
{
    if ( k->warn > 0 )
    {
        sky_erase((GLASS_W - 40) - 1, ((int32_t)k->y - 4) - 1, ROCKET_MARK + 2, ROCKET_MARK + 2);
    }
    else
    {
        sky_erase((int32_t)k->x - 1, (int32_t)k->y - 4, ROCKET_W + 14, ROCKET_H + 8);
    }
}

/**
 * @brief Draw a rocket flying left, or the mark that announces it.
 * @param k The rocket.
 */
static void rocket_draw(const rocket_t *k)
{
    const int32_t x = (int32_t)k->x;
    const int32_t y = (int32_t)k->y;

    if ( k->warn > 0 )
    {
        /* The mark blinks, faster once it no longer follows the hero. */
        uint32_t every = 6U;

        if ( k->warn <= ROCKET_LOCK )
        {
            every = 2U;
        }
        if ( 0U == ((s_game.frame / every) % 2U) )
        {
            const int32_t mx = GLASS_W - 40;
            const int32_t my = y - 4;

            mrect(mx, my, ROCKET_MARK, ROCKET_MARK, COL_TOMATO);
            mrect(mx + 6, my + 3, 4, 6, COL_PEARL);
            mrect(mx + 6, my + 11, 4, 3, COL_PEARL);
        }
    }
    else
    {
        const int32_t flick = 2 * (int32_t)(s_game.frame % 3U);

        mrect(x, y + 2, 6, ROCKET_H - 4, COL_TOMATO);
        mrect(x + 6, y, 18, ROCKET_H, COL_PEARL);
        mrect(x + 10, y, 3, ROCKET_H, COL_TOMATO);
        mrect(x + 20, y - 3, 6, 3, COL_GREY);
        mrect(x + 20, y + ROCKET_H, 6, 3, COL_GREY);
        mrect(x + 24, y + 2, 6, ROCKET_H - 4, COL_GREY);
        mrect(x + ROCKET_W, y + 2, 6 + flick, ROCKET_H - 4, COL_ORANGE);
        mrect(x + ROCKET_W, y + 4, 3 + flick, 2, COL_SUN);
    }
}

/**
 * @brief Move the rockets a frame, announce new ones, and see whether one hit the hero.
 * @param pace Pixels a frame the tunnel runs.
 */
static void rockets_step(float pace)
{
    run_t * const r = &s_run;
    int32_t about = 0;
    int32_t i;

    for ( i = 0; i < ROCKETS; i++ )
    {
        rocket_t * const k = &r->rockets[i];

        if ( k->live )
        {
            about++;
            if ( k->warn > 0 )
            {
                if ( k->warn > ROCKET_LOCK )
                {
                    /* The mark follows the hero, a little behind it. */
                    float dy = (r->y + (float)((RUN_SIZE - ROCKET_H) / 2)) - k->y;

                    if ( dy > 5.0f )
                    {
                        dy = 5.0f;
                    }
                    if ( dy < -5.0f )
                    {
                        dy = -5.0f;
                    }
                    k->y += dy;
                }
                k->warn--;
                if ( 0 == k->warn )
                {
                    k->x = (float)GLASS_W;
                    (void)kode_haptic_play("tick");
                    sfx(SFX_WHOOSH);
                }
                else if ( 0 == (k->warn % 8) )
                {
                    sfx(SFX_WARN);
                }
                else
                {
                    /* Still announced. */
                }
            }
            else
            {
                k->x -= pace + ROCKET_LEAD;
                if ( (k->x + (float)(ROCKET_W + 14)) < 0.0f )
                {
                    k->live = false;
                }
                else if ( (0 == r->shield) && run_touches(k->x, k->y, (float)ROCKET_W, (float)ROCKET_H) )
                {
                    k->live = false;
                    run_hit();
                }
                else
                {
                    /* Still flying. */
                }
            }
        }
    }

    if ( r->rocket_wait > 0 )
    {
        r->rocket_wait--;
    }
    /* A rocket and a gate never come together: while one is due or about, no new gate starts,
     * and the rocket waits until the last gate is behind the hero. */
    r->hold = (about > 0);
    if ( (about < rockets_wanted()) && (0 == r->rocket_wait) )
    {
        r->hold = true;
    }
    if ( (about < rockets_wanted()) && (0 == r->rocket_wait) && (!gates_ahead()) )
    {
        bool started = false;

        for ( i = 0; (i < ROCKETS) && (!started); i++ )
        {
            rocket_t * const k = &r->rockets[i];

            if ( !k->live )
            {
                k->live = true;
                k->warn = ROCKET_WARN;
                k->x = (float)GLASS_W;
                k->y = r->y + (float)((RUN_SIZE - ROCKET_H) / 2);
                started = true;
            }
        }
        r->rocket_wait = (int32_t)kode_random(80U, 150U) - (20 * (run_wave() - 1));
        if ( r->rocket_wait < 50 )
        {
            r->rocket_wait = 50;
        }
    }
}

/**
 * @brief Top of the power cell now: it bobs.
 * @return The row.
 */
static int32_t cell_top(void)
{
    return (int32_t)s_run.cell_y + (int32_t)s_bob[(s_game.frame / 4U) % (uint32_t)PRIZE_BOB];
}

/**
 * @brief Draw the power cell: a battery whose charge runs up.
 */
static void cell_draw(void)
{
    const int32_t x = (int32_t)s_run.cell_x;
    const int32_t y = cell_top();
    const int32_t lit = 1 + (int32_t)((s_game.frame / 6U) % 3U);
    int32_t i;

    mrect(x + 4, y, CELL_W - 8, 3, COL_PEARL);
    mrect(x, y + 3, CELL_W, CELL_H - 3, COL_PEARL);
    mrect(x + 2, y + 5, CELL_W - 4, CELL_H - 7, COL_NAVY);
    for ( i = 0; i < lit; i++ )
    {
        mrect(x + 3, (y + CELL_H) - (6 + (i * 4)), CELL_W - 6, 3, COL_LIME);
    }
}

/**
 * @brief Move the power cell a frame, and pick it up when the hero touches it.
 * @param pace Pixels a frame the tunnel runs.
 */
static void cell_step(float pace)
{
    run_t * const r = &s_run;

    if ( r->cell_live )
    {
        r->cell_x -= pace;
        if ( run_touches(r->cell_x - (float)CELL_REACH, r->cell_y - (float)CELL_REACH, (float)(CELL_W + (2 * CELL_REACH)),
                         (float)(CELL_H + (2 * CELL_REACH))) )
        {
            sparks_burst((int32_t)r->cell_x + (CELL_W / 2), (int32_t)r->cell_y + (CELL_H / 2), 16, 40U, COL_LIME);
            r->cell_live = false;
            r->cell_wait = (int32_t)kode_random(1U, 2U);
            r->cells++;
            s_game.score += POINTS_CELL * (uint32_t)s_game.round;
            buzz("click");
            led_flash(COL_LIME, 220U);
            if ( (0 == (r->cells % WAVE_CELLS)) && ((r->cells < RUN_CELLS) || (MODE_ARCADE == s_game.mode)) )
            {
                /* A wave is done: a breath, the sky turns, and then the city runs past faster. */
                r->to_slot = SLOT_FIRST;
                buzz("double");
                led_flash(COL_AQUA, 500U);
                sky_set(s_city[(r->cells / WAVE_CELLS) % RUN_WAVES]);
                lives_draw(COL_TOMATO, s_game.band[1]);
            }
            s_game.clip_top = 0;
            cellpips_draw();
            s_game.clip_top = FIELD_TOP;
            score_draw(COL_PEARL);
        }
        else if ( (r->cell_x + (float)CELL_W) < 0.0f )
        {
            /* Missed: another comes after the next gate. */
            r->cell_live = false;
            r->cell_wait = 1;
        }
        else
        {
            /* Still coming. */
        }
    }
}

/**
 * @brief Count the tunnel that ran past, and bring in the next gate or cell when its place comes.
 * @param pace Pixels a frame the tunnel runs.
 */
static void slots_step(float pace)
{
    run_t * const r = &s_run;

    r->to_slot -= pace;
    if ( r->to_slot <= 0.0f )
    {
        int32_t tighter = run_wave();

        if ( tighter > RUN_WAVES )
        {
            tighter = RUN_WAVES;
        }
        r->to_slot += SLOT_GAP - (SLOT_GAP_WAVE * (float)tighter);
        if ( (!r->cell_live) && (0 == r->cell_wait) )
        {
            r->cell_x = (float)(GLASS_W + 4);
            r->cell_y = (float)kode_random((uint32_t)(RUN_TOP + 24), (uint32_t)((RUN_FLOOR - CELL_H) - 28));
            r->cell_live = true;
        }
        else if ( r->hold )
        {
            /* A rocket has the tunnel: the gate waits a little. */
            r->to_slot = 40.0f;
            if ( r->cell_wait > 0 )
            {
                r->cell_wait--;
            }
        }
        else
        {
            bool started = false;
            int32_t i;

            for ( i = 0; (i < GATES) && (!started); i++ )
            {
                if ( !r->gates[i].live )
                {
                    gate_start(&r->gates[i]);
                    started = true;
                }
            }
            if ( r->cell_wait > 0 )
            {
                r->cell_wait--;
            }
        }
    }
}

/**
 * @brief Move the hero of level 4 a frame: up while the jet burns, down while it does not.
 */
static void run_move(void)
{
    run_t * const r = &s_run;

    r->thrust = any_held();
    r->vy += RUN_GRAVITY;
    if ( r->thrust )
    {
        r->vy -= RUN_LIFT;
    }
    if ( r->vy > RUN_VY_DOWN )
    {
        r->vy = RUN_VY_DOWN;
    }
    if ( r->vy < RUN_VY_UP )
    {
        r->vy = RUN_VY_UP;
    }
    r->y += r->vy;
    if ( r->y < (float)RUN_TOP )
    {
        r->y = (float)RUN_TOP;
        r->vy = 0.0f;
    }
    if ( r->y > (float)(RUN_FLOOR - RUN_SIZE) )
    {
        r->y = (float)(RUN_FLOOR - RUN_SIZE);
        r->vy = 0.0f;
    }
    if ( r->thrust )
    {
        if ( 0U == (s_game.frame % 2U) )
        {
            /* The jet leaves a trail. */
            spark_add((float)(RUN_X - 7), r->y + 46.0f, -1.5f - ((float)kode_random(0U, 10U) / 10.0f), 2.5f, 8, 3, COL_SUN);
            spark_add((float)(RUN_X - 4), r->y + 44.0f, -2.5f, 1.2f, 6, 2, COL_AQUA);
        }
    }
    else if ( (r->y >= (float)(RUN_FLOOR - RUN_SIZE)) && (0U == (s_game.frame % 5U)) )
    {
        /* Running on the floor kicks up dust. */
        spark_add((float)(RUN_X + 2), (float)(RUN_FLOOR - 4), -2.0f, -0.6f, 6, 2, COL_PINK);
    }
    else
    {
        /* Falling. */
    }
}

/**
 * @brief Paint the wall back under everything of level 4 that moves, but the lights.
 */
static void run_erase(void)
{
    const run_t * const r = &s_run;
    int32_t i;

    for ( i = 0; i < GATES; i++ )
    {
        const gate_t * const g = &r->gates[i];

        if ( g->live )
        {
            sky_erase((int32_t)g->x - 3, (int32_t)g->y - 3, g->w + 6, g->h + 6);
        }
    }
    for ( i = 0; i < ROCKETS; i++ )
    {
        if ( r->rockets[i].live )
        {
            rocket_erase(&r->rockets[i]);
        }
    }
    if ( r->cell_live )
    {
        sky_erase((int32_t)r->cell_x - 1, (int32_t)r->cell_y - 1, CELL_W + 2, CELL_H + 6);
    }
    sparks_erase();
    run_hero_erase(RUN_X, (int32_t)r->y, RUN_SCALE);
}

/**
 * @brief Draw a frame of level 4 over the lights, back to front.
 */
static void run_draw(void)
{
    const run_t * const r = &s_run;
    int32_t i;

    city_draw();
    road_draw();
    for ( i = 0; i < GATES; i++ )
    {
        if ( r->gates[i].live )
        {
            gate_draw(&r->gates[i]);
        }
    }
    if ( r->cell_live )
    {
        cell_draw();
    }
    for ( i = 0; i < ROCKETS; i++ )
    {
        if ( r->rockets[i].live )
        {
            rocket_draw(&r->rockets[i]);
        }
    }
    /* After a hit the hero flickers for as long as nothing can hit it. */
    if ( (0 == r->shield) || (0U == ((s_game.frame / 3U) % 2U)) )
    {
        run_hero_draw(RUN_X, (int32_t)r->y, RUN_SCALE, r->thrust);
    }
    sparks_draw();
}

/**
 * @brief Set level 4 up and draw its first frame.
 */
static void run_reset(void)
{
    run_t * const r = &s_run;
    int32_t i;

    lives_begin();
    s_game.daysun = false;
    s_game.clip_top = FIELD_TOP;
    r->y = (float)(RUN_FLOOR - RUN_SIZE);
    r->vy = 0.0f;
    r->cell_live = false;
    r->cell_wait = 2;
    r->cells = 0;
    r->shield = 0;
    r->rocket_wait = 90;
    r->to_slot = SLOT_FIRST;
    r->ticks = 0.0f;
    r->lanes = 0.0f;
    r->thrust = false;
    r->hold = false;
    for ( i = 0; i < GATES; i++ )
    {
        r->gates[i].live = false;
    }
    for ( i = 0; i < ROCKETS; i++ )
    {
        r->rockets[i].live = false;
    }
    for ( i = 0; i < LIGHTS; i++ )
    {
        light_place(&r->lights[i], true);
    }
    {
        float x = -10.0f;

        for ( i = 0; i < CITY_FAR; i++ )
        {
            x = tower_place(&r->far[i], false, x);
        }
        x = 20.0f;
        for ( i = 0; i < CITY_NEAR; i++ )
        {
            x = tower_place(&r->near[i], true, x);
        }
    }
    sparks_reset();
    led_dark();

    sky_set(s_city[0]);
    s_game.clip_top = 0;
    cellpips_draw();
    s_game.clip_top = FIELD_TOP;
    lives_draw(COL_TOMATO, s_game.band[1]);
    score_draw(COL_PEARL);
    run_draw();
}

/**
 * @brief Play level 4 until every power cell is picked up or the lives run out.
 * @return true when the last cell was picked up.
 */
static bool run_play(void)
{
    run_t * const r = &s_run;

    snd_music(&s_trk_jet);
    run_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && ((r->cells < RUN_CELLS) || (MODE_ARCADE == s_game.mode)) )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const float pace = run_pace();

        if ( (MODE_ARCADE == s_game.mode) && (0U == (s_game.frame % 20U)) )
        {
            /* From the menu the way flown counts too. */
            s_game.score++;
            score_draw(COL_PEARL);
        }

        exit_if_asked();
        run_erase();
        skyline_step(r->far, CITY_FAR, false, pace * 0.12f);
        skyline_step(r->near, CITY_NEAR, true, pace * 0.34f);
        lights_step(pace);
        sparks_move();
        r->ticks += pace;
        if ( r->ticks >= (float)TICK_PITCH )
        {
            r->ticks -= (float)TICK_PITCH;
        }
        r->lanes += pace * 1.7f;
        if ( r->lanes >= (float)LANE_PITCH )
        {
            r->lanes -= (float)LANE_PITCH;
        }
        run_move();
        if ( r->shield > 0 )
        {
            r->shield--;
        }
        slots_step(pace);
        gates_step(pace);
        rockets_step(pace);
        cell_step(pace);
        run_draw();
        led_service();
        frame_end(frame_start);
    }
    if ( (r->cells >= RUN_CELLS) && (s_game.lives > 0) )
    {
        s_game.score += POINTS_RUN * (uint32_t)s_game.round;
        buzz("success");
        hold(500U);
    }
    led_dark();
    return ((r->cells >= RUN_CELLS) && (s_game.lives > 0));
}

/* ---- Level 5, Ice Climb ---- */

/**
 * @brief Draw a square picture turned by quarter turns, in its own colours.
 * @param shape   The picture; as wide as it is high.
 * @param x       Left edge.
 * @param y       Top.
 * @param scale   Pixels of glass to one of the picture's.
 * @param quarter Quarter turns clockwise, 0 to 3.
 */
static void draw_px_turned(const px_shape_t *shape, int32_t x, int32_t y, int32_t scale, int32_t quarter)
{
    const int32_t side = (int32_t)shape->w;
    uint32_t i;

    for ( i = 0U; i < (uint32_t)shape->n; i++ )
    {
        const px_rect_t * const r = &shape->r[i];
        int32_t rx = (int32_t)r->x;
        int32_t ry = (int32_t)r->y;
        int32_t rw = (int32_t)r->w;
        int32_t rh = (int32_t)r->h;

        if ( 1 == quarter )
        {
            rx = side - ((int32_t)r->y + (int32_t)r->h);
            ry = (int32_t)r->x;
            rw = (int32_t)r->h;
            rh = (int32_t)r->w;
        }
        else if ( 2 == quarter )
        {
            rx = side - ((int32_t)r->x + (int32_t)r->w);
            ry = side - ((int32_t)r->y + (int32_t)r->h);
        }
        else if ( 3 == quarter )
        {
            rx = (int32_t)r->y;
            ry = side - ((int32_t)r->x + (int32_t)r->w);
            rw = (int32_t)r->h;
            rh = (int32_t)r->w;
        }
        else
        {
            /* Upright. */
        }
        mrect(x + (rx * scale), y + (ry * scale), rw * scale, rh * scale, s_art_palette[r->c]);
    }
}

/**
 * @brief The top floor: the story's tower has one, the tower from the menu goes on and on.
 * @return The floor.
 */
static int32_t climb_top(void)
{
    int32_t top = CLIMB_FLOORS;

    if ( MODE_ARCADE == s_game.mode )
    {
        top = 100000;
    }
    return top;
}

/**
 * @brief The zone being climbed.
 * @return 0 to CLIMB_ZONES - 1; from the menu it goes on to CLIMB_ZONES + 3, each zone faster.
 */
static int32_t climb_zone(void)
{
    int32_t zone = s_climb.best / ZONE_FLOORS;
    int32_t most = CLIMB_ZONES - 1;

    if ( MODE_ARCADE == s_game.mode )
    {
        most = CLIMB_ZONES + 3;
    }
    if ( zone > most )
    {
        zone = most;
    }
    return zone;
}

/**
 * @brief The row of the glass a height of the tower is at now.
 * @param h The height, in pixels above the ground floor.
 * @return The row.
 */
static int32_t climb_y(float h)
{
    return CLIMB_BASE - (int32_t)(h - s_climb.cam);
}

/**
 * @brief Make a ledge for a floor: narrower the higher the zone, and never too far from the one below.
 * @param l     The ledge.
 * @param floor Its floor.
 * @param below Middle of the ledge of the floor below.
 * @return Middle of the new ledge.
 */
static int32_t ledge_make(ledge_t *l, int32_t floor, int32_t below)
{
    const int32_t field = CLIMB_RIGHT - CLIMB_LEFT;
    int32_t zone = floor / ZONE_FLOORS;

    if ( zone > (CLIMB_ZONES - 1) )
    {
        zone = CLIMB_ZONES - 1;
    }
    l->floor = floor;
    if ( (0 == (floor % ZONE_FLOORS)) || (floor >= climb_top()) )
    {
        /* The ground, the first floor of a zone and the top run from wall to wall. */
        l->x = CLIMB_LEFT;
        l->w = field;
    }
    else
    {
        int32_t lo;
        int32_t hi;

        l->w = (int32_t)kode_random((uint32_t)(120 - (22 * zone)), (uint32_t)(160 - (25 * zone)));
        if ( (MODE_ARCADE == s_game.mode) && (floor >= (CLIMB_ZONES * ZONE_FLOORS)) )
        {
            /* High up the ledges are as short as they get. */
            l->w = (int32_t)kode_random(60U, 96U);
        }
        lo = (below - LEDGE_REACH) - (l->w / 2);
        hi = (below + LEDGE_REACH) - (l->w / 2);
        if ( lo < CLIMB_LEFT )
        {
            lo = CLIMB_LEFT;
        }
        if ( hi > (CLIMB_RIGHT - l->w) )
        {
            hi = CLIMB_RIGHT - l->w;
        }
        if ( hi < lo )
        {
            hi = lo;
        }
        l->x = (int32_t)kode_random((uint32_t)lo, (uint32_t)hi);
    }
    return l->x + (l->w / 2);
}

/**
 * @brief Build the floors that are about to come into view, in the places of the ones that sank out of it.
 */
static void climb_fill(void)
{
    climb_t * const c = &s_climb;
    bool more = true;

    while ( more && (c->top_floor < climb_top())
            && (climb_y((float)((c->top_floor + 1) * FLOOR_GAP)) > (FIELD_TOP - (2 * FLOOR_GAP))) )
    {
        int32_t i;

        more = false;
        for ( i = 0; (i < LEDGES) && (!more); i++ )
        {
            ledge_t * const l = &c->ledges[i];

            if ( (l->floor < 0) || (climb_y((float)(l->floor * FLOOR_GAP)) > (GLASS_H + 40)) )
            {
                c->top_floor++;
                c->top_mid = ledge_make(l, c->top_floor, c->top_mid);
                more = true;
            }
        }
    }
}

/**
 * @brief Paint the wall back where a ledge is.
 * @param l The ledge.
 */
static void ledge_erase(const ledge_t *l)
{
    const int32_t y = climb_y((float)(l->floor * FLOOR_GAP));

    sky_erase(l->x, y, l->w, LEDGE_H + ICICLE_H);
    if ( l->floor >= climb_top() )
    {
        sky_erase((GLASS_W / 2) - 2, y - FLAG_H, 26, FLAG_H);
    }
}

/**
 * @brief Draw a ledge of ice with its icicles; the top one is gold and carries a flag.
 * @param l The ledge.
 */
static void ledge_draw(const ledge_t *l)
{
    static const kode_color_t ice[CLIMB_ZONES] = { COL_SKYBLUE, COL_AQUA, COL_VIOLET };
    const int32_t y = climb_y((float)(l->floor * FLOOR_GAP));
    const int32_t zone = (l->floor / ZONE_FLOORS) % CLIMB_ZONES;
    kode_color_t body = ice[zone];

    if ( l->floor >= climb_top() )
    {
        body = COL_SUN;
    }
    if ( (y < GLASS_H) && ((y + LEDGE_H + ICICLE_H) > FIELD_TOP) )
    {
        mrect(l->x, y, l->w, 3, KODE_WHITE);
        mrect(l->x, y + 3, l->w, LEDGE_H - 3, body);
        mrect(l->x + 8, y + LEDGE_H, 4, ICICLE_H, body);
        mrect(l->x + (l->w / 2), y + LEDGE_H, 4, ICICLE_H - 3, body);
        mrect((l->x + l->w) - 14, y + LEDGE_H, 4, ICICLE_H - 1, body);
        if ( l->floor >= climb_top() )
        {
            mrect(GLASS_W / 2, y - FLAG_H, 3, FLAG_H, COL_PEARL);
            mrect((GLASS_W / 2) + 3, y - FLAG_H, 20, 12, COL_PINK);
            mrect((GLASS_W / 2) + 3, (y - FLAG_H) + 12, 12, 3, COL_PINK);
        }
    }
}

/**
 * @brief Draw the tower's two walls, their courses of stone sinking as the hero climbs.
 */
static void walls_draw(void)
{
    const int32_t shift = (int32_t)s_climb.cam % WALL_COURSE;
    int32_t y;

    rect(0, FIELD_TOP, CLIMB_WALL, GLASS_H - FIELD_TOP, COL_WALL);
    rect(CLIMB_RIGHT, FIELD_TOP, CLIMB_WALL, GLASS_H - FIELD_TOP, COL_WALL);
    for ( y = FIELD_TOP + shift; y < GLASS_H; y += WALL_COURSE )
    {
        rect(0, y, CLIMB_WALL, 2, COL_MORTAR);
        rect(CLIMB_RIGHT, y, CLIMB_WALL, 2, COL_MORTAR);
    }
    rect(CLIMB_WALL - 2, FIELD_TOP, 2, GLASS_H - FIELD_TOP, COL_MORTAR);
    rect(CLIMB_RIGHT, FIELD_TOP, 2, GLASS_H - FIELD_TOP, COL_MORTAR);
}

/**
 * @brief Put a snowflake at the top, or anywhere down the tower.
 * @param f     The flake.
 * @param first true for anywhere.
 */
static void flake_place(flake_t *f, bool first)
{
    f->x = (float)kode_random((uint32_t)(CLIMB_LEFT + 2), (uint32_t)(CLIMB_RIGHT - 6));
    f->layer = (uint8_t)kode_random(0U, 2U);
    f->y = (float)FIELD_TOP;
    if ( first )
    {
        f->y = (float)kode_random((uint32_t)FIELD_TOP, (uint32_t)(GLASS_H - 4));
    }
}

/**
 * @brief Paint the wall back where the snow is, let it fall and draw it.
 * @param sink Pixels the tower sank this frame.
 */
static void snow_step(float sink)
{
    static const kode_color_t colors[3] = { 0x6F9FD0U, 0xB9D6F2U, KODE_WHITE };
    int32_t i;

    for ( i = 0; i < SNOW; i++ )
    {
        flake_t * const f = &s_climb.snow[i];
        const int32_t side = 2 + (int32_t)f->layer;

        sky_erase((int32_t)f->x, (int32_t)f->y, side, side);
        f->y += 0.6f + (0.5f * (float)f->layer) + (sink * 0.5f);
        f->x += ((float)((s_game.frame / 16U) % 2U) - 0.5f) * 0.6f;
        if ( f->y > (float)GLASS_H )
        {
            flake_place(f, false);
        }
        mrect((int32_t)f->x, (int32_t)f->y, side, side, colors[f->layer]);
    }
}

/**
 * @brief Read the player: which way to run, and whether to jump.
 * @param side Set to -1, 0 or +1: left, neither, or right.
 * @return true while a jump is asked for.
 */
static bool climb_read(int32_t *side)
{
    const kode_buttons_t pad = kode_button_read_all();
    const climb_t * const c = &s_climb;
    bool jump = false;
    int16_t touch_x = 0;
    int16_t touch_y = 0;

    *side = 0;
    if ( pad.left )
    {
        *side = -1;
    }
    if ( pad.right )
    {
        *side = 1;
    }
    if ( pad.up || pad.top )
    {
        jump = true;
    }
    /* A finger on the glass: the hero runs towards it, and jumps when it is above the hero. */
    if ( kode_touch_read(&touch_x, &touch_y) )
    {
        const float middle = c->x + ((float)HERO_SIZE / 2.0f);

        if ( (float)touch_x < (middle - 22.0f) )
        {
            *side = -1;
        }
        if ( (float)touch_x > (middle + 22.0f) )
        {
            *side = 1;
        }
        if ( (int32_t)touch_y < (climb_y(c->h) - (HERO_SIZE + 20)) )
        {
            jump = true;
        }
    }
    return jump;
}

/**
 * @brief A combo is over: its floors, squared, are added to the score if there were enough of them.
 */
static void combo_end(void)
{
    climb_t * const c = &s_climb;

    if ( c->combo >= COMBO_MIN )
    {
        s_game.score += ((uint32_t)c->combo * (uint32_t)c->combo) * (uint32_t)s_game.round;
        sparks_burst((int32_t)c->x + (HERO_SIZE / 2), climb_y(c->h) - HERO_SIZE, 18, 46U, COL_SUN);
        buzz("success");
        led_flash(COL_SUN, 400U);
        score_draw(COL_PEARL);
    }
    c->combo = 0;
    c->combo_left = 0;
}

/**
 * @brief Draw the combo's clock on the left wall: a bar that runs down while the combo lasts.
 */
static void combo_draw(void)
{
    const climb_t * const c = &s_climb;
    const int32_t lit = (COMBO_BAR_H * c->combo_left) / COMBO_FRAMES;

    if ( c->combo_left > 0 )
    {
        rect(6, COMBO_BAR_Y, 10, COMBO_BAR_H - lit, COL_NAVY);
        rect(6, COMBO_BAR_Y + (COMBO_BAR_H - lit), 10, lit, COL_SUN);
    }
}

/**
 * @brief The hero came down on a ledge: stand on it, and count the floors gained.
 * @param slot The ledge's place among the ledges.
 */
static void climb_land(int32_t slot)
{
    climb_t * const c = &s_climb;
    const ledge_t * const l = &c->ledges[slot];
    const int32_t gained = l->floor - c->best;

    c->h = (float)(l->floor * FLOOR_GAP);
    c->vy = 0.0f;
    c->on = slot;
    c->spin = false;
    spark_add(c->x + 4.0f, (float)(climb_y(c->h) - 4), -1.6f, -0.8f, 6, 2, KODE_WHITE);
    spark_add(c->x + 26.0f, (float)(climb_y(c->h) - 4), 1.6f, -0.8f, 6, 2, KODE_WHITE);
    if ( gained > 0 )
    {
        const int32_t lit_was = c->best / CLIMB_PIP_FLOORS;
        const int32_t zone_was = climb_zone();

        c->best = l->floor;
        s_game.score += (POINTS_FLOOR * (uint32_t)gained) * (uint32_t)s_game.round;
        if ( gained >= 2 )
        {
            /* More than one floor in a jump: the combo grows, and its clock starts again. */
            c->combo += gained;
            c->combo_left = COMBO_FRAMES;
            s_game.score += (POINTS_COMBO * (uint32_t)(gained - 1)) * (uint32_t)s_game.round;
            sparks_burst((int32_t)c->x + (HERO_SIZE / 2), climb_y(c->h) - (HERO_SIZE / 2), 10 + (2 * gained), 40U, COL_AQUA);
            buzz("double");
            led_flash(COL_AQUA, 260U);
        }
        else
        {
            /* One floor at a time ends a combo. */
            combo_end();
            buzz("tick");
        }
        if ( climb_zone() != zone_was )
        {
            /* A new zone: the tower sinks faster from here. */
            sfx(SFX_WIN);
            led_flash(COL_PINK, 500U);
        }
        if ( (c->best / CLIMB_PIP_FLOORS) != lit_was )
        {
            s_game.clip_top = 0;
            pips_row_draw((c->best % CLIMB_FLOORS) / CLIMB_PIP_FLOORS, (c->best % CLIMB_FLOORS) / ZONE_FLOORS, COL_AQUA);
            s_game.clip_top = FIELD_TOP;
            led_flash(COL_SKYBLUE, 200U);
        }
        score_draw(COL_PEARL);
    }
}

/**
 * @brief Move the hero of level 5 a frame: run on the ice, jump higher the faster it runs, bounce off the walls.
 */
static void climb_move(void)
{
    climb_t * const c = &s_climb;
    int32_t side = 0;
    const bool jump = climb_read(&side);
    float speed;
    float middle;

    if ( 0 != side )
    {
        c->vx += (float)side * CLIMB_ACCEL;
    }
    else if ( c->on >= 0 )
    {
        /* Ice: the hero slides on for a while. */
        c->vx *= CLIMB_SLIDE;
    }
    else
    {
        c->vx *= 0.985f;
    }
    if ( c->vx > CLIMB_VX_MAX )
    {
        c->vx = CLIMB_VX_MAX;
    }
    if ( c->vx < -CLIMB_VX_MAX )
    {
        c->vx = -CLIMB_VX_MAX;
    }
    c->x += c->vx;
    if ( c->x < (float)CLIMB_LEFT )
    {
        c->x = (float)CLIMB_LEFT;
        c->vx = -c->vx * CLIMB_BOUNCE;
    }
    if ( c->x > (float)(CLIMB_RIGHT - HERO_SIZE) )
    {
        c->x = (float)(CLIMB_RIGHT - HERO_SIZE);
        c->vx = -c->vx * CLIMB_BOUNCE;
    }
    middle = c->x + ((float)HERO_SIZE / 2.0f);
    speed = c->vx;
    if ( speed < 0.0f )
    {
        speed = -speed;
    }

    if ( c->on >= 0 )
    {
        const ledge_t * const l = &c->ledges[c->on];

        if ( (middle < (float)(l->x - LEDGE_SLACK)) || (middle > (float)(l->x + l->w + LEDGE_SLACK)) )
        {
            /* Ran off the end. */
            c->on = -1;
        }
        else if ( jump )
        {
            /* The faster the run, the higher the jump; a fast one turns the hero over in the air. */
            c->vy = CLIMB_JUMP + (CLIMB_JUMP_RUN * speed);
            c->on = -1;
            c->air = 0;
            c->spin = (speed >= CLIMB_SPIN);
            sfx(SFX_JUMP);
        }
        else
        {
            /* Standing, or sliding. */
        }
    }
    if ( c->on < 0 )
    {
        const float was = c->h;

        c->vy -= CLIMB_GRAVITY;
        if ( c->vy < -CLIMB_VY_MAX )
        {
            c->vy = -CLIMB_VY_MAX;
        }
        c->h += c->vy;
        c->air++;
        if ( c->vy < 0.0f )
        {
            bool landed = false;
            int32_t i;

            /* Falling: a ledge the feet passed through this frame catches the hero. */
            for ( i = 0; (i < LEDGES) && (!landed); i++ )
            {
                const ledge_t * const l = &c->ledges[i];
                const float top = (float)(l->floor * FLOOR_GAP);

                if ( (l->floor >= 0) && (was >= top) && (c->h <= top) && (middle >= (float)(l->x - LEDGE_SLACK))
                     && (middle <= (float)(l->x + l->w + LEDGE_SLACK)) )
                {
                    climb_land(i);
                    landed = true;
                }
            }
        }
    }
}

/**
 * @brief Let the tower sink: as far as the hero climbed past the line, and on by itself once the climb is under way.
 * @return Pixels it sank this frame.
 */
static float climb_sink(void)
{
    climb_t * const c = &s_climb;
    const float was = c->cam;
    const int32_t head = climb_y(c->h) - HERO_SIZE;

    if ( head < CLIMB_LINE )
    {
        c->cam += (float)(CLIMB_LINE - head);
    }
    if ( c->wait > 0 )
    {
        c->wait--;
    }
    else if ( c->best >= CLIMB_FREE_FLOORS )
    {
        c->cam += CLIMB_PACE + (CLIMB_PACE_ZONE * (float)climb_zone()) + (CLIMB_PACE_ROUND * (float)(s_game.round - 1));
    }
    else
    {
        /* The first floors are climbed at the player's own pace. */
    }
    return c->cam - was;
}

/**
 * @brief The hero fell out of the bottom: a life less, and back onto the lowest ledge still well in view.
 */
static void climb_fell(void)
{
    climb_t * const c = &s_climb;
    int32_t slot = -1;
    int32_t lowest = 0;
    int32_t i;

    s_game.lives--;
    buzz("error");
    led_flash(KODE_RED, 300U);
    lives_draw(COL_TOMATO, s_ice[1]);
    for ( i = 0; i < LEDGES; i++ )
    {
        const ledge_t * const l = &c->ledges[i];
        const int32_t y = climb_y((float)(l->floor * FLOOR_GAP));

        if ( (l->floor >= 0) && (y <= (GLASS_H - 90)) && (y > lowest) )
        {
            lowest = y;
            slot = i;
        }
    }
    if ( slot >= 0 )
    {
        const ledge_t * const l = &c->ledges[slot];

        c->x = (float)((l->x + (l->w / 2)) - (HERO_SIZE / 2));
        c->h = (float)(l->floor * FLOOR_GAP);
        c->on = slot;
    }
    c->vx = 0.0f;
    c->vy = 0.0f;
    c->spin = false;
    c->combo = 0;
    c->combo_left = 0;
    c->shield = SHIELD_FRAMES;
    c->wait = CLIMB_REST;
}

/**
 * @brief Paint the wall back under everything of level 5 that moves, but the snow.
 */
static void climb_erase(void)
{
    const climb_t * const c = &s_climb;
    int32_t i;

    for ( i = 0; i < LEDGES; i++ )
    {
        if ( c->ledges[i].floor >= 0 )
        {
            ledge_erase(&c->ledges[i]);
        }
    }
    sparks_erase();
    sky_erase((int32_t)c->x - 1, (climb_y(c->h) - HERO_SIZE) - 1, HERO_SIZE + 2, HERO_SIZE + 2);
}

/**
 * @brief Draw a frame of level 5 over the snow, back to front.
 */
static void climb_draw(void)
{
    const climb_t * const c = &s_climb;
    int32_t i;

    walls_draw();
    combo_draw();
    for ( i = 0; i < LEDGES; i++ )
    {
        if ( c->ledges[i].floor >= 0 )
        {
            ledge_draw(&c->ledges[i]);
        }
    }
    /* After a fall the hero flickers for a moment. */
    if ( (0 == c->shield) || (0U == ((s_game.frame / 3U) % 2U)) )
    {
        int32_t quarter = 0;

        if ( c->spin && (c->on < 0) )
        {
            quarter = (c->air / 3) % 4;
            if ( c->vx < 0.0f )
            {
                quarter = (4 - quarter) % 4;
            }
        }
        draw_px_turned(&s_spr_owl_beanie, (int32_t)c->x, climb_y(c->h) - HERO_SIZE, HERO_SCALE, quarter);
    }
    sparks_draw();
}

/**
 * @brief Set level 5 up and draw its first frame.
 */
static void climb_reset(void)
{
    climb_t * const c = &s_climb;
    int32_t i;

    lives_begin();
    s_game.daysun = false;
    s_game.clip_top = FIELD_TOP;
    c->cam = 0.0f;
    c->x = (float)((GLASS_W - HERO_SIZE) / 2);
    c->h = 0.0f;
    c->vx = 0.0f;
    c->vy = 0.0f;
    c->on = 0;
    c->air = 0;
    c->spin = false;
    c->combo = 0;
    c->combo_left = 0;
    c->best = 0;
    c->shield = 0;
    c->wait = 0;
    c->top_floor = 0;
    for ( i = 0; i < LEDGES; i++ )
    {
        c->ledges[i].floor = -1;
    }
    c->top_mid = ledge_make(&c->ledges[0], 0, GLASS_W / 2);
    climb_fill();
    for ( i = 0; i < SNOW; i++ )
    {
        flake_place(&c->snow[i], true);
    }
    sparks_reset();
    led_dark();

    sky_set(s_ice);
    s_game.clip_top = 0;
    pips_row_draw(0, 0, COL_AQUA);
    s_game.clip_top = FIELD_TOP;
    lives_draw(COL_TOMATO, s_ice[1]);
    score_draw(COL_PEARL);
    climb_draw();
}

/**
 * @brief Play level 5 until the top floor is reached or the lives run out.
 * @return true when the hero stands on the top floor.
 */
static bool climb_play(void)
{
    climb_t * const c = &s_climb;

    snd_music(&s_trk_tower);
    climb_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && (c->best < climb_top()) )
    {
        const uint32_t frame_start = kode_uptime_ms();
        float sank;

        exit_if_asked();
        climb_erase();
        sparks_move();
        climb_move();
        sank = climb_sink();
        climb_fill();
        snow_step(sank);
        if ( c->shield > 0 )
        {
            c->shield--;
        }
        if ( c->combo_left > 0 )
        {
            c->combo_left--;
            if ( 0 == c->combo_left )
            {
                combo_end();
            }
        }
        if ( (climb_y(c->h) - HERO_SIZE) > GLASS_H )
        {
            climb_fell();
        }
        climb_draw();
        led_service();
        frame_end(frame_start);
    }
    if ( c->best >= climb_top() )
    {
        s_game.score += POINTS_CLIMB * (uint32_t)s_game.round;
        sparks_burst((int32_t)c->x + (HERO_SIZE / 2), climb_y(c->h) - HERO_SIZE, 20, 44U, COL_SUN);
        buzz("success");
        hold(500U);
    }
    led_dark();
    return (c->best >= climb_top());
}

/* ---- Level 6, Owl Breaker ---- */

/**
 * @brief Left edge of a column of bricks.
 * @param col The column, 0 to BRK_COLS - 1.
 * @return The column of the glass.
 */
static int32_t brick_x(int32_t col)
{
    return BRK_LEFT + (col * (BRICK_W + BRICK_GAP));
}

/**
 * @brief Top of a row of bricks.
 * @param row The row, 0 to BRK_ROWS - 1.
 * @return The row of the glass.
 */
static int32_t brick_y(int32_t row)
{
    return BRK_TOP + (row * (BRICK_H + BRICK_GAP));
}

/**
 * @brief Build the wall of a stage: one of the patterns in turn, its top rows harder from the second stage on.
 */
static void bricks_make(void)
{
    /* Each pattern: its rows from the top, a bit a brick, the leftmost brick the highest bit. */
    static const uint8_t patterns[BRK_PATTERNS][BRK_ROWS] = {
        { 0x7EU, 0xFFU, 0x7EU, 0x00U, 0x00U, 0x00U, 0x00U },
        { 0xAAU, 0x55U, 0xAAU, 0x55U, 0xAAU, 0x55U, 0x00U },
        { 0x18U, 0x3CU, 0x7EU, 0xFFU, 0x7EU, 0x3CU, 0x18U },
        { 0xDBU, 0xDBU, 0xDBU, 0xDBU, 0xDBU, 0xDBU, 0x00U },
        { 0xFFU, 0x81U, 0xBDU, 0xA5U, 0xBDU, 0x81U, 0xFFU }
    };
    const uint8_t * const rows = patterns[(uint32_t)(s_game.round - 1) % (uint32_t)BRK_PATTERNS];
    int32_t row;
    int32_t col;

    s_brk.left = 0;
    for ( row = 0; row < BRK_ROWS; row++ )
    {
        for ( col = 0; col < BRK_COLS; col++ )
        {
            uint8_t kind = BRICK_NONE;

            if ( 0U != ((uint32_t)rows[row] & (0x80U >> (uint32_t)col)) )
            {
                kind = BRICK_ONE;
                if ( (s_game.round >= 2) && (row < (s_game.round - 1)) && (row < 3) )
                {
                    kind = BRICK_TWO;
                }
                s_brk.left++;
            }
            s_brk.bricks[row][col] = kind;
        }
    }
}

/**
 * @brief Draw a brick, or the wall's ground where there is none.
 * @param row Its row.
 * @param col Its column.
 */
static void brick_draw(int32_t row, int32_t col)
{
    const uint8_t kind = s_brk.bricks[row][col];
    const int32_t x = brick_x(col);
    const int32_t y = brick_y(row);

    if ( BRICK_NONE != kind )
    {
        const kode_color_t color = s_word_colors[(uint32_t)row % (uint32_t)WORD_LEN];

        mrect(x, y, BRICK_W, BRICK_H, color);
        mrect(x, y, BRICK_W, 3, KODE_WHITE);
        mrect(x, (y + BRICK_H) - 3, BRICK_W, 3, color_mix(color, COL_BLACK, 3, 8));
        if ( BRICK_TWO == kind )
        {
            /* A harder brick wears a plate. */
            mrect(x + 6, y + 5, BRICK_W - 12, BRICK_H - 10, COL_PEARL);
            mrect(x + 9, y + 7, BRICK_W - 18, BRICK_H - 14, COL_GREY);
        }
    }
}

/**
 * @brief Whether a point is inside a brick; if it is, the brick takes the hit.
 * @param px The point's column.
 * @param py The point's row.
 * @return true when a brick was hit.
 */
static bool brick_hit(float px, float py)
{
    const int32_t x = (int32_t)px - BRK_LEFT;
    const int32_t y = (int32_t)py - BRK_TOP;
    bool hit = false;

    if ( (x >= 0) && (y >= 0) )
    {
        const int32_t col = x / (BRICK_W + BRICK_GAP);
        const int32_t row = y / (BRICK_H + BRICK_GAP);

        if ( (col < BRK_COLS) && (row < BRK_ROWS) && ((x % (BRICK_W + BRICK_GAP)) < BRICK_W)
             && ((y % (BRICK_H + BRICK_GAP)) < BRICK_H) && (BRICK_NONE != s_brk.bricks[row][col]) )
        {
            const int32_t bx = brick_x(col);
            const int32_t by = brick_y(row);

            hit = true;
            if ( BRICK_TWO == s_brk.bricks[row][col] )
            {
                s_brk.bricks[row][col] = BRICK_ONE;
                s_game.score += POINTS_BRICK * (uint32_t)s_game.round;
                sfx(SFX_BOUNCE);
            }
            else
            {
                s_brk.bricks[row][col] = BRICK_NONE;
                s_brk.left--;
                s_game.score += POINTS_BRICK * (uint32_t)s_game.round;
                sky_erase(bx, by, BRICK_W, BRICK_H);
                sparks_burst(bx + (BRICK_W / 2), by + (BRICK_H / 2), 8, 30U, s_word_colors[(uint32_t)row % (uint32_t)WORD_LEN]);
                sfx(SFX_BRICK);
                (void)kode_haptic_play("tick");
                led_flash(s_word_colors[(uint32_t)row % (uint32_t)WORD_LEN], 120U);
                if ( (!s_brk.gift_live) && (0U == kode_random(0U, 5U)) )
                {
                    /* Now and then a brick lets a gift fall. */
                    s_brk.gift_live = true;
                    s_brk.gift_wide = (0U == kode_random(0U, 1U));
                    s_brk.gift_x = (float)(bx + ((BRICK_W - GIFT_SIZE) / 2));
                    s_brk.gift_y = (float)by;
                }
            }
            score_draw(COL_PEARL);
        }
    }
    return hit;
}

/**
 * @brief How fast the ball flies now.
 * @return Pixels a frame.
 */
static float ball_speed(void)
{
    float speed = BALL_SPEED + (BALL_SPEED_ROUND * (float)(s_game.round - 1));

    if ( speed > BALL_SPEED_MAX )
    {
        speed = BALL_SPEED_MAX;
    }
    if ( s_brk.slow > 0 )
    {
        speed *= 0.7f;
    }
    return speed;
}

/**
 * @brief Width of the plank now.
 * @return Pixels.
 */
static int32_t plank_w(void)
{
    int32_t w = PLANK_W;

    if ( s_brk.wide > 0 )
    {
        w = PLANK_WIDE;
    }
    return w;
}

/**
 * @brief Send the ball off the plank: where it struck decides its way.
 */
static void ball_off_plank(void)
{
    const float speed = ball_speed();
    const float half = (float)plank_w() / 2.0f;
    float offset = ((s_brk.ball_x + ((float)BALL_SIZE / 2.0f)) - (s_brk.plank_x + half)) / half;

    if ( offset > 1.0f )
    {
        offset = 1.0f;
    }
    if ( offset < -1.0f )
    {
        offset = -1.0f;
    }
    s_brk.ball_vx = speed * 0.85f * offset;
    s_brk.ball_vy = -speed * (1.0f - (0.35f * offset * offset));
}

/**
 * @brief Move the plank: with the pad, or under a finger.
 */
static void plank_move(void)
{
    const kode_buttons_t pad = kode_button_read_all();
    const float most = (float)(BRK_RIGHT - plank_w());
    int16_t touch_x = 0;
    int16_t touch_y = 0;

    if ( pad.left )
    {
        s_brk.plank_x -= PLANK_SPEED;
    }
    if ( pad.right )
    {
        s_brk.plank_x += PLANK_SPEED;
    }
    if ( kode_touch_read(&touch_x, &touch_y) )
    {
        float dx = ((float)touch_x - ((float)plank_w() / 2.0f)) - s_brk.plank_x;

        if ( dx > (2.0f * PLANK_SPEED) )
        {
            dx = 2.0f * PLANK_SPEED;
        }
        if ( dx < (-2.0f * PLANK_SPEED) )
        {
            dx = -2.0f * PLANK_SPEED;
        }
        s_brk.plank_x += dx;
        s_brk.held = false;
    }
    if ( pad.up || pad.top )
    {
        s_brk.held = false;
    }
    if ( s_brk.plank_x < (float)BRK_LEFT )
    {
        s_brk.plank_x = (float)BRK_LEFT;
    }
    if ( s_brk.plank_x > most )
    {
        s_brk.plank_x = most;
    }
}

/**
 * @brief Move the ball a frame: off the walls, the bricks and the plank; past the plank it is lost.
 */
static void ball_move(void)
{
    if ( s_brk.held )
    {
        /* Waiting on the plank for the first press. */
        s_brk.ball_x = s_brk.plank_x + (((float)plank_w() - (float)BALL_SIZE) / 2.0f);
        s_brk.ball_y = (float)(PLANK_Y - BALL_SIZE);
        s_brk.ball_vx = 0.0f;
        s_brk.ball_vy = 0.0f;
    }
    else
    {
        const float side = (float)BALL_SIZE;

        if ( (s_brk.ball_vy < 0.01f) && (s_brk.ball_vy > -0.01f) )
        {
            /* Let go: straight up, a little to one side. */
            s_brk.ball_vx = ball_speed() * 0.3f;
            s_brk.ball_vy = -ball_speed() * 0.95f;
            sfx(SFX_JUMP);
        }
        s_brk.ball_x += s_brk.ball_vx;
        if ( s_brk.ball_x < (float)BRK_LEFT )
        {
            s_brk.ball_x = (float)BRK_LEFT;
            s_brk.ball_vx = -s_brk.ball_vx;
            sfx(SFX_BOUNCE);
        }
        if ( s_brk.ball_x > ((float)BRK_RIGHT - side) )
        {
            s_brk.ball_x = (float)BRK_RIGHT - side;
            s_brk.ball_vx = -s_brk.ball_vx;
            sfx(SFX_BOUNCE);
        }
        if ( brick_hit(s_brk.ball_x, s_brk.ball_y + (side / 2.0f)) || brick_hit(s_brk.ball_x + side, s_brk.ball_y + (side / 2.0f)) )
        {
            s_brk.ball_x -= s_brk.ball_vx;
            s_brk.ball_vx = -s_brk.ball_vx;
        }
        s_brk.ball_y += s_brk.ball_vy;
        if ( s_brk.ball_y < (float)FIELD_TOP )
        {
            s_brk.ball_y = (float)FIELD_TOP;
            s_brk.ball_vy = -s_brk.ball_vy;
            sfx(SFX_BOUNCE);
        }
        if ( brick_hit(s_brk.ball_x + (side / 2.0f), s_brk.ball_y) || brick_hit(s_brk.ball_x + (side / 2.0f), s_brk.ball_y + side) )
        {
            s_brk.ball_y -= s_brk.ball_vy;
            s_brk.ball_vy = -s_brk.ball_vy;
        }
        if ( (s_brk.ball_vy > 0.0f) && ((s_brk.ball_y + side) >= (float)PLANK_Y) && ((s_brk.ball_y + side) <= (float)(PLANK_Y + PLANK_H + 10))
             && ((s_brk.ball_x + side) >= s_brk.plank_x) && (s_brk.ball_x <= (s_brk.plank_x + (float)plank_w())) )
        {
            s_brk.ball_y = (float)PLANK_Y - side;
            ball_off_plank();
            sfx(SFX_LAND);
            (void)kode_haptic_play("tick");
        }
        if ( s_brk.ball_y > (float)GLASS_H )
        {
            /* Past the plank: a life less, and the ball is back on it. */
            s_game.lives--;
            s_brk.held = true;
            s_brk.wide = 0;
            s_brk.slow = 0;
            buzz("error");
            led_flash(KODE_RED, 300U);
            lives_draw(COL_TOMATO, s_game.band[1]);
        }
    }
}

/**
 * @brief Move the gift that falls, and take it when the plank catches it.
 */
static void gift_move(void)
{
    if ( s_brk.gift_live )
    {
        s_brk.gift_y += GIFT_FALL;
        if ( ((s_brk.gift_y + (float)GIFT_SIZE) >= (float)PLANK_Y) && (s_brk.gift_y <= (float)(PLANK_Y + PLANK_H))
             && ((s_brk.gift_x + (float)GIFT_SIZE) >= s_brk.plank_x) && (s_brk.gift_x <= (s_brk.plank_x + (float)plank_w())) )
        {
            s_brk.gift_live = false;
            if ( s_brk.gift_wide )
            {
                s_brk.wide = GIFT_FRAMES;
            }
            else
            {
                s_brk.slow = GIFT_FRAMES;
            }
            s_game.score += POINTS_GIFT * (uint32_t)s_game.round;
            score_draw(COL_PEARL);
            buzz("click");
            led_flash(COL_SUN, 300U);
        }
        else if ( s_brk.gift_y > (float)GLASS_H )
        {
            s_brk.gift_live = false;
        }
        else
        {
            /* Still falling. */
        }
    }
    if ( s_brk.wide > 0 )
    {
        s_brk.wide--;
    }
    if ( s_brk.slow > 0 )
    {
        s_brk.slow--;
    }
}

/**
 * @brief Paint the ground back under everything of level 6 that moves, but the stars.
 */
static void brk_erase(void)
{
    sparks_erase();
    sky_erase((int32_t)s_brk.ball_x - 6, (int32_t)s_brk.ball_y - 6, BALL_SIZE + 12, BALL_SIZE + 12);
    sky_erase((int32_t)s_brk.plank_x - 2, PLANK_Y - 1, PLANK_WIDE + 4, PLANK_H + HERO_SIZE + 4);
    if ( s_brk.gift_live )
    {
        sky_erase((int32_t)s_brk.gift_x - 1, (int32_t)s_brk.gift_y - 4, GIFT_SIZE + 2, GIFT_SIZE + 6);
    }
}

/**
 * @brief Draw a frame of level 6 over the stars: the wall, the gift, the owl under its plank, the ball.
 */
static void brk_draw(void)
{
    const int32_t px = (int32_t)s_brk.plank_x;
    const int32_t w = plank_w();
    const int32_t bx = (int32_t)s_brk.ball_x;
    const int32_t by = (int32_t)s_brk.ball_y;
    kode_color_t plank = COL_YELLOW;
    int32_t row;
    int32_t col;

    rect(BRK_LEFT - 6, FIELD_TOP, 4, GLASS_H - FIELD_TOP, COL_AQUA);
    rect(BRK_RIGHT + 2, FIELD_TOP, 4, GLASS_H - FIELD_TOP, COL_AQUA);
    for ( row = 0; row < BRK_ROWS; row++ )
    {
        for ( col = 0; col < BRK_COLS; col++ )
        {
            brick_draw(row, col);
        }
    }
    if ( s_brk.gift_live )
    {
        if ( s_brk.gift_wide )
        {
            draw_px(&s_spr_feather, (int32_t)s_brk.gift_x, (int32_t)s_brk.gift_y, 2, false, 0U);
        }
        else
        {
            draw_px(&s_spr_star, (int32_t)s_brk.gift_x, (int32_t)s_brk.gift_y, 2, true, COL_AQUA);
        }
    }
    /* The owl carries the plank on its head. */
    draw_px(hero_shape(), px + ((w - HERO_SIZE) / 2), PLANK_Y + PLANK_H, HERO_SCALE, false, 0U);
    if ( s_brk.wide > 0 )
    {
        plank = COL_LIME;
    }
    mrect(px, PLANK_Y, w, PLANK_H, plank);
    mrect(px, PLANK_Y, w, 2, KODE_WHITE);
    mrect(px, PLANK_Y, 6, PLANK_H, COL_TOMATO);
    mrect((px + w) - 6, PLANK_Y, 6, PLANK_H, COL_TOMATO);
    /* The ball, with a glow that follows it. */
    mrect(bx - 2, by - 2, BALL_SIZE + 4, BALL_SIZE + 4, (s_brk.slow > 0) ? COL_AQUA : COL_TICK);
    mrect(bx, by, BALL_SIZE, BALL_SIZE, COL_PEARL);
    mrect(bx + 2, by + 2, 3, 3, KODE_WHITE);
    sparks_draw();
}

/**
 * @brief Set level 6 up and draw its first frame.
 */
static void brk_reset(void)
{
    int32_t i;

    lives_begin();
    s_game.daysun = false;
    s_game.clip_top = FIELD_TOP;
    s_brk.plank_x = (float)((GLASS_W - PLANK_W) / 2);
    s_brk.held = true;
    s_brk.wide = 0;
    s_brk.slow = 0;
    s_brk.gift_live = false;
    s_brk.ball_vx = 0.0f;
    s_brk.ball_vy = 0.0f;
    if ( !(s_brk_kept && (MODE_STORY == s_game.mode) && (s_brk.left > 0)) )
    {
        bricks_make();
    }
    s_brk_kept = false;
    for ( i = 0; i < STARS; i++ )
    {
        star_place(&s_game.fly.stars[i], true);
    }
    sparks_reset();
    led_dark();

    sky_set(s_hall);
    lives_draw(COL_TOMATO, s_game.band[1]);
    score_draw(COL_PEARL);
    ball_move();
    brk_draw();
}

/**
 * @brief Play level 6 until the wall is gone or the lives run out.
 * @return true when no brick is left.
 */
static bool brk_play(void)
{
    snd_music(&s_trk_break);
    brk_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && (s_brk.left > 0) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        brk_erase();
        stars_step();
        sparks_move();
        plank_move();
        ball_move();
        gift_move();
        if ( (!s_brk.held) && (0U == (s_game.frame % 2U)) )
        {
            /* The ball leaves a trail. */
            spark_add(s_brk.ball_x + 3.0f, s_brk.ball_y + 3.0f, 0.0f, 0.0f, 5, 3, COL_TICK);
        }
        brk_draw();
        led_service();
        frame_end(frame_start);
    }
    if ( s_brk.left <= 0 )
    {
        s_game.score += POINTS_WALL * (uint32_t)s_game.round;
        buzz("success");
        hold(500U);
    }
    /* In the story, a wall half broken stays half broken when the level is tried again. */
    s_brk_kept = (MODE_STORY == s_game.mode) && (s_brk.left > 0);
    led_dark();
    return (s_brk.left <= 0);
}

/* ---- Level 7, Owl Parade ---- */

/**
 * @brief Left edge of a square of the meadow.
 * @param col Its column.
 * @return The column of the glass.
 */
static int32_t cell_x(int32_t col)
{
    return PAR_LEFT + (col * PAR_CELL);
}

/**
 * @brief Top of a square of the meadow.
 * @param row Its row.
 * @return The row of the glass.
 */
static int32_t cell_y(int32_t row)
{
    return PAR_TOP + (row * PAR_CELL);
}

/**
 * @brief Draw a square of the meadow as it is with nobody on it: grass in two greens, and here and there a flower.
 * @param col Its column.
 * @param row Its row.
 */
static void meadow_draw(int32_t col, int32_t row)
{
    const int32_t x = cell_x(col);
    const int32_t y = cell_y(row);
    const uint32_t mark = (((uint32_t)col * 7U) + ((uint32_t)row * 13U)) % 11U;
    kode_color_t grass = COL_GRASS;

    if ( 0 != ((col + row) % 2) )
    {
        grass = COL_GRASS_LIT;
    }
    rect(x, y, PAR_CELL, PAR_CELL, grass);
    if ( 0U == mark )
    {
        rect(x + 12, y + 14, 6, 6, COL_PINK);
        rect(x + 14, y + 16, 2, 2, COL_SUN);
    }
    else if ( 3U == mark )
    {
        rect(x + 20, y + 8, 4, 4, COL_PEARL);
        rect(x + 8, y + 22, 4, 4, COL_PEARL);
    }
    else if ( 6U == mark )
    {
        rect(x + 6, y + 10, 2, 8, COL_GRASS_LOW);
        rect(x + 10, y + 12, 2, 6, COL_GRASS_LOW);
        rect(x + 22, y + 20, 2, 6, COL_GRASS_LOW);
    }
    else
    {
        /* Plain grass. */
    }
}

/**
 * @brief Whether a square is taken by the parade or by a rock.
 * @param col Its column.
 * @param row Its row.
 * @return true when it is.
 */
static bool cell_taken(int32_t col, int32_t row)
{
    bool taken = false;
    int32_t i;

    for ( i = 0; i < s_par.len; i++ )
    {
        if ( ((int32_t)s_par.col[i] == col) && ((int32_t)s_par.row[i] == row) )
        {
            taken = true;
        }
    }
    for ( i = 0; i < s_par.rocks; i++ )
    {
        if ( ((int32_t)s_par.rock_col[i] == col) && ((int32_t)s_par.rock_row[i] == row) )
        {
            taken = true;
        }
    }
    return taken;
}

/**
 * @brief Put the owlet that waits on a free square.
 */
static void owlet_place(void)
{
    int32_t tries = 0;
    int32_t col;
    int32_t row;

    do
    {
        col = (int32_t)kode_random(0U, (uint32_t)(PAR_COLS - 1));
        row = (int32_t)kode_random(0U, (uint32_t)(PAR_ROWS - 1));
        tries++;
    }
    while ( cell_taken(col, row) && (tries < 200) );
    s_par.food_col = col;
    s_par.food_row = row;
}

/**
 * @brief Draw a member of the parade on its square: the owl at its head, owlets behind.
 * @param i Its place in the parade, 0 for the head.
 */
static void member_draw(int32_t i)
{
    const int32_t x = cell_x((int32_t)s_par.col[i]);
    const int32_t y = cell_y((int32_t)s_par.row[i]);

    meadow_draw((int32_t)s_par.col[i], (int32_t)s_par.row[i]);
    if ( 0 == i )
    {
        draw_px(hero_shape(), x, y, HERO_SCALE, false, 0U);
        /* A scout's cap. */
        rect(x + 4, y, 24, 5, COL_CAP);
        rect(x + 14, y + 4, 18, 3, COL_CAP_LOW);
    }
    else
    {
        draw_px(&s_spr_owlet, x + 4, y + 4 + ((int32_t)((s_game.frame / 8U) + (uint32_t)i) % 2), 2, false, 0U);
    }
}

/**
 * @brief Draw the owlet that waits: it hops on the spot under a mark.
 */
static void food_draw(void)
{
    const int32_t x = cell_x(s_par.food_col);
    const int32_t y = cell_y(s_par.food_row);
    const int32_t hop = (int32_t)s_bob[(s_game.frame / 3U) % (uint32_t)PRIZE_BOB];

    meadow_draw(s_par.food_col, s_par.food_row);
    draw_px(&s_spr_owlet, x + 4, (y + 6) - hop, 2, false, 0U);
    if ( 0U == ((s_game.frame / 10U) % 2U) )
    {
        rect(x + 13, y, 6, 5, COL_SUN);
    }
}

/**
 * @brief Draw a rock.
 * @param i Which.
 */
static void rock_draw(int32_t i)
{
    const int32_t x = cell_x((int32_t)s_par.rock_col[i]);
    const int32_t y = cell_y((int32_t)s_par.rock_row[i]);

    meadow_draw((int32_t)s_par.rock_col[i], (int32_t)s_par.rock_row[i]);
    rect(x + 4, y + 10, 24, 18, 0x6E6A78U);
    rect(x + 8, y + 5, 16, 6, 0x6E6A78U);
    rect(x + 8, y + 8, 8, 4, 0x9C98A6U);
    rect(x + 4, y + 24, 24, 4, 0x4A4654U);
}

/**
 * @brief Draw the whole meadow and everyone on it.
 */
static void par_draw_all(void)
{
    int32_t col;
    int32_t row;
    int32_t i;

    for ( row = 0; row < PAR_ROWS; row++ )
    {
        for ( col = 0; col < PAR_COLS; col++ )
        {
            meadow_draw(col, row);
        }
    }
    rect(PAR_LEFT - 5, PAR_TOP - 5, (PAR_COLS * PAR_CELL) + 10, 5, COL_GRASS_LOW);
    rect(PAR_LEFT - 5, PAR_TOP + (PAR_ROWS * PAR_CELL), (PAR_COLS * PAR_CELL) + 10, 5, COL_GRASS_LOW);
    rect(PAR_LEFT - 5, PAR_TOP, 5, PAR_ROWS * PAR_CELL, COL_GRASS_LOW);
    rect(PAR_LEFT + (PAR_COLS * PAR_CELL), PAR_TOP, 5, PAR_ROWS * PAR_CELL, COL_GRASS_LOW);
    for ( i = 0; i < s_par.rocks; i++ )
    {
        rock_draw(i);
    }
    for ( i = s_par.len - 1; i >= 0; i-- )
    {
        member_draw(i);
    }
    food_draw();
}

/**
 * @brief Line the parade up again in the middle of the meadow, as long as it was, heading right.
 */
static void par_line_up(void)
{
    int32_t i;

    if ( s_par.len > PAR_COLS )
    {
        s_par.len = PAR_COLS;
    }
    for ( i = 0; i < s_par.len; i++ )
    {
        s_par.col[i] = (uint8_t)(((PAR_COLS / 2) + (PAR_COLS - i)) % PAR_COLS);
        s_par.row[i] = (uint8_t)(PAR_ROWS / 2);
    }
    s_par.dx = 1;
    s_par.dy = 0;
    s_par.want_dx = 1;
    s_par.want_dy = 0;
    s_par.wait = 20;
}

/**
 * @brief Read the player: the way the parade should turn at its next step.
 */
static void par_read(void)
{
    int32_t dx = s_par.want_dx;
    int32_t dy = s_par.want_dy;
    int16_t touch_x = 0;
    int16_t touch_y = 0;

    if ( kode_button_was_pressed("left") )
    {
        dx = -1;
        dy = 0;
    }
    if ( kode_button_was_pressed("right") )
    {
        dx = 1;
        dy = 0;
    }
    if ( kode_button_was_pressed("up") )
    {
        dx = 0;
        dy = -1;
    }
    if ( kode_button_was_pressed("down") )
    {
        dx = 0;
        dy = 1;
    }
    /* A finger on the glass: the owl turns towards it, along the longer way. */
    if ( kode_touch_read(&touch_x, &touch_y) )
    {
        const int32_t ax = ((int32_t)touch_x - cell_x((int32_t)s_par.col[0])) - (PAR_CELL / 2);
        const int32_t ay = ((int32_t)touch_y - cell_y((int32_t)s_par.row[0])) - (PAR_CELL / 2);
        const int32_t wide = (ax < 0) ? (0 - ax) : ax;
        const int32_t tall = (ay < 0) ? (0 - ay) : ay;

        if ( (wide > tall) && (wide > PAR_CELL) )
        {
            dx = (ax < 0) ? -1 : 1;
            dy = 0;
        }
        else if ( tall > PAR_CELL )
        {
            dx = 0;
            dy = (ay < 0) ? -1 : 1;
        }
        else
        {
            /* On the owl itself: no turn. */
        }
    }
    /* The parade cannot turn back on itself. */
    if ( ((dx + s_par.dx) != 0) || ((dy + s_par.dy) != 0) )
    {
        s_par.want_dx = dx;
        s_par.want_dy = dy;
    }
}

/**
 * @brief Frames from one step of the parade to the next: fewer the longer it is and the later the stage.
 * @return The frames.
 */
static int32_t par_pace(void)
{
    int32_t frames = (PAR_STEP - (s_par.got / 3)) - (s_game.round - 1);

    if ( frames < PAR_STEP_MIN )
    {
        frames = PAR_STEP_MIN;
    }
    return frames;
}

/**
 * @brief The parade takes a step: it turns, moves a square, picks the owlet up, or walks into itself.
 */
static void par_step(void)
{
    const int32_t tail_col = (int32_t)s_par.col[s_par.len - 1];
    const int32_t tail_row = (int32_t)s_par.row[s_par.len - 1];
    int32_t col;
    int32_t row;
    int32_t i;

    s_par.dx = s_par.want_dx;
    s_par.dy = s_par.want_dy;
    /* Past an edge of the meadow the parade comes in at the other side. */
    col = (((int32_t)s_par.col[0] + s_par.dx) + PAR_COLS) % PAR_COLS;
    row = (((int32_t)s_par.row[0] + s_par.dy) + PAR_ROWS) % PAR_ROWS;

    if ( cell_taken(col, row) && (!((col == tail_col) && (row == tail_row))) )
    {
        /* Into its own line, or a rock: a life less, and the parade lines up again. */
        s_game.lives--;
        buzz("error");
        led_flash(KODE_RED, 300U);
        s_game.clip_top = 0;
        lives_draw(COL_TOMATO, s_game.band[1]);
        s_game.clip_top = FIELD_TOP;
        if ( s_game.lives > 0 )
        {
            par_line_up();
            if ( cell_taken(s_par.food_col, s_par.food_row) )
            {
                owlet_place();
            }
            par_draw_all();
        }
    }
    else
    {
        const bool picked = (col == s_par.food_col) && (row == s_par.food_row);

        if ( picked && (s_par.len < PAR_MAX) )
        {
            s_par.len++;
        }
        else
        {
            meadow_draw(tail_col, tail_row);
        }
        for ( i = s_par.len - 1; i > 0; i-- )
        {
            s_par.col[i] = s_par.col[i - 1];
            s_par.row[i] = s_par.row[i - 1];
        }
        s_par.col[0] = (uint8_t)col;
        s_par.row[0] = (uint8_t)row;
        if ( s_par.len > 1 )
        {
            member_draw(1);
        }
        member_draw(0);
        if ( picked )
        {
            s_par.got++;
            s_game.score += POINTS_OWLET * (uint32_t)s_game.round;
            buzz("click");
            led_flash(COL_SUN, 200U);
            s_game.clip_top = 0;
            pips_row_draw(s_par.got, s_par.got / WAVE_CELLS, COL_SUN);
            s_game.clip_top = FIELD_TOP;
            score_draw(COL_PEARL);
            if ( s_par.got < PAR_GOAL )
            {
                owlet_place();
            }
        }
    }
}

/**
 * @brief Set level 7 up and draw its first frame.
 */
static void par_reset(void)
{
    int32_t i;

    lives_begin();
    s_game.daysun = false;
    s_game.clip_top = 0;
    s_par.len = 3;
    s_par.got = 0;
    s_par.rocks = 0;
    par_line_up();
    /* From the second stage on rocks lie in the meadow, two more each stage. */
    s_par.rocks = 2 * (s_game.round - 1);
    if ( s_par.rocks > PAR_ROCKS )
    {
        s_par.rocks = PAR_ROCKS;
    }
    for ( i = 0; i < s_par.rocks; i++ )
    {
        s_par.rock_col[i] = (uint8_t)kode_random(0U, (uint32_t)(PAR_COLS - 1));
        s_par.rock_row[i] = (uint8_t)kode_random(0U, (uint32_t)(PAR_ROWS - 1));
        if ( (int32_t)s_par.rock_row[i] == (PAR_ROWS / 2) )
        {
            /* Never on the row the parade lines up on. */
            s_par.rock_row[i] = 0U;
        }
    }
    owlet_place();
    sparks_reset();
    led_dark();

    sky_set(s_meadow);
    pips_row_draw(0, 0, COL_SUN);
    lives_draw(COL_TOMATO, s_game.band[1]);
    score_draw(COL_PEARL);
    par_draw_all();
    s_game.clip_top = FIELD_TOP;
}

/**
 * @brief Play level 7 until twelve owlets follow or the lives run out.
 * @return true when the twelfth owlet was picked up.
 */
static bool par_play(void)
{
    snd_music(&s_trk_parade);
    par_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && (s_par.got < PAR_GOAL) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        par_read();
        if ( s_par.wait > 0 )
        {
            s_par.wait--;
        }
        else
        {
            par_step();
            s_par.wait = par_pace();
        }
        if ( (s_game.lives > 0) && (s_par.got < PAR_GOAL) )
        {
            food_draw();
            if ( (0U == (s_game.frame % 8U)) && (s_par.len > 1) )
            {
                int32_t i;

                /* The owlets bob as they walk. */
                for ( i = 1; i < s_par.len; i++ )
                {
                    member_draw(i);
                }
            }
        }
        led_service();
        frame_end(frame_start);
    }
    if ( s_par.got >= PAR_GOAL )
    {
        s_game.score += POINTS_PARADE * (uint32_t)s_game.round;
        buzz("success");
        hold(500U);
    }
    led_dark();
    return (s_par.got >= PAR_GOAL);
}

/* ---- Level 8, Gloom Owl ---- */

/**
 * @brief What stands in a square of the halls.
 * @param col Its column.
 * @param row Its row.
 * @return '.' for nothing; a wall's letter otherwise, and beyond the halls too.
 */
static char maze_at(int32_t col, int32_t row)
{
    char what = '#';

    if ( (col >= 0) && (col < MAZE_SIZE) && (row >= 0) && (row < MAZE_SIZE) )
    {
        what = s_gloom.maze[(row * MAZE_SIZE) + col];
    }
    return what;
}

/**
 * @brief Whether the owl, as wide as it is, can stand at a place.
 * @param x The place, in squares.
 * @param y The same, down the halls.
 * @return true when no wall is in the way.
 */
static bool gloom_free(float x, float y)
{
    return ('.' == maze_at((int32_t)(x - GLOOM_GIRTH), (int32_t)(y - GLOOM_GIRTH)))
           && ('.' == maze_at((int32_t)(x + GLOOM_GIRTH), (int32_t)(y - GLOOM_GIRTH)))
           && ('.' == maze_at((int32_t)(x - GLOOM_GIRTH), (int32_t)(y + GLOOM_GIRTH)))
           && ('.' == maze_at((int32_t)(x + GLOOM_GIRTH), (int32_t)(y + GLOOM_GIRTH)));
}

/**
 * @brief The colour of a wall, darker on the sides that face away and darker the further off.
 * @param what The wall's letter.
 * @param side true for a side that faces up or down the halls.
 * @param dist How far off, in squares.
 * @return The colour.
 */
static kode_color_t wall_color(char what, bool side, float dist)
{
    kode_color_t color = 0x5A6296U;
    int32_t shade = (int32_t)(dist * 0.9f);

    if ( '%' == what )
    {
        color = 0x2F8F7AU;
    }
    else if ( '&' == what )
    {
        color = 0x9A4A8AU;
    }
    else
    {
        /* Plain stone. */
    }
    if ( side )
    {
        shade += 2;
    }
    if ( shade > 7 )
    {
        shade = 7;
    }
    return color_mix(color, COL_BLACK, shade, 9);
}

/**
 * @brief Draw a run of columns of the view that share a wall's top, bottom and colour: ceiling, wall, floor.
 * @param first  The run's first column.
 * @param count  Columns in it.
 * @param top    Top of the wall, as it would be with no edge to the view.
 * @param tall   Its height, the same way.
 * @param color  Its colour.
 */
static void view_run_draw(int32_t first, int32_t count, int32_t top, int32_t tall, kode_color_t color)
{
    const int32_t x = first * RAY_W;
    const int32_t w = count * RAY_W;
    const int32_t end = VIEW_TOP + VIEW_H;
    int32_t from = top;
    int32_t to = top + tall;

    if ( from < VIEW_TOP )
    {
        from = VIEW_TOP;
    }
    if ( to > end )
    {
        to = end;
    }
    rect(x, VIEW_TOP, w, from - VIEW_TOP, COL_GLOOM_CEIL);
    rect(x, from, w, to - from, color);
    if ( tall > 48 )
    {
        /* Two courses along the wall, an eighth from its top and from its foot. */
        const int32_t upper = top + (tall / 8);
        const int32_t lower = (top + tall) - (tall / 8);

        if ( (upper > VIEW_TOP) && (upper < (end - 3)) )
        {
            rect(x, upper, w, 3, color_mix(color, COL_PEARL, 2, 9));
        }
        if ( (lower > VIEW_TOP) && (lower < (end - 3)) )
        {
            rect(x, lower, w, 3, color_mix(color, COL_BLACK, 3, 9));
        }
    }
    if ( to < end )
    {
        /* The floor, lighter where it is near. */
        int32_t split = VIEW_MID + 70;

        if ( split < to )
        {
            split = to;
        }
        rect(x, to, w, split - to, COL_GLOOM_FLOOR);
        rect(x, split, w, end - split, COL_GLOOM_NEAR);
    }
}

/**
 * @brief Draw the halls as the owl sees them: one ray a column, and how far each ray went is kept for the ghosts.
 */
static void view_draw(void)
{
    const float dir_x = cosf(s_gloom.angle);
    const float dir_y = sinf(s_gloom.angle);
    const float plane_x = -dir_y * GLOOM_FOV;
    const float plane_y = dir_x * GLOOM_FOV;
    int32_t run_first = 0;
    int32_t run_top = 0;
    int32_t run_tall = 0;
    kode_color_t run_color = 0U;
    int32_t c;

    for ( c = 0; c <= RAYS; c++ )
    {
        int32_t top = 0;
        int32_t tall = 0;
        kode_color_t color = 0U;

        if ( c < RAYS )
        {
            const float cam = ((2.0f * (float)c) / (float)RAYS) - 1.0f;
            const float ray_x = dir_x + (plane_x * cam);
            const float ray_y = dir_y + (plane_y * cam);
            int32_t col = (int32_t)s_gloom.x;
            int32_t row = (int32_t)s_gloom.y;
            float delta_x = 1.0e9f;
            float delta_y = 1.0e9f;
            float side_x;
            float side_y;
            int32_t step_x = 1;
            int32_t step_y = 1;
            bool side = false;
            float dist;
            int32_t n = 0;

            if ( (ray_x > 0.0001f) || (ray_x < -0.0001f) )
            {
                delta_x = fabsf(1.0f / ray_x);
            }
            if ( (ray_y > 0.0001f) || (ray_y < -0.0001f) )
            {
                delta_y = fabsf(1.0f / ray_y);
            }
            if ( ray_x < 0.0f )
            {
                step_x = -1;
                side_x = (s_gloom.x - (float)col) * delta_x;
            }
            else
            {
                side_x = (((float)col + 1.0f) - s_gloom.x) * delta_x;
            }
            if ( ray_y < 0.0f )
            {
                step_y = -1;
                side_y = (s_gloom.y - (float)row) * delta_y;
            }
            else
            {
                side_y = (((float)row + 1.0f) - s_gloom.y) * delta_y;
            }
            /* Square by square along the ray until a wall. */
            while ( ('.' == maze_at(col, row)) && (n < (2 * MAZE_SIZE)) )
            {
                if ( side_x < side_y )
                {
                    side_x += delta_x;
                    col += step_x;
                    side = false;
                }
                else
                {
                    side_y += delta_y;
                    row += step_y;
                    side = true;
                }
                n++;
            }
            dist = side_x - delta_x;
            if ( side )
            {
                dist = side_y - delta_y;
            }
            if ( dist < 0.05f )
            {
                dist = 0.05f;
            }
            s_gloom.depth[c] = dist;
            tall = (int32_t)((float)VIEW_H / dist);
            if ( tall > (4 * VIEW_H) )
            {
                tall = 4 * VIEW_H;
            }
            top = VIEW_MID - (tall / 2);
            color = wall_color(maze_at(col, row), side, dist);
            if ( 0 != ((col + row) % 2) )
            {
                /* Every other block of a wall is a shade lighter, so the walls show their blocks. */
                color = color_mix(color, COL_PEARL, 1, 12);
            }
        }
        if ( (c == RAYS) || ((c > run_first) && ((top != run_top) || (tall != run_tall) || (color != run_color))) )
        {
            view_run_draw(run_first, c - run_first, run_top, run_tall, run_color);
            run_first = c;
        }
        if ( c == run_first )
        {
            run_top = top;
            run_tall = tall;
            run_color = color;
        }
    }
}

/**
 * @brief Draw a ghost where the owl sees it, the parts a wall hides left out.
 * @param g The ghost.
 */
static void ghost_draw(const ghost_t *g)
{
    const float dir_x = cosf(s_gloom.angle);
    const float dir_y = sinf(s_gloom.angle);
    const float plane_x = -dir_y * GLOOM_FOV;
    const float plane_y = dir_x * GLOOM_FOV;
    const float rel_x = g->x - s_gloom.x;
    const float rel_y = g->y - s_gloom.y;
    const float inv = 1.0f / ((plane_x * dir_y) - (dir_x * plane_y));
    const float across = inv * ((dir_y * rel_x) - (dir_x * rel_y));
    const float ahead = inv * ((plane_x * rel_y) - (plane_y * rel_x));

    if ( ahead > 0.25f )
    {
        const int32_t mid = (int32_t)(((float)GLASS_W / 2.0f) * (1.0f + (across / ahead)));
        int32_t scale = (int32_t)(((float)VIEW_H / ahead) / 20.0f);
        int32_t x0;
        int32_t y0;
        uint32_t i;

        if ( scale < 1 )
        {
            scale = 1;
        }
        if ( scale > 16 )
        {
            scale = 16;
        }
        x0 = mid - (((int32_t)s_spr_ghost.w * scale) / 2);
        y0 = (VIEW_MID - (((int32_t)s_spr_ghost.h * scale) / 2)) + ((int32_t)s_bob[(s_game.frame / 4U) % (uint32_t)PRIZE_BOB] * scale) / 3;
        for ( i = 0U; i < (uint32_t)s_spr_ghost.n; i++ )
        {
            const px_rect_t * const r = &s_spr_ghost.r[i];
            const int32_t x = x0 + ((int32_t)r->x * scale);
            const int32_t w = (int32_t)r->w * scale;
            const int32_t ray = (x + (w / 2)) / RAY_W;
            int32_t y = y0 + ((int32_t)r->y * scale);
            int32_t h = (int32_t)r->h * scale;

            if ( (ray >= 0) && (ray < RAYS) && (ahead < s_gloom.depth[ray]) )
            {
                kode_color_t color = s_art_palette[r->c];

                if ( g->hurt > 0 )
                {
                    color = KODE_WHITE;
                }
                if ( y < VIEW_TOP )
                {
                    h -= VIEW_TOP - y;
                    y = VIEW_TOP;
                }
                if ( (y + h) > (VIEW_TOP + VIEW_H) )
                {
                    h = (VIEW_TOP + VIEW_H) - y;
                }
                rect(x, y, w, h, color);
            }
        }
    }
}

/**
 * @brief How far a ghost is from the owl.
 * @param g The ghost.
 * @return Squares.
 */
static float ghost_far(const ghost_t *g)
{
    const float dx = g->x - s_gloom.x;
    const float dy = g->y - s_gloom.y;

    return sqrtf((dx * dx) + (dy * dy));
}

/**
 * @brief Draw the ghosts, the far ones first.
 */
static void ghosts_draw(void)
{
    bool drawn[GHOSTS];
    int32_t n;
    int32_t i;

    for ( i = 0; i < GHOSTS; i++ )
    {
        drawn[i] = !s_gloom.ghosts[i].live;
    }
    for ( n = 0; n < GHOSTS; n++ )
    {
        int32_t furthest = -1;
        float most = -1.0f;

        for ( i = 0; i < GHOSTS; i++ )
        {
            if ( !drawn[i] )
            {
                const float far = ghost_far(&s_gloom.ghosts[i]);

                if ( far > most )
                {
                    most = far;
                    furthest = i;
                }
            }
        }
        if ( furthest >= 0 )
        {
            ghost_draw(&s_gloom.ghosts[furthest]);
            drawn[furthest] = true;
        }
    }
}

/**
 * @brief Bring a ghost into the halls, in an open square well away from the owl.
 * @param g The ghost.
 */
static void ghost_start(ghost_t *g)
{
    int32_t tries = 0;
    bool placed = false;

    while ( (!placed) && (tries < 60) )
    {
        const int32_t col = (int32_t)kode_random(1U, (uint32_t)(MAZE_SIZE - 2));
        const int32_t row = (int32_t)kode_random(1U, (uint32_t)(MAZE_SIZE - 2));

        g->x = (float)col + 0.5f;
        g->y = (float)row + 0.5f;
        if ( ('.' == maze_at(col, row)) && (ghost_far(g) > 5.0f) )
        {
            placed = true;
        }
        tries++;
    }
    g->hp = GHOST_HP;
    g->hurt = 0;
    g->live = true;
    s_gloom.spawned++;
}

/**
 * @brief Count, for every open square of the halls, the steps from it to the owl's square: the ghosts follow the count down.
 */
static void steps_count(void)
{
    uint8_t queue[MAZE_SIZE * MAZE_SIZE];
    int32_t head = 0;
    int32_t tail = 0;
    int32_t i;

    for ( i = 0; i < (MAZE_SIZE * MAZE_SIZE); i++ )
    {
        s_gloom.steps[i] = 255U;
    }
    i = ((int32_t)s_gloom.y * MAZE_SIZE) + (int32_t)s_gloom.x;
    s_gloom.steps[i] = 0U;
    queue[tail] = (uint8_t)i;
    tail++;
    while ( head < tail )
    {
        static const int8_t next[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        const int32_t at = (int32_t)queue[head];
        const int32_t col = at % MAZE_SIZE;
        const int32_t row = at / MAZE_SIZE;
        int32_t n;

        head++;
        for ( n = 0; n < 4; n++ )
        {
            const int32_t c = col + (int32_t)next[n][0];
            const int32_t r = row + (int32_t)next[n][1];

            if ( ('.' == maze_at(c, r)) && (255U == s_gloom.steps[(r * MAZE_SIZE) + c]) )
            {
                s_gloom.steps[(r * MAZE_SIZE) + c] = (uint8_t)(s_gloom.steps[at] + 1U);
                queue[tail] = (uint8_t)((r * MAZE_SIZE) + c);
                tail++;
            }
        }
    }
}

/**
 * @brief Move the ghosts a frame: they drift at the owl, round the walls, and one that reaches it costs a life and is thrown far off.
 */
static void ghosts_step(void)
{
    const float pace = GHOST_PACE + (GHOST_PACE_ROUND * (float)(s_game.round - 1));
    int32_t about = 0;
    int32_t most = 3 + s_game.round;
    int32_t i;

    if ( most > GHOSTS )
    {
        most = GHOSTS;
    }
    if ( 0U == (s_game.frame % 12U) )
    {
        steps_count();
    }
    for ( i = 0; i < GHOSTS; i++ )
    {
        ghost_t * const g = &s_gloom.ghosts[i];

        if ( g->live )
        {
            const float far = ghost_far(g);

            about++;
            if ( g->hurt > 0 )
            {
                g->hurt--;
            }
            else if ( far > 0.05f )
            {
                /* Towards the owl itself when it is in the same square or the next; else towards the
                 * middle of the neighbouring square that is fewest steps from the owl. */
                const int32_t col = (int32_t)g->x;
                const int32_t row = (int32_t)g->y;
                float to_x = s_gloom.x;
                float to_y = s_gloom.y;
                float span;

                if ( (int32_t)s_gloom.steps[(row * MAZE_SIZE) + col] > 1 )
                {
                    static const int8_t next[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
                    uint8_t least = s_gloom.steps[(row * MAZE_SIZE) + col];
                    int32_t n;

                    for ( n = 0; n < 4; n++ )
                    {
                        const int32_t c = col + (int32_t)next[n][0];
                        const int32_t r = row + (int32_t)next[n][1];

                        if ( ('.' == maze_at(c, r)) && (s_gloom.steps[(r * MAZE_SIZE) + c] < least) )
                        {
                            least = s_gloom.steps[(r * MAZE_SIZE) + c];
                            to_x = (float)c + 0.5f;
                            to_y = (float)r + 0.5f;
                        }
                    }
                }
                span = sqrtf(((to_x - g->x) * (to_x - g->x)) + ((to_y - g->y) * (to_y - g->y)));
                if ( span > 0.01f )
                {
                    g->x += ((to_x - g->x) / span) * pace;
                    g->y += ((to_y - g->y) / span) * pace;
                }
            }
            else
            {
                /* On the owl already. */
            }
            if ( (far < GHOST_REACH) && (far > 0.01f) )
            {
                /* It reached the owl: a life less, and the ghost is thrown back. */
                s_game.lives--;
                s_gloom.pain = 12;
                ghost_start(g);
                s_gloom.spawned--;
                buzz("error");
                led_flash(KODE_RED, 300U);
                lives_draw(COL_TOMATO, s_game.band[1]);
            }
        }
    }
    if ( (about < most) && ((s_gloom.spawned - s_gloom.caught) < most) && (s_gloom.spawned < GLOOM_GOAL) )
    {
        bool started = false;

        for ( i = 0; (i < GHOSTS) && (!started); i++ )
        {
            if ( !s_gloom.ghosts[i].live )
            {
                ghost_start(&s_gloom.ghosts[i]);
                started = true;
            }
        }
    }
}

/**
 * @brief The owl's lantern flashes: the nearest ghost in its beam, with no wall between, takes the hit.
 */
static void gloom_shoot(void)
{
    const float dir_x = cosf(s_gloom.angle);
    const float dir_y = sinf(s_gloom.angle);
    int32_t hit = -1;
    float nearest = 1.0e9f;
    int32_t i;

    s_gloom.cool = GLOOM_COOL;
    s_gloom.flash = 4;
    sfx(SFX_SHOOT);
    (void)kode_haptic_play("tick");
    for ( i = 0; i < GHOSTS; i++ )
    {
        const ghost_t * const g = &s_gloom.ghosts[i];

        if ( g->live )
        {
            const float rel_x = g->x - s_gloom.x;
            const float rel_y = g->y - s_gloom.y;
            const float ahead = (rel_x * dir_x) + (rel_y * dir_y);
            float across = (rel_y * dir_x) - (rel_x * dir_y);

            if ( across < 0.0f )
            {
                across = -across;
            }
            /* In the beam: straight ahead, within the ghost's own width, and nearer than the wall there. */
            if ( (ahead > 0.2f) && (across < GHOST_WIDE) && (ahead < s_gloom.depth[RAYS / 2]) && (ahead < nearest) )
            {
                nearest = ahead;
                hit = i;
            }
        }
    }
    if ( hit >= 0 )
    {
        ghost_t * const g = &s_gloom.ghosts[hit];

        g->hp--;
        g->hurt = 5;
        if ( g->hp <= 0 )
        {
            g->live = false;
            s_gloom.caught++;
            s_game.score += POINTS_GHOST * (uint32_t)s_game.round;
            sfx(SFX_POP);
            (void)kode_haptic_play("click");
            led_flash(COL_VIOLET, 250U);
            s_game.clip_top = 0;
            pips_row_draw(s_gloom.caught, s_gloom.caught / WAVE_CELLS, COL_VIOLET);
            s_game.clip_top = FIELD_TOP;
            score_draw(COL_PEARL);
        }
    }
}

/**
 * @brief Read the player and move the owl: turn, walk, and flash the lantern.
 */
static void gloom_move(void)
{
    const kode_buttons_t pad = kode_button_read_all();
    float turn = 0.0f;
    float walk = 0.0f;
    bool fire = pad.top;
    int16_t touch_x = 0;
    int16_t touch_y = 0;

    if ( pad.left )
    {
        turn = -GLOOM_TURN;
    }
    if ( pad.right )
    {
        turn = GLOOM_TURN;
    }
    if ( pad.up )
    {
        walk = GLOOM_WALK;
    }
    if ( pad.down )
    {
        walk = -GLOOM_WALK;
    }
    /* A finger: the sides turn, the middle walks on, the lantern at the bottom flashes. */
    if ( kode_touch_read(&touch_x, &touch_y) )
    {
        if ( (int32_t)touch_x < 130 )
        {
            turn = -GLOOM_TURN;
        }
        else if ( (int32_t)touch_x > 280 )
        {
            turn = GLOOM_TURN;
        }
        else if ( (int32_t)touch_y < (VIEW_MID + 60) )
        {
            walk = GLOOM_WALK;
        }
        else
        {
            fire = true;
        }
    }
    s_gloom.angle += turn;
    if ( s_gloom.angle > 6.2831853f )
    {
        s_gloom.angle -= 6.2831853f;
    }
    if ( s_gloom.angle < 0.0f )
    {
        s_gloom.angle += 6.2831853f;
    }
    if ( (walk > 0.0f) || (walk < 0.0f) )
    {
        const float to_x = s_gloom.x + (cosf(s_gloom.angle) * walk);
        const float to_y = s_gloom.y + (sinf(s_gloom.angle) * walk);

        /* Each way by itself, so the owl slides along a wall it walks into. */
        if ( gloom_free(to_x, s_gloom.y) )
        {
            s_gloom.x = to_x;
        }
        if ( gloom_free(s_gloom.x, to_y) )
        {
            s_gloom.y = to_y;
        }
        s_gloom.sway++;
    }
    if ( s_gloom.cool > 0 )
    {
        s_gloom.cool--;
    }
    else if ( fire )
    {
        gloom_shoot();
    }
    else
    {
        /* Lantern at rest. */
    }
}

/**
 * @brief Draw what is over the view: the beam, the lantern in the owl's wing, the mark in the middle, and pain's red edge.
 */
static void gloom_hands_draw(void)
{
    const int32_t mid = GLASS_W / 2;
    const int32_t end = VIEW_TOP + VIEW_H;
    const int32_t sway = (int32_t)s_bob[((uint32_t)s_gloom.sway / 3U) % (uint32_t)PRIZE_BOB];
    const int32_t lx = mid + 54;
    const int32_t ly = (end - 86) + sway;
    kode_color_t glass = COL_SUN;

    if ( s_gloom.flash > 0 )
    {
        /* The beam: from the lantern to the middle of the view. */
        glass = KODE_WHITE;
        rect(mid - 3, VIEW_MID - 3, 6, 6, KODE_WHITE);
        rect(mid + 8, VIEW_MID + 14, 10, 10, COL_SUN);
        rect(mid + 22, VIEW_MID + 34, 14, 14, COL_SUN);
        rect(mid + 38, VIEW_MID + 56, 18, 18, COL_ORANGE);
        s_gloom.flash--;
    }
    /* The wing that holds it, and the lantern. */
    rect(lx + 22, ly + 46, 40, (end - ly) - 46, 0x7A4E2BU);
    rect(lx + 16, ly + 40, 30, 12, 0xA9713FU);
    rect(lx + 6, ly - 8, 28, 6, 0x3A3A40U);
    rect(lx + 14, ly - 16, 12, 8, 0x3A3A40U);
    rect(lx, ly - 2, 40, 44, 0x3A3A40U);
    rect(lx + 5, ly + 3, 30, 34, glass);
    rect(lx + 12, ly + 10, 16, 20, KODE_WHITE);
    rect(lx + 18, ly + 3, 4, 34, 0x3A3A40U);
    /* The mark in the middle. */
    rect(mid - 10, VIEW_MID - 1, 6, 2, COL_PEARL);
    rect(mid + 4, VIEW_MID - 1, 6, 2, COL_PEARL);
    rect(mid - 1, VIEW_MID - 10, 2, 6, COL_PEARL);
    rect(mid - 1, VIEW_MID + 4, 2, 6, COL_PEARL);
    if ( s_gloom.pain > 0 )
    {
        rect(0, VIEW_TOP, GLASS_W, 8, COL_TOMATO);
        rect(0, end - 8, GLASS_W, 8, COL_TOMATO);
        rect(0, VIEW_TOP, 8, VIEW_H, COL_TOMATO);
        rect(GLASS_W - 8, VIEW_TOP, 8, VIEW_H, COL_TOMATO);
        s_gloom.pain--;
    }
    /* Under the view: the owl's face, which winces when it is hurt. */
    if ( s_gloom.pain > 0 )
    {
        draw_px(&s_spr_owl_blink, mid - (HERO_SIZE / 2), end + 8, HERO_SCALE, false, 0U);
    }
    else
    {
        draw_px(hero_shape(), mid - (HERO_SIZE / 2), end + 8, HERO_SCALE, false, 0U);
    }
}

/**
 * @brief Set level 8 up and draw its first frame.
 */
static void gloom_reset(void)
{
    /* Three halls, one a stage in turn: '.' is open, the other letters are walls of three kinds. */
    static const char * const mazes[GLOOM_MAZES] = {
        "################"
        "#......#.......#"
        "#.%%...#..&&...#"
        "#.%....#...&...#"
        "#......#.......#"
        "#...#......#...#"
        "#...#......#...#"
        "###.####..####.#"
        "#..............#"
        "#..&&......%%..#"
        "#..&........%..#"
        "#......##......#"
        "#......##......#"
        "#.%..........&.#"
        "#..............#"
        "################",
        "################"
        "#..............#"
        "#.#.#.#..#.#.#.#"
        "#..............#"
        "#.#..........#.#"
        "#....%%..%%....#"
        "#.#..%....%..#.#"
        "#..............#"
        "#..............#"
        "#.#..%....%..#.#"
        "#....%%..%%....#"
        "#.#..........#.#"
        "#..............#"
        "#.#.#.#..#.#.#.#"
        "#..............#"
        "################",
        "################"
        "#......&&......#"
        "#......&&......#"
        "#..##......##..#"
        "#..#........#..#"
        "#..............#"
        "#......%%......#"
        "#&&...%%%%...&&#"
        "#&&...%%%%...&&#"
        "#......%%......#"
        "#..............#"
        "#..#........#..#"
        "#..##......##..#"
        "#......&&......#"
        "#......&&......#"
        "################"
    };
    const int32_t end = VIEW_TOP + VIEW_H;
    int32_t i;

    lives_begin();
    s_game.daysun = false;
    s_game.clip_top = 0;
    s_gloom.maze = mazes[(uint32_t)(s_game.round - 1) % (uint32_t)GLOOM_MAZES];
    s_gloom.x = 1.5f;
    s_gloom.y = 1.5f;
    s_gloom.angle = 0.7f;
    s_gloom.caught = 0;
    s_gloom.spawned = 0;
    s_gloom.cool = 0;
    s_gloom.flash = 0;
    s_gloom.pain = 0;
    s_gloom.sway = 0;
    for ( i = 0; i < GHOSTS; i++ )
    {
        s_gloom.ghosts[i].live = false;
    }
    steps_count();
    sparks_reset();
    led_dark();

    sky_set(s_gloom_sky);
    pips_row_draw(0, 0, COL_VIOLET);
    lives_draw(COL_TOMATO, s_game.band[1]);
    score_draw(COL_PEARL);
    rect(0, end, GLASS_W, 4, COL_VIOLET);
    rect(0, end + 4, GLASS_W, GLASS_H - (end + 4), 0x120830U);
    view_draw();
    gloom_hands_draw();
    s_game.clip_top = FIELD_TOP;
}

/**
 * @brief Play level 8 until twelve ghosts are caught or the lives run out.
 * @return true when the twelfth ghost was caught.
 */
static bool gloom_play(void)
{
    snd_music(&s_trk_gloom);
    gloom_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && (s_gloom.caught < GLOOM_GOAL) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        gloom_move();
        ghosts_step();
        view_draw();
        ghosts_draw();
        gloom_hands_draw();
        led_service();
        frame_end(frame_start);
    }
    if ( s_gloom.caught >= GLOOM_GOAL )
    {
        s_game.score += POINTS_GLOOM * (uint32_t)s_game.round;
        buzz("success");
        hold(500U);
    }
    led_dark();
    return (s_gloom.caught >= GLOOM_GOAL);
}

/* ---- Level 9, Maze Owl ---- */

/**
 * @brief Whether a wall stands between a square of the garden and its neighbour.
 * @param col The square's column.
 * @param row Its row.
 * @param dx  The neighbour's way: columns.
 * @param dy  Rows.
 * @return true when a hedge, or the garden's edge, is in the way.
 */
static bool hedge_between(int32_t col, int32_t row, int32_t dx, int32_t dy)
{
    const int32_t to_col = col + dx;
    const int32_t to_row = row + dy;
    bool wall = true;

    if ( (to_col >= 0) && (to_col < MZ_COLS) && (to_row >= 0) && (to_row < MZ_ROWS) )
    {
        if ( dx > 0 )
        {
            wall = (0U != (s_mz.walls[(row * MZ_COLS) + col] & MZ_WALL_RIGHT));
        }
        else if ( dx < 0 )
        {
            wall = (0U != (s_mz.walls[(row * MZ_COLS) + to_col] & MZ_WALL_RIGHT));
        }
        else if ( dy > 0 )
        {
            wall = (0U != (s_mz.walls[(row * MZ_COLS) + col] & MZ_WALL_DOWN));
        }
        else
        {
            wall = (0U != (s_mz.walls[(to_row * MZ_COLS) + col] & MZ_WALL_DOWN));
        }
    }
    return wall;
}

/**
 * @brief Take the hedge between a square and its neighbour away.
 * @param col The square's column.
 * @param row Its row.
 * @param dx  The neighbour's way: columns.
 * @param dy  Rows.
 */
static void hedge_open(int32_t col, int32_t row, int32_t dx, int32_t dy)
{
    if ( dx > 0 )
    {
        s_mz.walls[(row * MZ_COLS) + col] &= (uint8_t)~MZ_WALL_RIGHT;
    }
    else if ( dx < 0 )
    {
        s_mz.walls[(row * MZ_COLS) + (col - 1)] &= (uint8_t)~MZ_WALL_RIGHT;
    }
    else if ( dy > 0 )
    {
        s_mz.walls[(row * MZ_COLS) + col] &= (uint8_t)~MZ_WALL_DOWN;
    }
    else
    {
        s_mz.walls[((row - 1) * MZ_COLS) + col] &= (uint8_t)~MZ_WALL_DOWN;
    }
}

/**
 * @brief Grow a new garden: every square reached, no way that ends blind, and a firefly on every square.
 */
static void garden_make(void)
{
    static const int8_t ways[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    uint8_t path[MZ_CELLS];
    int32_t depth = 0;
    int32_t i;
    int32_t n;

    for ( i = 0; i < MZ_CELLS; i++ )
    {
        s_mz.walls[i] = (uint8_t)(MZ_WALL_RIGHT | MZ_WALL_DOWN);
        s_mz.dots[i] = MZ_DOT;
    }
    /* A walk that never crosses itself opens a way to every square. MZ_SEEN marks the squares it has been to. */
    path[0] = 0U;
    s_mz.dots[0] |= MZ_SEEN;
    while ( depth >= 0 )
    {
        const int32_t col = (int32_t)path[depth] % MZ_COLS;
        const int32_t row = (int32_t)path[depth] / MZ_COLS;
        const uint32_t first = kode_random(0U, 3U);
        bool went = false;

        for ( n = 0; (n < 4) && (!went); n++ )
        {
            const int32_t dx = (int32_t)ways[(first + (uint32_t)n) % 4U][0];
            const int32_t dy = (int32_t)ways[(first + (uint32_t)n) % 4U][1];
            const int32_t c = col + dx;
            const int32_t r = row + dy;

            if ( (c >= 0) && (c < MZ_COLS) && (r >= 0) && (r < MZ_ROWS) && (0U == (s_mz.dots[(r * MZ_COLS) + c] & MZ_SEEN)) )
            {
                hedge_open(col, row, dx, dy);
                s_mz.dots[(r * MZ_COLS) + c] |= MZ_SEEN;
                depth++;
                path[depth] = (uint8_t)((r * MZ_COLS) + c);
                went = true;
            }
        }
        if ( !went )
        {
            depth--;
        }
    }
    /* Every blind end is opened to a neighbour, so the owl can never be cornered; then a few more hedges go. */
    for ( i = 0; i < MZ_CELLS; i++ )
    {
        const int32_t col = i % MZ_COLS;
        const int32_t row = i / MZ_COLS;
        int32_t open = 0;

        for ( n = 0; n < 4; n++ )
        {
            if ( !hedge_between(col, row, (int32_t)ways[n][0], (int32_t)ways[n][1]) )
            {
                open++;
            }
        }
        if ( open <= 1 )
        {
            const uint32_t first = kode_random(0U, 3U);
            bool done = false;

            for ( n = 0; (n < 4) && (!done); n++ )
            {
                const int32_t dx = (int32_t)ways[(first + (uint32_t)n) % 4U][0];
                const int32_t dy = (int32_t)ways[(first + (uint32_t)n) % 4U][1];
                const int32_t c = col + dx;
                const int32_t r = row + dy;

                if ( (c >= 0) && (c < MZ_COLS) && (r >= 0) && (r < MZ_ROWS) && hedge_between(col, row, dx, dy) )
                {
                    hedge_open(col, row, dx, dy);
                    done = true;
                }
            }
        }
    }
    for ( i = 0; i < MZ_EXTRA; i++ )
    {
        const int32_t col = (int32_t)kode_random(0U, (uint32_t)(MZ_COLS - 2));
        const int32_t row = (int32_t)kode_random(0U, (uint32_t)(MZ_ROWS - 2));

        if ( 0U == kode_random(0U, 1U) )
        {
            hedge_open(col, row, 1, 0);
        }
        else
        {
            hedge_open(col, row, 0, 1);
        }
    }
    /* A moonberry in each corner: for a while after one is eaten the foxes run from the owl. */
    for ( i = 0; i < MZ_CELLS; i++ )
    {
        s_mz.dots[i] = MZ_DOT;
    }
    s_mz.dots[0] = MZ_BERRY;
    s_mz.dots[MZ_COLS - 1] = MZ_BERRY;
    s_mz.dots[(MZ_ROWS - 1) * MZ_COLS] = MZ_BERRY;
    s_mz.dots[MZ_CELLS - 1] = MZ_BERRY;
    s_mz.left = MZ_CELLS;
}

/**
 * @brief Draw a square of the garden with nobody on it: lawn, its firefly or moonberry, and the hedges round it.
 * @param col Its column.
 * @param row Its row.
 */
static void garden_cell_draw(int32_t col, int32_t row)
{
    if ( (col >= 0) && (col < MZ_COLS) && (row >= 0) && (row < MZ_ROWS) )
    {
        const int32_t x = MZ_LEFT + (col * MZ_CELL);
        const int32_t y = MZ_TOP + (row * MZ_CELL);
        const uint8_t dot = s_mz.dots[(row * MZ_COLS) + col];

        rect(x, y, MZ_CELL, MZ_CELL, COL_LAWN);
        if ( MZ_DOT == dot )
        {
            /* A firefly: it glows and dims. */
            kode_color_t glow = COL_SUN;

            if ( 0U == (((s_game.frame / 12U) + (uint32_t)col + (uint32_t)row) % 3U) )
            {
                glow = COL_LIME;
            }
            rect(x + 14, y + 14, 6, 6, glow);
            rect(x + 16, y + 16, 2, 2, KODE_WHITE);
        }
        else if ( MZ_BERRY == dot )
        {
            const int32_t swell = (int32_t)((s_game.frame / 8U) % 2U);

            rect((x + 9) - swell, (y + 9) - swell, 16 + (2 * swell), 16 + (2 * swell), COL_VIOLET);
            rect(x + 11, y + 11, 12, 12, COL_PEARL);
            rect(x + 13, y + 13, 4, 4, KODE_WHITE);
        }
        else
        {
            /* Eaten. */
        }
        /* The hedges on its four sides, each drawn on the line between two squares. */
        if ( hedge_between(col, row, 1, 0) )
        {
            rect((x + MZ_CELL) - 3, y - 3, 6, MZ_CELL + 6, COL_HEDGE);
            rect((x + MZ_CELL) - 3, y - 3, 2, MZ_CELL + 6, COL_HEDGE_LIT);
        }
        if ( hedge_between(col, row, -1, 0) )
        {
            rect(x - 3, y - 3, 6, MZ_CELL + 6, COL_HEDGE);
            rect(x - 3, y - 3, 2, MZ_CELL + 6, COL_HEDGE_LIT);
        }
        if ( hedge_between(col, row, 0, 1) )
        {
            rect(x - 3, (y + MZ_CELL) - 3, MZ_CELL + 6, 6, COL_HEDGE);
            rect(x - 3, (y + MZ_CELL) - 3, MZ_CELL + 6, 2, COL_HEDGE_LIT);
        }
        if ( hedge_between(col, row, 0, -1) )
        {
            rect(x - 3, y - 3, MZ_CELL + 6, 6, COL_HEDGE);
            rect(x - 3, y - 3, MZ_CELL + 6, 2, COL_HEDGE_LIT);
        }
    }
}

/**
 * @brief Where a walker is on the glass now: on its way from its square to the next.
 * @param w The walker.
 * @param x Receives its left edge.
 * @param y Receives its top.
 */
static void walker_at(const walker_t *w, int32_t *x, int32_t *y)
{
    const int32_t from_x = MZ_LEFT + (w->col * MZ_CELL) + 1;
    const int32_t from_y = MZ_TOP + (w->row * MZ_CELL) + 1;

    *x = from_x + (((w->dx * MZ_CELL) * w->t) / w->pace);
    *y = from_y + (((w->dy * MZ_CELL) * w->t) / w->pace);
}

/**
 * @brief Draw the squares a walker is on again, as they are without it.
 * @param w The walker.
 */
static void walker_erase(const walker_t *w)
{
    garden_cell_draw(w->col, w->row);
    if ( (0 != w->dx) || (0 != w->dy) )
    {
        garden_cell_draw(w->col + w->dx, w->row + w->dy);
    }
}

/**
 * @brief A walker takes a step along its way; at the middle of a square it may turn.
 * @param w The walker.
 * @return true when it has just arrived at the middle of a square.
 */
static bool walker_step(walker_t *w)
{
    bool arrived = false;

    if ( (0 == w->dx) && (0 == w->dy) )
    {
        arrived = true;
    }
    else
    {
        w->t++;
        if ( w->t >= w->pace )
        {
            w->col += w->dx;
            w->row += w->dy;
            w->t = 0;
            arrived = true;
        }
    }
    return arrived;
}

/**
 * @brief Read the player: the way the owl wants to go.
 */
static void mz_read(void)
{
    const kode_buttons_t pad = kode_button_read_all();
    int16_t touch_x = 0;
    int16_t touch_y = 0;

    if ( pad.left )
    {
        s_mz.want_dx = -1;
        s_mz.want_dy = 0;
    }
    if ( pad.right )
    {
        s_mz.want_dx = 1;
        s_mz.want_dy = 0;
    }
    if ( pad.up )
    {
        s_mz.want_dx = 0;
        s_mz.want_dy = -1;
    }
    if ( pad.down )
    {
        s_mz.want_dx = 0;
        s_mz.want_dy = 1;
    }
    /* A finger on the glass: the owl heads towards it, along the longer way. */
    if ( kode_touch_read(&touch_x, &touch_y) )
    {
        int32_t x = 0;
        int32_t y = 0;
        int32_t ax;
        int32_t ay;
        int32_t wide;
        int32_t tall;

        walker_at(&s_mz.owl, &x, &y);
        ax = (int32_t)touch_x - (x + (HERO_SIZE / 2));
        ay = (int32_t)touch_y - (y + (HERO_SIZE / 2));
        wide = (ax < 0) ? (0 - ax) : ax;
        tall = (ay < 0) ? (0 - ay) : ay;
        if ( (wide > tall) && (wide > 20) )
        {
            s_mz.want_dx = (ax < 0) ? -1 : 1;
            s_mz.want_dy = 0;
        }
        else if ( tall > 20 )
        {
            s_mz.want_dx = 0;
            s_mz.want_dy = (ay < 0) ? -1 : 1;
        }
        else
        {
            /* On the owl itself. */
        }
    }
}

/**
 * @brief Move the owl a frame: at the middle of a square it eats what is there and turns the way the player wants, if it can.
 */
static void mz_owl_step(void)
{
    walker_t * const o = &s_mz.owl;

    /* Turning back is allowed at any moment. */
    if ( ((0 != o->dx) || (0 != o->dy)) && (s_mz.want_dx == (0 - o->dx)) && (s_mz.want_dy == (0 - o->dy)) && (o->t > 0) )
    {
        o->col += o->dx;
        o->row += o->dy;
        o->dx = 0 - o->dx;
        o->dy = 0 - o->dy;
        o->t = o->pace - o->t;
    }
    if ( walker_step(o) )
    {
        uint8_t * const dot = &s_mz.dots[(o->row * MZ_COLS) + o->col];

        if ( MZ_NONE != *dot )
        {
            if ( MZ_BERRY == *dot )
            {
                /* A moonberry: the foxes run. */
                s_mz.scare = MZ_SCARE - (30 * (s_game.round - 1));
                if ( s_mz.scare < 120 )
                {
                    s_mz.scare = 120;
                }
                s_mz.chain = 0;
                s_game.score += POINTS_BERRY * (uint32_t)s_game.round;
                buzz("double");
                led_flash(COL_VIOLET, 400U);
            }
            else
            {
                s_game.score += POINTS_FLY * (uint32_t)s_game.round;
                sfx(SFX_TICK);
            }
            *dot = MZ_NONE;
            s_mz.left--;
            s_game.clip_top = 0;
            pips_row_draw(((MZ_CELLS - s_mz.left) * RUN_CELLS) / MZ_CELLS, (((MZ_CELLS - s_mz.left) * RUN_CELLS) / MZ_CELLS) / WAVE_CELLS,
                          COL_SUN);
            s_game.clip_top = FIELD_TOP;
            score_draw(COL_PEARL);
        }
        if ( !hedge_between(o->col, o->row, s_mz.want_dx, s_mz.want_dy) )
        {
            o->dx = s_mz.want_dx;
            o->dy = s_mz.want_dy;
        }
        else if ( hedge_between(o->col, o->row, o->dx, o->dy) )
        {
            o->dx = 0;
            o->dy = 0;
        }
        else
        {
            /* Straight on. */
        }
    }
}

/**
 * @brief A fox chooses its way at the middle of a square: never back, and towards its mark, or away from the owl when it is scared.
 * @param which The fox.
 */
static void fox_turn(int32_t which)
{
    static const int8_t ways[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    walker_t * const f = &s_mz.fox[which];
    int32_t mark_col = s_mz.owl.col;
    int32_t mark_row = s_mz.owl.row;
    int32_t best = -1;
    int32_t best_far = 0;
    const bool scared = (s_mz.scare > 0) && (0 == s_mz.home[which]);
    const bool wander = (2 == which) || ((3 == which) && (0U == kode_random(0U, 2U)));
    int32_t n;

    if ( 1 == which )
    {
        /* The second fox heads for where the owl is going. */
        mark_col += 3 * s_mz.owl.dx;
        mark_row += 3 * s_mz.owl.dy;
    }
    if ( s_mz.home[which] > 0 )
    {
        mark_col = MZ_COLS / 2;
        mark_row = MZ_ROWS / 2;
    }
    for ( n = 0; n < 4; n++ )
    {
        const int32_t dx = (int32_t)ways[n][0];
        const int32_t dy = (int32_t)ways[n][1];

        if ( (!hedge_between(f->col, f->row, dx, dy)) && (!((dx == (0 - f->dx)) && (dy == (0 - f->dy)) && ((0 != f->dx) || (0 != f->dy)))) )
        {
            const int32_t wide = (f->col + dx) - mark_col;
            const int32_t tall = (f->row + dy) - mark_row;
            int32_t far = (wide * wide) + (tall * tall);

            if ( scared )
            {
                far = 0 - far;
            }
            if ( wander && (!scared) && (0 == s_mz.home[which]) )
            {
                far = (int32_t)kode_random(0U, 100U);
            }
            if ( (best < 0) || (far < best_far) )
            {
                best = n;
                best_far = far;
            }
        }
    }
    if ( best < 0 )
    {
        /* Nowhere but back. */
        f->dx = 0 - f->dx;
        f->dy = 0 - f->dy;
    }
    else
    {
        f->dx = (int32_t)ways[best][0];
        f->dy = (int32_t)ways[best][1];
    }
}

/**
 * @brief Put the owl and the foxes back where a garden begins.
 */
static void mz_places(void)
{
    int32_t i;

    s_mz.owl.col = MZ_COLS / 2;
    s_mz.owl.row = MZ_ROWS - 1;
    s_mz.owl.dx = 0;
    s_mz.owl.dy = 0;
    s_mz.owl.t = 0;
    s_mz.owl.pace = MZ_OWL_PACE;
    s_mz.want_dx = 0;
    s_mz.want_dy = 0;
    s_mz.scare = 0;
    for ( i = 0; i < MZ_FOXES; i++ )
    {
        s_mz.fox[i].col = (MZ_COLS / 2) - 1 + (i % 3);
        s_mz.fox[i].row = (i < 3) ? 0 : 1;
        s_mz.fox[i].dx = 0;
        s_mz.fox[i].dy = 0;
        s_mz.fox[i].t = 0;
        s_mz.fox[i].pace = MZ_FOX_PACE - (s_game.round - 1);
        if ( s_mz.fox[i].pace < (MZ_OWL_PACE + 1) )
        {
            s_mz.fox[i].pace = MZ_OWL_PACE + 1;
        }
        s_mz.home[i] = 30 + (i * 60);
    }
}

/**
 * @brief Draw the whole garden and everyone in it.
 */
static void mz_draw_all(void)
{
    int32_t col;
    int32_t row;

    for ( row = 0; row < MZ_ROWS; row++ )
    {
        for ( col = 0; col < MZ_COLS; col++ )
        {
            garden_cell_draw(col, row);
        }
    }
}

/**
 * @brief Move the foxes a frame, and see whether one met the owl.
 */
static void mz_foxes_step(void)
{
    int32_t ox = 0;
    int32_t oy = 0;
    int32_t i;

    walker_at(&s_mz.owl, &ox, &oy);
    for ( i = 0; i < s_mz.foxes; i++ )
    {
        walker_t * const f = &s_mz.fox[i];
        int32_t fx = 0;
        int32_t fy = 0;
        int32_t wide;
        int32_t tall;

        if ( s_mz.home[i] > 0 )
        {
            /* Waiting in its den, at the start or after the owl caught it. */
            s_mz.home[i]--;
        }
        else
        {
            const int32_t pace_was = f->pace;

            if ( (s_mz.scare > 0) && (0 == f->t) )
            {
                f->pace = MZ_FOX_PACE + 6;
            }
            else if ( (0 == s_mz.scare) && (0 == f->t) )
            {
                f->pace = MZ_FOX_PACE - (s_game.round - 1);
                if ( f->pace < (MZ_OWL_PACE + 1) )
                {
                    f->pace = MZ_OWL_PACE + 1;
                }
            }
            else
            {
                f->pace = pace_was;
            }
            if ( walker_step(f) )
            {
                fox_turn(i);
            }
        }
        walker_at(f, &fx, &fy);
        wide = fx - ox;
        tall = fy - oy;
        if ( ((wide * wide) + (tall * tall)) < (MZ_TOUCH * MZ_TOUCH) )
        {
            if ( (s_mz.scare > 0) && (0 == s_mz.home[i]) )
            {
                /* The owl caught a scared fox: back to its den it goes, and each one in a row is worth more. */
                walker_erase(f);
                s_mz.chain++;
                s_game.score += (POINTS_FOX * (uint32_t)s_mz.chain) * (uint32_t)s_game.round;
                f->col = MZ_COLS / 2;
                f->row = 0;
                f->dx = 0;
                f->dy = 0;
                f->t = 0;
                s_mz.home[i] = MZ_DEN;
                sfx(SFX_POP);
                (void)kode_haptic_play("click");
                led_flash(COL_SKYBLUE, 300U);
                score_draw(COL_PEARL);
            }
            else if ( 0 == s_mz.home[i] )
            {
                /* A fox caught the owl. */
                s_game.lives--;
                buzz("error");
                led_flash(KODE_RED, 300U);
                s_game.clip_top = 0;
                lives_draw(COL_TOMATO, s_game.band[1]);
                s_game.clip_top = FIELD_TOP;
                if ( s_game.lives > 0 )
                {
                    hold(500U);
                    mz_places();
                    mz_draw_all();
                }
            }
            else
            {
                /* Still in its den. */
            }
        }
    }
    if ( s_mz.scare > 0 )
    {
        s_mz.scare--;
    }
}

/**
 * @brief Draw the owl and the foxes where they are now.
 */
static void mz_walkers_draw(void)
{
    int32_t x = 0;
    int32_t y = 0;
    int32_t i;

    for ( i = 0; i < s_mz.foxes; i++ )
    {
        walker_at(&s_mz.fox[i], &x, &y);
        if ( (s_mz.scare > 0) && (0 == s_mz.home[i]) )
        {
            /* Scared: pale, and blinking when the scare is nearly over. */
            if ( (s_mz.scare > 60) || (0U == ((s_game.frame / 5U) % 2U)) )
            {
                draw_px(&s_spr_fox, x, y, HERO_SCALE, true, COL_SKYBLUE);
            }
            else
            {
                draw_px(&s_spr_fox, x, y, HERO_SCALE, false, 0U);
            }
        }
        else if ( (0 == s_mz.home[i]) || (0U == ((s_game.frame / 6U) % 2U)) )
        {
            draw_px(&s_spr_fox, x, y, HERO_SCALE, false, 0U);
        }
        else
        {
            /* In its den, it flickers. */
        }
    }
    walker_at(&s_mz.owl, &x, &y);
    draw_px(hero_shape(), x, y, HERO_SCALE, false, 0U);
}

/**
 * @brief Set level 9 up and draw its first frame.
 */
static void mz_reset(void)
{
    lives_begin();
    s_game.daysun = false;
    s_game.clip_top = 0;
    s_mz.foxes = 2 + s_game.round;
    if ( s_mz.foxes > MZ_FOXES )
    {
        s_mz.foxes = MZ_FOXES;
    }
    s_mz.chain = 0;
    garden_make();
    mz_places();
    sparks_reset();
    led_dark();

    sky_set(s_garden);
    pips_row_draw(0, 0, COL_SUN);
    lives_draw(COL_TOMATO, s_game.band[1]);
    score_draw(COL_PEARL);
    rect(MZ_LEFT - 6, MZ_TOP - 6, (MZ_COLS * MZ_CELL) + 12, (MZ_ROWS * MZ_CELL) + 12, COL_HEDGE);
    mz_draw_all();
    mz_walkers_draw();
    s_game.clip_top = FIELD_TOP;
}

/**
 * @brief Play level 9 until the garden is empty or the lives run out.
 * @return true when the last firefly was eaten.
 */
static bool mz_play(void)
{
    int32_t i;

    snd_music(&s_trk_maze);
    mz_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && (s_mz.left > 0) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        mz_read();
        walker_erase(&s_mz.owl);
        for ( i = 0; i < s_mz.foxes; i++ )
        {
            walker_erase(&s_mz.fox[i]);
        }
        mz_owl_step();
        mz_foxes_step();
        if ( (s_game.lives > 0) && (s_mz.left > 0) )
        {
            if ( 0U == (s_game.frame % 12U) )
            {
                /* The fireflies glow and dim. */
                mz_draw_all();
            }
            mz_walkers_draw();
        }
        led_service();
        frame_end(frame_start);
    }
    if ( s_mz.left <= 0 )
    {
        s_game.score += POINTS_GARDEN * (uint32_t)s_game.round;
        buzz("success");
        hold(500U);
    }
    led_dark();
    return (s_mz.left <= 0);
}

/* ---- Level 10, Bouncy Owl ---- */

/**
 * @brief What is in a square of the course.
 * @param col Its column.
 * @param row Its row.
 * @return The square's letter; a brick beyond the course.
 */
static char course_at(int32_t col, int32_t row)
{
    char what = '#';

    if ( (col >= 0) && (col < BNC_COLS) && (row >= 0) && (row < BNC_ROWS) )
    {
        what = (char)(s_bnc.tiles[row][col] & (uint8_t)BNC_LETTER);
    }
    return what;
}

/**
 * @brief Whether a square of the course is under water.
 * @param col Its column.
 * @param row Its row.
 * @return true when it is.
 */
static bool course_wet(int32_t col, int32_t row)
{
    bool wet = false;

    if ( (col >= 0) && (col < BNC_COLS) && (row >= 0) && (row < BNC_ROWS) )
    {
        wet = (0U != (s_bnc.tiles[row][col] & (uint8_t)BNC_WET));
    }
    return wet;
}

/**
 * @brief Put something else in a square of the course; the water stays.
 * @param col  Its column.
 * @param row  Its row.
 * @param what The new letter.
 */
static void course_put(int32_t col, int32_t row, char what)
{
    s_bnc.tiles[row][col] = (uint8_t)((s_bnc.tiles[row][col] & (uint8_t)BNC_WET) | (uint8_t)what);
}

/**
 * @brief Whether the owl cannot pass a square: bricks and rubber always, a small hoop while the owl is big.
 * @param what The square's letter.
 * @return true when it cannot.
 */
static bool course_solid(char what)
{
    return ('#' == what) || ('R' == what) || (s_bnc.big && (('o' == what) || ('u' == what)));
}

/**
 * @brief The side of the owl's body.
 * @return BNC_BIG or BNC_SMALL.
 */
static float bnc_size(void)
{
    return s_bnc.big ? (float)BNC_BIG : (float)BNC_SMALL;
}

/**
 * @brief Whether a box touches something the owl cannot pass.
 * @param x Left edge, in the course's own pixels.
 * @param y Top.
 * @param w Width.
 * @param h Height.
 * @return true when it does.
 */
static bool course_blocks(float x, float y, float w, float h)
{
    const int32_t c0 = (int32_t)floorf(x / (float)BNC_TILE);
    const int32_t c1 = (int32_t)floorf(((x + w) - 0.01f) / (float)BNC_TILE);
    const int32_t r0 = (int32_t)floorf(y / (float)BNC_TILE);
    const int32_t r1 = (int32_t)floorf(((y + h) - 0.01f) / (float)BNC_TILE);
    bool blocked = false;
    int32_t c;
    int32_t r;

    for ( r = r0; r <= r1; r++ )
    {
        for ( c = c0; c <= c1; c++ )
        {
            if ( course_solid(course_at(c, r)) )
            {
                blocked = true;
            }
        }
    }
    return blocked;
}

/**
 * @brief How much of the owl is under water.
 * @return Nothing, 0, to all of it, 1.
 */
static float bnc_depth(void)
{
    const float size = bnc_size();
    const int32_t col = (int32_t)((s_bnc.x + (size / 2.0f)) / (float)BNC_TILE);
    int32_t row = (int32_t)(((s_bnc.y + size) - 1.0f) / (float)BNC_TILE);
    float depth = 0.0f;

    if ( course_wet(col, row) )
    {
        /* Up to where the water ends. */
        while ( course_wet(col, row - 1) )
        {
            row--;
        }
        depth = ((s_bnc.y + size) - (float)(row * BNC_TILE)) / size;
        if ( depth > 1.0f )
        {
            depth = 1.0f;
        }
        if ( course_solid(course_at(col, row - 1)) && (depth > 0.5f) )
        {
            /* Water right up to the bricks: no air to float in. */
            depth = 1.0f;
        }
    }
    return depth;
}

/**
 * @brief Read a course into the level: its squares, its hoops, its foes, and where the owl begins.
 */
static void course_load(void)
{
    /* Three courses, one a stage in turn. '#' brick, 'R' rubber, '~' water, '^' and 'v' thorns, 'o' a small hoop,
     * 'O' a large one, two squares high, 'P' a pump, 'D' a valve, 'c' a crystal to begin again at, '+' a life,
     * 's' speed, 'j' a higher jump, 'x' and 'y' a foe that goes across or up and down, 'S' the start, 'E' the way out. */
    static const char * const courses[BNC_COURSES][BNC_ROWS] = {
        {
            "################################################################",
            "################################################################",
            "################################################################",
            "################################################################",
            "################################################################",
            "################################################################",
            "################################################################",
            "######################.........................vv..######......#",
            "################...................................######......#",
            "################...................................######......#",
            "################...............O...................######......#",
            "################+.o.......c.P....D........c..D.......o.........#",
            "######################...##########~~~~~~################...y..#",
            "###############..........##########~~~~~~################......#",
            "#........................##########~~~~~~################......#",
            "#........................##########~~~~~~################......#",
            "#........................##########~~\357~~\320################......#",
            "#........................################################......#",
            "#.S....o..^^...#######RR#################################..^..E#",
            "################################################################",
        },
        {
            "################################################################",
            "#..........##################################..................#",
            "#..........###################...vv.................x..........#",
            "#..........###################.................................#",
            "#.S...o....###################..........................O......#",
            "#########..###################.+....o...D.....c..^^............#",
            "#########..################################..################..#",
            "#########..################################..################..#",
            "#########..################################..################..#",
            "#########..###############...................################..#",
            "#########..###############...................################..#",
            "#########..###############............O......################..#",
            "#########..###############..........c........################..#",
            "#########..###############~~~~~~~~~########RR################..#",
            "#....................#####~~~~~~~~~#############.....y.........#",
            "#....................#####~~~\370~~~~~#############...............#",
            "#....................#####~~~~~~~~~#############...............#",
            "#.o..^^.....c..^^......o..~~~~~~~\320~#############.E......^^.....#",
            "################################################################",
            "################################################################",
        },
        {
            "################################################################",
            "############..........x........######...########################",
            "############.....O.............######...################.......#",
            "############...c...........D.....o......################.......#",
            "############~~#######################...################.......#",
            "############~~#######################...################...O...#",
            "############~~#######################.....................c....#",
            "############~~#######################.....................###..#",
            "############~~#######################.....................###..#",
            "############~~#######################.....................###..#",
            "############~~#######################.c..s..^^^^^...o..j..###..#",
            "############~~###############################################..#",
            "#..........#~~###############################################..#",
            "#..........#~~##########################......o................#",
            "#..........#~~##########################...........y...........#",
            "#.S..o.....#~~##########################...x...................#",
            "########~~~~~~##########################.......................#",
            "########~~~~~~##########################.E.............^^......#",
            "########~~\357~~\320################################R#################",
            "################################################################",
        },
    };
    const char * const * const rows = courses[(uint32_t)(s_game.round - 1) % (uint32_t)BNC_COURSES];
    int32_t col;
    int32_t row;

    s_bnc.hoops = 0;
    s_bnc.got = 0;
    s_bnc.foes = 0;
    for ( row = 0; row < BNC_ROWS; row++ )
    {
        for ( col = 0; col < BNC_COLS; col++ )
        {
            uint8_t raw = (uint8_t)rows[row][col];
            char what;

            if ( (uint8_t)'~' == raw )
            {
                raw = (uint8_t)BNC_WET | (uint8_t)'.';
            }
            what = (char)(raw & (uint8_t)BNC_LETTER);
            if ( ('o' == what) || ('O' == what) )
            {
                s_bnc.hoops++;
            }
            else if ( 'S' == what )
            {
                s_bnc.home_x = (float)(col * BNC_TILE);
                s_bnc.home_y = (float)(row * BNC_TILE);
                what = '.';
            }
            else if ( ('x' == what) || ('y' == what) )
            {
                if ( s_bnc.foes < BNC_FOES )
                {
                    s_bnc.foe_x[s_bnc.foes] = (float)(col * BNC_TILE);
                    s_bnc.foe_y[s_bnc.foes] = (float)(row * BNC_TILE);
                    s_bnc.foe_down[s_bnc.foes] = ('y' == what);
                    s_bnc.foe_v[s_bnc.foes] = BNC_FOE_PACE + (0.3f * (float)((s_game.round - 1) / BNC_COURSES));
                    s_bnc.foes++;
                }
                what = '.';
            }
            else
            {
                /* Kept as it is. */
            }
            s_bnc.tiles[row][col] = (uint8_t)((raw & (uint8_t)BNC_WET) | (uint8_t)what);
        }
    }
    /* The lower half of each large hoop. */
    for ( row = 0; row < (BNC_ROWS - 1); row++ )
    {
        for ( col = 0; col < BNC_COLS; col++ )
        {
            if ( 'O' == course_at(col, row) )
            {
                course_put(col, row + 1, '0');
            }
        }
    }
    s_bnc.home_big = false;
}

/**
 * @brief Put the owl back where it last began, at rest, the size it was there.
 */
static void bnc_home(void)
{
    s_bnc.big = s_bnc.home_big;
    s_bnc.x = s_bnc.home_x + (((float)BNC_TILE - bnc_size()) / 2.0f);
    s_bnc.y = (s_bnc.home_y + (float)BNC_TILE) - bnc_size();
    s_bnc.vx = 0.0f;
    s_bnc.vy = 0.0f;
    s_bnc.spring = 0.0f;
    s_bnc.ground = false;
    s_bnc.wet = false;
    s_bnc.fast = 0;
    s_bnc.high = 0;
    s_bnc.shield = SHIELD_FRAMES / 2;
}

/**
 * @brief The owl is popped: a life less, a burst of feathers, and in a moment back to where it last began.
 */
static void bnc_pop(void)
{
    if ( (0 == s_bnc.shield) && (0 == s_bnc.pop) )
    {
        const float half = bnc_size() / 2.0f;

        s_game.lives--;
        buzz("error");
        sfx(SFX_POP);
        led_flash(KODE_RED, 300U);
        sparks_burst((int32_t)((s_bnc.x + half) - s_bnc.cam_x), BNC_TOP + (int32_t)((s_bnc.y + half) - s_bnc.cam_y), 22, 46U,
                     COL_BNC_FEATHER);
        s_game.clip_top = 0;
        lives_draw(COL_LIME, s_game.band[1]);
        s_game.clip_top = FIELD_TOP;
        s_bnc.pop = BNC_POP;
    }
}

/**
 * @brief Blow the owl up, or let its air out, where there is room for it.
 * @param big true for the big owl.
 */
static void bnc_resize(bool big)
{
    static const int8_t shifts[5] = { 0, -8, 8, -16, 16 };
    const float was = bnc_size();
    const float mid = s_bnc.x + (was / 2.0f);
    const float feet = s_bnc.y + was;
    const float size = big ? (float)BNC_BIG : (float)BNC_SMALL;
    const bool before = s_bnc.big;
    bool fits = false;
    int32_t i;

    s_bnc.big = big;
    for ( i = 0; (i < 5) && (!fits); i++ )
    {
        const float x = (mid - (size / 2.0f)) + (float)shifts[i];

        if ( !course_blocks(x, feet - size, size, size) )
        {
            s_bnc.x = x;
            s_bnc.y = feet - size;
            fits = true;
        }
    }
    if ( fits )
    {
        buzz("double");
        sfx(big ? SFX_WHOOSH : SFX_TWO);
        led_flash(big ? COL_MINT : COL_VIOLET, 260U);
        sparks_burst((int32_t)(mid - s_bnc.cam_x), BNC_TOP + (int32_t)((feet - (size / 2.0f)) - s_bnc.cam_y), 10, 30U,
                     big ? COL_MINT : COL_VIOLET);
    }
    else
    {
        s_bnc.big = before;
    }
}

/**
 * @brief Read the player and move the owl a frame: it rolls, jumps, bounces where it lands, and floats or sinks in water.
 */
static void bnc_move(void)
{
    const kode_buttons_t pad = kode_button_read_all();
    const float size = bnc_size();
    const float depth = bnc_depth();
    float top_speed = BNC_VX_MAX;
    float accel = BNC_ACCEL;
    float jump_speed = s_bnc.big ? BNC_JUMP_BIG : BNC_JUMP;
    float lift = s_bnc.big ? BNC_LIFT_BIG : BNC_LIFT_SMALL;
    int32_t side = 0;
    bool jump = pad.up || pad.top;
    bool afloat;
    int16_t touch_x = 0;
    int16_t touch_y = 0;

    if ( pad.left )
    {
        side = -1;
    }
    if ( pad.right )
    {
        side = 1;
    }
    /* A finger on the glass: the owl rolls towards it, and jumps when it is above the owl. */
    if ( kode_touch_read(&touch_x, &touch_y) )
    {
        const float middle = (s_bnc.x - s_bnc.cam_x) + (size / 2.0f);

        if ( (float)touch_x < (middle - 22.0f) )
        {
            side = -1;
        }
        if ( (float)touch_x > (middle + 22.0f) )
        {
            side = 1;
        }
        if ( (float)touch_y < (((float)BNC_TOP + (s_bnc.y - s_bnc.cam_y)) - 30.0f) )
        {
            jump = true;
        }
    }
    if ( s_bnc.fast > 0 )
    {
        top_speed = BNC_VX_FAST;
        accel = BNC_ACCEL_FAST;
    }
    if ( s_bnc.high > 0 )
    {
        jump_speed = BNC_JUMP_HIGH;
    }
    if ( depth > 0.5f )
    {
        top_speed *= BNC_VX_WET;
        if ( !s_bnc.big )
        {
            jump_speed = BNC_JUMP_WET;
        }
    }
    if ( 0 != side )
    {
        s_bnc.vx += (float)side * accel;
    }
    else
    {
        s_bnc.vx *= BNC_ROLL;
    }
    if ( s_bnc.vx > top_speed )
    {
        s_bnc.vx = top_speed;
    }
    if ( s_bnc.vx < -top_speed )
    {
        s_bnc.vx = -top_speed;
    }
    /* The big owl floats: from the top of the water it can jump as from the ground. */
    afloat = s_bnc.big && (depth > 0.25f) && (depth < 0.95f) && (s_bnc.vy > -2.0f);
    if ( jump && (s_bnc.ground || afloat) )
    {
        s_bnc.vy = -jump_speed;
        s_bnc.ground = false;
        sfx(SFX_JUMP);
    }
    s_bnc.vy += BNC_GRAVITY * (1.0f - (lift * depth));
    if ( depth > 0.0f )
    {
        s_bnc.vy *= BNC_WET_DRAG;
        if ( (!s_bnc.big) && (depth > 0.5f) && (s_bnc.vy > BNC_SINK_MAX) )
        {
            s_bnc.vy = BNC_SINK_MAX;
        }
        if ( (!s_bnc.wet) && (s_bnc.vy > 2.0f) )
        {
            /* Into the water with a splash. */
            sparks_burst((int32_t)((s_bnc.x + (size / 2.0f)) - s_bnc.cam_x), BNC_TOP + (int32_t)((s_bnc.y + size) - s_bnc.cam_y), 10, 30U,
                         COL_BNC_WATER_LIT);
            sfx(SFX_TICK);
        }
        else if ( (depth >= 1.0f) && (0U == (s_game.frame % 14U)) )
        {
            /* A bubble. */
            spark_add((s_bnc.x + (size / 2.0f)) - s_bnc.cam_x, ((float)BNC_TOP + s_bnc.y) - s_bnc.cam_y, 0.0f, -1.4f, 16, 3, COL_BNC_WATER_LIT);
        }
        else
        {
            /* Quiet water. */
        }
    }
    s_bnc.wet = (depth > 0.0f);
    if ( s_bnc.vy > BNC_VY_MAX )
    {
        s_bnc.vy = BNC_VY_MAX;
    }

    /* Sideways first, then up or down, each stopped at the edge of what is in the way. */
    s_bnc.x += s_bnc.vx;
    if ( course_blocks(s_bnc.x, s_bnc.y, size, size) )
    {
        if ( s_bnc.vx > 0.0f )
        {
            s_bnc.x = (floorf((s_bnc.x + size) / (float)BNC_TILE) * (float)BNC_TILE) - size;
        }
        else
        {
            s_bnc.x = (floorf(s_bnc.x / (float)BNC_TILE) + 1.0f) * (float)BNC_TILE;
        }
        if ( course_blocks(s_bnc.x, s_bnc.y, size, size) )
        {
            s_bnc.x -= s_bnc.vx;
        }
        s_bnc.vx = ((s_bnc.vx > 3.0f) || (s_bnc.vx < -3.0f)) ? (-s_bnc.vx * 0.3f) : 0.0f;
    }
    s_bnc.y += s_bnc.vy;
    s_bnc.ground = false;
    if ( course_blocks(s_bnc.x, s_bnc.y, size, size) )
    {
        const float fall = s_bnc.vy;

        if ( fall > 0.0f )
        {
            const int32_t under = (int32_t)floorf((s_bnc.y + size) / (float)BNC_TILE);
            const int32_t c0 = (int32_t)((s_bnc.x + 2.0f) / (float)BNC_TILE);
            const int32_t c1 = (int32_t)(((s_bnc.x + size) - 2.0f) / (float)BNC_TILE);

            s_bnc.y = ((float)under * (float)BNC_TILE) - size;
            if ( course_blocks(s_bnc.x, s_bnc.y, size, size) )
            {
                s_bnc.y = (s_bnc.y + (float)BNC_TILE) - fall;
            }
            if ( ('R' == course_at(c0, under)) || ('R' == course_at(c1, under)) )
            {
                /* Rubber: every bounce with the jump held is higher than the last. */
                float up = (s_bnc.spring > fall) ? s_bnc.spring : fall;

                if ( up < (jump_speed * 0.8f) )
                {
                    up = jump_speed * 0.8f;
                }
                up *= jump ? BNC_RUBBER_GAIN : BNC_RUBBER_KEEP;
                if ( up > BNC_RUBBER_MAX )
                {
                    up = BNC_RUBBER_MAX;
                }
                s_bnc.vy = -up;
                s_bnc.spring = up;
                sfx(SFX_BOUNCE);
            }
            else
            {
                /* Down onto a brick: a hard landing bounces, a soft one rests. */
                if ( fall > BNC_BOUNCE_FROM )
                {
                    s_bnc.vy = -fall * BNC_BOUNCE;
                    sfx(SFX_LAND);
                }
                else
                {
                    s_bnc.vy = 0.0f;
                }
                s_bnc.ground = true;
                s_bnc.spring = 0.0f;
            }
        }
        else
        {
            s_bnc.y = (floorf(s_bnc.y / (float)BNC_TILE) + 1.0f) * (float)BNC_TILE;
            if ( course_blocks(s_bnc.x, s_bnc.y, size, size) )
            {
                s_bnc.y = (s_bnc.y - (float)BNC_TILE) - fall;
            }
            s_bnc.vy = 0.0f;
        }
    }
    s_bnc.turn += s_bnc.vx;
}

/**
 * @brief Whether a box touches the owl's body.
 * @param x Left edge, in the course's own pixels.
 * @param y Top.
 * @param w Width.
 * @param h Height.
 * @return true when it does.
 */
static bool bnc_hits(float x, float y, float w, float h)
{
    const float size = bnc_size();

    return (s_bnc.x < (x + w)) && ((s_bnc.x + size) > x) && (s_bnc.y < (y + h)) && ((s_bnc.y + size) > y);
}

/**
 * @brief A hoop is collected: points, and the last one opens the way out.
 */
static void bnc_hoop_got(void)
{
    s_bnc.got++;
    s_game.score += POINTS_HOOP * (uint32_t)s_game.round;
    buzz("click");
    sfx(SFX_PICK);
    led_flash(COL_SUN, 220U);
    s_game.clip_top = 0;
    pips_row_draw((s_bnc.got * RUN_CELLS) / s_bnc.hoops, ((s_bnc.got * RUN_CELLS) / s_bnc.hoops) / WAVE_CELLS, COL_SUN);
    s_game.clip_top = FIELD_TOP;
    score_draw(KODE_WHITE);
    if ( s_bnc.got >= s_bnc.hoops )
    {
        sfx(SFX_WIN);
    }
}

/**
 * @brief See what the owl touches: hoops, crystals, pumps and valves, thorns, the way out.
 * @return true when the owl went out through the open way out.
 */
static bool bnc_touch(void)
{
    const float size = bnc_size();
    const int32_t mid_col = (int32_t)((s_bnc.x + (size / 2.0f)) / (float)BNC_TILE);
    const int32_t mid_row = (int32_t)((s_bnc.y + (size / 2.0f)) / (float)BNC_TILE);
    const int32_t c0 = (int32_t)((s_bnc.x + 3.0f) / (float)BNC_TILE);
    const int32_t c1 = (int32_t)(((s_bnc.x + size) - 3.0f) / (float)BNC_TILE);
    const int32_t r0 = (int32_t)((s_bnc.y + 3.0f) / (float)BNC_TILE);
    const int32_t r1 = (int32_t)(((s_bnc.y + size) - 3.0f) / (float)BNC_TILE);
    bool out = false;
    int32_t col;
    int32_t row;

    for ( row = r0; row <= r1; row++ )
    {
        for ( col = c0; col <= c1; col++ )
        {
            const char what = course_at(col, row);
            const float x = (float)(col * BNC_TILE);
            const float y = (float)(row * BNC_TILE);
            const bool middle = (col == mid_col) && (row == mid_row);

            if ( ('o' == what) && middle && (!s_bnc.big) )
            {
                course_put(col, row, 'u');
                bnc_hoop_got();
            }
            else if ( (('O' == what) || ('0' == what)) && middle )
            {
                const int32_t top = ('O' == what) ? row : (row - 1);

                course_put(col, top, 'U');
                course_put(col, top + 1, 'V');
                bnc_hoop_got();
            }
            else if ( 'c' == what )
            {
                /* A crystal: from now on the owl begins again here, the size it is now. */
                course_put(col, row, 'C');
                s_bnc.home_x = x;
                s_bnc.home_y = y;
                s_bnc.home_big = s_bnc.big;
                s_game.score += POINTS_CRYSTAL;
                score_draw(KODE_WHITE);
                buzz("double");
                sfx(SFX_TWO);
                led_flash(COL_AQUA, 300U);
            }
            else if ( '+' == what )
            {
                course_put(col, row, '.');
                if ( s_game.lives < LIVES )
                {
                    s_game.lives++;
                    s_game.clip_top = 0;
                    lives_draw(COL_LIME, s_game.band[1]);
                    s_game.clip_top = FIELD_TOP;
                }
                else
                {
                    s_game.score += POINTS_SPARE_LIFE;
                    score_draw(KODE_WHITE);
                }
                buzz("double");
                sfx(SFX_LETTER);
                led_flash(COL_LIME, 300U);
            }
            else if ( ('s' == what) || ('j' == what) )
            {
                int32_t * const clock = ('s' == what) ? &s_bnc.fast : &s_bnc.high;

                if ( *clock < (BNC_BOOST - 20) )
                {
                    buzz("click");
                    sfx(SFX_WHOOSH);
                }
                *clock = BNC_BOOST;
            }
            else if ( ('P' == what) && (!s_bnc.big) )
            {
                bnc_resize(true);
            }
            else if ( ('D' == what) && s_bnc.big )
            {
                bnc_resize(false);
            }
            else if ( ('^' == what) && bnc_hits(x + 5.0f, y + 15.0f, 22.0f, 17.0f) )
            {
                bnc_pop();
            }
            else if ( ('v' == what) && bnc_hits(x + 5.0f, y, 22.0f, 17.0f) )
            {
                bnc_pop();
            }
            else if ( ('E' == what) && middle && (s_bnc.got >= s_bnc.hoops) )
            {
                out = true;
            }
            else
            {
                /* Nothing to touch here. */
            }
        }
    }
    return out;
}

/**
 * @brief Move the foes a frame, to and fro between whatever is in their way, and see whether one touched the owl.
 */
static void bnc_foes_step(void)
{
    int32_t i;

    for ( i = 0; i < s_bnc.foes; i++ )
    {
        const float v = s_bnc.foe_v[i];
        float x = s_bnc.foe_x[i];
        float y = s_bnc.foe_y[i];
        int32_t col;
        int32_t row;

        if ( s_bnc.foe_down[i] )
        {
            y += v;
            col = (int32_t)(x / (float)BNC_TILE);
            row = (int32_t)floorf((y + ((v > 0.0f) ? ((float)BNC_TILE - 0.5f) : 0.0f)) / (float)BNC_TILE);
        }
        else
        {
            x += v;
            col = (int32_t)floorf((x + ((v > 0.0f) ? ((float)BNC_TILE - 0.5f) : 0.0f)) / (float)BNC_TILE);
            row = (int32_t)(y / (float)BNC_TILE);
        }
        if ( '.' == course_at(col, row) )
        {
            s_bnc.foe_x[i] = x;
            s_bnc.foe_y[i] = y;
        }
        else
        {
            s_bnc.foe_v[i] = -v;
        }
        if ( (0 == s_bnc.pop) && bnc_hits(s_bnc.foe_x[i] + 6.0f, s_bnc.foe_y[i] + 6.0f, 20.0f, 20.0f) )
        {
            bnc_pop();
        }
    }
}

/**
 * @brief Draw a hoop, or the half of it that is in front of the owl.
 * @param x     Left edge of its square on the glass.
 * @param y     Top.
 * @param large true for a large hoop, two squares high.
 * @param live  false once it is collected.
 * @param front true for the half in front, false for the half behind.
 */
static void hoop_draw(int32_t x, int32_t y, bool large, bool live, bool front)
{
    const int32_t w = large ? 22 : 14;
    const int32_t h = large ? (2 * BNC_TILE) : BNC_TILE;
    const int32_t left = (x + (BNC_TILE / 2)) - (w / 2);
    const kode_color_t lit = live ? COL_SUN : COL_GREY;
    const kode_color_t low = live ? COL_BNC_HOOP_LOW : COL_BNC_HOOP_DEAD;

    if ( front )
    {
        mrect((left + w) - 4, y + 4, 4, h - 8, lit);
        mrect((left + w) - 6, y + 2, 3, 3, lit);
        mrect((left + w) - 6, (y + h) - 5, 3, 3, lit);
    }
    else
    {
        mrect(left + 3, y + 1, w - 7, 3, low);
        mrect(left + 3, (y + h) - 4, w - 7, 3, low);
        mrect(left, y + 4, 4, h - 8, low);
    }
}

/**
 * @brief Draw what stands in a square of the course, other than bricks and hoops.
 * @param what Its letter.
 * @param x    Left edge on the glass.
 * @param y    Top.
 * @param col  Its column, for what moves out of step with its neighbours.
 */
static void thing_draw(char what, int32_t x, int32_t y, int32_t col)
{
    const uint32_t beat = (s_game.frame / 6U) + (uint32_t)col;
    int32_t i;

    if ( 'R' == what )
    {
        mrect(x, y, BNC_TILE, BNC_TILE, COL_BNC_RUBBER);
        mrect(x, y, BNC_TILE, 5, COL_BNC_RUBBER_LIT);
        mrect(x + 6, y + 12, 20, 3, COL_BNC_RUBBER_LOW);
        mrect(x + 6, y + 21, 20, 3, COL_BNC_RUBBER_LOW);
    }
    else if ( '^' == what )
    {
        for ( i = 0; i < 4; i++ )
        {
            mrect(x + (i * 8) + 3, y + 14, 2, 6, COL_PEARL);
            mrect(x + (i * 8) + 2, y + 20, 4, 6, COL_GREY);
            mrect(x + (i * 8) + 1, y + 26, 6, 6, COL_GREY);
        }
    }
    else if ( 'v' == what )
    {
        for ( i = 0; i < 4; i++ )
        {
            mrect(x + (i * 8) + 1, y, 6, 6, COL_GREY);
            mrect(x + (i * 8) + 2, y + 6, 4, 6, COL_GREY);
            mrect(x + (i * 8) + 3, y + 12, 2, 6, COL_PEARL);
        }
    }
    else if ( ('P' == what) || ('D' == what) )
    {
        /* A pump breathes out, a valve breathes in; the arrow says which. */
        const bool pump = ('P' == what);
        const kode_color_t body = pump ? COL_MINT : COL_VIOLET;
        const int32_t breath = (int32_t)(beat % 2U) * 2;

        mrect(x + 3, y + 27, 26, 5, COL_GREY);
        mrect(x + 7, (y + 15) - breath, 18, 12 + breath, body);
        mrect(x + 7, (y + 15) - breath, 18, 3, KODE_WHITE);
        mrect(x + 14, y + 4, 4, 8, KODE_WHITE);
        if ( pump )
        {
            mrect(x + 11, y + 4, 10, 3, KODE_WHITE);
            mrect(x + 13, y + 1, 6, 3, KODE_WHITE);
        }
        else
        {
            mrect(x + 11, y + 9, 10, 3, KODE_WHITE);
            mrect(x + 13, y + 12, 6, 3, KODE_WHITE);
        }
    }
    else if ( ('c' == what) || ('C' == what) )
    {
        const kode_color_t gem = ('C' == what) ? COL_AQUA : COL_GREY;

        mrect(x + 12, y + 4, 8, 4, gem);
        mrect(x + 8, y + 8, 16, 10, gem);
        mrect(x + 12, y + 18, 8, 6, gem);
        mrect(x + 14, y + 24, 4, 4, gem);
        mrect(x + 11, y + 9, 4, 5, KODE_WHITE);
        mrect(x + 8, y + 29, 16, 3, COL_GREY);
    }
    else if ( '+' == what )
    {
        draw_px(&s_spr_feather, x + 7, (y + 6) - (int32_t)s_bob[beat % (uint32_t)PRIZE_BOB], 2, false, 0U);
    }
    else if ( 's' == what )
    {
        for ( i = 0; i < 2; i++ )
        {
            const int32_t at = x + 4 + (i * 12) + ((int32_t)(beat % 2U) * 2);

            mrect(at, y + 8, 5, 5, COL_ORANGE);
            mrect(at + 4, y + 13, 5, 6, COL_ORANGE);
            mrect(at, y + 19, 5, 5, COL_ORANGE);
        }
    }
    else if ( 'j' == what )
    {
        for ( i = 0; i < 2; i++ )
        {
            const int32_t at = (y + 6 + (i * 12)) - ((int32_t)(beat % 2U) * 2);

            mrect(x + 13, at, 6, 5, COL_LIME);
            mrect(x + 8, at + 4, 6, 5, COL_LIME);
            mrect(x + 18, at + 4, 6, 5, COL_LIME);
        }
    }
    else if ( 'E' == what )
    {
        const bool open = (s_bnc.got >= s_bnc.hoops);

        mrect(x + 1, y - 10, 30, 42, open ? COL_SUN : COL_GREY);
        mrect(x + 5, y - 6, 22, 38, open ? KODE_WHITE : COL_BNC_BACK);
        if ( open )
        {
            if ( 0U == (beat % 2U) )
            {
                mrect(x + 10, y + 2, 12, 22, COL_SUN);
            }
        }
        else
        {
            for ( i = 0; i < 3; i++ )
            {
                mrect(x + 8 + (i * 7), y - 6, 3, 38, COL_GREY);
            }
        }
    }
    else
    {
        /* Nothing stands here. */
    }
}

/**
 * @brief Draw a frame of level 10: the wall behind, the water, the bricks and what stands between them, the foes, the owl.
 */
static void bnc_draw(void)
{
    const int32_t cam_x = (int32_t)s_bnc.cam_x;
    const int32_t cam_y = (int32_t)s_bnc.cam_y;
    const int32_t col0 = cam_x / BNC_TILE;
    const int32_t col1 = (cam_x + GLASS_W - 1) / BNC_TILE;
    const int32_t row0 = cam_y / BNC_TILE;
    const int32_t row1 = (cam_y + BNC_VIEW - 1) / BNC_TILE;
    int32_t col;
    int32_t row;
    int32_t i;

    /* The wall far behind, which slides half as fast as the course. */
    sky_erase(0, BNC_TOP, GLASS_W, BNC_VIEW);
    for ( row = -((cam_y / 2) % BNC_FAR); row < BNC_VIEW; row += BNC_FAR )
    {
        for ( col = -((cam_x / 2) % BNC_FAR); col < GLASS_W; col += BNC_FAR )
        {
            mrect(col + 6, BNC_TOP + row + 10, 24, 2, COL_BNC_FAR);
            mrect(col + 6, BNC_TOP + row + 12, 2, 10, COL_BNC_FAR);
            mrect(col + 38, BNC_TOP + row + 42, 24, 2, COL_BNC_FAR);
            mrect(col + 60, BNC_TOP + row + 44, 2, 10, COL_BNC_FAR);
        }
    }
    for ( row = row0; row <= row1; row++ )
    {
        const int32_t y = BNC_TOP + ((row * BNC_TILE) - cam_y);

        for ( col = col0; col <= col1; col++ )
        {
            const char what = course_at(col, row);
            const int32_t x = (col * BNC_TILE) - cam_x;

            if ( '#' == what )
            {
                if ( (col == col0) || ('#' != course_at(col - 1, row)) )
                {
                    /* A run of bricks is one slab with its joints drawn on it. */
                    int32_t end = col;

                    while ( (end < col1) && ('#' == course_at(end + 1, row)) )
                    {
                        end++;
                    }
                    mrect(x, y, ((end - col) + 1) * BNC_TILE, BNC_TILE, COL_BNC_BRICK);
                    mrect(x, y + 14, ((end - col) + 1) * BNC_TILE, 2, COL_BNC_BRICK_LOW);
                    mrect(x, y + 30, ((end - col) + 1) * BNC_TILE, 2, COL_BNC_BRICK_LOW);
                }
            }
            else if ( course_wet(col, row) )
            {
                mrect(x, y, BNC_TILE, BNC_TILE, COL_BNC_WATER);
                if ( (!course_wet(col, row - 1)) && ('#' != course_at(col, row - 1)) )
                {
                    /* The top of the water laps. */
                    mrect(x + ((0U == (((s_game.frame / 10U) + (uint32_t)col) % 2U)) ? 0 : 16), y, 16, 3, COL_BNC_WATER_LIT);
                }
            }
            else
            {
                /* Air. */
            }
        }
        for ( col = col0; col <= col1; col++ )
        {
            const char what = course_at(col, row);
            const int32_t x = (col * BNC_TILE) - cam_x;

            if ( '#' == what )
            {
                mrect(x + 15, y, 2, 14, COL_BNC_BRICK_LOW);
                mrect(x + 30, y + 16, 2, 14, COL_BNC_BRICK_LOW);
                if ( !course_solid(course_at(col, row - 1)) )
                {
                    mrect(x, y, BNC_TILE, 3, COL_BNC_BRICK_LIT);
                }
            }
            else if ( ('o' == what) || ('u' == what) )
            {
                hoop_draw(x, y, false, ('o' == what), false);
            }
            else if ( ('O' == what) || ('U' == what) )
            {
                hoop_draw(x, y, true, ('O' == what), false);
            }
            else
            {
                thing_draw(what, x, y, col);
            }
        }
    }
    for ( i = 0; i < s_bnc.foes; i++ )
    {
        const int32_t x = (int32_t)s_bnc.foe_x[i] - cam_x;
        const int32_t y = BNC_TOP + ((int32_t)s_bnc.foe_y[i] - cam_y);

        if ( (x > -BNC_TILE) && (x < GLASS_W) && (y > (BNC_TOP - BNC_TILE)) && (y < GLASS_H) )
        {
            /* A ball of spines that breathes as it goes. */
            const int32_t puff = (int32_t)((s_game.frame / 6U) % 2U);

            mrect(x + 14, y + 1 + puff, 4, 30 - (2 * puff), COL_PEARL);
            mrect(x + 1 + puff, y + 14, 30 - (2 * puff), 4, COL_PEARL);
            mrect(x + 5, y + 5, 4, 4, COL_PEARL);
            mrect(x + 23, y + 5, 4, 4, COL_PEARL);
            mrect(x + 5, y + 23, 4, 4, COL_PEARL);
            mrect(x + 23, y + 23, 4, 4, COL_PEARL);
            mrect(x + 6, y + 6, 20, 20, COL_VIOLET);
            mrect(x + 9, y + 12, 5, 5, KODE_WHITE);
            mrect(x + 18, y + 12, 5, 5, KODE_WHITE);
            mrect(x + 11, y + 14, 2, 3, COL_BLACK);
            mrect(x + 20, y + 14, 2, 3, COL_BLACK);
        }
    }
    /* The owl rolls: it turns a quarter for every stretch it has rolled. After a pop it is away, then flickers. */
    if ( (0 == s_bnc.pop) && ((0 == s_bnc.shield) || (0U == ((s_game.frame / 3U) % 2U))) )
    {
        int32_t quarter = ((int32_t)(s_bnc.turn / (s_bnc.big ? 40.0f : 26.0f))) % 4;

        if ( quarter < 0 )
        {
            quarter += 4;
        }
        draw_px_turned(&s_spr_owl, ((int32_t)s_bnc.x - BNC_INSET) - cam_x, BNC_TOP + (((int32_t)s_bnc.y - BNC_INSET) - cam_y),
                       s_bnc.big ? (HERO_SCALE + 1) : HERO_SCALE, quarter);
    }
    /* The near half of every hoop goes over the owl, so the owl is seen to go through. */
    for ( row = row0 - 1; row <= row1; row++ )
    {
        for ( col = col0; col <= col1; col++ )
        {
            const char what = course_at(col, row);
            const int32_t x = (col * BNC_TILE) - cam_x;
            const int32_t y = BNC_TOP + ((row * BNC_TILE) - cam_y);

            if ( ('o' == what) || ('u' == what) )
            {
                hoop_draw(x, y, false, ('o' == what), true);
            }
            else if ( ('O' == what) || ('U' == what) )
            {
                hoop_draw(x, y, true, ('O' == what), true);
            }
            else
            {
                /* No hoop. */
            }
        }
    }
    sparks_draw();
    /* How long the speed and the higher jump still last. */
    mrect(12, BNC_TOP + 8, (s_bnc.fast * 96) / BNC_BOOST, 5, COL_ORANGE);
    mrect(12, BNC_TOP + 16, (s_bnc.high * 96) / BNC_BOOST, 5, COL_LIME);
}

/**
 * @brief Slide the course so the owl stays in the middle of the glass.
 * @param at_once true to jump there, false to follow smoothly.
 */
static void bnc_camera(bool at_once)
{
    const float half = bnc_size() / 2.0f;
    float want_x = (s_bnc.x + half) - ((float)GLASS_W / 2.0f);
    float want_y = (s_bnc.y + half) - ((float)BNC_VIEW / 2.0f);

    if ( want_x < 0.0f )
    {
        want_x = 0.0f;
    }
    if ( want_x > (float)((BNC_COLS * BNC_TILE) - GLASS_W) )
    {
        want_x = (float)((BNC_COLS * BNC_TILE) - GLASS_W);
    }
    if ( want_y < 0.0f )
    {
        want_y = 0.0f;
    }
    if ( want_y > (float)((BNC_ROWS * BNC_TILE) - BNC_VIEW) )
    {
        want_y = (float)((BNC_ROWS * BNC_TILE) - BNC_VIEW);
    }
    if ( at_once )
    {
        s_bnc.cam_x = want_x;
        s_bnc.cam_y = want_y;
    }
    else
    {
        s_bnc.cam_x += (want_x - s_bnc.cam_x) * 0.2f;
        s_bnc.cam_y += (want_y - s_bnc.cam_y) * 0.2f;
    }
}

/**
 * @brief Set level 10 up and draw its first frame.
 */
static void bnc_reset(void)
{
    lives_begin();
    s_game.daysun = false;
    s_game.clip_top = FIELD_TOP;
    course_load();
    bnc_home();
    s_bnc.shield = 0;
    s_bnc.pop = 0;
    s_bnc.turn = 0.0f;
    bnc_camera(true);
    sparks_reset();
    led_dark();

    sky_set(s_cellar);
    s_game.clip_top = 0;
    pips_row_draw(0, 0, COL_SUN);
    lives_draw(COL_LIME, s_game.band[1]);
    s_game.clip_top = FIELD_TOP;
    score_draw(KODE_WHITE);
    bnc_draw();
}

/**
 * @brief Play a frame of level 10, without drawing it.
 * @return true when the owl went out.
 */
static bool bnc_step(void)
{
    bool out = false;

    if ( s_bnc.pop > 0 )
    {
        s_bnc.pop--;
        if ( (0 == s_bnc.pop) && (s_game.lives > 0) )
        {
            bnc_home();
        }
    }
    else
    {
        bnc_move();
        out = bnc_touch();
    }
    bnc_foes_step();
    if ( s_bnc.shield > 0 )
    {
        s_bnc.shield--;
    }
    if ( s_bnc.fast > 0 )
    {
        s_bnc.fast--;
    }
    if ( s_bnc.high > 0 )
    {
        s_bnc.high--;
    }
    return out;
}

/**
 * @brief Play level 10 until the owl is out of the course or the lives run out.
 * @return true when the owl went out.
 */
static bool bnc_play(void)
{
    bool out = false;

    snd_music(&s_trk_bounce);
    bnc_reset();
    buttons_flush();
    while ( ((s_game.lives > 0) || (s_bnc.pop > 0)) && (!out) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        sparks_move();
        out = bnc_step();
        bnc_camera(false);
        bnc_draw();
        led_service();
        frame_end(frame_start);
    }
    if ( out )
    {
        s_game.score += POINTS_COURSE * (uint32_t)s_game.round;
        buzz("success");
        hold(500U);
    }
    led_dark();
    return out;
}

/* ---- Level 11, Owl Stack ---- */

/**
 * @brief Where the block on the hook hangs now: it swings like a pendulum.
 * @param x Receives its left edge.
 * @param y Receives its top.
 */
static void hook_at(int32_t *x, int32_t *y)
{
    const float swing = sinf(s_stk.phase);
    const float reach = (float)STK_REACH;

    *x = ((GLASS_W - STK_W) / 2) + (int32_t)(swing * reach);
    *y = (STK_HOOK_Y + 70) - (int32_t)((swing * swing) * 16.0f);
}

static int32_t text_draw(const char *text, int32_t x, int32_t y, int32_t limit, kode_color_t color);   /* Further down. */

/**
 * @brief The sound of something done just right: two bright notes, higher each time in a row.
 * @param streak How many in a row, 1 or more.
 */
static void cheer_play(int32_t streak)
{
    static const uint16_t notes[8] = { 784U, 880U, 988U, 1047U, 1175U, 1319U, 1480U, 1568U };
    static tone_t tones[3];
    const uint16_t hz = notes[(streak < 1) ? 0 : ((streak > 8) ? 7 : (streak - 1))];

    tones[0].wave = WAVE_PULSE;
    tones[0].from = hz;
    tones[0].to = hz;
    tones[0].ms = 70U;
    tones[0].vol = 38U;
    tones[1] = tones[0];
    tones[1].from = (uint16_t)((hz * 5U) / 4U);
    tones[1].to = tones[1].from;
    tones[2] = tones[0];
    tones[2].from = (uint16_t)((hz * 3U) / 2U);
    tones[2].to = tones[2].from;
    tones[2].ms = 220U;
    snd_play(tones, 3U);
}

/**
 * @brief How far a floor of the tower leans now: the tower sways, more the higher the floor and the worse it was built.
 * @param floor The floor, 0 for the ground floor.
 * @return Pixels to the right.
 */
static int32_t stack_lean(int32_t floor)
{
    const float high = (float)(floor - s_stk.base) / (float)STK_KEPT;

    return (int32_t)(sinf((float)s_game.frame * 0.06f) * s_stk.wobble * high);
}

/**
 * @brief The row of the glass a floor's top is at now.
 * @param floor The floor.
 * @return The row.
 */
static int32_t stack_y(int32_t floor)
{
    return (STK_GROUND - ((floor + 1) * STK_H)) + (int32_t)s_stk.cam;
}

/**
 * @brief Draw a floor of the tower: a flat with windows, an owlet at one of them.
 * @param x     Left edge.
 * @param y     Top.
 * @param floor Which floor: its colour and its lit windows go by it.
 */
static void flat_draw(int32_t x, int32_t y, int32_t floor)
{
    static const kode_color_t walls[4] = { 0xE8B04AU, 0xE07A5FU, 0x6FB3D2U, 0x8FC27AU };
    const kode_color_t wall = walls[(uint32_t)floor % 4U];
    int32_t i;

    mrect(x, y, STK_W, STK_H, wall);
    mrect(x, y, STK_W, 4, color_mix(wall, KODE_WHITE, 3, 8));
    mrect(x, (y + STK_H) - 4, STK_W, 4, color_mix(wall, COL_BLACK, 3, 8));
    for ( i = 0; i < 3; i++ )
    {
        const int32_t wx = x + 13 + (i * 26);
        kode_color_t glass = COL_NAVY;

        if ( 0U != ((((uint32_t)floor * 5U) + (uint32_t)i) % 3U) )
        {
            glass = COL_DAYSUN;
        }
        mrect(wx, y + 10, 18, 22, COL_PEARL);
        mrect(wx + 2, y + 12, 14, 18, glass);
        if ( (uint32_t)i == ((uint32_t)floor % 3U) )
        {
            /* An owlet looks out. */
            mrect(wx + 4, y + 18, 10, 12, 0xA9713FU);
            mrect(wx + 5, y + 20, 3, 3, KODE_WHITE);
            mrect(wx + 10, y + 20, 3, 3, KODE_WHITE);
            mrect(wx + 8, y + 23, 2, 2, COL_YELLOW);
        }
    }
}

/**
 * @brief Draw a frame of level 11: the sky for this height, the tower, the crane's rope and the block on it or falling.
 */
static void stack_draw(void)
{
    int32_t floor;
    int32_t hx = 0;
    int32_t hy = 0;
    int32_t i;

    sky_fill(0, FIELD_TOP, GLASS_W, GLASS_H - FIELD_TOP);
    if ( s_stk.floors >= 10 )
    {
        /* High up, stars. */
        for ( i = 0; i < CITY_STARS; i++ )
        {
            mrect((int32_t)s_city_stars[i][0], (int32_t)s_city_stars[i][1] + (((int32_t)s_stk.cam / 6) % 40), 2, 2, COL_PEARL);
        }
    }
    ambient_draw();
    /* The ground, while it is in view. */
    mrect(0, STK_GROUND + (int32_t)s_stk.cam, GLASS_W, 8, COL_GRASS_LIT);
    mrect(0, STK_GROUND + 8 + (int32_t)s_stk.cam, GLASS_W, 80, COL_GRASS);
    for ( floor = s_stk.base; floor < s_stk.floors; floor++ )
    {
        flat_draw(s_stk.x[floor - s_stk.base] + stack_lean(floor), stack_y(floor), floor);
    }
    /* The crane's arm, its rope and its hook. */
    mrect(0, STK_HOOK_Y - 8, GLASS_W, 6, COL_YELLOW);
    mrect(0, STK_HOOK_Y - 2, GLASS_W, 2, COL_YELLOW_LOW);
    if ( STK_SWING == s_stk.state )
    {
        hook_at(&hx, &hy);
        for ( i = 0; i < 8; i++ )
        {
            mrect((((GLASS_W / 2) * (8 - i)) + ((hx + (STK_W / 2)) * i)) / 8, STK_HOOK_Y + (((hy - STK_HOOK_Y) * i) / 8), 3,
                  ((hy - STK_HOOK_Y) / 8) + 1, COL_NAVY);
        }
        flat_draw(hx, hy, s_stk.floors);
        /* The owl rides the block. */
        draw_px(hero_shape(), hx + ((STK_W - HERO_SIZE) / 2), hy - HERO_SIZE, HERO_SCALE, false, 0U);
        mrect(hx + ((STK_W - HERO_SIZE) / 2) + 4, (hy - HERO_SIZE) - 4, 24, 6, COL_YELLOW);
    }
    else
    {
        flat_draw((int32_t)s_stk.fall_x, (int32_t)s_stk.fall_y, s_stk.floors);
    }
    if ( s_stk.cheer > 0 )
    {
        /* Right on top: the flat shines, a ring of light opens from it, and the word rises over it. */
        const int32_t age = STK_CHEER - s_stk.cheer;
        const int32_t cy = s_stk.cheer_y + (STK_H / 2);
        const int32_t r = 30 + (age * 5);
        const kode_color_t glow = (0 == ((age / 3) % 2)) ? KODE_WHITE : COL_SUN;
        char count[4] = { 'X', '0', '\0', '\0' };

        if ( age < 12 )
        {
            mrect(s_stk.cheer_x - (STK_W / 2) - 3, s_stk.cheer_y - 3, STK_W + 6, 3, glow);
            mrect(s_stk.cheer_x - (STK_W / 2) - 3, s_stk.cheer_y + STK_H, STK_W + 6, 3, glow);
            mrect(s_stk.cheer_x - (STK_W / 2) - 3, s_stk.cheer_y, 3, STK_H, glow);
            mrect(s_stk.cheer_x + (STK_W / 2), s_stk.cheer_y, 3, STK_H, glow);
        }
        if ( age < 22 )
        {
            mrect(s_stk.cheer_x - r, cy - (r / 2), 2 * r, 2, glow);
            mrect(s_stk.cheer_x - r, cy + (r / 2), 2 * r, 2, glow);
            mrect(s_stk.cheer_x - r, cy - (r / 2), 2, r, glow);
            mrect(s_stk.cheer_x + r, cy - (r / 2), 2, r + 2, glow);
        }
        (void)text_draw("PERFECT", s_stk.cheer_x - 44, (s_stk.cheer_y - 30) - age, 99, glow);
        if ( s_stk.streak > 1 )
        {
            count[1] = (char)('0' + ((s_stk.streak > 9) ? 9 : s_stk.streak));
            (void)text_draw(count, s_stk.cheer_x + 50, (s_stk.cheer_y - 30) - age, 99, COL_AQUA);
        }
    }
    sparks_draw();
}

/**
 * @brief The falling block came down on the tower: it stays if enough of it is over the floor below, else it is lost.
 */
static void stack_land(void)
{
    const int32_t top = s_stk.floors - 1;
    int32_t under = (GLASS_W - STK_W) / 2;
    int32_t off;
    int32_t far;

    if ( top >= s_stk.base )
    {
        under = s_stk.x[top - s_stk.base] + stack_lean(top);
    }
    off = (int32_t)s_stk.fall_x - under;
    far = (off < 0) ? (0 - off) : off;
    if ( (s_stk.floors > 0) && (far > ((STK_W * 45) / 100)) )
    {
        /* Too far to a side: the block tips off, and a life goes with it. */
        s_game.lives--;
        s_stk.streak = 0;
        sparks_burst((int32_t)s_stk.fall_x + (STK_W / 2), (int32_t)s_stk.fall_y + STK_H, 14, 40U, COL_TOMATO);
        buzz("error");
        led_flash(KODE_RED, 300U);
        s_game.clip_top = 0;
        lives_draw(COL_LIME, s_game.band[1]);
        s_game.clip_top = FIELD_TOP;
    }
    else
    {
        int32_t i;

        if ( far <= STK_EXACT )
        {
            /* Right on top: it snaps into place, the tower steadies, and each one in a row is worth more. */
            off = 0;
            s_stk.streak++;
            s_stk.wobble *= 0.7f;
            s_game.score += (POINTS_EXACT * (uint32_t)s_stk.streak) * (uint32_t)s_game.round;
            sparks_burst(under + (STK_W / 2), (int32_t)s_stk.fall_y + STK_H, 16, 44U, COL_SUN);
            sparks_burst(under + 6, (int32_t)s_stk.fall_y + (STK_H / 2), 10, 52U, KODE_WHITE);
            sparks_burst((under + STK_W) - 6, (int32_t)s_stk.fall_y + (STK_H / 2), 10, 52U, COL_AQUA);
            s_stk.cheer = STK_CHEER;
            s_stk.cheer_x = under + (STK_W / 2);
            s_stk.cheer_y = (int32_t)s_stk.fall_y;
            cheer_play(s_stk.streak);
            (void)kode_haptic_play("double");
            led_flash((s_stk.streak >= 3) ? COL_AQUA : COL_SUN, 420U);
        }
        else
        {
            s_stk.streak = 0;
            s_stk.wobble += (float)far * 0.12f;
            if ( s_stk.wobble > STK_WOBBLE_MAX )
            {
                s_stk.wobble = STK_WOBBLE_MAX;
            }
            sfx(SFX_LAND);
            (void)kode_haptic_play("tick");
        }
        if ( (s_stk.floors - s_stk.base) >= STK_KEPT )
        {
            /* Only the floors in view are kept: the lowest one is forgotten. */
            for ( i = 1; i < STK_KEPT; i++ )
            {
                s_stk.x[i - 1] = s_stk.x[i];
            }
            s_stk.base++;
        }
        s_stk.x[s_stk.floors - s_stk.base] = (under - stack_lean(top)) + off;
        if ( 0 == s_stk.floors )
        {
            s_stk.x[0] = (int32_t)s_stk.fall_x;
        }
        s_stk.floors++;
        s_stk.built++;
        s_game.score += POINTS_FLOOR_BUILT * (uint32_t)s_game.round;
        /* The higher the tower, the later the sky; the top of the glass is drawn again in the new sky. */
        for ( i = 0; i < BANDS; i++ )
        {
            int32_t step = s_stk.floors;

            if ( step > 20 )
            {
                step = 20;
            }
            s_game.band[i] = color_mix(s_day[i], s_night[i], step, 20);
        }
        s_game.daysun = (s_stk.floors < 8);
        s_game.clip_top = 0;
        sky_fill(0, 0, GLASS_W, FIELD_TOP);
        pips_row_draw(s_stk.built % (RUN_CELLS + 1), (s_stk.built % (RUN_CELLS + 1)) / WAVE_CELLS, COL_SUN);
        lives_draw(COL_LIME, s_game.band[1]);
        s_game.clip_top = FIELD_TOP;
        score_draw(KODE_WHITE);
    }
    s_stk.state = STK_SWING;
    s_stk.phase = 0.0f;
}

/**
 * @brief Set level 11 up and draw its first frame.
 */
static void stack_reset(void)
{
    int32_t i;

    lives_begin();
    s_game.daysun = true;
    s_game.cloud_near = KODE_WHITE;
    s_game.cloud_far = COL_CLOUD_FAR;
    s_game.clip_top = FIELD_TOP;
    for ( i = 0; i < CLOUDS; i++ )
    {
        s_game.hop.clouds[i].near = (i >= 3);
        cloud_place(&s_game.hop.clouds[i], true);
    }
    for ( i = 0; i < BIRDS; i++ )
    {
        s_game.hop.birds[i].x = 0.0f;
        s_game.hop.birds[i].y = 0;
        s_game.hop.birds[i].wait = (int32_t)kode_random(40U, 200U);
    }
    s_stk.floors = 0;
    s_stk.base = 0;
    s_stk.built = 0;
    s_stk.streak = 0;
    s_stk.cheer = 0;
    s_stk.wobble = 0.0f;
    s_stk.cam = 0.0f;
    s_stk.phase = 0.0f;
    s_stk.state = STK_SWING;
    sparks_reset();
    led_dark();

    sky_set(s_day);
    s_game.clip_top = 0;
    pips_row_draw(0, 0, COL_SUN);
    lives_draw(COL_LIME, s_game.band[1]);
    s_game.clip_top = FIELD_TOP;
    score_draw(KODE_WHITE);
    stack_draw();
}

/**
 * @brief Play level 11 until the tower is twelve floors high or the lives run out.
 * @return true when the twelfth floor was built.
 */
static bool stack_play(void)
{
    bool armed = false;

    snd_music(&s_trk_stack);
    stack_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && (s_stk.built < STK_GOAL) )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const bool held = any_held();
        float want;

        exit_if_asked();
        ambient_move();
        sparks_move();
        if ( s_stk.cheer > 0 )
        {
            s_stk.cheer--;
        }
        if ( STK_SWING == s_stk.state )
        {
            /* The crane swings faster the higher the tower and the later the stage. */
            s_stk.phase += STK_SWING_PACE + (0.0035f * (float)s_stk.built) + (0.012f * (float)(s_game.round - 1));
            if ( !held )
            {
                armed = true;
            }
            else if ( armed )
            {
                int32_t hx = 0;
                int32_t hy = 0;

                /* Let go: the block falls from where it hangs, carried a little by the swing. */
                hook_at(&hx, &hy);
                s_stk.fall_x = (float)hx;
                s_stk.fall_y = (float)hy;
                s_stk.fall_vx = cosf(s_stk.phase) * 1.6f;
                s_stk.fall_vy = 0.0f;
                s_stk.state = STK_FALL;
                armed = false;
                sfx(SFX_JUMP);
            }
            else
            {
                /* Still held from the last drop. */
            }
        }
        else
        {
            s_stk.fall_vy += 0.7f;
            s_stk.fall_x += s_stk.fall_vx;
            s_stk.fall_y += s_stk.fall_vy;
            if ( (s_stk.fall_y + (float)STK_H) >= (float)stack_y(s_stk.floors - 1) )
            {
                s_stk.fall_y = (float)(stack_y(s_stk.floors - 1) - STK_H);
                stack_land();
            }
        }
        /* The tower sinks so that its top stays where the next block can land on it. */
        want = (float)((s_stk.floors * STK_H) - STK_ROOM);
        if ( want < 0.0f )
        {
            want = 0.0f;
        }
        s_stk.cam += (want - s_stk.cam) * 0.15f;
        if ( s_game.lives > 0 )
        {
            sparks_erase();
            stack_draw();
        }
        led_service();
        frame_end(frame_start);
    }
    if ( s_stk.built >= STK_GOAL )
    {
        s_game.score += POINTS_TOWER * (uint32_t)s_game.round;
        buzz("success");
        hold(500U);
    }
    led_dark();
    return (s_stk.built >= STK_GOAL);
}

/* ---- Level 12, Sling Owl ---- */

/**
 * @brief Left edge of a column of the fort.
 * @param col The column.
 * @return The column of the glass.
 */
static int32_t fort_x(int32_t col)
{
    return SLG_FORT_X + (col * SLG_CELL);
}

/**
 * @brief Top of a row of the fort, the lowest row being 0.
 * @param row The row.
 * @return The row of the glass.
 */
static int32_t fort_y(int32_t row)
{
    return SLG_GROUND - ((row + 1) * SLG_CELL);
}

/**
 * @brief Build a fort: one of the plans in turn, crates of wood and of stone with a fox on some of the stacks.
 */
static void fort_make(void)
{
    /* Each plan: its columns from the left, each from the ground up. 'W' wood, 'S' stone, 'F' a fox. */
    static const char * const plans[SLG_PLANS][SLG_COLS] = {
        { "WWF", "SF", "WWW", "WSWF", "SWF" },
        { "SWF", "WWWF", "SS", "WSWF", "SWWF" },
        { "SSF", "WSWF", "SWW", "SSWF", "WWSF" },
        { "SWSF", "SSF", "SWWF", "WSSF", "SSWF" }
    };
    const char * const * const plan = plans[(uint32_t)(s_game.round - 1) % (uint32_t)SLG_PLANS];
    int32_t col;
    int32_t row;

    s_slg.foxes = 0;
    for ( col = 0; col < SLG_COLS; col++ )
    {
        bool ended = false;

        for ( row = 0; row < SLG_ROWS; row++ )
        {
            uint8_t what = SLG_NONE;

            if ( (!ended) && ('\0' == plan[col][row]) )
            {
                ended = true;
            }
            if ( !ended )
            {
                if ( 'W' == plan[col][row] )
                {
                    what = SLG_WOOD;
                }
                else if ( 'S' == plan[col][row] )
                {
                    what = SLG_STONE;
                }
                else
                {
                    what = SLG_FOX;
                    s_slg.foxes++;
                }
            }
            s_slg.fort[col][row] = what;
            s_slg.drop[col][row] = 0U;
        }
    }
    s_slg.shots = (s_slg.foxes > SLG_SHOTS) ? s_slg.foxes : SLG_SHOTS;
}

/**
 * @brief A fox is gone: a puff, its points, and the mark at the top.
 * @param col Its column.
 * @param row Its row.
 */
static void fox_gone(int32_t col, int32_t row)
{
    s_slg.fort[col][row] = SLG_NONE;
    s_slg.foxes--;
    s_slg.caught++;
    s_game.score += POINTS_SLING_FOX * (uint32_t)s_game.round;
    sparks_burst(fort_x(col) + (SLG_CELL / 2), fort_y(row) + (SLG_CELL / 2), 16, 40U, COL_ORANGE);
    sfx(SFX_POP);
    (void)kode_haptic_play("click");
    led_flash(COL_ORANGE, 250U);
    s_game.clip_top = 0;
    pips_row_draw(s_slg.caught % (RUN_CELLS + 1), (s_slg.caught % (RUN_CELLS + 1)) / WAVE_CELLS, COL_ORANGE);
    s_game.clip_top = FIELD_TOP;
    score_draw(KODE_WHITE);
}

/**
 * @brief Let what stands on nothing come down a row: crates settle, and a fox that falls is gone.
 */
static void fort_settle(void)
{
    int32_t col;
    int32_t row;

    for ( col = 0; col < SLG_COLS; col++ )
    {
        for ( row = 1; row < SLG_ROWS; row++ )
        {
            if ( (SLG_NONE != s_slg.fort[col][row]) && (SLG_NONE == s_slg.fort[col][row - 1]) && (0U == s_slg.drop[col][row]) )
            {
                if ( SLG_FOX == s_slg.fort[col][row] )
                {
                    fox_gone(col, row);
                }
                else
                {
                    s_slg.fort[col][row - 1] = s_slg.fort[col][row];
                    s_slg.fort[col][row] = SLG_NONE;
                    s_slg.drop[col][row - 1] = (uint8_t)SLG_CELL;
                }
            }
        }
    }
    for ( col = 0; col < SLG_COLS; col++ )
    {
        for ( row = 0; row < SLG_ROWS; row++ )
        {
            if ( s_slg.drop[col][row] > 0U )
            {
                /* Still coming down: a few pixels a frame. */
                if ( s_slg.drop[col][row] > 6U )
                {
                    s_slg.drop[col][row] = (uint8_t)(s_slg.drop[col][row] - 6U);
                }
                else
                {
                    s_slg.drop[col][row] = 0U;
                    sfx(SFX_LAND);
                }
            }
        }
    }
}

/**
 * @brief Whether anything of the fort is still coming down.
 * @return true while it is.
 */
static bool fort_moving(void)
{
    bool moving = false;
    int32_t col;
    int32_t row;

    for ( col = 0; col < SLG_COLS; col++ )
    {
        for ( row = 0; row < SLG_ROWS; row++ )
        {
            if ( s_slg.drop[col][row] > 0U )
            {
                moving = true;
            }
            if ( (row > 0) && (SLG_NONE != s_slg.fort[col][row]) && (SLG_NONE == s_slg.fort[col][row - 1]) )
            {
                moving = true;
            }
        }
    }
    return moving;
}

/**
 * @brief The speed the owl leaves the sling with, from how far and which way the sling is pulled.
 * @param vx Receives pixels a frame right.
 * @param vy Receives pixels a frame down.
 */
static void sling_speed(float *vx, float *vy)
{
    *vx = cosf(s_slg.angle) * s_slg.power;
    *vy = -sinf(s_slg.angle) * s_slg.power;
}

/**
 * @brief Read the player while the owl is in the sling: aim, pull, and let go.
 * @return true on the frame the sling is let go.
 */
static bool sling_read(void)
{
    const kode_buttons_t pad = kode_button_read_all();
    bool go = false;
    int16_t touch_x = 0;
    int16_t touch_y = 0;

    if ( pad.up )
    {
        s_slg.angle += 0.02f;
    }
    if ( pad.down )
    {
        s_slg.angle -= 0.02f;
    }
    if ( pad.right )
    {
        s_slg.power += 0.12f;
    }
    if ( pad.left )
    {
        s_slg.power -= 0.12f;
    }
    if ( kode_touch_read(&touch_x, &touch_y) )
    {
        /* A finger pulls the sling back: the owl will fly the other way, harder the further it is pulled. */
        const float back_x = (float)SLG_X - (float)touch_x;
        const float back_y = (float)touch_y - (float)SLG_Y;
        const float pull = sqrtf((back_x * back_x) + (back_y * back_y));

        if ( pull > 12.0f )
        {
            s_slg.angle = atan2f(back_y, back_x);
            s_slg.power = pull / 9.0f;
            s_slg.pulled = true;
        }
    }
    else if ( s_slg.pulled )
    {
        /* The finger came off: let go. */
        s_slg.pulled = false;
        go = true;
    }
    else
    {
        /* No finger. */
    }
    if ( s_slg.angle < 0.15f )
    {
        s_slg.angle = 0.15f;
    }
    if ( s_slg.angle > 1.35f )
    {
        s_slg.angle = 1.35f;
    }
    if ( s_slg.power < SLG_POWER_MIN )
    {
        s_slg.power = SLG_POWER_MIN;
    }
    if ( s_slg.power > SLG_POWER_MAX )
    {
        s_slg.power = SLG_POWER_MAX;
    }
    if ( pad.top && s_slg.armed )
    {
        go = true;
    }
    if ( !pad.top )
    {
        s_slg.armed = true;
    }
    return go;
}

/**
 * @brief Move the owl in flight a frame: it breaks wood, is stopped by stone unless it is fast, and takes a fox with it.
 * @return true when the flight is over.
 */
static bool sling_fly(void)
{
    const int32_t col = ((int32_t)s_slg.x + (HERO_SIZE / 2) - SLG_FORT_X) / SLG_CELL;
    const int32_t row = (SLG_GROUND - ((int32_t)s_slg.y + (HERO_SIZE / 2))) / SLG_CELL;
    const float speed = sqrtf((s_slg.vx * s_slg.vx) + (s_slg.vy * s_slg.vy));
    bool over = false;

    s_slg.vy += SLG_GRAVITY;
    s_slg.x += s_slg.vx;
    s_slg.y += s_slg.vy;
    s_slg.air++;
    if ( (((int32_t)s_slg.x + (HERO_SIZE / 2)) >= SLG_FORT_X) && (col >= 0) && (col < SLG_COLS) && (row >= 0) && (row < SLG_ROWS)
         && (SLG_NONE != s_slg.fort[col][row]) )
    {
        const uint8_t what = s_slg.fort[col][row];

        if ( SLG_FOX == what )
        {
            fox_gone(col, row);
            s_slg.vx *= 0.8f;
            s_slg.vy *= 0.8f;
        }
        else if ( (SLG_WOOD == what) || (speed > SLG_STONE_SPEED) )
        {
            /* The crate breaks, and the owl loses some of its speed. */
            s_slg.fort[col][row] = SLG_NONE;
            s_game.score += POINTS_CRATE * (uint32_t)s_game.round;
            sparks_burst(fort_x(col) + (SLG_CELL / 2), fort_y(row) + (SLG_CELL / 2), 10, 34U, (SLG_WOOD == what) ? COL_ORANGE : COL_GREY);
            sfx(SFX_BRICK);
            (void)kode_haptic_play("tick");
            score_draw(KODE_WHITE);
            s_slg.vx *= (SLG_WOOD == what) ? 0.62f : 0.35f;
            s_slg.vy *= 0.7f;
        }
        else
        {
            /* Stone, and too slow for it: the owl bounces back. */
            s_slg.x -= s_slg.vx;
            s_slg.vx = -s_slg.vx * 0.3f;
            sfx(SFX_BOUNCE);
        }
    }
    if ( (s_slg.y + (float)HERO_SIZE) >= (float)SLG_GROUND )
    {
        /* The ground: a bounce or two, then it rolls to a stop. */
        s_slg.y = (float)(SLG_GROUND - HERO_SIZE);
        if ( s_slg.vy > 2.0f )
        {
            s_slg.vy = -s_slg.vy * 0.4f;
            sfx(SFX_LAND);
        }
        else
        {
            s_slg.vy = 0.0f;
        }
        s_slg.vx *= 0.9f;
        if ( (s_slg.vx < 0.4f) && (s_slg.vx > -0.4f) )
        {
            over = true;
        }
    }
    if ( (s_slg.x > (float)(GLASS_W + 20)) || (s_slg.x < -60.0f) || (s_slg.air > 200) )
    {
        over = true;
    }
    return over;
}

/**
 * @brief Draw a frame of level 12: the sky, the ground, the fort, the sling and the owl in it or in flight.
 */
static void sling_draw(void)
{
    int32_t col;
    int32_t row;
    int32_t i;

    sky_fill(0, FIELD_TOP, GLASS_W, GLASS_H - FIELD_TOP);
    ambient_draw();
    mrect(0, SLG_GROUND, GLASS_W, 8, COL_GRASS_LIT);
    mrect(0, SLG_GROUND + 8, GLASS_W, GLASS_H - (SLG_GROUND + 8), COL_GRASS);
    for ( col = 0; col < SLG_COLS; col++ )
    {
        for ( row = 0; row < SLG_ROWS; row++ )
        {
            const uint8_t what = s_slg.fort[col][row];
            const int32_t x = fort_x(col);
            const int32_t y = fort_y(row) - (int32_t)s_slg.drop[col][row];

            if ( SLG_WOOD == what )
            {
                mrect(x + 1, y + 1, SLG_CELL - 2, SLG_CELL - 2, 0xC98A4BU);
                mrect(x + 1, y + 1, SLG_CELL - 2, 3, 0xE0A868U);
                mrect(x + 1, y + 14, SLG_CELL - 2, 2, 0x9C6B3FU);
                mrect(x + 14, y + 1, 2, SLG_CELL - 2, 0x9C6B3FU);
            }
            else if ( SLG_STONE == what )
            {
                mrect(x + 1, y + 1, SLG_CELL - 2, SLG_CELL - 2, 0x8E8A92U);
                mrect(x + 1, y + 1, SLG_CELL - 2, 3, 0xB8B4BCU);
                mrect(x + 6, y + 12, 10, 3, 0x6E6A78U);
                mrect(x + 18, y + 22, 8, 3, 0x6E6A78U);
            }
            else if ( SLG_FOX == what )
            {
                draw_px(&s_spr_fox, x, y + (int32_t)((s_game.frame / 12U) % 2U), HERO_SCALE, false, 0U);
            }
            else
            {
                /* Nothing. */
            }
        }
    }
    /* The sling: a post and a fork. */
    mrect(SLG_X - 3, SLG_Y + 10, 6, SLG_GROUND - (SLG_Y + 10), 0x7A4E2BU);
    mrect(SLG_X - 14, SLG_Y - 6, 5, 20, 0x7A4E2BU);
    mrect(SLG_X + 9, SLG_Y - 6, 5, 20, 0x7A4E2BU);
    mrect(SLG_X - 14, SLG_Y + 10, 28, 5, 0x7A4E2BU);
    if ( SLG_AIM == s_slg.state )
    {
        float vx = 0.0f;
        float vy = 0.0f;
        float px = (float)SLG_X;
        float py = (float)SLG_Y;
        const int32_t ox = SLG_X - (int32_t)(cosf(s_slg.angle) * s_slg.power * 3.0f);
        const int32_t oy = SLG_Y + (int32_t)(sinf(s_slg.angle) * s_slg.power * 3.0f);

        /* The way the owl would fly, as a row of dots, and the owl pulled back in the sling's band. */
        sling_speed(&vx, &vy);
        for ( i = 0; i < 16; i++ )
        {
            vy += SLG_GRAVITY;
            px += vx;
            py += vy;
            if ( (0 == (i % 5)) && (py < (float)SLG_GROUND) )
            {
                mrect((int32_t)px - 2, (int32_t)py - 2, 4, 4, KODE_WHITE);
            }
        }
        mrect(ox - 2, oy - 2, (SLG_X - 12) - (ox - 2), 3, COL_NAVY);
        draw_px(hero_shape(), ox - (HERO_SIZE / 2), oy - (HERO_SIZE / 2), HERO_SCALE, false, 0U);
    }
    else if ( SLG_FLY == s_slg.state )
    {
        draw_px_turned(&s_spr_owl, (int32_t)s_slg.x, (int32_t)s_slg.y, HERO_SCALE, (s_slg.air / 4) % 4);
    }
    else
    {
        /* The fort settles. */
    }
    /* The owls still to fly wait in a row behind the sling. */
    for ( i = 0; i < (s_slg.shots - ((SLG_AIM == s_slg.state) ? 1 : 0)); i++ )
    {
        draw_px(&s_spr_owlet, 8 + (i * 20), SLG_GROUND - 24, 2, false, 0U);
    }
    sparks_draw();
}

/**
 * @brief Set level 12 up and draw its first frame.
 */
static void sling_reset(void)
{
    int32_t i;

    lives_begin();
    s_game.daysun = true;
    s_game.cloud_near = KODE_WHITE;
    s_game.cloud_far = COL_CLOUD_FAR;
    s_game.clip_top = FIELD_TOP;
    for ( i = 0; i < CLOUDS; i++ )
    {
        s_game.hop.clouds[i].near = (i >= 3);
        cloud_place(&s_game.hop.clouds[i], true);
    }
    for ( i = 0; i < BIRDS; i++ )
    {
        s_game.hop.birds[i].x = 0.0f;
        s_game.hop.birds[i].y = 0;
        s_game.hop.birds[i].wait = (int32_t)kode_random(40U, 200U);
    }
    fort_make();
    s_slg.caught = 0;
    s_slg.angle = 0.75f;
    s_slg.power = 9.0f;
    s_slg.state = SLG_AIM;
    s_slg.pulled = false;
    s_slg.armed = false;
    sparks_reset();
    led_dark();

    sky_set(s_day);
    s_game.clip_top = 0;
    pips_row_draw(0, 0, COL_ORANGE);
    lives_draw(COL_LIME, s_game.band[1]);
    s_game.clip_top = FIELD_TOP;
    score_draw(KODE_WHITE);
    sling_draw();
}

/**
 * @brief Play level 12 until no fox is left in the fort or the lives run out.
 * @return true when the last fox is gone.
 */
static bool sling_play(void)
{
    snd_music(&s_trk_sling);
    sling_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && (s_slg.foxes > 0) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        ambient_move();
        sparks_move();
        if ( SLG_AIM == s_slg.state )
        {
            if ( sling_read() )
            {
                s_slg.x = (float)(SLG_X - (HERO_SIZE / 2));
                s_slg.y = (float)(SLG_Y - (HERO_SIZE / 2));
                sling_speed(&s_slg.vx, &s_slg.vy);
                s_slg.air = 0;
                s_slg.state = SLG_FLY;
                s_slg.armed = false;
                sfx(SFX_WHOOSH);
                (void)kode_haptic_play("click");
            }
        }
        else if ( SLG_FLY == s_slg.state )
        {
            fort_settle();
            if ( sling_fly() )
            {
                s_slg.state = SLG_SETTLE;
                s_slg.shots--;
            }
        }
        else
        {
            fort_settle();
            if ( !fort_moving() )
            {
                if ( (s_slg.shots <= 0) && (s_slg.foxes > 0) )
                {
                    /* No owl left and foxes still there: a life less, and the fort stands again. */
                    s_game.lives--;
                    buzz("error");
                    led_flash(KODE_RED, 300U);
                    s_game.clip_top = 0;
                    lives_draw(COL_LIME, s_game.band[1]);
                    s_game.clip_top = FIELD_TOP;
                    s_slg.caught = 0;
                    fort_make();
                    s_game.clip_top = 0;
                    pips_row_draw(0, 0, COL_ORANGE);
                    s_game.clip_top = FIELD_TOP;
                }
                s_slg.state = SLG_AIM;
            }
        }
        if ( s_game.lives > 0 )
        {
            sparks_erase();
            sling_draw();
        }
        led_service();
        frame_end(frame_start);
    }
    if ( s_slg.foxes <= 0 )
    {
        /* Every owl that did not have to fly is worth a bonus. */
        s_game.score += (POINTS_FORT + (POINTS_SPARE * (uint32_t)s_slg.shots)) * (uint32_t)s_game.round;
        buzz("success");
        hold(500U);
    }
    led_dark();
    return (s_slg.foxes <= 0);
}

/* ---- Level 13, Owl Raid ---- */

/**
 * @brief Whether two boxes touch.
 * @param ax Left edge of the first.
 * @param ay Its top.
 * @param aw Its width.
 * @param ah Its height.
 * @param bx Left edge of the second.
 * @param by Its top.
 * @param bw Its width.
 * @param bh Its height.
 * @return true when they do.
 */
static bool boxes_meet(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh)
{
    return (ax < (bx + bw)) && ((ax + aw) > bx) && (ay < (by + bh)) && ((ay + ah) > by);
}

/**
 * @brief How many foes must fall before the big one comes.
 * @return The count of this stage.
 */
static int32_t raid_goal(void)
{
    int32_t goal = RAID_KILLS + (4 * (s_game.round - 1));

    if ( goal > 72 )
    {
        goal = 72;
    }
    return goal;
}

/**
 * @brief The owl is hit: a life less, and a while in which nothing can hit it again.
 */
static void raid_hurt(void)
{
    if ( 0 == s_raid.shield )
    {
        s_game.lives--;
        s_raid.shield = SHIELD_FRAMES;
        s_raid.triple = 0;
        buzz("error");
        led_flash(KODE_RED, 300U);
        sparks_burst((int32_t)s_raid.x + (HERO_SIZE / 2), (int32_t)s_raid.y + (HERO_SIZE / 2), 16, 40U, COL_ORANGE);
        s_game.clip_top = 0;
        lives_draw(COL_LIME, s_game.band[1]);
        s_game.clip_top = FIELD_TOP;
    }
}

/**
 * @brief Send a bolt from a foe.
 * @param x  Where it starts: left edge.
 * @param y  Top.
 * @param vx Pixels a frame right.
 * @param vy Pixels a frame down.
 */
static void raid_bolt(float x, float y, float vx, float vy)
{
    int32_t i;
    bool sent = false;

    for ( i = 0; (i < RAID_BOLTS) && (!sent); i++ )
    {
        raid_dot_t * const b = &s_raid.bolts[i];

        if ( !b->live )
        {
            b->x = x;
            b->y = y;
            b->vx = vx;
            b->vy = vy;
            b->live = true;
            sent = true;
        }
    }
}

/**
 * @brief Send a new foe in from the right; the later the stage and the fight, the more kinds there are.
 */
static void raid_spawn(void)
{
    int32_t i;
    bool sent = false;

    for ( i = 0; (i < RAID_FOES) && (!sent); i++ )
    {
        raid_foe_t * const f = &s_raid.foes[i];

        if ( !f->live )
        {
            uint32_t kinds = 2U;

            if ( (s_raid.kills >= 4) || (s_game.round > 1) )
            {
                kinds = 3U;
            }
            if ( (s_raid.kills >= 9) || (s_game.round > 2) )
            {
                kinds = 4U;
            }
            f->kind = (uint8_t)kode_random(0U, kinds - 1U);
            f->x = (float)GLASS_W;
            f->y = (float)kode_random((uint32_t)RAID_TOP + 10U, (uint32_t)RAID_BOTTOM - 10U);
            f->age = 0;
            f->hp = (RAID_GUN == f->kind) ? 3U : ((RAID_DIVER == f->kind) ? 2U : 1U);
            f->live = true;
            sent = true;
        }
    }
}

/**
 * @brief A foe is shot down: sparks, points, and now and then a prize is left behind.
 * @param f The foe.
 */
static void raid_kill(raid_foe_t *f)
{
    const int32_t goal = raid_goal();

    f->live = false;
    s_raid.kills++;
    s_game.score += POINTS_RAID_FOE * (uint32_t)(1U + (uint32_t)f->kind) * (uint32_t)s_game.round;
    sparks_burst((int32_t)f->x + (RAID_FOE / 2), (int32_t)f->y + (RAID_FOE / 2), 12, 40U, COL_SUN);
    sfx(SFX_POP);
    if ( (0 == (s_raid.kills % 7)) && (!s_raid.prize) )
    {
        s_raid.prize = true;
        s_raid.prize_x = f->x;
        s_raid.prize_y = f->y;
    }
    if ( s_raid.kills <= goal )
    {
        s_game.clip_top = 0;
        pips_row_draw((s_raid.kills * RUN_CELLS) / goal, ((s_raid.kills * RUN_CELLS) / goal) / WAVE_CELLS, COL_SUN);
        s_game.clip_top = FIELD_TOP;
    }
    score_draw(KODE_WHITE);
}

/**
 * @brief Read the player: the owl flies where it is steered and fires while asked to.
 */
static void raid_fly(void)
{
    const kode_buttons_t pad = kode_button_read_all();
    bool fire = pad.top;
    int16_t touch_x = 0;
    int16_t touch_y = 0;

    if ( pad.left )
    {
        s_raid.x -= RAID_SPEED;
    }
    if ( pad.right )
    {
        s_raid.x += RAID_SPEED;
    }
    if ( pad.up )
    {
        s_raid.y -= RAID_SPEED;
    }
    if ( pad.down )
    {
        s_raid.y += RAID_SPEED;
    }
    /* A finger on the glass: the owl flies to just left of it, and fires. */
    if ( kode_touch_read(&touch_x, &touch_y) )
    {
        float dx = ((float)touch_x - 70.0f) - s_raid.x;
        float dy = ((float)touch_y - ((float)HERO_SIZE / 2.0f)) - s_raid.y;

        if ( dx > RAID_SPEED )
        {
            dx = RAID_SPEED;
        }
        if ( dx < -RAID_SPEED )
        {
            dx = -RAID_SPEED;
        }
        if ( dy > (RAID_SPEED * 1.5f) )
        {
            dy = RAID_SPEED * 1.5f;
        }
        if ( dy < -(RAID_SPEED * 1.5f) )
        {
            dy = -(RAID_SPEED * 1.5f);
        }
        s_raid.x += dx;
        s_raid.y += dy;
        fire = true;
    }
    if ( s_raid.x < (float)RAID_LEFT )
    {
        s_raid.x = (float)RAID_LEFT;
    }
    if ( s_raid.x > (float)RAID_RIGHT )
    {
        s_raid.x = (float)RAID_RIGHT;
    }
    if ( s_raid.y < (float)RAID_TOP )
    {
        s_raid.y = (float)RAID_TOP;
    }
    if ( s_raid.y > (float)RAID_BOTTOM )
    {
        s_raid.y = (float)RAID_BOTTOM;
    }
    if ( s_raid.fire > 0 )
    {
        s_raid.fire--;
    }
    else if ( fire )
    {
        const int32_t rows = (s_raid.triple > 0) ? 3 : 1;
        int32_t row;
        int32_t i;

        for ( row = 0; row < rows; row++ )
        {
            bool sent = false;

            for ( i = 0; (i < RAID_SHOTS) && (!sent); i++ )
            {
                raid_dot_t * const s = &s_raid.shots[i];

                if ( !s->live )
                {
                    s->x = s_raid.x + (float)HERO_SIZE;
                    s->y = s_raid.y + 14.0f;
                    s->vx = RAID_SHOT_V;
                    s->vy = (3 == rows) ? ((float)(row - 1) * 2.0f) : 0.0f;
                    s->live = true;
                    sent = true;
                }
            }
        }
        s_raid.fire = RAID_FIRE_GAP;
        sfx(SFX_TICK);
    }
    else
    {
        /* Not firing. */
    }
}

/**
 * @brief Move the owl's shots a frame and see what each hit.
 * @return true when a shot brought the big one down.
 */
static bool raid_shots_step(void)
{
    bool won = false;
    int32_t i;
    int32_t k;

    for ( i = 0; i < RAID_SHOTS; i++ )
    {
        raid_dot_t * const s = &s_raid.shots[i];

        if ( s->live )
        {
            s->x += s->vx;
            s->y += s->vy;
            if ( (s->x > (float)GLASS_W) || (s->y < (float)FIELD_TOP) || (s->y > (float)GLASS_H) )
            {
                s->live = false;
            }
            for ( k = 0; (k < RAID_FOES) && s->live; k++ )
            {
                raid_foe_t * const f = &s_raid.foes[k];

                if ( f->live && boxes_meet(s->x, s->y, 12.0f, 4.0f, f->x, f->y, (float)RAID_FOE, (float)RAID_FOE) )
                {
                    s->live = false;
                    if ( f->hp > 1U )
                    {
                        f->hp--;
                        sparks_burst((int32_t)s->x + 10, (int32_t)s->y, 4, 26U, KODE_WHITE);
                    }
                    else
                    {
                        raid_kill(f);
                    }
                }
            }
            if ( s->live && s_raid.boss && (s_raid.boss_hp > 0)
                 && boxes_meet(s->x, s->y, 12.0f, 4.0f, s_raid.boss_x + 10.0f, s_raid.boss_y, (float)RAID_BOSS_W, (float)RAID_BOSS_H) )
            {
                s->live = false;
                s_raid.boss_hp--;
                s_raid.boss_flash = 3;
                s_game.score += POINTS_RAID_HIT;
                sparks_burst((int32_t)s->x + 10, (int32_t)s->y, 4, 26U, COL_SUN);
                if ( 0 == s_raid.boss_hp )
                {
                    won = true;
                }
            }
        }
    }
    return won;
}

/**
 * @brief Move the foes, their bolts, the prize and the big one a frame, and see what touched the owl.
 */
static void raid_foes_step(void)
{
    const float ox = s_raid.x + 5.0f;
    const float oy = s_raid.y + 5.0f;
    const float os = (float)(HERO_SIZE - 10);
    const float pace = 1.0f + (0.12f * (float)(s_game.round - 1));
    int32_t i;

    for ( i = 0; i < RAID_FOES; i++ )
    {
        raid_foe_t * const f = &s_raid.foes[i];

        if ( f->live )
        {
            f->age++;
            if ( RAID_DART == f->kind )
            {
                f->x -= 3.7f * pace;
            }
            else if ( RAID_WEAVER == f->kind )
            {
                f->x -= 2.5f * pace;
                f->y += cosf((float)f->age * 0.12f) * 4.6f;
            }
            else if ( RAID_DIVER == f->kind )
            {
                float dy = (s_raid.y - f->y) * 0.05f;

                if ( dy > 1.8f )
                {
                    dy = 1.8f;
                }
                if ( dy < -1.8f )
                {
                    dy = -1.8f;
                }
                f->x -= 3.0f * pace;
                f->y += dy;
            }
            else
            {
                f->x -= 1.7f * pace;
                if ( (0 == (f->age % 48)) && (f->x > (s_raid.x + 60.0f)) )
                {
                    raid_bolt(f->x, f->y + 10.0f, -4.8f * pace, (s_raid.y - f->y) * 0.013f);
                }
            }
            if ( f->y < (float)RAID_TOP )
            {
                f->y = (float)RAID_TOP;
            }
            if ( f->y > (float)RAID_BOTTOM )
            {
                f->y = (float)RAID_BOTTOM;
            }
            if ( f->x < (float)(-RAID_FOE) )
            {
                f->live = false;
            }
            else if ( boxes_meet(ox, oy, os, os, f->x + 3.0f, f->y + 3.0f, (float)(RAID_FOE - 6), (float)(RAID_FOE - 6)) && (0 == s_raid.shield) )
            {
                f->live = false;
                sparks_burst((int32_t)f->x + (RAID_FOE / 2), (int32_t)f->y + (RAID_FOE / 2), 10, 36U, COL_TOMATO);
                raid_hurt();
            }
            else
            {
                /* Still coming. */
            }
        }
    }
    for ( i = 0; i < RAID_BOLTS; i++ )
    {
        raid_dot_t * const b = &s_raid.bolts[i];

        if ( b->live )
        {
            b->x += b->vx;
            b->y += b->vy;
            if ( (b->x < -8.0f) || (b->y < (float)FIELD_TOP) || (b->y > (float)GLASS_H) )
            {
                b->live = false;
            }
            else if ( boxes_meet(ox, oy, os, os, b->x, b->y, 8.0f, 8.0f) && (0 == s_raid.shield) )
            {
                b->live = false;
                raid_hurt();
            }
            else
            {
                /* Still flying. */
            }
        }
    }
    if ( s_raid.prize )
    {
        s_raid.prize_x -= 2.0f;
        if ( s_raid.prize_x < -20.0f )
        {
            s_raid.prize = false;
        }
        else if ( boxes_meet(ox, oy, os, os, s_raid.prize_x, s_raid.prize_y, 20.0f, 20.0f) )
        {
            s_raid.prize = false;
            s_raid.triple = RAID_TRIPLE;
            buzz("double");
            sfx(SFX_PICK);
            led_flash(COL_AQUA, 260U);
        }
        else
        {
            /* Still drifting. */
        }
    }
    if ( s_raid.boss )
    {
        const float home = (float)(GLASS_W - RAID_BOSS_W - 12);

        if ( s_raid.boss_x > home )
        {
            s_raid.boss_x -= 2.0f;
        }
        s_raid.boss_y += s_raid.boss_vy;
        if ( (s_raid.boss_y < (float)RAID_TOP) || (s_raid.boss_y > (float)((RAID_BOTTOM + HERO_SIZE) - RAID_BOSS_H)) )
        {
            s_raid.boss_vy = -s_raid.boss_vy;
            s_raid.boss_y += s_raid.boss_vy;
        }
        if ( s_raid.boss_flash > 0 )
        {
            s_raid.boss_flash--;
        }
        s_raid.boss_fire--;
        if ( (s_raid.boss_fire <= 0) && (s_raid.boss_x <= home) )
        {
            const float mouth = s_raid.boss_y + ((float)RAID_BOSS_H / 2.0f);

            /* A fan of three; with half its strength gone, one more aimed at the owl. */
            raid_bolt(s_raid.boss_x, mouth, -4.8f * pace, -1.5f);
            raid_bolt(s_raid.boss_x, mouth, -5.2f * pace, 0.0f);
            raid_bolt(s_raid.boss_x, mouth, -4.8f * pace, 1.5f);
            if ( s_raid.boss_hp < (s_raid.boss_max / 2) )
            {
                /* With half its strength gone, one more, aimed at the owl; and it fires a little sooner. */
                raid_bolt(s_raid.boss_x, mouth, -5.6f * pace, ((s_raid.y + 12.0f) - mouth) * 0.022f);
            }
            s_raid.boss_fire = ((s_raid.boss_hp < (s_raid.boss_max / 2)) ? 42 : 50) - (4 * s_game.round);
            if ( s_raid.boss_fire < 20 )
            {
                s_raid.boss_fire = 20;
            }
            sfx(SFX_WARN);
        }
        if ( boxes_meet(ox, oy, os, os, s_raid.boss_x + 10.0f, s_raid.boss_y, (float)RAID_BOSS_W, (float)RAID_BOSS_H) )
        {
            raid_hurt();
        }
    }
}

/**
 * @brief Draw a foe.
 * @param f The foe.
 */
static void raid_foe_draw(const raid_foe_t *f)
{
    const int32_t x = (int32_t)f->x;
    const int32_t y = (int32_t)f->y;
    const int32_t beat = (int32_t)((s_game.frame / 5U) % 2U);

    if ( RAID_DART == f->kind )
    {
        mrect(x, y + 10, 8, 6, COL_PEARL);
        mrect(x + 6, y + 6, 18, 14, COL_TOMATO);
        mrect(x + 10, y + 2, 10, 4, COL_TOMATO);
        mrect(x + 10, y + 20, 10, 4, COL_TOMATO);
        mrect(x + 9, y + 10, 6, 6, KODE_WHITE);
        mrect(x + 24, y + 9 + beat, 4, 8 - (2 * beat), COL_ORANGE);
    }
    else if ( RAID_WEAVER == f->kind )
    {
        mrect(x + 4, y + 10, 20, 8, COL_VIOLET);
        mrect(x + 8, y + 5, 12, 5, COL_PINK);
        mrect(x, y + 13, 28, 3, COL_PEARL);
        mrect(x + 6 + (beat * 4), y + 19, 3, 3, COL_SUN);
        mrect(x + 16 - (beat * 4), y + 19, 3, 3, COL_SUN);
        mrect(x + 11, y + 7, 4, 3, KODE_WHITE);
    }
    else if ( RAID_DIVER == f->kind )
    {
        mrect(x + 4, y + 4, 20, 20, COL_LIME);
        mrect(x, y + 10, 4, 8, COL_LIME);
        mrect(x + 8, y, 4, 4, COL_PEARL);
        mrect(x + 16, y, 4, 4, COL_PEARL);
        mrect(x + 8, y + 24, 4, 4, COL_PEARL);
        mrect(x + 16, y + 24, 4, 4, COL_PEARL);
        mrect(x + 7, y + 9, 6, 6, KODE_WHITE);
        mrect(x + 7, y + 11, 3, 3, COL_BLACK);
        mrect(x + 9, y + 18, 10, 2, COL_BLACK);
    }
    else
    {
        mrect(x + 6, y + 2, 20, 24, COL_GREY);
        mrect(x + 6, y + 2, 20, 4, COL_PEARL);
        mrect(x, y + 11, 8, 6, COL_PEARL);
        mrect(x + 12, y + 9, 8, 8, (0 == beat) ? COL_TOMATO : COL_ORANGE);
        mrect(x + 10, y + 26, 12, 2, COL_GREY);
    }
}

/**
 * @brief Draw a frame of level 13: the night, the hills going by, the foes and their bolts, the big one, the owl.
 */
static void raid_draw(void)
{
    static const uint8_t ridge[16] = { 20, 26, 34, 30, 22, 18, 24, 38, 46, 40, 28, 20, 16, 22, 30, 24 };
    const int32_t near = (int32_t)s_raid.scroll;
    const int32_t far = near / 2;
    int32_t i;

    sky_erase(0, FIELD_TOP, GLASS_W, GLASS_H - FIELD_TOP);
    for ( i = 0; i < RAID_STARS; i++ )
    {
        const int32_t size = (0 == (i % 3)) ? 3 : 2;

        mrect((int32_t)s_raid.star_x[i], (int32_t)s_raid.star_y[i], size, size, (0 == (i % 3)) ? KODE_WHITE : COL_SKYBLUE);
    }
    /* Two rows of hills, the far one going by half as fast. */
    for ( i = 0; i <= ((GLASS_W / 16) + 1); i++ )
    {
        const int32_t h = (int32_t)ridge[(uint32_t)((far / 16) + i + 5) % 16U] + 26;

        mrect((i * 16) - (far % 16), GLASS_H - h, 16, h, COL_RAID_FAR);
    }
    for ( i = 0; i <= ((GLASS_W / 16) + 1); i++ )
    {
        const int32_t h = (int32_t)ridge[(uint32_t)((near / 16) + i) % 16U];

        mrect((i * 16) - (near % 16), GLASS_H - h, 16, h, COL_RAID_NEAR);
        mrect((i * 16) - (near % 16), GLASS_H - h, 16, 3, COL_RAID_LIT);
    }
    if ( s_raid.prize )
    {
        const int32_t x = (int32_t)s_raid.prize_x;
        const int32_t y = (int32_t)s_raid.prize_y + (int32_t)s_bob[(s_game.frame / 4U) % (uint32_t)PRIZE_BOB];

        mrect(x, y, 20, 20, COL_AQUA);
        mrect(x + 2, y + 2, 16, 16, COL_NAVY);
        mrect(x + 5, y + 5, 10, 2, KODE_WHITE);
        mrect(x + 5, y + 9, 10, 2, KODE_WHITE);
        mrect(x + 5, y + 13, 10, 2, KODE_WHITE);
    }
    for ( i = 0; i < RAID_FOES; i++ )
    {
        if ( s_raid.foes[i].live )
        {
            raid_foe_draw(&s_raid.foes[i]);
        }
    }
    if ( s_raid.boss )
    {
        const int32_t x = (int32_t)s_raid.boss_x;
        const int32_t y = (int32_t)s_raid.boss_y;
        const kode_color_t hull = (s_raid.boss_flash > 0) ? KODE_WHITE : COL_RAID_BOSS;
        const int32_t beat = (int32_t)((s_game.frame / 6U) % 2U);

        mrect(x + 18, y, 54, RAID_BOSS_H, hull);
        mrect(x + 8, y + 12, 12, RAID_BOSS_H - 24, hull);
        mrect(x, y + 30, 10, RAID_BOSS_H - 60, COL_PEARL);
        mrect(x + 30, y - 8, 30, 8, COL_GREY);
        mrect(x + 30, y + RAID_BOSS_H, 30, 8, COL_GREY);
        mrect(x + 24, y + 14, 16, 16, KODE_WHITE);
        mrect(x + 24, y + RAID_BOSS_H - 30, 16, 16, KODE_WHITE);
        mrect(x + 26 + beat, y + 19, 7, 8, COL_BLACK);
        mrect(x + 26 + beat, y + RAID_BOSS_H - 25, 7, 8, COL_BLACK);
        mrect(x + 48, y + 10, 18, 4, COL_RAID_BOSS_LOW);
        mrect(x + 48, y + 40, 18, 4, COL_RAID_BOSS_LOW);
        mrect(x + 48, y + RAID_BOSS_H - 14, 18, 4, COL_RAID_BOSS_LOW);
        mrect(x + 72, y + 20 + (beat * 4), 8, 12, COL_ORANGE);
        mrect(x + 72, y + RAID_BOSS_H - 36 + (beat * 4), 8, 12, COL_ORANGE);
        /* How much of it is left. */
        mrect(100, FIELD_TOP + 10, 210, 8, COL_NAVY);
        mrect(100, FIELD_TOP + 10, (s_raid.boss_hp * 210) / s_raid.boss_max, 8, COL_TOMATO);
    }
    for ( i = 0; i < RAID_SHOTS; i++ )
    {
        if ( s_raid.shots[i].live )
        {
            mrect((int32_t)s_raid.shots[i].x, (int32_t)s_raid.shots[i].y, 12, 4, COL_SUN);
            mrect((int32_t)s_raid.shots[i].x + 8, (int32_t)s_raid.shots[i].y, 4, 4, KODE_WHITE);
        }
    }
    for ( i = 0; i < RAID_BOLTS; i++ )
    {
        if ( s_raid.bolts[i].live )
        {
            mrect((int32_t)s_raid.bolts[i].x, (int32_t)s_raid.bolts[i].y, 8, 8, COL_TOMATO);
            mrect((int32_t)s_raid.bolts[i].x + 2, (int32_t)s_raid.bolts[i].y + 2, 4, 4, KODE_WHITE);
        }
    }
    /* The owl and the jet on its back; after a hit it flickers. */
    if ( (0 == s_raid.shield) || (0U == ((s_game.frame / 3U) % 2U)) )
    {
        const int32_t x = (int32_t)s_raid.x;
        const int32_t y = (int32_t)s_raid.y;
        const int32_t flame = 6 + ((int32_t)((s_game.frame / 2U) % 3U) * 4);

        mrect(x - 4, y + 10, 8, 14, COL_GREY);
        mrect(x - 4 - flame, y + 13, flame, 8, COL_ORANGE);
        mrect(x - 4 - (flame / 2), y + 15, flame / 2, 4, COL_SUN);
        draw_px(&s_spr_owl, x, y, HERO_SCALE, false, 0U);
    }
    sparks_draw();
    mrect(12, FIELD_TOP + 10, (s_raid.triple * 72) / RAID_TRIPLE, 5, COL_AQUA);
}

/**
 * @brief Set level 13 up and draw its first frame.
 */
static void raid_reset(void)
{
    int32_t i;

    lives_begin();
    s_game.daysun = false;
    s_game.clip_top = FIELD_TOP;
    s_raid = (raid_t){ 0 };
    s_raid.x = 40.0f;
    s_raid.y = 280.0f;
    s_raid.wait = 40;
    for ( i = 0; i < RAID_STARS; i++ )
    {
        s_raid.star_x[i] = (uint16_t)kode_random(0U, (uint32_t)GLASS_W - 1U);
        s_raid.star_y[i] = (uint16_t)kode_random((uint32_t)FIELD_TOP + 4U, (uint32_t)GLASS_H - 80U);
    }
    sparks_reset();
    led_dark();

    sky_set(s_night);
    s_game.clip_top = 0;
    pips_row_draw(0, 0, COL_SUN);
    lives_draw(COL_LIME, s_game.band[1]);
    s_game.clip_top = FIELD_TOP;
    score_draw(KODE_WHITE);
    raid_draw();
}

/**
 * @brief Play level 13 until the big one is shot down or the lives run out.
 * @return true when it was shot down.
 */
static bool raid_play(void)
{
    bool won = false;
    int32_t i;

    snd_music(&s_trk_raid);
    raid_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && (!won) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        sparks_move();
        s_raid.scroll += 2.0f;
        for ( i = 0; i < RAID_STARS; i++ )
        {
            const uint16_t step = (0 == (i % 3)) ? 2U : 1U;

            s_raid.star_x[i] = (s_raid.star_x[i] < step) ? (uint16_t)(GLASS_W - 1) : (uint16_t)(s_raid.star_x[i] - step);
        }
        raid_fly();
        won = raid_shots_step();
        raid_foes_step();
        if ( s_raid.shield > 0 )
        {
            s_raid.shield--;
        }
        if ( s_raid.triple > 0 )
        {
            s_raid.triple--;
        }
        if ( !s_raid.boss )
        {
            if ( s_raid.kills < raid_goal() )
            {
                s_raid.wait--;
                if ( s_raid.wait <= 0 )
                {
                    int32_t gap = 44 - (4 * s_game.round) - (s_raid.kills / 4);

                    if ( gap < 18 )
                    {
                        gap = 18;
                    }
                    raid_spawn();
                    if ( (s_raid.kills >= 30) && (0U == kode_random(0U, 3U)) )
                    {
                        /* Later in the fight they come in pairs. */
                        raid_spawn();
                    }
                    s_raid.wait = gap + (int32_t)kode_random(0U, 14U);
                }
            }
            else
            {
                bool clear = true;

                for ( i = 0; i < RAID_FOES; i++ )
                {
                    if ( s_raid.foes[i].live )
                    {
                        clear = false;
                    }
                }
                if ( clear )
                {
                    /* The sky is empty: the big one comes. */
                    s_raid.boss = true;
                    s_raid.boss_max = RAID_BOSS_HP + (10 * (s_game.round - 1));
                    s_raid.boss_hp = s_raid.boss_max;
                    s_raid.boss_x = (float)GLASS_W;
                    s_raid.boss_y = 240.0f;
                    s_raid.boss_vy = 1.8f + (0.3f * (float)(s_game.round - 1));
                    s_raid.boss_fire = 60;
                    buzz("double");
                    sfx(SFX_WARN);
                    led_flash(KODE_RED, 400U);
                }
            }
        }
        raid_draw();
        led_service();
        frame_end(frame_start);
    }
    if ( won )
    {
        /* It goes down in a row of bursts. */
        for ( i = 0; i < 5; i++ )
        {
            sparks_burst((int32_t)s_raid.boss_x + 20 + (int32_t)kode_random(0U, 50U), (int32_t)s_raid.boss_y + (int32_t)kode_random(0U, (uint32_t)RAID_BOSS_H),
                         14, 46U, COL_ORANGE);
            sfx(SFX_BRICK);
            s_raid.boss_flash = 2;
            raid_draw();
            hold(110U);
            sparks_move();
        }
        s_game.score += POINTS_RAID_BOSS * (uint32_t)s_game.round;
        buzz("success");
        hold(400U);
    }
    led_dark();
    return won;
}

/* ---- Level 14, Owl Drop ---- */

/**
 * @brief How fast the ledges rise now: faster the deeper the owl is and the later the stage.
 * @return Pixels a frame.
 */
static float drop_rise(void)
{
    float rise = DROP_RISE + (0.022f * (float)s_drop.passed) + (0.35f * (float)(s_game.round - 1));

    if ( rise > DROP_RISE_MAX )
    {
        rise = DROP_RISE_MAX;
    }
    return rise;
}

/**
 * @brief Make a ledge anew, below the lowest one.
 * @param p     The ledge.
 * @param y     Its top.
 * @param plain true for a plain one whatever the dice say.
 */
static void pad_make(pad_t *p, float y, bool plain)
{
    const uint32_t dice = kode_random(0U, 99U);
    const bool deep = (s_drop.passed >= 6) || (s_game.round > 1);

    p->w = (int16_t)kode_random(70U, 120U);
    p->x = (float)kode_random((uint32_t)DROP_WALL, (uint32_t)(GLASS_W - DROP_WALL) - (uint32_t)p->w);
    p->y = y;
    p->vx = 0.0f;
    p->crumb = 0;
    p->kind = PAD_PLAIN;
    p->gone = false;
    p->counted = false;
    p->prize = false;
    if ( (!plain) && deep )
    {
        if ( (dice < 16U) && (!s_drop.thorn_last) )
        {
            p->kind = PAD_THORN;
            p->w = 64;
        }
        else if ( dice < 32U )
        {
            p->kind = PAD_CRUMB;
        }
        else if ( dice < 48U )
        {
            p->kind = PAD_SLIDE;
            p->vx = ((0U == (dice % 2U)) ? 1.4f : -1.4f) + (0.2f * (float)(s_game.round - 1));
        }
        else if ( dice < 56U )
        {
            p->kind = PAD_SPRING;
        }
        else
        {
            /* Plain. */
        }
    }
    s_drop.thorn_last = (PAD_THORN == p->kind);
    if ( (PAD_PLAIN == p->kind) || (PAD_SLIDE == p->kind) )
    {
        p->prize = (kode_random(0U, 99U) < 30U);
    }
}

/**
 * @brief Put the owl on a plain ledge near the middle of the glass, at rest.
 */
static void drop_home(void)
{
    int32_t best = 0;
    float off = 10000.0f;
    int32_t i;

    for ( i = 0; i < DROP_PADS; i++ )
    {
        const float d = fabsf(s_drop.pads[i].y - (float)DROP_HOME_Y);

        if ( d < off )
        {
            off = d;
            best = i;
        }
    }
    s_drop.pads[best].kind = PAD_PLAIN;
    s_drop.pads[best].vx = 0.0f;
    s_drop.pads[best].gone = false;
    s_drop.pads[best].crumb = 0;
    s_drop.x = s_drop.pads[best].x + (((float)s_drop.pads[best].w - (float)DROP_BODY) / 2.0f);
    s_drop.y = s_drop.pads[best].y - (float)DROP_BODY;
    s_drop.vx = 0.0f;
    s_drop.vy = 0.0f;
    s_drop.on = best;
    s_drop.shield = SHIELD_FRAMES / 2;
}

/**
 * @brief The owl is popped: a life less, feathers, and in a moment back on a ledge.
 */
static void drop_pop(void)
{
    if ( 0 == s_drop.away )
    {
        s_game.lives--;
        buzz("error");
        sfx(SFX_POP);
        led_flash(KODE_RED, 300U);
        sparks_burst((int32_t)s_drop.x + (DROP_BODY / 2), (int32_t)s_drop.y + (DROP_BODY / 2), 20, 46U, COL_BNC_FEATHER);
        s_game.clip_top = 0;
        lives_draw(COL_LIME, s_game.band[1]);
        s_game.clip_top = FIELD_TOP;
        s_drop.away = DROP_AWAY;
        s_drop.on = -1;
    }
}

/**
 * @brief Move the ledges a frame, and bring each that left at the top back in at the bottom.
 */
static void pads_step(void)
{
    const float rise = drop_rise();
    float lowest = 0.0f;
    int32_t i;

    for ( i = 0; i < DROP_PADS; i++ )
    {
        pad_t * const p = &s_drop.pads[i];

        p->y -= rise;
        p->x += p->vx;
        if ( (p->x < (float)DROP_WALL) || ((p->x + (float)p->w) > (float)(GLASS_W - DROP_WALL)) )
        {
            p->vx = -p->vx;
            p->x += p->vx;
        }
        if ( p->crumb > 0 )
        {
            p->crumb--;
            if ( 0 == p->crumb )
            {
                p->gone = true;
                sparks_burst((int32_t)p->x + ((int32_t)p->w / 2), (int32_t)p->y, 10, 30U, COL_DROP_CRUMB);
                sfx(SFX_BRICK);
                if ( s_drop.on == i )
                {
                    s_drop.on = -1;
                }
            }
        }
        if ( p->y > lowest )
        {
            lowest = p->y;
        }
    }
    for ( i = 0; i < DROP_PADS; i++ )
    {
        pad_t * const p = &s_drop.pads[i];

        if ( (p->y + (float)DROP_PAD_H) < (float)FIELD_TOP )
        {
            if ( s_drop.on == i )
            {
                s_drop.on = -1;
            }
            lowest += (float)DROP_PITCH;
            pad_make(p, lowest, false);
        }
    }
}

/**
 * @brief Read the player and move the owl a frame: it rolls on its ledge and falls from its edge to the next.
 */
static void drop_move(void)
{
    const kode_buttons_t pad = kode_button_read_all();
    const float feet_was = s_drop.y + (float)DROP_BODY;
    const float rise = drop_rise();
    int32_t side = 0;
    int16_t touch_x = 0;
    int16_t touch_y = 0;
    int32_t i;

    if ( pad.left )
    {
        side = -1;
    }
    if ( pad.right )
    {
        side = 1;
    }
    if ( kode_touch_read(&touch_x, &touch_y) )
    {
        const float middle = s_drop.x + ((float)DROP_BODY / 2.0f);

        if ( (float)touch_x < (middle - 14.0f) )
        {
            side = -1;
        }
        if ( (float)touch_x > (middle + 14.0f) )
        {
            side = 1;
        }
    }
    if ( 0 != side )
    {
        s_drop.vx += (float)side * DROP_ACCEL;
    }
    else
    {
        s_drop.vx *= 0.84f;
    }
    if ( s_drop.vx > DROP_VX_MAX )
    {
        s_drop.vx = DROP_VX_MAX;
    }
    if ( s_drop.vx < -DROP_VX_MAX )
    {
        s_drop.vx = -DROP_VX_MAX;
    }
    s_drop.x += s_drop.vx;
    if ( s_drop.x < (float)DROP_WALL )
    {
        s_drop.x = (float)DROP_WALL;
        s_drop.vx = 0.0f;
    }
    if ( s_drop.x > (float)((GLASS_W - DROP_WALL) - DROP_BODY) )
    {
        s_drop.x = (float)((GLASS_W - DROP_WALL) - DROP_BODY);
        s_drop.vx = 0.0f;
    }
    s_drop.turn += s_drop.vx;
    if ( s_drop.on >= 0 )
    {
        const pad_t * const p = &s_drop.pads[s_drop.on];

        /* Carried by its ledge until it rolls off an end. */
        s_drop.x += p->vx;
        s_drop.y = p->y - (float)DROP_BODY;
        s_drop.vy = 0.0f;
        if ( ((s_drop.x + (float)DROP_BODY) < (p->x + 2.0f)) || (s_drop.x > ((p->x + (float)p->w) - 2.0f)) )
        {
            s_drop.on = -1;
        }
    }
    else
    {
        s_drop.vy += DROP_GRAVITY;
        if ( s_drop.vy > DROP_VY_MAX )
        {
            s_drop.vy = DROP_VY_MAX;
        }
        s_drop.y += s_drop.vy;
        for ( i = 0; (i < DROP_PADS) && (s_drop.on < 0); i++ )
        {
            pad_t * const p = &s_drop.pads[i];
            const float feet = s_drop.y + (float)DROP_BODY;

            /* Down onto a ledge: the feet were above its top a frame ago and are not now. */
            if ( (!p->gone) && (s_drop.vy >= 0.0f) && (feet_was <= (p->y + rise + 1.0f)) && (feet >= p->y)
                 && ((s_drop.x + (float)DROP_BODY) > (p->x + 2.0f)) && (s_drop.x < ((p->x + (float)p->w) - 2.0f)) )
            {
                s_drop.y = p->y - (float)DROP_BODY;
                if ( PAD_THORN == p->kind )
                {
                    if ( 0 == s_drop.shield )
                    {
                        drop_pop();
                    }
                    else
                    {
                        s_drop.vy = -DROP_SPRING / 2.0f;
                    }
                }
                else if ( PAD_SPRING == p->kind )
                {
                    s_drop.vy = -DROP_SPRING;
                    sfx(SFX_BOUNCE);
                }
                else
                {
                    s_drop.on = i;
                    s_drop.vy = 0.0f;
                    sfx(SFX_LAND);
                    if ( (PAD_CRUMB == p->kind) && (0 == p->crumb) )
                    {
                        p->crumb = DROP_CRUMB;
                    }
                }
            }
        }
    }
    /* Ledges left above, and feathers. */
    for ( i = 0; i < DROP_PADS; i++ )
    {
        pad_t * const p = &s_drop.pads[i];

        if ( (!p->counted) && (p->y < (s_drop.y - 8.0f)) )
        {
            p->counted = true;
            s_drop.passed++;
            s_game.score += POINTS_LEDGE * (uint32_t)s_game.round;
            if ( s_drop.passed <= DROP_GOAL )
            {
                s_game.clip_top = 0;
                pips_row_draw((s_drop.passed * RUN_CELLS) / DROP_GOAL, ((s_drop.passed * RUN_CELLS) / DROP_GOAL) / WAVE_CELLS, COL_SUN);
                s_game.clip_top = FIELD_TOP;
            }
            score_draw(KODE_WHITE);
        }
        if ( p->prize && (!p->gone)
             && boxes_meet(s_drop.x, s_drop.y, (float)DROP_BODY, (float)DROP_BODY, p->x + (((float)p->w - 18.0f) / 2.0f), p->y - 24.0f, 18.0f, 22.0f) )
        {
            p->prize = false;
            s_game.score += POINTS_DROP_FEATHER * (uint32_t)s_game.round;
            score_draw(KODE_WHITE);
            buzz("click");
            sfx(SFX_PICK);
            led_flash(COL_SUN, 200U);
        }
    }
    /* The thorns at the top, and the dark below. */
    if ( (s_drop.y < (float)(FIELD_TOP + DROP_THORNS)) && (0 == s_drop.shield) )
    {
        drop_pop();
    }
    else if ( s_drop.y > (float)GLASS_H )
    {
        s_drop.shield = 0;
        drop_pop();
    }
    else
    {
        /* Safe. */
    }
}

/**
 * @brief Draw a frame of level 14: the shaft going by, the thorns at its top, the ledges, the owl.
 */
static void drop_draw(void)
{
    const int32_t slide = (int32_t)s_drop.scroll;
    int32_t i;
    int32_t k;

    sky_erase(0, FIELD_TOP, GLASS_W, GLASS_H - FIELD_TOP);
    /* Marks on the wall behind, going by half as fast as the ledges; the walls at the sides as fast. */
    for ( i = -((slide / 2) % 64); i < (GLASS_H - FIELD_TOP); i += 64 )
    {
        for ( k = 0; k < 6; k++ )
        {
            mrect(30 + (k * 64) + ((0 == ((i + (slide / 2)) / 64 % 2)) ? 0 : 24), FIELD_TOP + i + 20, 22, 2, COL_DROP_FAR);
        }
    }
    mrect(0, FIELD_TOP, DROP_WALL, GLASS_H - FIELD_TOP, COL_DROP_WALL);
    mrect(GLASS_W - DROP_WALL, FIELD_TOP, DROP_WALL, GLASS_H - FIELD_TOP, COL_DROP_WALL);
    for ( i = -(slide % 40); i < (GLASS_H - FIELD_TOP); i += 40 )
    {
        mrect(0, FIELD_TOP + i, DROP_WALL, 3, COL_DROP_WALL_LOW);
        mrect(GLASS_W - DROP_WALL, FIELD_TOP + i + 20, DROP_WALL, 3, COL_DROP_WALL_LOW);
    }
    for ( i = 0; i < DROP_PADS; i++ )
    {
        const pad_t * const p = &s_drop.pads[i];
        const int32_t x = (int32_t)p->x;
        const int32_t y = (int32_t)p->y;
        const int32_t w = (int32_t)p->w;

        if ( (!p->gone) && (y < GLASS_H) )
        {
            if ( PAD_THORN == p->kind )
            {
                mrect(x, y, w, DROP_PAD_H, COL_TOMATO);
                for ( k = 0; k < (w / 8); k++ )
                {
                    mrect(x + (k * 8) + 3, y - 10, 2, 5, COL_PEARL);
                    mrect(x + (k * 8) + 2, y - 5, 4, 5, COL_GREY);
                }
            }
            else if ( PAD_CRUMB == p->kind )
            {
                const int32_t shake = (p->crumb > 0) ? ((int32_t)(s_game.frame % 2U) * 2) : 0;

                mrect(x + shake, y, w, DROP_PAD_H, COL_DROP_CRUMB);
                mrect(x + shake + (w / 3), y, 2, DROP_PAD_H, COL_DROP_CRUMB_LOW);
                mrect(x + shake + ((2 * w) / 3), y + 3, 2, DROP_PAD_H - 3, COL_DROP_CRUMB_LOW);
            }
            else if ( PAD_SPRING == p->kind )
            {
                mrect(x, y, w, DROP_PAD_H, COL_BNC_RUBBER);
                mrect(x, y, w, 3, COL_BNC_RUBBER_LIT);
            }
            else
            {
                mrect(x, y, w, DROP_PAD_H, (PAD_SLIDE == p->kind) ? COL_AQUA : COL_PEARL);
                mrect(x, y, w, 2, KODE_WHITE);
                mrect(x, y + DROP_PAD_H - 3, w, 3, (PAD_SLIDE == p->kind) ? COL_SKYBLUE : COL_GREY);
                mrect(x + 6, y + DROP_PAD_H, 4, 6, COL_DROP_WALL_LOW);
                mrect(x + w - 10, y + DROP_PAD_H, 4, 6, COL_DROP_WALL_LOW);
                mrect(x + 4, y + DROP_PAD_H + 6, w - 8, 3, COL_DROP_WALL);
            }
            if ( p->prize )
            {
                draw_px(&s_spr_feather, x + ((w - 18) / 2), (y - 24) - (int32_t)s_bob[((s_game.frame / 4U) + (uint32_t)i) % (uint32_t)PRIZE_BOB], 2, false, 0U);
            }
        }
    }
    /* The thorns at the top. */
    mrect(0, FIELD_TOP, GLASS_W, 4, COL_GREY);
    for ( i = 0; i < ((GLASS_W / 12) + 1); i++ )
    {
        mrect(i * 12, FIELD_TOP + 4, 8, 6, COL_GREY);
        mrect((i * 12) + 2, FIELD_TOP + 10, 4, 6, COL_PEARL);
    }
    if ( (0 == s_drop.away) && ((0 == s_drop.shield) || (0U == ((s_game.frame / 3U) % 2U))) )
    {
        int32_t quarter = ((int32_t)(s_drop.turn / 26.0f)) % 4;

        if ( quarter < 0 )
        {
            quarter += 4;
        }
        draw_px_turned(&s_spr_owl, (int32_t)s_drop.x - 4, (int32_t)s_drop.y - 4, HERO_SCALE, quarter);
    }
    sparks_draw();
}

/**
 * @brief Set level 14 up and draw its first frame.
 */
static void drop_reset(void)
{
    int32_t i;

    lives_begin();
    s_game.daysun = false;
    s_game.clip_top = FIELD_TOP;
    s_drop = (drop_t){ 0 };
    for ( i = 0; i < DROP_PADS; i++ )
    {
        pad_make(&s_drop.pads[i], (float)(FIELD_TOP + 90 + (i * DROP_PITCH)), true);
    }
    drop_home();
    s_drop.shield = 0;
    sparks_reset();
    led_dark();

    sky_set(s_hall);
    s_game.clip_top = 0;
    pips_row_draw(0, 0, COL_SUN);
    lives_draw(COL_LIME, s_game.band[1]);
    s_game.clip_top = FIELD_TOP;
    score_draw(KODE_WHITE);
    drop_draw();
}

/**
 * @brief Play level 14 until the owl is deep enough or the lives run out.
 * @return true when it got down.
 */
static bool drop_play(void)
{
    snd_music(&s_trk_drop);
    drop_reset();
    buttons_flush();
    while ( ((s_game.lives > 0) || (s_drop.away > 0)) && (s_drop.passed < DROP_GOAL) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        sparks_move();
        s_drop.scroll += drop_rise();
        pads_step();
        if ( s_drop.away > 0 )
        {
            s_drop.away--;
            if ( (0 == s_drop.away) && (s_game.lives > 0) )
            {
                drop_home();
            }
        }
        else
        {
            drop_move();
        }
        if ( s_drop.shield > 0 )
        {
            s_drop.shield--;
        }
        drop_draw();
        led_service();
        frame_end(frame_start);
    }
    if ( s_drop.passed >= DROP_GOAL )
    {
        s_game.score += POINTS_SHAFT * (uint32_t)s_game.round;
        buzz("success");
        hold(500U);
    }
    led_dark();
    return (s_drop.passed >= DROP_GOAL);
}

/* ---- Level 15, Mist Ferry ---- */

static void save_write(void);   /* Further down, with the rest of what the board keeps. */

/**
 * @brief The picture of a letter of the game's own set.
 * @param ch The letter: A to Z, or one of ? . , ! ' and -.
 * @return Its picture, or NULL for a space and for anything else.
 */
static const px_shape_t *font_of(char ch)
{
    static const char marks[6] = { '?', '.', ',', '!', '\'', '-' };
    const px_shape_t *shape = NULL;
    int32_t i;

    if ( (ch >= 'A') && (ch <= 'Z') )
    {
        shape = s_font[(int32_t)ch - (int32_t)'A'];
    }
    for ( i = 0; i < 6; i++ )
    {
        if ( marks[i] == ch )
        {
            shape = s_font[26 + i];
        }
    }
    return shape;
}

/**
 * @brief Write a line of words, put together letter by letter.
 * @param text  The line.
 * @param x     Left edge.
 * @param y     Top.
 * @param limit Letters to write at most, spaces counted; the rest is left out.
 * @param color Its colour.
 * @return How many letters the line has, spaces counted.
 */
static int32_t text_draw(const char *text, int32_t x, int32_t y, int32_t limit, kode_color_t color)
{
    int32_t at = x;
    int32_t i = 0;

    while ( '\0' != text[i] )
    {
        const px_shape_t * const shape = font_of(text[i]);

        if ( NULL == shape )
        {
            at += FERRY_SPACE * LABEL_SCALE;
        }
        else
        {
            if ( i < limit )
            {
                draw_px(shape, at, y, LABEL_SCALE, true, color);
            }
            at += ((int32_t)shape->w + 1) * LABEL_SCALE;
        }
        i++;
    }
    return i;
}

/**
 * @brief Draw the small owl dressed as a groom: a top hat, a dark coat and a red bow.
 * @param x     Left edge.
 * @param y     Top.
 * @param scale Pixels of glass to one of its picture.
 * @param blink true for shut eyes.
 */
static void groom_owl_draw(int32_t x, int32_t y, int32_t scale, bool blink)
{
    draw_px(blink ? &s_spr_owl_blink : &s_spr_owl, x, y, scale, false, 0U);
    mrect(x + scale, y + (9 * scale), 3 * scale, 5 * scale, COL_FERRY_ROBE);
    mrect(x + (12 * scale), y + (9 * scale), 3 * scale, 5 * scale, COL_FERRY_ROBE);
    mrect(x + (5 * scale), y + (9 * scale), 2 * scale, 2 * scale, COL_TOMATO);
    mrect(x + (9 * scale), y + (9 * scale), 2 * scale, 2 * scale, COL_TOMATO);
    mrect(x + (7 * scale), y + (9 * scale), 2 * scale, scale, COL_FERRY_ROBE);
    mrect(x + (4 * scale), y - (5 * scale), 8 * scale, 6 * scale, COL_FERRY_ROBE);
    mrect(x + (4 * scale), y - (5 * scale), scale, 6 * scale, COL_FERRY_ROBE_LIT);
    mrect(x + (4 * scale), y, 8 * scale, scale, COL_TOMATO);
    mrect(x + (2 * scale), y + scale, 12 * scale, scale, COL_FERRY_ROBE);
}

/* The ferryman's riddles: the first answer is the right one. Old riddles that everyone owns. */
static const ferry_card_t s_ferry_riddles[FERRY_RIDDLES] = {
    { { "I FOLLOW YOU ALL DAY", "AND LEAVE YOU AT NIGHT.", "WHAT AM I?" }, { "YOUR SHADOW", "YOUR NAME", "YOUR FEAR" } },
    { { "THE MORE YOU TAKE,", "THE MORE YOU LEAVE", "BEHIND. WHAT ARE THEY?" }, { "FOOTSTEPS", "COINS", "BREATHS" } },
    { { "I HAVE NO VOICE, YET", "I ANSWER WHEN YOU CALL.", "WHAT AM I?" }, { "AN ECHO", "A GRAVE", "THE MIST" } },
    { { "FEED ME AND I LIVE.", "GIVE ME WATER AND I DIE.", "WHAT AM I?" }, { "FIRE", "A FISH", "ANGER" } },
    { { "YOU CAN KEEP ME ONLY", "AFTER YOU GIVE ME.", "WHAT AM I?" }, { "YOUR WORD", "A GIFT", "A SECRET" } },
    { { "I AM ALWAYS COMING", "BUT I NEVER ARRIVE.", "WHAT AM I?" }, { "TOMORROW", "THE SHORE", "THE TIDE" } },
    { { "WHO MAKES ME NEEDS ME", "NOT. WHO USES ME", "SEES ME NOT." }, { "A COFFIN", "A MASK", "A LIE" } },
    { { "SAY MY NAME", "AND I AM GONE.", "WHAT AM I?" }, { "SILENCE", "A SHADOW", "A DREAM" } },
    { { "I HAVE CITIES BUT NO", "HOUSES, RIVERS BUT NO", "WATER. WHAT AM I?" }, { "A MAP", "A DREAM", "A GRAVE" } },
    { { "THE MORE OF ME THERE IS,", "THE LESS YOU SEE.", "WHAT AM I?" }, { "DARKNESS", "SILENCE", "SLEEP" } },
    { { "I FLY WITHOUT WINGS", "AND CRY WITHOUT EYES.", "WHAT AM I?" }, { "A CLOUD", "A GHOST", "THE WIND" } },
    { { "I HAVE HANDS BUT I", "CANNOT HOLD YOU.", "WHAT AM I?" }, { "A CLOCK", "A GHOST", "A STATUE" } },
    { { "WHO HAS ME WANTS TO", "SHARE ME. SHARED,", "I AM NO MORE." }, { "A SECRET", "A SORROW", "A CANDLE" } },
    { { "I RUN BUT NEVER WALK,", "HAVE A BED BUT NEVER", "SLEEP. WHAT AM I?" }, { "A RIVER", "A CLOCK", "A THIEF" } },
    { { "LIGHT AS A FEATHER,", "YET NO ONE HOLDS ME", "FOR LONG. WHAT AM I?" }, { "YOUR BREATH", "A PROMISE", "A FEATHER" } },
    { { "I GO UP AND NEVER", "COME DOWN.", "WHAT AM I?" }, { "YOUR AGE", "SMOKE", "A PRAYER" } },
    { { "THE POOR HAVE ME. THE", "RICH NEED ME. EAT ME", "AND YOU DIE." }, { "NOTHING", "HUNGER", "SALT" } },
    { { "I HAVE ONE EYE AND", "CANNOT SEE.", "WHAT AM I?" }, { "A NEEDLE", "A CROW", "THE MOON" } },
    { { "WHAT CAN YOU CATCH", "BUT NEVER THROW?", "ANSWER, LITTLE OWL." }, { "A COLD", "A FISH", "A FALL" } }
};

/* His hard choices: the first answer is the kind one, the second the one that takes. */
static const ferry_card_t s_ferry_choices[FERRY_CHOICES] = {
    { { "A HAND REACHES FROM THE", "WATER. A CHEST DRIFTS", "THE OTHER WAY." }, { "PULL THE HAND", "TAKE THE CHEST", NULL } },
    { { "A LOST SOUL BEGS A SEAT.", "THE RAFT WILL RIDE LOW", "AND SLOW." }, { "LET IT ABOARD", "ROW ON ALONE", NULL } },
    { { "I CAN SHOW YOU THE DAY", "YOU DIE. OR A STRANGER", "FORGETS HIS PAIN." }, { "EASE THE STRANGER", "SHOW ME THE DAY", NULL } },
    { { "A CHILD IS LOST IN THE", "MIST. YOUR LANTERN", "COULD LEAD IT HOME." }, { "GIVE THE LANTERN", "KEEP MY LIGHT", NULL } },
    { { "A CROWN FLOATS BY.", "A DROWNING CROW", "CALLS YOUR NAME." }, { "SAVE THE CROW", "TAKE THE CROWN", NULL } },
    { { "LIE TO ME AND CROSS", "FREE. THE TRUTH WILL", "COST YOU A FEATHER." }, { "TELL THE TRUTH", "TELL A LIE", NULL } },
    { { "A BELL RINGS UNDER THE", "WATER. RING IT BACK AND", "THE DROWNED MAY REST." }, { "RING IT BACK", "TAKE THE GOLD BELL", NULL } },
    { { "HER VOICE, KEPT IN A", "SHELL. OR WARMTH FOR A", "STRANGER'S LAST NIGHT." }, { "GIVE THE WARMTH", "KEEP HER VOICE", NULL } }
};

/**
 * @brief Deal a crossing: which riddles and which choices come, in what order.
 */
static void ferry_deal(void)
{
    int32_t i;

    for ( i = 0; i < FERRY_RIDDLES; i++ )
    {
        s_fry.riddle[i] = (uint8_t)i;
    }
    for ( i = 0; i < FERRY_CHOICES; i++ )
    {
        s_fry.choice[i] = (uint8_t)i;
    }
    for ( i = FERRY_RIDDLES - 1; i > 0; i-- )
    {
        const uint32_t k = kode_random(0U, (uint32_t)i);
        const uint8_t keep = s_fry.riddle[i];

        s_fry.riddle[i] = s_fry.riddle[k];
        s_fry.riddle[k] = keep;
    }
    for ( i = FERRY_CHOICES - 1; i > 0; i-- )
    {
        const uint32_t k = kode_random(0U, (uint32_t)i);
        const uint8_t keep = s_fry.choice[i];

        s_fry.choice[i] = s_fry.choice[k];
        s_fry.choice[k] = keep;
    }
}

/**
 * @brief Whether this stop of the crossing is a riddle, not a choice.
 * @return true for a riddle.
 */
static bool ferry_riddle(void)
{
    return (0 == (s_fry.stop % 2));
}

/**
 * @brief The card the ferryman holds up now.
 * @return The riddle or the choice of this stop of the crossing.
 */
static const ferry_card_t *ferry_card(void)
{
    const int32_t turn = s_fry.stop / 2;

    return ferry_riddle() ? &s_ferry_riddles[s_fry.riddle[turn % FERRY_RIDDLES]] : &s_ferry_choices[s_fry.choice[turn % FERRY_CHOICES]];
}

/**
 * @brief The answer that stands in a place of the list on the glass.
 * @param place The place, from the top.
 * @return Which of the card's answers it is.
 */
static int32_t ferry_pick_at(int32_t place)
{
    const int32_t count = ferry_riddle() ? 3 : 2;

    return (place + (int32_t)s_fry.turned) % count;
}

/**
 * @brief Which of the three waters the raft is on.
 * @return 0 the reed marsh, 1 the drowned city, 2 the garden of stone.
 */
static int32_t ferry_act(void)
{
    int32_t act = s_fry.stop / 2;

    if ( act > 2 )
    {
        act = 2;
    }
    return act;
}

/**
 * @brief Where something that drifts by is on the glass, coming in at the right and leaving at the left, again and again.
 * @param pace  How fast it goes by, as a share of the raft's way.
 * @param phase Where in its round it began.
 * @param span  The length of its round.
 * @return Its left edge; it is off the glass for the part of the round beyond the glass's width.
 */
static int32_t ferry_by(float pace, int32_t phase, int32_t span)
{
    return (span - 80) - (int32_t)fmodf((s_fry.drift * pace) + (float)phase, (float)span);
}

/**
 * @brief Draw what lies far off on the water the raft is on: dead trees, a drowned city, or stone watchers.
 * @param act The water.
 */
static void ferry_far_draw(int32_t act)
{
    const int32_t w = FERRY_WATER;
    int32_t i;
    int32_t k;

    if ( 0 == act )
    {
        /* The reed marsh: a low moon, dead trees, and fireflies. */
        disc(96, 176, 24, COL_FERRY_MOON);
        disc(105, 170, 22, sky_at(170));
        for ( i = 0; i < 4; i++ )
        {
            const int32_t x = ferry_by(0.35f, i * 137, GLASS_W + 160);

            mrect(x, w - 80 - ((i % 2) * 20), 6, 80 + ((i % 2) * 20), COL_MARSH_FAR);
            mrect(x - 18, w - 62, 20, 3, COL_MARSH_FAR);
            mrect(x - 18, w - 74, 3, 14, COL_MARSH_FAR);
            mrect(x + 4, w - 48, 22, 3, COL_MARSH_FAR);
            mrect(x + 24, w - 64, 3, 18, COL_MARSH_FAR);
        }
        for ( i = 0; i < 10; i++ )
        {
            const int32_t x = ferry_by(0.2f + (0.1f * (float)(i % 3)), i * 71, GLASS_W + 100);
            const int32_t y = 150 + ((i * 37) % 100) + (int32_t)(sinf(((float)s_game.frame * 0.05f) + (float)i) * 8.0f);

            if ( 0U != (((s_game.frame / 11U) + (uint32_t)i) % 3U) )
            {
                mrect(x - 2, y - 2, 7, 7, COL_MARSH_GLOW);
                mrect(x, y, 3, 3, COL_MARSH_FLY);
            }
        }
    }
    else if ( 1 == act )
    {
        /* The drowned city: towers standing in the water, a window lit here and there, lanterns hung from nothing. */
        for ( i = 0; i < 5; i++ )
        {
            const int32_t x = ferry_by(0.3f, i * 118, GLASS_W + 200);
            const int32_t tall = 70 + ((i * 47) % 70);
            const int32_t wide = 44 + ((i * 13) % 26);

            mrect(x, w - tall, wide, tall, COL_CITY_FAR);
            mrect(x + 6, w - tall - 10, wide - 20, 10, COL_CITY_FAR);
            for ( k = 0; k < 6; k++ )
            {
                if ( 0U == (((s_game.frame / 24U) + (uint32_t)(k * 3) + (uint32_t)i) % 4U) )
                {
                    mrect(x + 8 + ((k % 2) * 18), (w - tall) + 12 + ((k / 2) * 20), 6, 9, COL_CITY_LIT);
                }
            }
        }
        for ( i = 0; i < 3; i++ )
        {
            const int32_t x = ferry_by(0.8f, i * 190, GLASS_W + 180);
            const int32_t hang = 44 + (i * 16);
            const int32_t swing = (int32_t)(sinf(((float)s_game.frame * 0.06f) + (float)i) * 5.0f);

            mrect(x, FIELD_TOP, 2, hang / 2, COL_CITY_FAR);
            mrect(x + (swing / 2), FIELD_TOP + (hang / 2), 2, hang / 2, COL_CITY_FAR);
            mrect((x - 8) + swing, FIELD_TOP + hang - 4, 18, 20, COL_FERRY_GLOW);
            mrect((x - 4) + swing, FIELD_TOP + hang, 10, 12, (0U == ((s_game.frame / 5U) % 3U)) ? COL_ORANGE : COL_SUN);
        }
        for ( i = 0; i < 12; i++ )
        {
            mrect(((i * 61) + (GLASS_W * 8) - (int32_t)(s_fry.drift * 0.5f)) % GLASS_W, FIELD_TOP + ((((i * 47) + (int32_t)s_game.frame) % (w - FIELD_TOP))), 2, 2,
                  COL_FERRY_MOON);
        }
    }
    else
    {
        /* The garden of stone: ribbons of light in the sky, and hooded watchers whose eyes open as the raft goes by. */
        for ( k = 0; k < 2; k++ )
        {
            for ( i = 0; i < 21; i++ )
            {
                const int32_t y = 150 + (k * 22) + (int32_t)(sinf(((float)i * 0.4f) + ((float)s_game.frame * 0.02f) + (float)(k * 2)) * 12.0f);

                mrect(i * 20, y, 20, 5 - k, (0 == k) ? COL_STONE_RIBBON : COL_STONE_RIBBON_LOW);
            }
        }
        for ( i = 0; i < 3; i++ )
        {
            const int32_t x = ferry_by(0.4f, i * 210, GLASS_W + 220);
            const bool near = (x > 60) && (x < 300);

            mrect(x, w - 120, 64, 120, COL_STONE_FAR);
            mrect(x + 8, w - 146, 48, 30, COL_STONE_FAR);
            mrect(x + 18, w - 154, 28, 8, COL_STONE_FAR);
            mrect(x + 16, w - 136, 32, 18, COL_FERRY_VOID);
            if ( near )
            {
                mrect(x + 21, w - 130, 7, 4, COL_SUN);
                mrect(x + 36, w - 130, 7, 4, COL_SUN);
            }
            mrect(x, w - 120, 3, 120, COL_STONE_EDGE);
        }
        for ( i = 0; i < 3; i++ )
        {
            draw_px((0U == (((s_game.frame / 6U) + (uint32_t)i) % 2U)) ? &s_spr_bird_a : &s_spr_bird_b,
                    (int32_t)fmodf((s_fry.drift * (1.2f + (0.3f * (float)i))) + (float)(i * 150), (float)(GLASS_W + 60)) - 30, 150 + (i * 26), 2, true, COL_FERRY_VOID);
        }
    }
}

/**
 * @brief Draw what goes by close to the raft, in front of it: reeds, a shape under the water, candles afloat.
 * @param act The water.
 */
static void ferry_near_draw(int32_t act)
{
    const int32_t w = FERRY_WATER;
    int32_t i;

    if ( 0 == act )
    {
        for ( i = 0; i < 7; i++ )
        {
            const int32_t x = ferry_by(1.7f, i * 97, GLASS_W + 280);
            const int32_t tall = 44 + ((i * 23) % 34);
            const int32_t lean = (int32_t)(sinf(((float)s_game.frame * 0.05f) + (float)i) * 4.0f);

            mrect(x, FERRY_BOX - (tall / 2), 3, tall / 2, COL_MARSH_REED);
            mrect(x + (lean / 2), FERRY_BOX - tall, 3, tall / 2, COL_MARSH_REED);
            mrect((x - 2) + lean, FERRY_BOX - tall - 14, 7, 16, COL_FERRY_LOG_LOW);
        }
        for ( i = 0; i < 2; i++ )
        {
            const int32_t x = ferry_by(1.0f, i * 260, GLASS_W + 300);

            if ( 0U != (((s_game.frame / 30U) + (uint32_t)i) % 4U) )
            {
                mrect(x, w + 10, 3, 3, COL_MARSH_FLY);
                mrect(x + 7, w + 10, 3, 3, COL_MARSH_FLY);
            }
        }
    }
    else if ( 1 == act )
    {
        /* Something very long goes by under the raft. */
        const int32_t x = ferry_by(1.3f, 0, GLASS_W + 900);

        mrect(x, w + 10, 300, 14, COL_CITY_DEEP);
        mrect(x - 30, w + 13, 30, 8, COL_CITY_DEEP);
        mrect(x + 300, w + 6, 26, 6, COL_CITY_DEEP);
        mrect(x + 300, w + 22, 26, 6, COL_CITY_DEEP);
        mrect(x - 16, w + 14, 4, 3, COL_CITY_LIT);
    }
    else
    {
        for ( i = 0; i < 9; i++ )
        {
            const int32_t x = ferry_by(1.2f, i * 61, GLASS_W + 150);
            const int32_t y = w + 6 + ((i % 3) * 8) + (int32_t)(sinf(((float)s_game.frame * 0.1f) + (float)i) * 1.5f);

            mrect(x, y, 3, 6, KODE_WHITE);
            mrect(x, y - 4, 3, 4, (0U == (((s_game.frame / 4U) + (uint32_t)i) % 3U)) ? COL_SUN : COL_ORANGE);
            mrect(x - 2, y + 6, 7, 1, COL_ORANGE);
        }
    }
}

/**
 * @brief Draw the water, the raft and who rides it, between what is far and what is near.
 */
static void ferry_scene_draw(void)
{
    static const kode_color_t waters[3] = { COL_MARSH_WATER, COL_CITY_WATER, COL_STONE_WATER };
    static const kode_color_t ripples[3] = { COL_MARSH_RIPPLE, COL_CITY_RIPPLE, COL_STONE_RIPPLE };
    static const kode_color_t fogs[3] = { COL_MARSH_FOG, COL_CITY_FOG, COL_STONE_FOG };
    static const int16_t fog_y[FERRY_FOG] = { 158, 186, 212, 236, 254, 268, 228, 260 };
    static const int16_t fog_w[FERRY_FOG] = { 220, 300, 180, 260, 200, 320, 240, 280 };
    const int32_t act = ferry_act();
    const float t = (float)s_game.frame;
    const int32_t bob = (int32_t)(sinf(t * 0.07f) * 2.0f);
    const int32_t shake = (s_fry.shake > 0) ? (((int32_t)(s_game.frame % 2U) * 6) - 3) : 0;
    const int32_t hop = (s_fry.hop > 0) ? (int32_t)(sinf(((float)(FERRY_HOP - s_fry.hop) / (float)FERRY_HOP) * 3.1416f) * (float)FERRY_HOP_HIGH) : 0;
    const int32_t deck = ((FERRY_WATER - 8) + bob + (2 * s_fry.weight)) - hop;
    const int32_t rx = FERRY_RAFT_X + shake;
    const int32_t sway = (int32_t)(sinf(t * 0.045f) * 3.0f);
    const bool speaks = (FERRY_ROW != s_fry.phase) && (s_fry.shown < s_fry.letters);
    kode_color_t eyes = COL_AQUA;
    int32_t i;

    if ( s_fry.weight > s_fry.mercy )
    {
        eyes = COL_TOMATO;
    }
    else if ( s_fry.mercy > s_fry.weight )
    {
        eyes = COL_SUN;
    }
    else
    {
        /* The scales are level. */
    }
    if ( speaks && (0U == ((s_game.frame / 3U) % 2U)) )
    {
        eyes = KODE_WHITE;
    }
    sky_erase(0, FIELD_TOP, GLASS_W, FERRY_BOX - FIELD_TOP);
    if ( s_fry.stop >= (FERRY_STOPS - 1) )
    {
        /* The far shore is near: a first light low in the sky. */
        const int32_t glow = (s_fry.stop >= FERRY_STOPS) ? 44 : 22;

        mrect(0, FERRY_WATER - glow, GLASS_W, glow, COL_STONE_DAWN_LOW);
        mrect(0, FERRY_WATER - (glow / 2), GLASS_W, glow / 2, COL_STONE_DAWN);
    }
    ferry_far_draw(act);
    /* The mist behind the raft. */
    for ( i = 0; i < 5; i++ )
    {
        const float pace = 0.25f + (0.12f * (float)i);
        const int32_t x = (int32_t)fmodf((s_fry.drift * pace) + ((float)i * 173.0f), (float)(GLASS_W + (int32_t)fog_w[i])) - (int32_t)fog_w[i];

        mrect(x, (int32_t)fog_y[i], (int32_t)fog_w[i], 8 + (i * 2), fogs[act]);
    }
    /* The water and its ripples. */
    mrect(0, FERRY_WATER, GLASS_W, FERRY_BOX - FERRY_WATER, waters[act]);
    for ( i = 0; i < 7; i++ )
    {
        const int32_t x = GLASS_W - (int32_t)fmodf((s_fry.drift * 1.4f) + ((float)i * 83.0f), (float)(GLASS_W + 40));

        mrect(x, FERRY_WATER + 3 + ((i % 4) * 7), 26, 2, ripples[act]);
    }
    /* Rocks to hop and lights to catch, while the raft is under way. */
    for ( i = 0; i < FERRY_THINGS; i++ )
    {
        const int32_t x = (int32_t)s_fry.thing_x[i];

        if ( FERRY_ROCK == s_fry.thing[i] )
        {
            /* A pale rock with a moonlit top and white foam about its foot; a sign blinks over it while it is ahead. */
            mrect(x, FERRY_WATER - 16, 30, 28, COL_FERRY_ROCK);
            mrect(x + 5, FERRY_WATER - 24, 18, 8, COL_FERRY_ROCK);
            mrect(x + 5, FERRY_WATER - 24, 18, 3, COL_FERRY_ROCK_LIT);
            mrect(x, FERRY_WATER - 16, 30, 3, COL_FERRY_ROCK_LIT);
            mrect(x, FERRY_WATER - 16, 4, 28, COL_FERRY_ROCK_LIT);
            mrect(x + 22, FERRY_WATER - 8, 8, 20, COL_FERRY_ROCK_LOW);
            mrect(x - 8, FERRY_WATER + 1, 46, 3, KODE_WHITE);
            mrect(x - 14, FERRY_WATER + 6, 12, 2, COL_PEARL);
            mrect(x + 34, FERRY_WATER + 6, 12, 2, COL_PEARL);
            if ( (x > (FERRY_RAFT_X + FERRY_RAFT_W)) && (0 == (((int32_t)t / 5) % 2)) )
            {
                mrect(x + 10, FERRY_WATER - 58, 10, 18, COL_SUN);
                mrect(x + 10, FERRY_WATER - 36, 10, 8, COL_SUN);
            }
        }
        else if ( FERRY_LIGHT == s_fry.thing[i] )
        {
            const int32_t y = (FERRY_WATER - FERRY_LIGHT_HIGH) + (int32_t)(sinf((t * 0.15f) + (float)i) * 4.0f);

            mrect(x - 4, y - 4, 16, 16, COL_FERRY_GLOW);
            mrect(x, y, 8, 8, COL_AQUA);
            mrect(x + 2, y + 2, 4, 4, KODE_WHITE);
        }
        else
        {
            /* Nothing in this place. */
        }
    }
    /* Souls that were helped follow the raft. */
    for ( i = 0; i < s_fry.mercy; i++ )
    {
        const int32_t x = (rx - 34) - (i * 22);
        const int32_t y = (FERRY_WATER - 44) + (int32_t)(sinf((t * 0.09f) + (float)i) * 6.0f);

        mrect(x - 2, y - 2, 12, 12, COL_FERRY_GLOW);
        mrect(x, y, 8, 8, COL_AQUA);
        mrect(x + 2, y + 2, 4, 4, KODE_WHITE);
        mrect(x - 8, y + 3, 6, 2, COL_FERRY_GLOW);
    }
    /* The raft with its cracks, its lantern, and what was taken. */
    mrect(rx, deck, FERRY_RAFT_W, 12, COL_FERRY_LOG);
    mrect(rx, deck, FERRY_RAFT_W, 3, COL_FERRY_LOG_LIT);
    for ( i = 0; i < 6; i++ )
    {
        mrect(rx + 10 + (i * 40), deck + 3, 2, 9, COL_FERRY_LOG_LOW);
    }
    for ( i = 0; i < s_fry.cracks; i++ )
    {
        mrect(rx + 196 - (i * 30), deck, 3, 12, COL_FERRY_VOID);
        mrect(rx + 199 - (i * 30), deck + 4, 6, 2, COL_FERRY_VOID);
    }
    mrect(rx + 6, deck - 46, 3, 46, COL_FERRY_LOG_LOW);
    mrect(rx - 2, deck - 46, 12, 3, COL_FERRY_LOG_LOW);
    mrect(rx - 9 - s_fry.lights, deck - 45 - s_fry.lights, 18 + (2 * s_fry.lights), 20 + (2 * s_fry.lights), COL_FERRY_GLOW);
    mrect(rx - 5, deck - 42, 10, 13, (0U == ((s_game.frame / 4U) % 3U)) ? COL_ORANGE : COL_SUN);
    mrect(rx - 3, deck - 38, 6, 7, KODE_WHITE);
    for ( i = 0; i < s_fry.weight; i++ )
    {
        mrect(rx + 92 + (i * 18), deck - 12, 14, 12, COL_SUN);
        mrect(rx + 92 + (i * 18), deck - 12, 14, 4, COL_BNC_HOOP_LOW);
        mrect(rx + 98 + (i * 18), deck - 8, 2, 3, COL_BLACK);
    }
    groom_owl_draw(rx + 26, deck - 46, CHASE_SCALE, s_fry.shake > 0);
    /* The ferryman: a tall hood, two lights for eyes that tell how the scales stand, and the scythe he poles with. */
    {
        const int32_t fx = rx + 168;
        const int32_t hem = (int32_t)((s_game.frame / 8U) % 2U) * 2;
        const int32_t push = (FERRY_ROW == s_fry.phase) ? (int32_t)(sinf(t * 0.12f) * 8.0f) : sway;

        mrect(fx + 50 + push, deck - 128, 4, 160, COL_FERRY_LOG_LOW);
        mrect(fx + 16 + push, deck - 132, 38, 5, COL_PEARL);
        mrect(fx + 8 + push, deck - 128, 12, 5, COL_PEARL);
        mrect(fx + 2 + push, deck - 123, 9, 6, COL_PEARL);
        mrect(fx - 1 + push, deck - 117, 5, 8, COL_GREY);
        mrect(fx + 6, deck - 74, 40, 74, COL_FERRY_ROBE);
        mrect(fx, deck - 58, 52, 44, COL_FERRY_ROBE);
        mrect(fx, deck - 58, 3, 44, COL_FERRY_ROBE_LIT);
        mrect(fx + 6, deck - 74, 3, 16, COL_FERRY_ROBE_LIT);
        mrect(fx + 2, deck - 14, 8, 10 + hem, COL_FERRY_ROBE);
        mrect(fx + 18, deck - 4, 10, 6 - hem, COL_FERRY_ROBE);
        mrect(fx + 38, deck - 14, 10, 12 + hem, COL_FERRY_ROBE);
        mrect(fx - 6 - hem, deck - 40, 8, 26, COL_FERRY_ROBE);
        mrect(fx + 10, deck - 100, 32, 30, COL_FERRY_ROBE);
        mrect(fx + 16, deck - 106, 20, 6, COL_FERRY_ROBE);
        mrect(fx + 10, deck - 100, 3, 30, COL_FERRY_ROBE_LIT);
        mrect(fx + 15, deck - 94, 22, 18, COL_FERRY_VOID);
        if ( 0U != ((s_game.frame / 4U) % 40U) )
        {
            mrect(fx + 18, deck - 88, 5, 4, eyes);
            mrect(fx + 28, deck - 88, 5, 4, eyes);
        }
        mrect(fx + 44 + push, deck - 54, 12, 6, COL_PEARL);
        mrect(fx + 46 + push, deck - 48, 3, 4, COL_PEARL);
        mrect(fx + 51 + push, deck - 48, 3, 4, COL_PEARL);
        if ( FERRY_ASK == s_fry.phase )
        {
            /* His other hand, held out to the owl for an answer. */
            mrect(fx - 30, deck - 50, 32, 6, COL_FERRY_ROBE);
            mrect(fx - 40, deck - 50, 10, 5, COL_PEARL);
            mrect(fx - 44, deck - 52, 5, 3, COL_PEARL);
        }
    }
    if ( s_fry.stop >= FERRY_STOPS )
    {
        /* The landing of the far shore, with a lamp lit on it. */
        mrect(GLASS_W - 70, FERRY_WATER - 10, 70, 8, COL_FERRY_LOG);
        mrect(GLASS_W - 64, FERRY_WATER - 2, 6, 30, COL_FERRY_LOG_LOW);
        mrect(GLASS_W - 22, FERRY_WATER - 2, 6, 30, COL_FERRY_LOG_LOW);
        mrect(GLASS_W - 30, FERRY_WATER - 70, 4, 60, COL_FERRY_LOG_LOW);
        disc(GLASS_W - 28, FERRY_WATER - 76, 20, COL_STONE_DAWN);
        mrect(GLASS_W - 34, FERRY_WATER - 84, 12, 14, COL_SUN);
    }
    ferry_near_draw(act);
    /* The mist in front: thicker for every thing taken. */
    for ( i = 5; i < (FERRY_FOG - 2 + s_fry.weight); i++ )
    {
        const int32_t n = i % FERRY_FOG;
        const float pace = 0.5f + (0.2f * (float)(i - 5));
        const int32_t x = (int32_t)fmodf((s_fry.drift * pace) + ((float)i * 211.0f), (float)(GLASS_W + (int32_t)fog_w[n])) - (int32_t)fog_w[n];

        mrect(x, (int32_t)fog_y[n], (int32_t)fog_w[n], 6, fogs[act]);
    }
    sparks_draw();
}

/**
 * @brief Draw what the ferryman says, and under it the answers to pick from.
 */
static void ferry_box_draw(void)
{
    int32_t left = s_fry.shown;
    int32_t i;

    rect(0, FERRY_BOX, GLASS_W, GLASS_H - FERRY_BOX, COL_FERRY_VOID);
    rect(0, FERRY_BOX, GLASS_W, 2, COL_FERRY_MOON);
    for ( i = 0; i < 3; i++ )
    {
        if ( NULL != s_fry.says[i] )
        {
            left -= text_draw(s_fry.says[i], FERRY_TEXT_X, FERRY_BOX + 11 + (i * FERRY_LINE), left, (FERRY_ROW == s_fry.phase) ? COL_FERRY_INK : COL_PEARL);
        }
    }
    if ( (FERRY_ASK == s_fry.phase) && (s_fry.shown >= s_fry.letters) )
    {
        const ferry_card_t * const card = ferry_card();
        const int32_t count = ferry_riddle() ? 3 : 2;

        for ( i = 0; i < count; i++ )
        {
            const int32_t y = FERRY_PICK_Y + (i * FERRY_PICK_PITCH);
            const bool on = (i == s_fry.cursor);

            if ( on )
            {
                rect(FERRY_PICK_X - 14, y - 5, GLASS_W - (2 * (FERRY_PICK_X - 14)), 27, COL_FERRY_BAR);
                rect(FERRY_PICK_X - 14, y - 5, 4, 27, COL_SUN);
            }
            (void)text_draw(card->pick[ferry_pick_at(i)], FERRY_PICK_X, y, 99, on ? COL_SUN : COL_FERRY_INK);
        }
        /* The candle: when it is out, silence was the answer. */
        rect(GLASS_W - 120, FERRY_BOX + 5, (s_fry.clock * 100) / s_fry.clock_full, 3, COL_ORANGE);
    }
}

/**
 * @brief Give the ferryman something to say; it is written out letter by letter.
 * @param a The first line.
 * @param b The second, or NULL.
 * @param c The third, or NULL.
 */
static void ferry_say(const char *a, const char *b, const char *c)
{
    int32_t i;

    s_fry.says[0] = a;
    s_fry.says[1] = b;
    s_fry.says[2] = c;
    s_fry.letters = 0;
    for ( i = 0; i < 3; i++ )
    {
        if ( NULL != s_fry.says[i] )
        {
            s_fry.letters += text_draw(s_fry.says[i], 0, 0, 0, COL_PEARL);
        }
    }
    s_fry.shown = 0;
}

/**
 * @brief Hold a card up: its words, its answers in a new order, the candle whole.
 */
static void ferry_ask(void)
{
    const ferry_card_t * const card = ferry_card();
    int32_t i;

    for ( i = 0; i < FERRY_THINGS; i++ )
    {
        s_fry.thing[i] = FERRY_NONE;
    }
    ferry_say(card->ask[0], card->ask[1], card->ask[2]);
    s_fry.turned = (uint8_t)kode_random(0U, ferry_riddle() ? 2U : 1U);
    s_fry.cursor = 0;
    s_fry.clock = s_fry.clock_full;
    s_fry.phase = FERRY_ASK;
}

/**
 * @brief A life is lost on the raft: it shakes, feathers fly.
 */
static void ferry_hurt(void)
{
    s_game.lives--;
    s_fry.shake = 18;
    buzz("error");
    sfx(SFX_HIT);
    led_flash(KODE_RED, 300U);
    sparks_burst(FERRY_RAFT_X + 50, FERRY_WATER - 30, 14, 40U, COL_BNC_FEATHER);
    s_game.clip_top = 0;
    lives_draw(COL_LIME, s_game.band[1]);
    s_game.clip_top = FIELD_TOP;
}

/**
 * @brief The player has answered, or the candle went out: what follows from it, and what the ferryman says to it.
 * @param pick Which of the card's answers; -1 for silence.
 */
static void ferry_answer(int32_t pick)
{
    if ( ferry_riddle() )
    {
        if ( 0 == pick )
        {
            s_game.score += POINTS_RIDDLE * (uint32_t)s_game.round;
            buzz("click");
            sfx(SFX_PICK);
            led_flash(COL_LIME, 300U);
            ferry_say("SO IT IS.", "THE WATER GROWS CALM.", NULL);
        }
        else
        {
            ferry_hurt();
            ferry_say((pick < 0) ? "SILENCE IS AN ANSWER TOO." : "NO.", "THE RIVER TAKES A FEATHER.", NULL);
        }
    }
    else if ( 0 == pick )
    {
        s_fry.mercy++;
        s_game.score += POINTS_MERCY * (uint32_t)s_game.round;
        buzz("double");
        sfx(SFX_TWO);
        led_flash(COL_AQUA, 300U);
        ferry_say("KIND. YOU GAIN NOTHING.", "AND YET A LIGHT", "FOLLOWS US NOW.");
    }
    else
    {
        s_fry.weight++;
        if ( pick > 0 )
        {
            s_game.score += POINTS_TAKEN * (uint32_t)s_game.round;
        }
        buzz("click");
        sfx(SFX_WARN);
        led_flash(COL_SUN, 300U);
        ferry_say((pick < 0) ? "SILENCE IS A CHOICE TOO." : "IT IS YOURS.", "SO IS ITS WEIGHT.", "THE MIST DRAWS CLOSER.");
    }
    score_draw(KODE_WHITE);
    s_fry.phase = FERRY_REPLY;
    s_fry.wait = FERRY_REPLY_FRAMES;
}

/**
 * @brief The raft gets under way to the next stop; where the water changes, its sky comes up as it goes.
 */
static void ferry_row(void)
{
    static const kode_color_t * const skies[3] = { s_marsh, s_drowned, s_stones };
    const int32_t act = ferry_act();
    int32_t i;

    s_fry.phase = FERRY_ROW;
    s_fry.wait = FERRY_ROW_FRAMES;
    led_glow((0 == act) ? GLOW_MARSH : ((1 == act) ? GLOW_CITY : GLOW_STONE));
    s_fry.spawn = 30;
    for ( i = 0; i < BANDS; i++ )
    {
        s_fry.sky_from[i] = s_game.band[i];
        s_fry.sky_to[i] = skies[act][i];
    }
    if ( 0 == s_fry.stop )
    {
        ferry_say("THE REED MARSH.", "HOP THE ROCKS.", "CATCH THE LIGHTS.");
    }
    else if ( 2 == s_fry.stop )
    {
        ferry_say("THE DROWNED CITY.", "DO NOT LOOK DOWN.", NULL);
    }
    else if ( 4 == s_fry.stop )
    {
        ferry_say("THE GARDEN OF STONE.", "THEY WATCH. LET THEM.", NULL);
    }
    else if ( s_fry.stop >= FERRY_STOPS )
    {
        ferry_say("A LIGHT AHEAD.", NULL, NULL);
    }
    else
    {
        ferry_say(NULL, NULL, NULL);
    }
}

/**
 * @brief A frame under way: rocks and lights come by, the raft hops when asked, and what it meets is settled.
 * @param hop_asked true when the player asked for a hop this frame.
 */
static void ferry_row_step(bool hop_asked)
{
    const float pace = FERRY_ROW_PACE + (0.4f * (float)(s_game.round - 1));
    const int32_t high = (s_fry.hop > 0) ? (int32_t)(sinf(((float)(FERRY_HOP - s_fry.hop) / (float)FERRY_HOP) * 3.1416f) * (float)FERRY_HOP_HIGH) : 0;
    const int32_t mixed = FERRY_ROW_FRAMES - s_fry.wait;
    int32_t i;

    s_fry.drift += pace - 1.0f;
    if ( mixed <= 40 )
    {
        for ( i = 0; i < BANDS; i++ )
        {
            s_game.band[i] = color_mix(s_fry.sky_from[i], s_fry.sky_to[i], mixed, 40);
        }
        if ( 40 == mixed )
        {
            s_game.clip_top = 0;
            sky_fill(0, 0, GLASS_W, FIELD_TOP);
            pips_row_draw((s_fry.stop * RUN_CELLS) / FERRY_STOPS, ((s_fry.stop * RUN_CELLS) / FERRY_STOPS) / WAVE_CELLS, COL_SUN);
            lives_draw(COL_LIME, s_game.band[1]);
            s_game.clip_top = FIELD_TOP;
            score_draw(KODE_WHITE);
        }
    }
    if ( hop_asked && (0 == s_fry.hop) )
    {
        s_fry.hop = FERRY_HOP;
        sfx(SFX_JUMP);
    }
    if ( s_fry.hop > 0 )
    {
        s_fry.hop--;
        if ( 0 == s_fry.hop )
        {
            sparks_burst(FERRY_RAFT_X + (FERRY_RAFT_W / 2), FERRY_WATER, 8, 30U, COL_FERRY_MOON);
            sfx(SFX_LAND);
        }
    }
    s_fry.spawn--;
    if ( (s_fry.spawn <= 0) && (s_fry.wait > 60) )
    {
        for ( i = 0; i < FERRY_THINGS; i++ )
        {
            if ( FERRY_NONE == s_fry.thing[i] )
            {
                s_fry.thing[i] = (kode_random(0U, 99U) < 55U) ? FERRY_ROCK : FERRY_LIGHT;
                s_fry.thing_x[i] = (float)(GLASS_W + 10);
                break;
            }
        }
        s_fry.spawn = (int32_t)kode_random(44U, 70U) - (4 * (s_game.round - 1));
        if ( s_fry.spawn < 34 )
        {
            s_fry.spawn = 34;
        }
    }
    for ( i = 0; i < FERRY_THINGS; i++ )
    {
        if ( FERRY_NONE != s_fry.thing[i] )
        {
            const float x = s_fry.thing_x[i];

            s_fry.thing_x[i] -= pace;
            if ( (FERRY_ROCK == s_fry.thing[i]) && (x < (float)(FERRY_RAFT_X + FERRY_RAFT_W)) && (x > (float)(FERRY_RAFT_X + FERRY_RAFT_W - 30)) && (high < 16) )
            {
                /* The bow strikes a rock: a crack in the raft, and the third crack costs a life. */
                s_fry.thing[i] = FERRY_NONE;
                s_fry.cracks++;
                s_fry.shake = 14;
                sparks_burst(FERRY_RAFT_X + FERRY_RAFT_W, FERRY_WATER - 6, 12, 36U, COL_FERRY_LOG_LIT);
                buzz("click");
                sfx(SFX_BRICK);
                if ( s_fry.cracks >= FERRY_CRACKS )
                {
                    s_fry.cracks = 0;
                    ferry_hurt();
                }
            }
            else if ( (FERRY_LIGHT == s_fry.thing[i]) && (x < (float)(FERRY_RAFT_X + 84)) && (x > (float)(FERRY_RAFT_X + 10)) && (high > 22) )
            {
                /* The owl reaches a light in the air. */
                s_fry.thing[i] = FERRY_NONE;
                if ( s_fry.lights < 6 )
                {
                    s_fry.lights++;
                }
                s_game.score += POINTS_LIGHT * (uint32_t)s_game.round;
                score_draw(KODE_WHITE);
                sparks_burst((int32_t)x, FERRY_WATER - FERRY_LIGHT_HIGH, 10, 30U, COL_AQUA);
                buzz("click");
                sfx(SFX_PICK);
                led_flash(COL_AQUA, 200U);
            }
            else if ( x < -40.0f )
            {
                s_fry.thing[i] = FERRY_NONE;
            }
            else
            {
                /* Still coming. */
            }
        }
    }
}

/**
 * @brief Set level 15 up and draw its first frame.
 */
static void ferry_reset(void)
{
    lives_begin();
    s_game.daysun = false;
    s_game.clip_top = FIELD_TOP;
    s_fry = (ferry_t){ 0 };
    ferry_deal();
    s_fry.clock_full = FERRY_CLOCK - (90 * (s_game.round - 1));
    if ( s_fry.clock_full < 240 )
    {
        s_fry.clock_full = 240;
    }
    s_fry.clock = s_fry.clock_full;
    s_fry.phase = FERRY_TALK;
    if ( 1U == s_game.ferry_past )
    {
        ferry_say("YOU AGAIN, LITTLE OWL.", "LAST TIME YOU CARRIED", "NOTHING. WE SHALL SEE.");
    }
    else if ( 2U == s_game.ferry_past )
    {
        ferry_say("YOU AGAIN, LITTLE OWL.", "LAST TIME YOUR WINGS", "WERE FULL. WE SHALL SEE.");
    }
    else
    {
        ferry_say("I AM THE FERRYMAN.", "ANSWER. CHOOSE. THE FAR", "SHORE WEIGHS WHAT YOU DO.");
    }
    sparks_reset();
    led_dark();

    sky_set(s_marsh);
    s_game.clip_top = 0;
    pips_row_draw(0, 0, COL_SUN);
    lives_draw(COL_LIME, s_game.band[1]);
    s_game.clip_top = FIELD_TOP;
    score_draw(KODE_WHITE);
    ferry_scene_draw();
    ferry_box_draw();
}

/**
 * @brief Play level 15: a crossing of three waters and six stops, and the weighing on the far shore.
 * @return true when the owl was let ashore.
 */
static bool ferry_play(void)
{
    bool ashore = false;
    bool was_up = true;
    bool was_down = true;
    bool was_top = true;
    bool was_touch = true;

    snd_music(&s_trk_ferry);
    ferry_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && (!ashore) )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const kode_buttons_t pad = kode_button_read_all();
        const bool up = pad.up && (!was_up);
        const bool down = pad.down && (!was_down);
        int16_t touch_x = 0;
        int16_t touch_y = 0;
        const bool finger = kode_touch_read(&touch_x, &touch_y);
        const bool tap = finger && (!was_touch);
        bool go = (pad.top || pad.right) && (!was_top);

        was_up = pad.up;
        was_down = pad.down;
        was_top = pad.top || pad.right;
        was_touch = finger;
        exit_if_asked();
        sparks_move();
        s_fry.drift += 1.0f;
        if ( s_fry.shake > 0 )
        {
            s_fry.shake--;
        }
        if ( FERRY_ROW == s_fry.phase )
        {
            /* Under way: the words write themselves while the player minds the water. */
            if ( s_fry.shown < s_fry.letters )
            {
                s_fry.shown++;
            }
            ferry_row_step(go || up || tap);
            s_fry.wait--;
            if ( (s_fry.wait <= 0) && (0 == s_fry.hop) && (s_game.lives > 0) )
            {
                if ( s_fry.stop >= FERRY_STOPS )
                {
                    s_fry.phase = FERRY_TALK;
                    if ( s_fry.weight > s_fry.mercy )
                    {
                        ferry_say("THE FAR SHORE. BUT YOU", "CARRY TOO MUCH TO LAND.", "THE MIST KEEPS YOU.");
                    }
                    else if ( 0 == s_fry.weight )
                    {
                        ferry_say("THE FAR SHORE. YOU GAVE", "ALL AND KEPT NOTHING.", "SHE IS WAITING FOR YOU.");
                    }
                    else
                    {
                        ferry_say("THE FAR SHORE.", "YOU TRAVEL LIGHT.", "GO TO HER, LITTLE OWL.");
                    }
                }
                else
                {
                    ferry_ask();
                }
            }
        }
        else if ( s_fry.shown < s_fry.letters )
        {
            /* The words come a letter at a time; a press brings them all. */
            s_fry.shown++;
            if ( 0 == (s_fry.shown % 3) )
            {
                sfx(SFX_TICK);
            }
            if ( go || tap )
            {
                s_fry.shown = s_fry.letters;
            }
        }
        else if ( FERRY_TALK == s_fry.phase )
        {
            if ( go || tap )
            {
                if ( s_fry.stop >= FERRY_STOPS )
                {
                    /* The far shore: what was taken against what was given. */
                    if ( s_fry.weight > s_fry.mercy )
                    {
                        ferry_hurt();
                        s_game.clip_top = 0;
                        pips_row_draw(0, 0, COL_SUN);
                        s_game.clip_top = FIELD_TOP;
                        s_fry.stop = 0;
                        s_fry.weight = 0;
                        s_fry.mercy = 0;
                        s_fry.cracks = 0;
                        ferry_deal();
                        ferry_row();
                        ferry_say("WE BEGIN AGAIN.", "THIS TIME, CARRY LESS.", NULL);
                    }
                    else
                    {
                        ashore = true;
                    }
                }
                else
                {
                    ferry_row();
                }
            }
        }
        else if ( FERRY_ASK == s_fry.phase )
        {
            const int32_t count = ferry_riddle() ? 3 : 2;
            int32_t picked = -2;

            if ( up && (s_fry.cursor > 0) )
            {
                s_fry.cursor--;
                sfx(SFX_TICK);
            }
            if ( down && (s_fry.cursor < (count - 1)) )
            {
                s_fry.cursor++;
                sfx(SFX_TICK);
            }
            if ( go )
            {
                picked = ferry_pick_at(s_fry.cursor);
            }
            if ( tap && ((int32_t)touch_y >= (FERRY_PICK_Y - 6)) )
            {
                const int32_t row = ((int32_t)touch_y - (FERRY_PICK_Y - 6)) / FERRY_PICK_PITCH;

                if ( row < count )
                {
                    s_fry.cursor = row;
                    picked = ferry_pick_at(row);
                }
            }
            s_fry.clock--;
            if ( s_fry.clock <= 0 )
            {
                picked = -1;
            }
            if ( picked > -2 )
            {
                ferry_answer(picked);
            }
        }
        else
        {
            /* The ferryman has had his say; the raft goes on to the next stop. */
            s_fry.wait--;
            if ( (s_fry.wait <= 0) || go || tap )
            {
                s_fry.stop++;
                s_game.clip_top = 0;
                pips_row_draw((s_fry.stop * RUN_CELLS) / FERRY_STOPS, ((s_fry.stop * RUN_CELLS) / FERRY_STOPS) / WAVE_CELLS, COL_SUN);
                s_game.clip_top = FIELD_TOP;
                ferry_row();
            }
        }
        if ( s_game.lives > 0 )
        {
            ferry_scene_draw();
            ferry_box_draw();
        }
        led_service();
        frame_end(frame_start);
    }
    if ( ashore )
    {
        /* He will remember how this crossing went; one with nothing taken is worth as much again. */
        s_game.ferry_past = (0 == s_fry.weight) ? 1U : 2U;
        if ( 0 == s_fry.weight )
        {
            s_game.score += POINTS_SHORE * (uint32_t)s_game.round;
        }
        save_write();
        s_game.score += (POINTS_SHORE + (POINTS_MERCY * (uint32_t)s_fry.mercy)) * (uint32_t)s_game.round;
        buzz("success");
        sfx(SFX_WIN);
        hold(600U);
    }
    led_dark();
    return ashore;
}

/* ---- Between the levels: the owl in its next outfit, and the letter a level is worth ---- */

/**
 * @brief The picture of a letter of KODE X SCHEMATRIX.
 * @param i The letter, 0 to PHRASE_LEN - 1.
 * @return Its picture.
 */
static const px_shape_t *phrase_glyph(int32_t i)
{
    const px_shape_t *glyph = s_gly_schematrix[WORD_LEN - 1];

    if ( i < KODE_LEN )
    {
        glyph = s_gly_kode[i];
    }
    else if ( i > KODE_LEN )
    {
        glyph = s_gly_schematrix[(i - KODE_LEN) - 1];
    }
    else
    {
        /* The X between the two names. */
    }
    return glyph;
}

/**
 * @brief Where a letter of the phrase starts, from the phrase's left edge.
 * @param i The letter.
 * @return The column, in the lettering's own pixels.
 */
static int32_t phrase_col(int32_t i)
{
    int32_t col = GLY_KODE_W + PHRASE_GAP;

    if ( i < KODE_LEN )
    {
        col = (int32_t)s_gly_kode_x[i];
    }
    else if ( i > KODE_LEN )
    {
        col += PHRASE_X_W + PHRASE_GAP + (int32_t)s_gly_schematrix_x[(i - KODE_LEN) - 1];
    }
    else
    {
        /* The X. */
    }
    return col;
}

/**
 * @brief The colour of a letter of the phrase once it is won.
 * @param i The letter.
 * @return Its colour.
 */
static kode_color_t phrase_color(int32_t i)
{
    kode_color_t color = COL_PEARL;

    if ( i < KODE_LEN )
    {
        color = COL_YELLOW;
    }
    else if ( i > KODE_LEN )
    {
        color = s_word_colors[(i - KODE_LEN) - 1];
    }
    else
    {
        /* The X. */
    }
    return color;
}

/**
 * @brief Draw one letter of the phrase in its place in a centred line.
 * @param i     The letter.
 * @param y     Top of the line.
 * @param scale Pixels of glass to one of the lettering's.
 * @param color Its colour.
 */
static void phrase_letter_draw(int32_t i, int32_t y, int32_t scale, kode_color_t color)
{
    draw_label(phrase_glyph(i), ((GLASS_W - (PHRASE_W * scale)) / 2) + (phrase_col(i) * scale), y, scale, color);
}

/**
 * @brief Draw the phrase in one line: the letters won in their colours, the rest dim.
 * @param y     Top.
 * @param scale Pixels of glass to one of the lettering's.
 * @param lit   Letters won.
 * @param dim   Colour of a letter not won yet.
 */
static void phrase_draw(int32_t y, int32_t scale, int32_t lit, kode_color_t dim)
{
    int32_t i;

    for ( i = 0; i < PHRASE_LEN; i++ )
    {
        kode_color_t color = dim;

        if ( i < lit )
        {
            color = phrase_color(i);
        }
        phrase_letter_draw(i, y, scale, color);
    }
}

/**
 * @brief Draw the owl, large, dressed for a level.
 * @param x     Left edge of the canvas every outfit shares.
 * @param y     Its top.
 * @param scale Pixels of glass to one of the picture's.
 * @param look  The outfit.
 * @param shut  true for eyes shut.
 */
static void big_owl_draw(int32_t x, int32_t y, int32_t scale, look_t look, bool shut)
{
    if ( LOOK_WINGS == look )
    {
        draw_px(&s_big_wings, x, y, scale, false, 0U);
    }
    if ( LOOK_JET == look )
    {
        draw_px(&s_big_flames, x, y, scale, false, 0U);
    }
    draw_px(&s_big_owl, x, y, scale, false, 0U);
    if ( shut || (LOOK_BEANIE == look) )
    {
        draw_px(&s_big_lids, x, y, scale, false, 0U);
    }
    if ( LOOK_WINGS == look )
    {
        draw_px(&s_big_goggles_up, x, y, scale, false, 0U);
    }
    else if ( LOOK_JET == look )
    {
        draw_px(&s_big_scarf, x, y, scale, false, 0U);
        draw_px(&s_big_goggles_up, x, y, scale, false, 0U);
    }
    else if ( LOOK_PACK == look )
    {
        draw_px(&s_big_pack, x, y, scale, false, 0U);
        draw_px(&s_big_goggles_down, x, y, scale, false, 0U);
    }
    else if ( LOOK_BEANIE == look )
    {
        draw_px(&s_big_jacket, x, y, scale, false, 0U);
        draw_px(&s_big_beanie, x, y, scale, false, 0U);
    }
    else if ( LOOK_HELMET == look )
    {
        draw_px(&s_big_helmet, x, y, scale, false, 0U);
    }
    else if ( LOOK_CAP == look )
    {
        draw_px(&s_big_cap, x, y, scale, false, 0U);
    }
    else if ( LOOK_HUNTER == look )
    {
        draw_px(&s_big_scarf, x, y, scale, false, 0U);
        draw_px(&s_big_goggles_down, x, y, scale, false, 0U);
    }
    else if ( LOOK_LAMP == look )
    {
        draw_px(&s_big_lamp, x, y, scale, false, 0U);
    }
    else if ( LOOK_BAND == look )
    {
        draw_px(&s_big_band, x, y, scale, false, 0U);
    }
    else if ( LOOK_BUILDER == look )
    {
        draw_px(&s_big_vest, x, y, scale, false, 0U);
        draw_px(&s_big_helmet, x, y, scale, false, 0U);
    }
    else if ( LOOK_BANDANA == look )
    {
        draw_px(&s_big_bandana, x, y, scale, false, 0U);
    }
    else if ( LOOK_SPACE == look )
    {
        draw_px(&s_big_bubble, x, y, scale, false, 0U);
    }
    else if ( LOOK_MUFFS == look )
    {
        draw_px(&s_big_scarf, x, y, scale, false, 0U);
        draw_px(&s_big_muffs, x, y, scale, false, 0U);
    }
    else if ( LOOK_GROOM == look )
    {
        draw_px(&s_big_tux, x, y, scale, false, 0U);
        draw_px(&s_big_tophat, x, y, scale, false, 0U);
    }
    else
    {
        /* As it is. */
    }
}

/**
 * @brief Draw the bag the letters go in.
 * @param lift Pixels it is lifted off its place: it hops when a letter lands in it.
 */
static void bag_draw(int32_t lift)
{
    sky_fill(BAG_X - 2, BAG_Y - 10, ((int32_t)s_spr_bag.w * BAG_SCALE) + 4, ((int32_t)s_spr_bag.h * BAG_SCALE) + 12);
    draw_px(&s_spr_bag, BAG_X, BAG_Y - lift, BAG_SCALE, false, 0U);
}

/**
 * @brief A letter was won: it shows large, drops into the bag, and lights up in the phrase at the top.
 * @param letter The letter, 0 to PHRASE_LEN - 1.
 */
static void letter_award(int32_t letter)
{
    const px_shape_t * const glyph = phrase_glyph(letter);
    const kode_color_t color = phrase_color(letter);
    const int32_t mid = BAG_X + (((int32_t)s_spr_bag.w * BAG_SCALE) / 2);
    int32_t y = DROP_Y;
    int32_t scale = DROP_SCALE;
    int32_t n;

    /* Large, and still for a moment. */
    (void)kode_haptic_play("double");
    sfx(SFX_LETTER);
    (void)kode_led_set_color(color);
    for ( n = 0; n < 22; n++ )
    {
        exit_if_asked();
        draw_label(glyph, mid - (((int32_t)glyph->w * scale) / 2), y, scale, ((n % 6) < 3) ? KODE_WHITE : color);
        hold(FRAME_MS);
        s_game.frame++;
    }
    /* Down into the bag, smaller as it goes. */
    for ( n = 0; n < 14; n++ )
    {
        exit_if_asked();
        sky_fill(mid - 34, y - 2, 68, (GLY_KODE_H * scale) + 4);
        y += (BAG_Y - DROP_Y) / 14;
        if ( (scale > 3) && (1 == (n % 3)) )
        {
            scale--;
        }
        bag_draw(0);
        draw_label(glyph, mid - (((int32_t)glyph->w * scale) / 2), y, scale, color);
        hold(FRAME_MS);
        s_game.frame++;
    }
    sky_fill(mid - 34, y - 2, 68, (GLY_KODE_H * scale) + 4);
    /* The bag hops, and the letter lights up at the top. */
    buzz("click");
    for ( n = 0; n < 8; n++ )
    {
        static const int8_t hop[8] = { 4, 8, 10, 8, 5, 2, 1, 0 };

        bag_draw((int32_t)hop[n]);
        hold(FRAME_MS);
        s_game.frame++;
    }
    for ( n = 0; n < 6; n++ )
    {
        phrase_letter_draw(letter, PHRASE_Y, PHRASE_SCALE, (0 == (n % 2)) ? KODE_WHITE : color);
        hold(70U);
        s_game.frame++;
    }
    buzz("tick");
}

/** @brief What the owl wears before each level, and at home once that game has a star. */
static const look_t s_looks[LEVELS] = { LOOK_PLAIN, LOOK_WINGS, LOOK_JET, LOOK_PACK, LOOK_BEANIE, LOOK_HELMET, LOOK_CAP,
                                      LOOK_HUNTER, LOOK_LAMP, LOOK_BAND, LOOK_BUILDER, LOOK_BANDANA, LOOK_SPACE,
                                      LOOK_MUFFS, LOOK_GROOM };

/**
 * @brief Before a level: its sky comes up, the owl stands there in the level's outfit, and the level is named.
 *
 * When the level before was won for the first time, the letter it is worth
 * shows first and drops into the bag.
 *
 * @param level The level about to begin, 1 to LEVELS.
 * @param award true when a letter was just won.
 */
static void show_intro(int32_t level, bool award)
{
    static const kode_color_t * const skies[LEVELS] = { s_day, s_night, s_dusk_sea, s_city[0], s_ice, s_hall, s_night,
                                                        s_gloom_sky, s_garden, s_cellar, s_day, s_day, s_night, s_hall, s_mist };
    static const px_shape_t * const numbers[LEVELS] = { NULL, &s_txt_level2, &s_txt_level3, &s_txt_level4, &s_txt_level5,
                                                        &s_txt_level6, &s_txt_level7, &s_txt_level8, &s_txt_level9,
                                                        &s_txt_level10, &s_txt_level11, &s_txt_level12, &s_txt_level13,
                                                        &s_txt_level14, &s_txt_level15 };
    static const px_shape_t * const hints[LEVELS] = { &s_txt_hold, &s_txt_stars, &s_txt_thrust, &s_txt_fly, &s_txt_climb,
                                                      &s_txt_break, &s_txt_lead, &s_txt_shoot, &s_txt_flies, &s_txt_hoops,
                                                      &s_txt_drop, &s_txt_pull, &s_txt_raid, &s_txt_roll, &s_txt_ferry };
    static const kode_color_t accents[LEVELS] = { COL_YELLOW, COL_SKYBLUE, COL_SUN, COL_PINK, COL_AQUA, COL_LIME, COL_ORANGE,
                                                  COL_VIOLET, COL_MINT, COL_TOMATO, COL_SUN, COL_ORANGE, COL_AQUA,
                                                  COL_PEARL, COL_FERRY_INK };
    const bool story = (MODE_STORY == s_game.mode);
    const int32_t steps = 12;
    const int32_t ox = (GLASS_W - ((int32_t)s_big_owl.w * BIG_SCALE)) / 2;
    const look_t look = s_looks[level - 1];
    const kode_color_t * const sky = skies[level - 1];
    kode_color_t from[BANDS];
    int32_t lit = s_game.letters;
    uint32_t waited = 0U;
    bool asked = false;
    bool shut = false;
    int32_t step;
    int32_t i;

    if ( award )
    {
        lit--;
    }
    s_game.daysun = false;
    s_game.clip_top = 0;
    sparks_reset();
    snd_music(&s_trk_menu);
    if ( story )
    {
        buzz("success");
    }
    for ( i = 0; i < BANDS; i++ )
    {
        from[i] = s_game.band[i];
    }
    for ( step = 1; step <= steps; step++ )
    {
        for ( i = 0; i < BANDS; i++ )
        {
            s_game.band[i] = color_mix(from[i], sky[i], step, steps);
        }
        sky_fill(0, 0, GLASS_W, GLASS_H);
        big_owl_draw(ox, BIG_Y, BIG_SCALE, look, false);
        (void)kode_led_set_color(color_mix(COL_NAVY, accents[level - 1], step, steps));
        hold(70U);
        s_game.frame++;
    }
    if ( story )
    {
        phrase_draw(PHRASE_Y, PHRASE_SCALE, lit, color_mix(sky[0], COL_PEARL, 1, 4));
        bag_draw(0);
        if ( award )
        {
            letter_award(s_game.letters - 1);
        }
        if ( NULL != numbers[level - 1] )
        {
            draw_centred(numbers[level - 1], 80, 3, COL_PEARL);
        }
        draw_centred(s_names[level - 1], 118, LABEL_SCALE, accents[level - 1]);
    }
    else
    {
        /* A game from the menu: its name alone, large. */
        draw_centred(s_names[level - 1], 78, 3, accents[level - 1]);
    }
    draw_centred(hints[level - 1], 144, LABEL_SCALE, COL_PEARL);
    if ( s_game.just_saved )
    {
        draw_centred(&s_txt_saved, PRESS_Y + 8, LABEL_SCALE, COL_LIME);
    }
    buzz("double");

    buttons_flush();
    while ( (waited < 12000U) && ((waited < 1200U) || (!go_on_pressed())) )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const bool blink = ((s_game.frame % (uint32_t)BLINK_EVERY) < (uint32_t)BLINK_FRAMES);

        exit_if_asked();
        /* The owl blinks while it waits. */
        if ( blink != shut )
        {
            shut = blink;
            big_owl_draw(ox, BIG_Y, BIG_SCALE, look, shut);
        }
        if ( (!asked) && (waited >= 1200U) )
        {
            if ( s_game.just_saved )
            {
                sky_fill(0, PRESS_Y + 6, GLASS_W, 24);
                s_game.just_saved = false;
            }
            draw_centred(&s_txt_press, PRESS_Y + 8, LABEL_SCALE, COL_PEARL);
            asked = true;
        }
        frame_end(frame_start);
        waited += FRAME_MS;
    }
    led_dark();
    buttons_flush();
}

/* ---- The last screen: a beach at sunset ---- */

/**
 * @brief Paint the sea back over a row of it.
 * @param s    The line of light that was there.
 * @param sway How far it sat from its rest.
 */
static void shimmer_erase(const shimmer_t *s, int32_t sway)
{
    rect((int32_t)s->x0 + sway, (int32_t)s->y, ((int32_t)s->x1 - (int32_t)s->x0), 3, COL_SEA);
}

/**
 * @brief Draw the beach: the dusk sky, the striped sun, the sea, the sand and the palm.
 */
static void beach_draw(void)
{
    int32_t i;

    s_game.clip_top = 0;
    for ( i = 0; i <= BANDS; i++ )
    {
        int32_t bottom = BEACH_HORIZON;

        if ( i < BANDS )
        {
            bottom = s_dusk_y[i + 1];
        }
        rect(0, s_dusk_y[i], GLASS_W, bottom - s_dusk_y[i], s_dusk[i]);
    }
    /* A few stars, high up. */
    for ( i = 0; i < 22; i++ )
    {
        rect((int32_t)kode_random(24U, 386U), (int32_t)kode_random(16U, 46U) + ((i % 3) * 60), 2, 2, COL_PEARL);
    }
    draw_px(&s_spr_sun, (GLASS_W / 2) - BEACH_SUN_R, BEACH_HORIZON - BEACH_SUN_R, 1, false, 0U);
    rect(0, BEACH_HORIZON, GLASS_W, BEACH_SAND - BEACH_HORIZON, COL_SEA);
    rect(0, BEACH_SAND, GLASS_W, GLASS_H - BEACH_SAND, COL_SAND);
    rect(0, BEACH_SAND, GLASS_W, 5, COL_SAND_LIT);
    rect(40, 404, 80, 3, COL_SAND_LOW);
    rect(250, 430, 110, 3, COL_SAND_LOW);
    rect(230, 462, 70, 3, COL_SAND_LOW);
    draw_px(&s_spr_palm, BEACH_PALM_X, BEACH_PALM_Y, 3, true, COL_PALM);
}

/**
 * @brief Draw the hero on its lounger, the drink lowered or raised.
 * @param sip true for raised.
 */
static void lounger_draw(bool sip)
{
    const int32_t x = BEACH_HERO_X + (BEACH_ARM_COL * BEACH_HERO_SCALE);
    const int32_t w = BEACH_ARM_COLS * BEACH_HERO_SCALE;
    const int32_t bottom = BEACH_HERO_Y + (BEACH_ARM_ROWS * BEACH_HERO_SCALE);
    const px_shape_t *shape = &s_spr_relax_low;

    if ( sip )
    {
        shape = &s_spr_relax_sip;
    }
    /* The sea and the sand back where the arm and the drink were, then the whole picture. */
    rect(x, BEACH_HERO_Y, w, BEACH_SAND - BEACH_HERO_Y, COL_SEA);
    rect(x, BEACH_SAND, w, 5, COL_SAND_LIT);
    rect(x, BEACH_SAND + 5, w, bottom - (BEACH_SAND + 5), COL_SAND);
    draw_px(shape, BEACH_HERO_X, BEACH_HERO_Y, BEACH_HERO_SCALE, false, 0U);
}

/**
 * @brief Keep the beach alive for some frames: the light on the sea sways.
 * @param frames How many frames.
 * @param leave  true to stop as soon as the player goes on.
 * @return true when the player went on.
 */
static bool beach_idle(uint32_t frames, bool leave)
{
    bool gone = false;
    uint32_t n;

    for ( n = 0U; (n < frames) && (!gone); n++ )
    {
        const uint32_t frame_start = kode_uptime_ms();
        int32_t i;

        exit_if_asked();
        if ( 0U == (s_game.frame % 3U) )
        {
            const uint32_t now = s_game.frame / 3U;

            for ( i = 0; i < SHIMMERS; i++ )
            {
                const shimmer_t * const s = &s_shimmers[i];
                const int32_t was = (int32_t)s_sway[((now + (uint32_t)SHIMMER_SWAY - 1U) + ((uint32_t)i * 3U)) % (uint32_t)SHIMMER_SWAY];
                const int32_t is = (int32_t)s_sway[(now + ((uint32_t)i * 3U)) % (uint32_t)SHIMMER_SWAY];

                shimmer_erase(s, was);
                rect((int32_t)s->x0 + is, (int32_t)s->y, (int32_t)s->x1 - (int32_t)s->x0, 3, s->color);
            }
        }
        if ( 0U == (s_game.frame % 12U) )
        {
            (void)kode_led_set_color(s_word_colors[(s_game.frame / 12U) % (uint32_t)WORD_LEN]);
        }
        /* Now and then the hero takes a sip. */
        if ( 0U == (s_game.frame % (uint32_t)SIP_EVERY) )
        {
            lounger_draw(true);
        }
        if ( (uint32_t)SIP_FRAMES == (s_game.frame % (uint32_t)SIP_EVERY) )
        {
            lounger_draw(false);
        }
        if ( leave && go_on_pressed() )
        {
            gone = true;
        }
        frame_end(frame_start);
    }
    return gone;
}

/**
 * @brief The end: the owl stretched out on the beach with a drink, and both names, the letters won lit.
 *
 * The scene is left alone for a few seconds. Then a PLAY AGAIN button comes up,
 * and nothing starts again until the player presses a button.
 */
static void show_beach(void)
{
    const int32_t mid = GLASS_W / 2;
    kode_color_t kode[KODE_LEN];
    kode_color_t word[WORD_LEN];
    kode_color_t cross = 0x2E356AU;
    int32_t i;

    /* The letters won are lit; the ones still to win wait, dim, for the levels to come. */
    for ( i = 0; i < KODE_LEN; i++ )
    {
        kode[i] = 0x2E356AU;
        if ( i < s_game.letters )
        {
            kode[i] = COL_PEARL;
        }
    }
    for ( i = 0; i < WORD_LEN; i++ )
    {
        word[i] = 0x3A4480U;
        if ( (i + KODE_LEN + 1) < s_game.letters )
        {
            word[i] = COL_PEARL;
        }
    }
    if ( s_game.letters > KODE_LEN )
    {
        cross = COL_SUN;
    }

    snd_music(&s_trk_land);
    beach_draw();
    lounger_draw(false);
    buzz("success");
    (void)beach_idle(30U, false);

    /* The names, one line at a time: the same letters, the same colour, each line centred. */
    draw_word(s_gly_kode, s_gly_kode_x, KODE_LEN, mid - ((GLY_KODE_W * BEACH_TEXT_SCALE) / 2), BEACH_KODE_Y,
              BEACH_TEXT_SCALE, kode, true);
    buzz("tick");
    (void)beach_idle(10U, false);
    for ( i = 0; i < CROSS_BLOCKS; i++ )
    {
        const int32_t left = mid - ((CROSS_BLOCKS * CROSS_BLOCK) / 2);

        rect(left + (i * CROSS_BLOCK), BEACH_CROSS_Y + (i * CROSS_BLOCK), CROSS_BLOCK, CROSS_BLOCK, cross);
        rect(left + (((CROSS_BLOCKS - 1) - i) * CROSS_BLOCK), BEACH_CROSS_Y + (i * CROSS_BLOCK), CROSS_BLOCK, CROSS_BLOCK, cross);
    }
    buzz("tick");
    (void)beach_idle(10U, false);
    draw_word(s_gly_schematrix, s_gly_schematrix_x, WORD_LEN, mid - ((GLY_SCHEMATRIX_W * BEACH_TEXT_SCALE) / 2), BEACH_WORD_Y,
              BEACH_TEXT_SCALE, word, true);
    buzz("double");

    /* The scene by itself for a while: a press in these seconds does nothing. */
    (void)beach_idle(BEACH_REST_FRAMES, false);

    /* The button, and then for as long as it takes: only a press goes on. */
    rect(mid - (AGAIN_W / 2), AGAIN_Y, AGAIN_W, AGAIN_H, COL_NAVY);
    rect(mid - (AGAIN_W / 2), AGAIN_Y, AGAIN_W, 3, COL_SUN);
    draw_centred(&s_txt_again, AGAIN_Y + 9, LABEL_SCALE, COL_PEARL);
    buzz("tick");
    buttons_flush();
    while ( !beach_idle(30U, true) )
    {
        /* The sea goes on until the player does. */
    }
    led_dark();
    buttons_flush();
}

/* ---- What is kept between visits ---- */

/**
 * @brief Read a number from a text of numbers with commas between them, and step past it.
 * @param text Where to read; moved past the number and the comma after it.
 * @return The number; 0 when there is none.
 */
static uint32_t save_number(const char **text)
{
    const char *at = *text;
    uint32_t value = 0U;

    while ( (*at >= '0') && (*at <= '9') )
    {
        value = (value * 10U) + (uint32_t)((int32_t)*at - (int32_t)'0');
        at++;
    }
    if ( ',' == *at )
    {
        at++;
    }
    *text = at;
    return value;
}

/**
 * @brief Read what the board keeps for the game: the letters won, whether sound is on, each game's best score, and the
 * story's score at the furthest level reached.
 */
static void save_read(void)
{
    const char *kept = kode_setting_get(SAVE_KEY);
    int32_t i;

    s_game.letters = 0;
    s_game.story_score = 0U;
    s_game.seen_film = false;
    s_game.ferry_past = 0U;
    s_game.feathers = 0U;
    s_game.old_best = 0U;
    s_game.rush_best = 0U;
    s_game.nest = 0;
    s_game.wear = 0;
    s_game.just_saved = false;
    s_game.sound = true;
    for ( i = 0; i < GAMES; i++ )
    {
        s_game.best[i] = 0U;
    }
    if ( (NULL != kept) && ('\0' != kept[0]) )
    {
        s_game.letters = (int32_t)save_number(&kept);
        s_game.sound = (0U != save_number(&kept));
        for ( i = 0; i < GAMES; i++ )
        {
            s_game.best[i] = save_number(&kept);
        }
        s_game.story_score = save_number(&kept);
        s_game.seen_film = (0U != save_number(&kept));
        s_game.ferry_past = (uint8_t)(save_number(&kept) % 3U);
        s_game.feathers = save_number(&kept);
        s_game.old_best = save_number(&kept);
        s_game.rush_best = save_number(&kept);
        s_game.nest = (int32_t)(save_number(&kept) % (uint32_t)(NEST_THINGS + 1));
        s_game.wear = (int32_t)(save_number(&kept) % (uint32_t)LEVELS);
    }
    if ( s_game.letters > LEVELS )
    {
        s_game.letters = LEVELS;
    }
    s_game.reached = s_game.letters + 1;
    if ( s_game.reached > LEVELS )
    {
        s_game.reached = LEVELS;
    }
}

/**
 * @brief Write a number as text, and a comma after it.
 * @param out   Where to write.
 * @param value The number.
 * @return Where the text goes on.
 */
static char *save_put(char *out, uint32_t value)
{
    char digits[10];
    uint32_t left = value;
    int32_t n = 0;
    char *at = out;

    do
    {
        digits[n] = (char)('0' + (int32_t)(left % 10U));
        left /= 10U;
        n++;
    }
    while ( (left > 0U) && (n < 10) );
    while ( n > 0 )
    {
        n--;
        *at = digits[n];
        at++;
    }
    *at = ',';
    at++;
    return at;
}

/**
 * @brief Keep the letters won, the sound's switch and the best scores in the board's settings.
 */
static void save_write(void)
{
    char text[(GAMES * 11) + 90];
    char *at = text;
    int32_t i;

    at = save_put(at, (uint32_t)s_game.letters);
    at = save_put(at, s_game.sound ? 1U : 0U);
    for ( i = 0; i < GAMES; i++ )
    {
        at = save_put(at, s_game.best[i]);
    }
    at = save_put(at, s_game.story_score);
    at = save_put(at, s_game.seen_film ? 1U : 0U);
    at = save_put(at, (uint32_t)s_game.ferry_past);
    at = save_put(at, s_game.feathers);
    at = save_put(at, s_game.old_best);
    at = save_put(at, s_game.rush_best);
    at = save_put(at, (uint32_t)s_game.nest);
    at = save_put(at, (uint32_t)s_game.wear);
    *at = '\0';
    (void)kode_setting_set(SAVE_KEY, text);
}

/* ---- The menus ---- */

/**
 * @brief How many stars a game's best score is worth.
 * @param game The game, 1 to GAMES.
 * @param next Receives the score of the next star, or 0 when all three are won; may be NULL.
 * @return 0 to 3.
 */
static int32_t stars_of(int32_t game, uint32_t *next)
{
    /* The scores of one, two and three stars; first guesses, to be set right by play on the board. */
    static const uint16_t marks[GAMES][3] = {
        { 100U, 250U, 500U }, { 150U, 350U, 700U }, { 300U, 600U, 1000U }, { 300U, 700U, 1200U }, { 300U, 700U, 1200U },
        { 500U, 1200U, 2500U }, { 500U, 1200U, 2500U }, { 1500U, 4000U, 8000U }, { 400U, 1000U, 2000U }, { 300U, 700U, 1500U },
        { 400U, 1000U, 2500U }, { 300U, 800U, 1600U }, { 800U, 2000U, 4500U }, { 300U, 700U, 1500U }, { 500U, 1200U, 2500U }
    };
    int32_t stars = 0;
    int32_t i;

    for ( i = 0; i < 3; i++ )
    {
        if ( s_game.best[game - 1] >= (uint32_t)marks[game - 1][i] )
        {
            stars = i + 1;
        }
    }
    if ( NULL != next )
    {
        *next = (stars < 3) ? (uint32_t)marks[game - 1][stars] : 0U;
    }
    return stars;
}

/**
 * @brief Draw a game's three stars in a row: the ones won lit.
 * @param game  The game, 1 to GAMES.
 * @param x     Left edge of the first.
 * @param y     Top.
 * @param scale Pixels of glass to one of a star's.
 */
static void stars_draw(int32_t game, int32_t x, int32_t y, int32_t scale)
{
    const int32_t won = stars_of(game, NULL);
    int32_t i;

    for ( i = 0; i < 3; i++ )
    {
        draw_px(&s_spr_star, x + (i * ((int32_t)s_spr_star.w + 2) * scale), y, scale, true, (i < won) ? COL_SUN : COL_STAR_DIM);
    }
}

/**
 * @brief Whether the first game is open: it takes OLD_STARS stars from the other games.
 * @return true when it is.
 */
static bool old_open(void)
{
    int32_t stars = 0;
    int32_t game;

    for ( game = 1; game <= GAMES; game++ )
    {
        stars += stars_of(game, NULL);
    }
    return (stars >= OLD_STARS);
}

/**
 * @brief Write a line of words in the middle of the glass.
 * @param text  The line.
 * @param y     Top.
 * @param color Its colour.
 */
static void text_centred(const char *text, int32_t y, kode_color_t color)
{
    int32_t w = 0;
    int32_t i;

    for ( i = 0; '\0' != text[i]; i++ )
    {
        const px_shape_t * const shape = font_of(text[i]);

        w += (NULL == shape) ? (FERRY_SPACE * LABEL_SCALE) : (((int32_t)shape->w + 1) * LABEL_SCALE);
    }
    (void)text_draw(text, (GLASS_W - w) / 2, y, 99, color);
}

/**
 * @brief Whether a finger just came down on the glass, and where.
 * @param x Receives its column.
 * @param y Receives its row.
 * @return true on the frame it came down.
 */
static bool touch_began(int16_t *x, int16_t *y)
{
    const bool down = kode_touch_read(x, y);
    const bool began = down && (!s_game.touch_was);

    s_game.touch_was = down;
    return began;
}

/**
 * @brief Draw the three lines of the first menu, the chosen one lit.
 * @param chosen The chosen line, 0 to 2.
 */
static void menu_lines_draw(int32_t chosen)
{
    const px_shape_t *lines[5] = { &s_txt_story, &s_txt_games, &s_txt_rush, &s_txt_nest, &s_txt_sound_off };
    int32_t i;

    if ( s_game.sound )
    {
        lines[4] = &s_txt_sound_on;
    }
    for ( i = 0; i < 5; i++ )
    {
        const int32_t y = MENU_Y + (i * MENU_PITCH);
        const int32_t w = (int32_t)lines[i]->w * MENU_SCALE;
        kode_color_t color = 0x8E96C8U;

        sky_fill(0, y - 3, GLASS_W, (GLY_KODE_H * MENU_SCALE) + 6);
        if ( i == chosen )
        {
            color = COL_SUN;
            rect(((GLASS_W - w) / 2) - 20, y + 5, 8, 8, COL_SUN);
            rect(((GLASS_W + w) / 2) + 12, y + 5, 8, 8, COL_SUN);
        }
        draw_centred(lines[i], y, MENU_SCALE, color);
    }
}

/**
 * @brief The first menu: the game's name, the owl, STORY, GAMES and the sound's switch.
 * @return 0 for the story, 1 for the games, 2 for a rush, 3 for the nest.
 */
static int32_t menu_main(void)
{
    const int32_t ox = (GLASS_W - ((int32_t)s_big_owl.w * 4)) / 2;
    int32_t chosen = 0;
    int32_t picked = -1;
    bool shut = false;
    int32_t i;

    s_game.daysun = false;
    s_game.clip_top = 0;
    sky_set(s_night);
    for ( i = 0; i < 30; i++ )
    {
        rect((int32_t)kode_random(24U, 386U), (int32_t)kode_random(20U, 480U), 2, 2, 0xA9B2DCU);
    }
    {
        /* Her stars: one more for every letter won, joined as they come, until she is whole in the sky. */
        static const uint8_t at[PHRASE_LEN][2] = {
            { 10, 0 }, { 45, 12 }, { 80, 0 }, { 88, 40 }, { 90, 95 }, { 62, 150 }, { 28, 150 }, { 0, 95 }, { 2, 40 }, { 45, 70 },
            { 28, 42 }, { 62, 42 }, { 45, 56 }, { 45, 120 }, { 78, 14 }
        };
        const bool whole = (s_game.letters >= PHRASE_LEN);
        const kode_color_t ink = whole ? COL_PALE : 0xA9B2DCU;
        int32_t k;

        for ( i = 0; (i < s_game.letters) && (i < PHRASE_LEN); i++ )
        {
            const int32_t x = 306 + (int32_t)at[i][0];
            const int32_t y = 84 + (int32_t)at[i][1];

            for ( k = 1; (k < 6) && (i > 0) && (i < 9); k++ )
            {
                rect(306 + (int32_t)at[i - 1][0] + ((((int32_t)at[i][0] - (int32_t)at[i - 1][0]) * k) / 6),
                     84 + (int32_t)at[i - 1][1] + ((((int32_t)at[i][1] - (int32_t)at[i - 1][1]) * k) / 6), 2, 2, 0x4A5490U);
            }
            rect(x - 3, y, 8, 2, ink);
            rect(x, y - 3, 2, 8, ink);
        }
        for ( k = 1; (k < 6) && (s_game.letters >= 9); k++ )
        {
            rect(306 + (int32_t)at[8][0] + ((((int32_t)at[0][0] - (int32_t)at[8][0]) * k) / 6),
                 84 + (int32_t)at[8][1] + ((((int32_t)at[0][1] - (int32_t)at[8][1]) * k) / 6), 2, 2, 0x4A5490U);
        }
        if ( whole )
        {
            rect(306 + 76, 84 + 10, 8, 8, COL_PINK);
        }
    }
    draw_centred(&s_txt_title, 30, 4, COL_PEARL);
    big_owl_draw(ox, MENU_OWL_Y, 4, s_looks[s_game.wear], false);
    draw_px(&s_spr_feather, 16, 76, 2, false, 0U);
    (void)draw_number(s_game.feathers, 16 + 22 + (14 * 5), 78, LABEL_SCALE, COL_SUN);
    phrase_draw(MENU_PHRASE_Y, PHRASE_SCALE, s_game.letters, 0x2E356AU);
    menu_lines_draw(chosen);

    buttons_flush();
    s_game.touch_was = true;
    while ( picked < 0 )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const bool blink = ((s_game.frame % (uint32_t)BLINK_EVERY) < (uint32_t)BLINK_FRAMES);
        int32_t want = chosen;
        bool go = false;
        int16_t touch_x = 0;
        int16_t touch_y = 0;

        exit_if_asked();
        if ( blink != shut )
        {
            shut = blink;
            big_owl_draw(ox, MENU_OWL_Y, 4, s_looks[s_game.wear], shut);
        }
        if ( kode_button_was_pressed("up") && (want > 0) )
        {
            want--;
        }
        if ( kode_button_was_pressed("down") && (want < 4) )
        {
            want++;
        }
        if ( kode_button_was_pressed("top") || kode_button_was_pressed("right") )
        {
            go = true;
        }
        if ( touch_began(&touch_x, &touch_y) )
        {
            for ( i = 0; i < 5; i++ )
            {
                if ( ((int32_t)touch_y >= ((MENU_Y + (i * MENU_PITCH)) - 6))
                     && ((int32_t)touch_y < ((MENU_Y + ((i + 1) * MENU_PITCH)) - 6)) )
                {
                    want = i;
                    go = true;
                }
            }
        }
        if ( want != chosen )
        {
            chosen = want;
            menu_lines_draw(chosen);
            sfx(SFX_TICK);
        }
        if ( go )
        {
            if ( 4 == chosen )
            {
                /* The sound's switch: turned here, and kept. */
                s_game.sound = !s_game.sound;
                if ( s_game.sound )
                {
                    snd_open();
                }
                else
                {
                    snd_close();
                }
                save_write();
                menu_lines_draw(chosen);
                buzz("tick");
            }
            else
            {
                picked = chosen;
                buzz("double");
            }
        }
        frame_end(frame_start);
    }
    return picked;
}

/**
 * @brief Draw one line of the games' menu: the game's name and its best score.
 * @param game   The game, 1 to GAMES.
 * @param chosen true when it is the chosen one.
 */
static void games_line_draw(int32_t game, bool chosen)
{
    const int32_t y = GAMES_Y + ((game - 1) * GAMES_PITCH);
    kode_color_t ink = COL_PEARL;

    sky_fill(GAMES_X, y, GLASS_W - (2 * GAMES_X), GAMES_PITCH - 6);
    if ( chosen )
    {
        rect(GAMES_X, y, GLASS_W - (2 * GAMES_X), GAMES_PITCH - 6, 0x2A3272U);
        rect(GAMES_X, y, 5, GAMES_PITCH - 6, COL_SUN);
        ink = COL_SUN;
    }
    if ( game > GAMES )
    {
        /* The first game, once enough stars have opened it. */
        (void)text_draw("THE FIRST GAME", GAMES_X + 18, y + 1, 99, chosen ? KODE_WHITE : COL_GREY);
        if ( s_game.old_best > 0U )
        {
            (void)draw_number(s_game.old_best, (GLASS_W - GAMES_X) - 12, y + 1, LABEL_SCALE, KODE_WHITE);
        }
    }
    else if ( game > s_game.reached )
    {
        /* The story has not come this far yet: a padlock and no name. */
        const kode_color_t dim = chosen ? 0x8E96C8U : 0x4A4F86U;

        rect(GAMES_X + 20, y + 8, 12, 9, dim);
        rect(GAMES_X + 22, y + 2, 2, 6, dim);
        rect(GAMES_X + 28, y + 2, 2, 6, dim);
        rect(GAMES_X + 22, y + 2, 8, 2, dim);
        (void)text_draw("LOCKED", GAMES_X + 44, y + 1, 99, dim);
    }
    else
    {
        draw_label(s_names[game - 1], GAMES_X + 18, y + 1, LABEL_SCALE, ink);
        stars_draw(game, 246, y + 5, 1);
        if ( s_game.best[game - 1] > 0U )
        {
            (void)draw_number(s_game.best[game - 1], (GLASS_W - GAMES_X) - 12, y + 1, LABEL_SCALE, COL_AQUA);
        }
    }
}

/**
 * @brief The games' menu: every game by name, with its best score.
 * @return The game chosen, 1 to GAMES, or OLD_GAME for the first game; 0 to go back.
 */
static int32_t menu_games(void)
{
    const int32_t rows = GAMES + (old_open() ? 1 : 0);
    int32_t chosen = s_game.last_game;
    int32_t picked = -1;
    int32_t i;

    s_game.daysun = false;
    s_game.clip_top = 0;
    sky_set(s_night);
    draw_centred(&s_txt_games, 26, 3, COL_PEARL);
    for ( i = 1; i <= rows; i++ )
    {
        games_line_draw(i, (i == chosen));
    }
    /* An arrow at the bottom left: back. */
    for ( i = 0; i < 6; i++ )
    {
        rect(150 + (i * 2), 462 - (i * 2), 2, 2 + (i * 4), 0x8E96C8U);
    }
    draw_label(&s_txt_menu, 170, 454, LABEL_SCALE, 0x8E96C8U);

    buttons_flush();
    s_game.touch_was = true;
    while ( picked < 0 )
    {
        const uint32_t frame_start = kode_uptime_ms();
        int32_t want = chosen;
        int16_t touch_x = 0;
        int16_t touch_y = 0;

        exit_if_asked();
        if ( kode_button_was_pressed("up") && (want > 1) )
        {
            want--;
        }
        if ( kode_button_was_pressed("down") && (want < rows) )
        {
            want++;
        }
        if ( kode_button_was_pressed("left") )
        {
            picked = 0;
        }
        if ( kode_button_was_pressed("top") || kode_button_was_pressed("right") )
        {
            picked = chosen;
        }
        if ( touch_began(&touch_x, &touch_y) )
        {
            if ( (int32_t)touch_y >= (GAMES_Y + (rows * GAMES_PITCH)) )
            {
                picked = 0;
            }
            else if ( (int32_t)touch_y >= GAMES_Y )
            {
                want = 1 + (((int32_t)touch_y - GAMES_Y) / GAMES_PITCH);
                picked = want;
            }
            else
            {
                /* Above the list. */
            }
        }
        if ( want != chosen )
        {
            games_line_draw(chosen, false);
            chosen = want;
            games_line_draw(chosen, true);
            sfx(SFX_TICK);
        }
        if ( (picked > 0) && (picked <= GAMES) && (picked > s_game.reached) )
        {
            /* A game opens here once the story has reached it. */
            picked = -1;
            buzz("error");
        }
        frame_end(frame_start);
    }
    if ( picked > 0 )
    {
        s_game.last_game = picked;
        buzz("double");
    }
    else
    {
        buzz("tick");
    }
    return picked;
}

/* ---- The story's first screen and the end of a game ---- */

/**
 * @brief Left edge of a level's box on the story's first screen.
 * @param level The level, 1 to LEVELS.
 * @return The column.
 */
static int32_t pick_x(int32_t level)
{
    const int32_t row = (level - 1) / PICK_PER_ROW;
    const int32_t count = (0 == row) ? PICK_PER_ROW : (LEVELS - PICK_PER_ROW);
    const int32_t total = (count * PICK_W) + ((count - 1) * PICK_GAP);

    return ((GLASS_W - total) / 2) + (((level - 1) % PICK_PER_ROW) * (PICK_W + PICK_GAP));
}

/**
 * @brief Top of a level's box on the story's first screen: the boxes stand in two rows.
 * @param level The level, 1 to LEVELS.
 * @return The row of the glass.
 */
static int32_t pick_y(int32_t level)
{
    return PICK_ROW_Y + (((level - 1) / PICK_PER_ROW) * PICK_PITCH_Y);
}

/**
 * @brief Draw the levels' boxes: the one to begin at lit, the ones not reached yet dark.
 * @param chosen The level to begin at.
 */
static void pick_draw(int32_t chosen)
{
    int32_t level;

    for ( level = 1; level <= LEVELS; level++ )
    {
        const int32_t x = pick_x(level);
        kode_color_t box = 0x1B2356U;
        kode_color_t ink = 0x33307AU;

        if ( level == chosen )
        {
            box = COL_SUN;
            ink = COL_NAVY;
        }
        else if ( level <= s_game.reached )
        {
            box = COL_DIM_NIGHT;
            ink = COL_PEARL;
        }
        else
        {
            /* Not reached yet. */
        }
        int32_t w = (int32_t)s_gly_digit[level % 10]->w * 2;

        if ( level >= 10 )
        {
            w += ((int32_t)s_gly_digit[level / 10]->w * 2) + 2;
        }
        rect(x, pick_y(level), PICK_W, PICK_BOX, box);
        /* Every number the same size, in the middle of its box. */
        (void)draw_number((uint32_t)level, x + ((PICK_W + w) / 2), pick_y(level) + 5, 2, ink);
    }
}

/**
 * @brief The story's first screen: the owl on a box under a night sky, the phrase so far, and the level to begin at.
 *
 * Once a level was reached, Left and Right choose the level to begin at and
 * any other button begins. Left and Right held together open every level.
 */
static void show_story(void)
{
    const int32_t mid = GLASS_W / 2;
    const int32_t scale = 6;
    const int32_t hero_x = mid - ((HERO_PX * scale) / 2);
    const int32_t hero_y = 178;
    int32_t chosen = s_game.reached;
    bool go = false;
    int32_t i;

    s_game.daysun = false;
    s_game.clip_top = 0;
    sky_set(s_night);
    for ( i = 0; i < 26; i++ )
    {
        rect((int32_t)kode_random(24U, 386U), (int32_t)kode_random(30U, 470U), 2, 2, 0xA9B2DCU);
    }
    draw_centred(&s_txt_story, 44, 4, COL_PEARL);
    phrase_draw(104, PHRASE_SCALE, s_game.letters, 0x2E356AU);
    rect(hero_x - 24, hero_y + (HERO_PX * scale), (HERO_PX * scale) + 48, 6, KODE_WHITE);
    rect(hero_x - 24, hero_y + (HERO_PX * scale) + 6, (HERO_PX * scale) + 48, 20, COL_YELLOW);
    rect(hero_x - 24, hero_y + (HERO_PX * scale) + 26, (HERO_PX * scale) + 48, 6, COL_YELLOW_LOW);
    draw_centred(&s_txt_press, 368, LABEL_SCALE, COL_SUN);

    buttons_flush();
    s_game.touch_was = true;
    while ( !go )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const kode_buttons_t pad = kode_button_read_all();
        int32_t want = chosen;
        int16_t touch_x = 0;
        int16_t touch_y = 0;

        exit_if_asked();
        /* The owl blinks while it waits. */
        draw_px(hero_shape(), hero_x, hero_y, scale, false, 0U);
        if ( pad.left && pad.right && (s_game.reached < LEVELS) )
        {
            /* Left and right held together open every level, to try one out; nothing is kept. */
            s_game.reached = LEVELS;
            s_game.boxes = false;
            buzz("double");
        }
        if ( s_game.reached > 1 )
        {
            if ( !s_game.boxes )
            {
                const int32_t left = pick_x(1) - 20;
                const int32_t right = pick_x(PICK_PER_ROW) + PICK_W + 8;

                for ( i = 0; i < 5; i++ )
                {
                    rect(left + (i * 2), (PICK_ROW_Y + 13) - (i * 2), 2, 2 + (i * 4), COL_PEARL);
                    rect((right + 8) - (i * 2), (PICK_ROW_Y + 13) - (i * 2), 2, 2 + (i * 4), COL_PEARL);
                }
                pick_draw(chosen);
                s_game.boxes = true;
            }
            if ( kode_button_was_pressed("left") && (want > 1) )
            {
                want--;
            }
            if ( kode_button_was_pressed("right") && (want < s_game.reached) )
            {
                want++;
            }
            if ( touch_began(&touch_x, &touch_y) )
            {
                /* A finger on a box that was reached begins there; anywhere else it begins at the lit one. */
                for ( i = 1; i <= s_game.reached; i++ )
                {
                    if ( ((int32_t)touch_x >= (pick_x(i) - (PICK_GAP / 2))) && ((int32_t)touch_x < (pick_x(i) + PICK_W + (PICK_GAP / 2)))
                         && ((int32_t)touch_y >= (pick_y(i) - 3)) && ((int32_t)touch_y < (pick_y(i) + PICK_BOX + 3)) )
                    {
                        want = i;
                    }
                }
                go = true;
            }
            if ( want != chosen )
            {
                chosen = want;
                pick_draw(chosen);
                sfx(SFX_TICK);
            }
            if ( kode_button_was_pressed("top") || kode_button_was_pressed("up") || kode_button_was_pressed("down") )
            {
                go = true;
            }
        }
        else if ( go_on_pressed() )
        {
            go = true;
        }
        else
        {
            /* Still waiting. */
        }
        frame_end(frame_start);
    }
    s_game.boxes = false;
    s_game.level = chosen;
    buzz("double");
}

/**
 * @brief Draw a number with its middle on the glass's middle.
 * @param value The number.
 * @param y     Top.
 * @param scale Pixels of glass to one of a digit's.
 * @param color Its colour.
 */
static void number_centred(uint32_t value, int32_t y, int32_t scale, kode_color_t color)
{
    /* Drawn once off the glass's edge to learn its width, then in place. */
    const int32_t left = draw_number(value, 0, GLASS_H, scale, color);

    (void)draw_number(value, (GLASS_W / 2) + ((0 - left) / 2), y, scale, color);
}

/**
 * @brief The story's game over: the score, and the same level again once the player goes on.
 */
static void show_game_over(void)
{
    const int32_t mid = GLASS_W / 2;

    led_dark();
    snd_music(NULL);
    sfx(SFX_OVER);
    s_game.daysun = false;
    s_game.clip_top = 0;
    sky_set(s_night);
    draw_px(&s_spr_owl_blink, mid - ((HERO_PX * 5) / 2), 96, 5, false, 0U);
    draw_centred(&s_txt_over, 204, 4, COL_TOMATO);
    number_centred(s_game.score, 262, 3, COL_PEARL);
    draw_centred(&s_txt_press, 340, LABEL_SCALE, COL_SKYBLUE);
    hold(600U);
    buttons_flush();
    while ( !go_on_pressed() )
    {
        exit_if_asked();
        hold(FRAME_MS);
    }
}

/**
 * @brief Draw the two buttons under a game's score: PLAY AGAIN and MENU, the chosen one lit.
 * @param again true when PLAY AGAIN is the chosen one.
 */
static void over_buttons_draw(bool again)
{
    kode_color_t left = 0x1B2356U;
    kode_color_t right = 0x1B2356U;
    kode_color_t left_ink = COL_PEARL;
    kode_color_t right_ink = COL_PEARL;

    if ( again )
    {
        left = COL_SUN;
        left_ink = COL_NAVY;
    }
    else
    {
        right = COL_SUN;
        right_ink = COL_NAVY;
    }
    rect(34, OVER_Y, 196, 36, left);
    draw_label(&s_txt_again, 34 + ((196 - ((int32_t)s_txt_again.w * LABEL_SCALE)) / 2), OVER_Y + 9, LABEL_SCALE, left_ink);
    rect(244, OVER_Y, 132, 36, right);
    draw_label(&s_txt_menu, 244 + ((132 - ((int32_t)s_txt_menu.w * LABEL_SCALE)) / 2), OVER_Y + 9, LABEL_SCALE, right_ink);
}

/**
 * @brief The end of a game from the menu: the score, the best score, and PLAY AGAIN or MENU.
 * @param game The game, 1 to GAMES.
 * @return true to play again.
 */
static bool show_score(int32_t game)
{
    const int32_t mid = GLASS_W / 2;
    const bool record = (s_game.score > s_game.best[game - 1]);
    const uint32_t earned = s_game.score / 20U;
    bool again = true;
    bool chosen = false;

    led_dark();
    snd_music(NULL);
    s_game.daysun = false;
    s_game.clip_top = 0;
    sky_set(s_night);
    draw_centred(s_names[game - 1], 40, 3, COL_PEARL);
    draw_px(&s_spr_owl_blink, mid - ((HERO_PX * 4) / 2), 84, 4, false, 0U);
    draw_centred(&s_txt_over, 164, 3, COL_TOMATO);
    number_centred(s_game.score, 212, 5, COL_PEARL);
    s_game.feathers += earned;
    draw_px(&s_spr_feather, mid + 70, 262, 2, false, 0U);
    (void)draw_number(earned, mid + 66, 264, LABEL_SCALE, COL_SUN);
    save_write();
    if ( record )
    {
        /* A new best score: kept at once. */
        s_game.best[game - 1] = s_game.score;
        save_write();
        draw_centred(&s_txt_newbest, 286, 3, COL_SUN);
        sfx(SFX_LETTER);
        (void)kode_led_set_color(COL_SUN);
    }
    else
    {
        draw_label(&s_txt_best, mid - 96, 290, LABEL_SCALE, COL_AQUA);
        (void)draw_number(s_game.best[game - 1], mid + 96, 290, LABEL_SCALE, COL_AQUA);
        sfx(SFX_OVER);
    }
    {
        /* The game's stars, and how far this go was from the next one. */
        uint32_t next = 0U;

        stars_draw(game, mid - 49, 398, 3);
        (void)stars_of(game, &next);
        if ( 0U == next )
        {
            (void)text_draw("ALL THREE STARS", mid - 106, 436, 99, COL_SUN);
        }
        else if ( s_game.score < next )
        {
            (void)draw_number(next - s_game.score, mid - 62, 436, LABEL_SCALE, COL_PEARL);
            (void)text_draw("TO THE NEXT STAR", mid - 50, 436, 99, COL_PEARL);
        }
        else
        {
            /* A star was won with this very go. */
        }
    }
    over_buttons_draw(again);
    hold(700U);
    buttons_flush();
    s_game.touch_was = true;
    while ( !chosen )
    {
        const uint32_t frame_start = kode_uptime_ms();
        bool want = again;
        int16_t touch_x = 0;
        int16_t touch_y = 0;

        exit_if_asked();
        if ( kode_button_was_pressed("left") )
        {
            want = true;
        }
        if ( kode_button_was_pressed("right") )
        {
            want = false;
        }
        if ( touch_began(&touch_x, &touch_y) )
        {
            want = ((int32_t)touch_x < 238);
            chosen = true;
        }
        if ( want != again )
        {
            again = want;
            over_buttons_draw(again);
            sfx(SFX_TICK);
        }
        if ( kode_button_was_pressed("top") || kode_button_was_pressed("up") || kode_button_was_pressed("down") )
        {
            chosen = true;
        }
        if ( record && (0U == (s_game.frame % 6U)) )
        {
            draw_centred(&s_txt_newbest, 286, 3, s_word_colors[(s_game.frame / 6U) % (uint32_t)WORD_LEN]);
        }
        frame_end(frame_start);
    }
    led_dark();
    buzz("double");
    return again;
}

/**
 * @brief Between two stages of a game from the menu: STAGE and its number, for a moment, over the game.
 */
static void show_stage(void)
{
    const int32_t w = ((int32_t)s_txt_stage.w * 4) + 20 + (8 * 4);
    const int32_t x = (GLASS_W - w) / 2;
    int32_t n;

    s_game.clip_top = 0;
    rect(x - 22, 210, w + 44, 76, COL_NAVY);
    rect(x - 22, 210, w + 44, 4, COL_SUN);
    rect(x - 22, 282, w + 44, 4, COL_SUN);
    draw_label(&s_txt_stage, x, 230, 4, COL_PEARL);
    (void)draw_number((uint32_t)s_game.round, x + w, 230, 4, COL_SUN);
    buzz("success");
    for ( n = 0; n < 40; n++ )
    {
        exit_if_asked();
        (void)kode_led_set_color(s_word_colors[(uint32_t)n % (uint32_t)WORD_LEN]);
        hold(FRAME_MS);
        s_game.frame++;
    }
    led_dark();
}

/* ---- The two ways to play ---- */

/**
 * @brief Play one level, by its number.
 * @param level The level, 1 to LEVELS.
 * @return true when it was won; false when the lives ran out.
 */
static bool level_play(int32_t level)
{
    bool done;

    static const uint8_t lands[LEVELS] = { SCN_MEADOW, SCN_NEBULA, SCN_ISLES, SCN_NONE, SCN_PEAKS, SCN_HALL, SCN_NONE, SCN_NONE, SCN_NONE,
                                           SCN_NONE, SCN_TOWN, SCN_MEADOW, SCN_NONE, SCN_NONE, SCN_NONE };
    static const uint8_t airs[LEVELS] = { AMB_WIND, AMB_NONE, AMB_WATER, AMB_WIND, AMB_WIND, AMB_NONE, AMB_NONE, AMB_WIND, AMB_NIGHT,
                                          AMB_WATER, AMB_WIND, AMB_NONE, AMB_WIND, AMB_WIND, AMB_WATER };
    static const uint8_t glows[LEVELS] = { GLOW_NONE, GLOW_NIGHT, GLOW_SUNSET, GLOW_CITY, GLOW_SNOW, GLOW_NIGHT, GLOW_NONE, GLOW_STONE,
                                           GLOW_MARSH, GLOW_FIRE, GLOW_NONE, GLOW_NONE, GLOW_NIGHT, GLOW_NIGHT, GLOW_MARSH };

    scn_set(lands[level - 1]);
    snd_ambience(airs[level - 1]);
    led_glow(glows[level - 1]);
    s_game.in_level = true;
    s_game.streak = 0;
    s_game.streak_score = s_game.score;
    s_game.lives_seen = LIVES;
    s_game.hurt_bar = 0;
    if ( 1 == level )
    {
        done = hop_play();
    }
    else if ( 2 == level )
    {
        done = fly_play();
    }
    else if ( 3 == level )
    {
        done = land_play();
    }
    else if ( 4 == level )
    {
        done = run_play();
    }
    else if ( 5 == level )
    {
        done = climb_play();
    }
    else if ( 6 == level )
    {
        done = brk_play();
    }
    else if ( 7 == level )
    {
        done = par_play();
    }
    else if ( 8 == level )
    {
        done = gloom_play();
    }
    else if ( 9 == level )
    {
        done = mz_play();
    }
    else if ( 10 == level )
    {
        done = bnc_play();
    }
    else if ( 11 == level )
    {
        done = stack_play();
    }
    else if ( 12 == level )
    {
        done = sling_play();
    }
    else if ( 13 == level )
    {
        done = raid_play();
    }
    else if ( 14 == level )
    {
        done = drop_play();
    }
    else
    {
        done = ferry_play();
    }
    s_game.in_level = false;
    s_scn_count = 0;
    snd_ambience(AMB_NONE);
    led_glow(GLOW_NONE);
    return done;
}

/* ---- Between the levels of the story: the owl and the one it follows ---- */

/**
 * @brief Draw the pale owl: the owl's own shape in moonlight, with dark eyes and a flower by its ear.
 * @param x     Left edge.
 * @param y     Top.
 * @param scale Pixels of glass to one of its picture.
 */
static void pale_owl_paint(int32_t x, int32_t y, int32_t scale)
{
    const kode_color_t glow = (0U == ((s_game.frame / 5U) % 2U)) ? COL_PALE : COL_PALE_LOW;

    draw_px(&s_spr_owl, x, y, scale, true, glow);
    rect(x + (5 * scale), y + (10 * scale), 6 * scale, 4 * scale, KODE_WHITE);
    rect(x + (3 * scale), y + (4 * scale), 4 * scale, 4 * scale, KODE_WHITE);
    rect(x + (9 * scale), y + (4 * scale), 4 * scale, 4 * scale, KODE_WHITE);
    rect(x + (4 * scale), y + (5 * scale), 2 * scale, 2 * scale, COL_PALE_EYE);
    rect(x + (10 * scale), y + (5 * scale), 2 * scale, 2 * scale, COL_PALE_EYE);
    rect(x + (2 * scale), y + (3 * scale), scale, scale, COL_PALE_EYE);
    rect(x + (13 * scale), y + (3 * scale), scale, scale, COL_PALE_EYE);
    rect(x + (7 * scale), y + (8 * scale), 2 * scale, 2 * scale, COL_SUN);
    rect(x + (12 * scale), y + scale, 3 * scale, 3 * scale, COL_PINK);
    rect(x + (13 * scale), y + (2 * scale), scale, scale, COL_SUN);
}

/**
 * @brief Draw her in a scene; the second time round the story, seen through her eyes, it is the owl that stands there.
 * @param x     Left edge.
 * @param y     Top.
 * @param scale Pixels of glass to one of the picture's.
 */
static void pale_owl_draw(int32_t x, int32_t y, int32_t scale)
{
    if ( s_game.her_eyes )
    {
        draw_px(&s_spr_owl, x, y, scale, false, 0U);
    }
    else
    {
        pale_owl_paint(x, y, scale);
    }
}

/**
 * @brief Draw the pale owl as a bride: a veil, a small crown, a white dress and flowers in her wings.
 * @param x     Left edge.
 * @param y     Top.
 * @param scale Pixels of glass to one of her picture.
 */
static void bride_owl_draw(int32_t x, int32_t y, int32_t scale)
{
    rect(x - (2 * scale), y + scale, 3 * scale, 12 * scale, KODE_WHITE);
    rect(x - (3 * scale), y + (9 * scale), 2 * scale, 6 * scale, COL_PALE);
    pale_owl_paint(x, y, scale);
    rect(x + scale, y, 14 * scale, scale, KODE_WHITE);
    rect(x + (5 * scale), y - scale, 6 * scale, scale, COL_SUN);
    rect(x + (7 * scale), y - (2 * scale), 2 * scale, scale, COL_SUN);
    rect(x + scale, y + (11 * scale), 14 * scale, 3 * scale, KODE_WHITE);
    rect(x - scale, y + (14 * scale), 18 * scale, 2 * scale, KODE_WHITE);
    rect(x + scale, y + (13 * scale), 14 * scale, scale, COL_PALE);
    rect(x + (6 * scale), y + (9 * scale), 4 * scale, 3 * scale, COL_PINK);
    rect(x + (7 * scale), y + (10 * scale), 2 * scale, scale, COL_SUN);
    rect(x + (7 * scale), y + (12 * scale), 2 * scale, scale, COL_GRASS_LOW);
}

/**
 * @brief Draw a small sign over someone's head that says how they feel.
 * @param x    Left edge.
 * @param y    Top.
 * @param mark MARK_ALERT, MARK_ASK, MARK_TEAR or MARK_HEART.
 * @param t    A frame count, for what moves.
 */
static void mark_draw(int32_t x, int32_t y, uint8_t mark, int32_t t)
{
    if ( MARK_ALERT == mark )
    {
        rect(x + 4, y - ((t / 3) % 2), 5, 13, COL_SUN);
        rect(x + 4, (y + 16) - ((t / 3) % 2), 5, 5, COL_SUN);
    }
    else if ( MARK_ASK == mark )
    {
        rect(x + 2, y, 10, 4, COL_PEARL);
        rect(x + 9, y + 4, 4, 6, COL_PEARL);
        rect(x + 5, y + 9, 5, 4, COL_PEARL);
        rect(x + 5, y + 16, 5, 5, COL_PEARL);
    }
    else if ( MARK_TEAR == mark )
    {
        const int32_t fall = (t % 24);

        rect(x + 4, y + 22 + fall, 4, 4, COL_SKYBLUE);
        rect(x + 3, y + 26 + fall, 6, 5, COL_SKYBLUE);
        rect(x + 5, y + 27 + fall, 2, 2, KODE_WHITE);
    }
    else
    {
        const int32_t up = (t % 30) / 2;

        rect(x, y - up, 5, 5, COL_PINK);
        rect(x + 7, y - up, 5, 5, COL_PINK);
        rect(x, (y + 4) - up, 12, 5, COL_PINK);
        rect(x + 2, (y + 9) - up, 8, 3, COL_PINK);
        rect(x + 4, (y + 12) - up, 4, 2, COL_PINK);
    }
}

/**
 * @brief Draw the sky, the stars, the ground and the sparks of a scene between the levels.
 * @param ground Colour of the ground.
 * @param edge   Colour of its top edge.
 * @param stars  true for a sky with stars.
 */
static void chase_stage_draw(kode_color_t ground, kode_color_t edge, bool stars)
{
    int32_t i;

    sky_fill(0, 0, GLASS_W, CHASE_GROUND);
    for ( i = 0; stars && (i < 16); i++ )
    {
        if ( 0U != (((s_game.frame / 9U) + (uint32_t)i) % 5U) )
        {
            rect((i * 97) % GLASS_W, 30 + ((i * 53) % 250), 2, 2, (0 == (i % 3)) ? KODE_WHITE : COL_SKYBLUE);
        }
    }
    rect(0, CHASE_GROUND, GLASS_W, GLASS_H - CHASE_GROUND, ground);
    rect(0, CHASE_GROUND, GLASS_W, 3, edge);
}

/**
 * @brief Where someone who walks is now.
 * @param t    The frame of the scene.
 * @param from Where the walk began.
 * @param pace Pixels a frame.
 * @param stop Where it ends.
 * @return The left edge.
 */
static int32_t chase_walk(int32_t t, int32_t from, int32_t pace, int32_t stop)
{
    int32_t x = from + (t * pace);

    if ( x > stop )
    {
        x = stop;
    }
    return x;
}

/**
 * @brief Draw the owl of a scene: it bobs while it walks, and may have its eyes shut.
 * @param t     The frame of the scene.
 * @param x     Left edge.
 * @param y     Top, at rest.
 * @param walks true while it walks.
 * @param blink true for shut eyes.
 */
static void chase_hero_draw(int32_t t, int32_t x, int32_t y, bool walks, bool blink)
{
    if ( s_game.her_eyes )
    {
        pale_owl_paint(x, walks ? (y - (((t / 4) % 2) * 3)) : y, CHASE_SCALE);
    }
    else
    {
        draw_px(blink ? &s_spr_owl_blink : &s_spr_owl, x, walks ? (y - (((t / 4) % 2) * 3)) : y, CHASE_SCALE, false, 0U);
    }
}

/**
 * @brief Draw banks of mist drifting over a scene.
 * @param t     The frame of the scene.
 * @param banks How many.
 */
static void chase_mist_draw(int32_t t, int32_t banks)
{
    int32_t i;

    for ( i = 0; i < banks; i++ )
    {
        const int32_t w = 200 + (i * 40);
        const int32_t x = (((t * (2 + i)) + (i * 170)) % (GLASS_W + w)) - w;

        rect(x, 250 + (i * 34), w, 8 + (i * 2), (0 == (i % 2)) ? COL_FERRY_FOG : COL_FERRY_FOG_LOW);
    }
}

/**
 * @brief Draw a small flower lying on the ground.
 * @param x Left edge.
 * @param y Top.
 */
static void chase_flower_draw(int32_t x, int32_t y)
{
    rect(x, y, 9, 9, COL_PINK);
    rect(x + 3, y + 3, 3, 3, COL_SUN);
    rect(x + 9, y + 6, 8, 2, COL_GRASS_LOW);
}

/**
 * @brief Draw a fir tree as a shape against the sky.
 * @param x     Its middle.
 * @param base  The row it stands on.
 * @param tall  Its height.
 * @param color Its colour.
 */
static void fir_draw(int32_t x, int32_t base, int32_t tall, kode_color_t color)
{
    int32_t k;

    rect(x - 2, base - (tall / 5), 4, tall / 5, color);
    for ( k = 0; k < 3; k++ )
    {
        const int32_t w = (tall / 2) - ((k * tall) / 7);

        rect(x - (w / 2), (base - (tall / 5)) - (((k + 1) * tall) / 4), w, (tall / 4) + 1, color);
    }
}

/**
 * @brief Draw a row of hills as a shape against the sky.
 * @param base  The row they stand on.
 * @param tall  Their height, at most.
 * @param phase Where along the row the glass begins.
 * @param color Their colour.
 */
static void hills_draw(int32_t base, int32_t tall, float phase, kode_color_t color)
{
    int32_t x;

    for ( x = 0; x < GLASS_W; x += 14 )
    {
        const int32_t h = (int32_t)((float)tall * (0.55f + (0.3f * sinf(((float)x * 0.021f) + phase)) + (0.15f * sinf(((float)x * 0.057f) + (phase * 2.0f)))));

        rect(x, base - h, 14, h, color);
    }
}

/**
 * @brief Draw a cloud.
 * @param x     Left edge.
 * @param y     Top of its lower part.
 * @param w     Width.
 * @param color Its colour.
 */
static void puff_draw(int32_t x, int32_t y, int32_t w, kode_color_t color)
{
    rect(x, y, w, 10, color);
    rect(x + (w / 6), y - 7, w / 2, 7, color);
    rect(x + (w / 3), y - 12, w / 4, 5, color);
}

/**
 * @brief Draw windows in rows, some lit, a few going on and off.
 * @param x    Left edge of the first.
 * @param y    Top of the first row.
 * @param cols Windows in a row.
 * @param rows Rows.
 * @param seed Which are lit.
 * @param dim  Colour of the dark ones.
 */
static void panes_draw(int32_t x, int32_t y, int32_t cols, int32_t rows, int32_t seed, kode_color_t dim)
{
    int32_t i;

    for ( i = 0; i < (cols * rows); i++ )
    {
        const uint32_t mood = ((uint32_t)(i * 7) + (uint32_t)seed + (s_game.frame / 40U)) % 5U;
        const bool lit = (0 != (((i * 5) + seed) % 3)) && (0U != mood);

        rect(x + ((i % cols) * 14), y + ((i / cols) * 18), 7, 10, lit ? COL_CITY_LIT : dim);
    }
}

/**
 * @brief Draw what lies behind the owls of a scene: the land, the weather, and everything that lives there.
 * @param scene Which scene, 0 to 13.
 * @param t     Its frame.
 */
static void chase_back_draw(int32_t scene, int32_t t)
{
    const int32_t g = CHASE_GROUND;
    const kode_color_t far = color_mix(s_game.band[3], COL_BLACK, 2, 5);
    const kode_color_t near = color_mix(s_game.band[4], COL_BLACK, 3, 5);
    const float f = (float)t;
    int32_t i;

    if ( 0 == scene )
    {
        /* A night meadow: a big moon, hills, firs, fireflies, grass. */
        disc(84, 110, 46, COL_PEARL);
        disc(70, 98, 8, COL_GREY);
        disc(100, 126, 6, COL_GREY);
        disc(96, 90, 4, COL_GREY);
        hills_draw(g, 120, 0.4f, far);
        hills_draw(g, 60, 2.2f, near);
        for ( i = 0; i < 6; i++ )
        {
            fir_draw(20 + (i * 74), g, 70 + ((i * 37) % 50), COL_CHASE_GROUND);
        }
        for ( i = 0; i < 9; i++ )
        {
            if ( 0U != (((s_game.frame / 9U) + (uint32_t)i) % 3U) )
            {
                rect(30 + ((i * 47) % 350) + (int32_t)(sinf((f * 0.05f) + (float)i) * 10.0f), 300 + ((i * 29) % 80) + (int32_t)(cosf((f * 0.07f) + (float)i) * 6.0f), 3, 3,
                     COL_MARSH_FLY);
            }
        }
    }
    else if ( 1 == scene )
    {
        /* A road at dusk: the sun going down behind two ranges, a fence, birds flying home. */
        disc(300, 330, 60, COL_SUN);
        disc(300, 330, 46, COL_ORANGE);
        hills_draw(g, 150, 1.0f, far);
        hills_draw(g, 80, 3.0f, near);
        for ( i = 0; i < 9; i++ )
        {
            rect(10 + (i * 48), g - 26, 5, 26, COL_CHASE_GROUND);
        }
        rect(0, g - 20, GLASS_W, 3, COL_CHASE_GROUND);
        rect(0, g - 10, GLASS_W, 3, COL_CHASE_GROUND);
        for ( i = 0; i < 5; i++ )
        {
            draw_px((0U == (((s_game.frame / 6U) + (uint32_t)i) % 2U)) ? &s_spr_bird_a : &s_spr_bird_b, ((t * 2) + (i * 26)) % (GLASS_W + 40) - 20,
                    120 + (i * 9) + ((i % 2) * 14), 2, true, COL_CHASE_GROUND);
        }
        puff_draw(40 + (t / 6), 150, 90, 0xC06A9AU);
        puff_draw(230 - (t / 8), 200, 70, 0x9A4A8AU);
    }
    else if ( 2 == scene )
    {
        /* Over the city at sunset: two rows of towers with their windows, a tank on legs, masts with red lights, smoke. */
        disc(210, 250, 70, COL_SUN);
        rect(140, 244, 140, 4, s_game.band[3]);
        rect(140, 262, 140, 5, s_game.band[3]);
        rect(140, 282, 140, 6, s_game.band[4]);
        for ( i = 0; i < 7; i++ )
        {
            const int32_t tall = 60 + ((i * 53) % 90);

            rect((i * 62) - 10, (g - 70) - tall, 50, tall, far);
            panes_draw(((i * 62) - 10) + 6, ((g - 70) - tall) + 8, 3, tall / 22, i * 3, near);
        }
        rect(64, g - 220, 2, 60, near);
        rect(60, g - 224, 10, 5, (0U == ((s_game.frame / 12U) % 2U)) ? COL_TOMATO : near);
        rect(344, g - 200, 2, 40, near);
        rect(340, g - 204, 10, 5, (0U == ((s_game.frame / 15U) % 2U)) ? near : COL_TOMATO);
        rect(96, g - 112, 44, 30, COL_CHASE_ROOF);
        rect(100, g - 82, 4, 12, COL_CHASE_ROOF);
        rect(132, g - 82, 4, 12, COL_CHASE_ROOF);
        rect(300, g - 96, 14, 26, COL_CHASE_ROOF);
        for ( i = 0; i < 4; i++ )
        {
            const int32_t up = (t + (i * 26)) % 100;

            rect(302 + (int32_t)(sinf(((float)up * 0.07f) + (float)i) * 8.0f), (g - 100) - up, 6 + (up / 12), 6 + (up / 12), near);
        }
        /* A line of washing across the gap. */
        rect(176, g - 100, 76, 1, COL_PEARL);
        for ( i = 0; i < 4; i++ )
        {
            rect(184 + (i * 17), g - 99, 10, 14 + (int32_t)(sinf((f * 0.15f) + (float)i) * 3.0f), (0 == (i % 2)) ? KODE_WHITE : COL_AQUA);
        }
        puff_draw((t / 3) - 40, 130, 110, 0x9A4A9AU);
        puff_draw(300 - (t / 5), 170, 80, 0xC0508AU);
    }
    else if ( 3 == scene )
    {
        /* Snow country: white peaks, firs under snow, a cabin with a lit window and a smoking chimney, a snowman. */
        for ( i = 0; i < 4; i++ )
        {
            const int32_t x = (i * 120) - 30;
            const int32_t tall = 150 + ((i * 41) % 50);
            int32_t k;

            for ( k = 0; k < 6; k++ )
            {
                rect((x + 75) - (15 + (k * 12)), (g - tall) + (k * (tall / 6)), 30 + (k * 24), (tall / 6) + 1, (k < 2) ? KODE_WHITE : far);
            }
        }
        for ( i = 0; i < 5; i++ )
        {
            const int32_t x = 30 + (i * 84);

            fir_draw(x, g, 64 + ((i * 29) % 30), near);
            rect(x - 12, g - 44, 24, 4, KODE_WHITE);
            rect(x - 7, g - 60, 14, 4, KODE_WHITE);
        }
        rect(18, g - 46, 60, 46, COL_FERRY_LOG_LOW);
        rect(10, g - 58, 76, 14, KODE_WHITE);
        rect(30, g - 30, 14, 14, COL_CITY_LIT);
        rect(60, g - 72, 8, 16, COL_FERRY_LOG_LOW);
        for ( i = 0; i < 4; i++ )
        {
            const int32_t up = (t + (i * 24)) % 96;

            rect(60 + (int32_t)(sinf(((float)up * 0.08f) + (float)i) * 8.0f), (g - 76) - up, 6 + (up / 14), 6 + (up / 14), COL_PEARL);
        }
        disc(356, g - 14, 16, KODE_WHITE);
        disc(356, g - 38, 11, KODE_WHITE);
        rect(351, g - 42, 3, 3, COL_BLACK);
        rect(358, g - 42, 3, 3, COL_BLACK);
        rect(355, g - 37, 8, 3, COL_ORANGE);
        for ( i = 0; i < 5; i++ )
        {
            rect((i * 96) - 20, g - 8, 80, 10, KODE_WHITE);
        }
    }
    else if ( 4 == scene )
    {
        /* Through the owl's eyes: a long hall going by, its panels, its lamps, the pictures on its walls. */
        for ( i = 0; i < 5; i++ )
        {
            const int32_t out = ((t * 3) + (i * 60)) % 300;

            rect(205 - (30 + out), 120 - (out / 3), 6, 280 + ((2 * out) / 3), COL_CHASE_ROOF);
            rect(205 + (24 + out), 120 - (out / 3), 6, 280 + ((2 * out) / 3), COL_CHASE_ROOF);
            rect(205 - (10 + (out / 6)), 60 - (out / 5), 20 + (out / 3), 6 + (out / 30), (0 == (i % 2)) ? COL_SUN : COL_ROOM_GLOW);
            if ( 1 == (i % 2) )
            {
                rect(205 - (50 + out), 200 - (out / 6), 12 + (out / 10), 20 + (out / 8), COL_FERRY_LOG);
                rect(205 + (40 + out), 190 - (out / 6), 12 + (out / 10), 20 + (out / 8), COL_FERRY_LOG);
            }
        }
        for ( i = 0; i < 6; i++ )
        {
            rect(0, g + 8 + (i * 16) + ((t * 2) % 16), GLASS_W, 2, COL_CHASE_EDGE);
        }
        for ( i = 0; i < 10; i++ )
        {
            rect(((i * 83) + (t * (1 + (i % 2)))) % GLASS_W, 80 + ((i * 61) % 300), 2, 2, COL_ROOM_GLOW);
        }
    }
    else if ( 5 == scene )
    {
        /* A meadow in the morning, with everything a morning has; and the same meadow when the weather turns. */
        const bool storm = (t >= 84);

        hills_draw(g, 110, 0.8f, storm ? far : 0x4FA86AU);
        hills_draw(g, 54, 2.6f, storm ? near : 0x3F9458U);
        rect(332, g - 120, 16, 120, storm ? COL_FERRY_VOID : COL_FERRY_LOG_LOW);
        disc(340, g - 140, 48, storm ? near : 0x2F8A4AU);
        disc(306, g - 118, 30, storm ? near : 0x3F9E5AU);
        if ( storm )
        {
            puff_draw(20 + (t / 2), 120, 150, COL_FERRY_FOG_LOW);
            puff_draw(190 - (t / 3), 96, 170, COL_FERRY_FOG);
            puff_draw(300 + (t / 4), 140, 120, COL_FERRY_FOG_LOW);
            if ( (t % 40) < 3 )
            {
                rect(150, 110, 4, 60, KODE_WHITE);
                rect(140, 166, 14, 4, KODE_WHITE);
                rect(140, 166, 4, 70, KODE_WHITE);
            }
        }
        else
        {
            puff_draw(150 + (t / 4), 120, 100, KODE_WHITE);
            puff_draw(280 - (t / 6), 170, 76, COL_CLOUD_FAR);
            for ( i = 0; i < 3; i++ )
            {
                /* Butterflies. */
                const int32_t x = 60 + (i * 110) + (int32_t)(sinf((f * 0.06f) + (float)i) * 26.0f);
                const int32_t y = (g - 70) + (int32_t)(cosf((f * 0.09f) + (float)(i * 2)) * 18.0f);
                const int32_t flap = (int32_t)((s_game.frame / 3U) % 2U) * 3;

                rect(x - 5 + flap, y, 5 - flap, 6, (0 == (i % 2)) ? COL_PINK : COL_SUN);
                rect(x + 1, y, 5 - flap, 6, (0 == (i % 2)) ? COL_PINK : COL_SUN);
            }
        }
        for ( i = 0; i < 14; i++ )
        {
            const int32_t x = 8 + (i * 29);
            const int32_t lean = (int32_t)(sinf((f * 0.08f) + (float)i) * 2.0f);

            rect(x, g - 10, 2, 10, COL_GRASS_LOW);
            rect((x - 2) + lean, g - 15, 6, 6, storm ? COL_GREY : ((0 == (i % 3)) ? COL_PINK : ((1 == (i % 3)) ? KODE_WHITE : COL_SUN)));
        }
        /* A basket and a pot of tea by the cloth. */
        rect(352, g - 22, 30, 20, COL_FERRY_LOG);
        rect(358, g - 32, 18, 3, COL_FERRY_LOG);
        rect(358, g - 32, 3, 12, COL_FERRY_LOG);
        rect(373, g - 32, 3, 12, COL_FERRY_LOG);
    }
    else if ( 6 == scene )
    {
        /* A back street in the mist: house fronts, a few lit windows, a sign that cannot make up its mind, wires, rain,
         * a cat on a bin, steam from the road. */
        for ( i = 0; i < 4; i++ )
        {
            const int32_t tall = 190 + ((i * 37) % 60);

            rect(i * 106, g - tall, 100, tall, COL_FERRY_FAR);
            panes_draw((i * 106) + 14, (g - tall) + 16, 5, 4, i * 5, COL_FERRY_WATER);
            rect((i * 106) + 36, g - 46, 26, 46, COL_FERRY_WATER);
        }
        rect(118, g - 96, 64, 22, COL_FERRY_VOID);
        if ( 0U != ((s_game.frame / 4U) % 9U) )
        {
            rect(124, g - 90, 52, 3, COL_PINK);
            rect(124, g - 82, 36, 3, COL_AQUA);
        }
        rect(0, g - 250, GLASS_W, 1, COL_FERRY_VOID);
        rect(0, g - 236, GLASS_W, 1, COL_FERRY_VOID);
        for ( i = 0; i < 16; i++ )
        {
            rect(((i * 37) + (GLASS_W * 4) - (t * 2)) % GLASS_W, ((i * 53) + (t * 11)) % g, 1, 7, COL_FERRY_MOON);
        }
        for ( i = 0; i < 3; i++ )
        {
            /* The lamps, mirrored in the wet road. */
            rect(64 + (i * 130), g + 6, 16, 3, COL_FERRY_GLOW);
            rect(60 + (i * 130), g + 14, 24, 2, COL_FERRY_GLOW);
        }
        rect(20, g - 34, 26, 34, COL_FERRY_FOG_LOW);
        rect(18, g - 38, 30, 5, COL_FERRY_FOG);
        rect(24, g - 50, 16, 12, COL_FERRY_VOID);
        rect(24, g - 55, 4, 5, COL_FERRY_VOID);
        rect(36, g - 55, 4, 5, COL_FERRY_VOID);
        rect(40, g - 46 + (int32_t)(sinf(f * 0.1f) * 2.0f), 3, 12, COL_FERRY_VOID);
        if ( 0U != ((s_game.frame / 30U) % 5U) )
        {
            rect(27, g - 46, 3, 3, COL_MARSH_FLY);
            rect(34, g - 46, 3, 3, COL_MARSH_FLY);
        }
        for ( i = 0; i < 4; i++ )
        {
            const int32_t up = (t + (i * 22)) % 90;

            rect(150 + (int32_t)(sinf(((float)up * 0.09f) + (float)i) * 10.0f), (g - 4) - up, 8 + (up / 8), 6, COL_FERRY_FOG_LOW);
        }
    }
    else if ( 7 == scene )
    {
        /* A garden pond at night: a willow, reeds, lilies, a frog, the moon and its light on the water, dragonflies. */
        disc(320, 100, 30, COL_PEARL);
        hills_draw(g, 90, 1.7f, far);
        rect(40, g - 170, 18, 170, COL_CHASE_GROUND);
        disc(50, g - 180, 60, near);
        for ( i = 0; i < 9; i++ )
        {
            const int32_t lean = (int32_t)(sinf((f * 0.06f) + (float)i) * 5.0f);

            rect(2 + (i * 12), g - 190, 3, 60, near);
            rect(2 + (i * 12) + (lean / 2), g - 130, 3, 50 + ((i * 13) % 40), near);
        }
        for ( i = 0; i < 6; i++ )
        {
            const int32_t x = 300 + (i * 9);
            const int32_t lean = (int32_t)(sinf((f * 0.07f) + (float)i) * 3.0f);

            rect(x, g - 30, 3, 30, COL_MARSH_REED);
            rect(x + lean, g - 60 - ((i * 7) % 16), 3, 32, COL_MARSH_REED);
            rect((x - 2) + lean, g - 74 - ((i * 7) % 16), 7, 14, COL_FERRY_LOG_LOW);
        }
        for ( i = 0; i < 10; i++ )
        {
            if ( 0U != (((s_game.frame / 8U) + (uint32_t)i) % 3U) )
            {
                rect(80 + ((i * 43) % 300) + (int32_t)(sinf((f * 0.05f) + (float)i) * 12.0f), 200 + ((i * 31) % 150), 3, 3, COL_MARSH_FLY);
            }
        }
    }
    else if ( 8 == scene )
    {
        /* A playground at sunset: the sun low, hills, a fence, a slide, leaves coming down. */
        disc(110, 300, 64, COL_SUN);
        disc(110, 300, 50, COL_ORANGE);
        hills_draw(g, 120, 0.2f, far);
        hills_draw(g, 56, 1.9f, near);
        for ( i = 0; i < 12; i++ )
        {
            rect(4 + (i * 36), g - 22, 4, 22, COL_CHASE_GROUND);
        }
        rect(0, g - 16, GLASS_W, 3, COL_CHASE_GROUND);
        rect(30, g - 86, 4, 86, COL_CHASE_GROUND);
        rect(52, g - 86, 4, 86, COL_CHASE_GROUND);
        rect(26, g - 90, 34, 5, COL_CHASE_GROUND);
        for ( i = 0; i < 8; i++ )
        {
            rect(56 + (i * 8), (g - 84) + (i * 10), 12, 5, COL_CHASE_GROUND);
            rect(34, (g - 76) + (i * 10), 18, 2, COL_CHASE_GROUND);
        }
        for ( i = 0; i < 9; i++ )
        {
            rect(250 + ((i * 37) % 150) + (int32_t)(sinf((f * 0.08f) + (float)i) * 14.0f), ((i * 47) + (t * 2)) % g, 5, 4, (0 == (i % 2)) ? COL_ORANGE : COL_TOMATO);
        }
    }
    else if ( 9 == scene )
    {
        /* A street of sleeping houses: roofs against the stars, a moon with clouds over it, a fence, smoke, a letter box. */
        disc(90, 110, 34, COL_PEARL);
        puff_draw(40 + (t / 3), 118, 90, near);
        puff_draw(280 - (t / 5), 90, 110, far);
        for ( i = 0; i < 3; i++ )
        {
            const int32_t x = -30 + (i * 88);

            rect(x, g - 110, 76, 110, far);
            rect(x - 6, g - 122, 88, 14, near);
            rect(x + 14, g - 84, 16, 18, (1 == i) ? COL_CITY_LIT : near);
            rect(x + 46, g - 84, 16, 18, near);
        }
        rect(344, g - 232, 16, 46, COL_FERRY_ROBE);
        for ( i = 0; i < 4; i++ )
        {
            const int32_t up = (t + (i * 24)) % 96;

            rect(346 + (int32_t)(sinf(((float)up * 0.08f) + (float)i) * 9.0f), (g - 236) - up, 6 + (up / 12), 6 + (up / 12), near);
        }
        for ( i = 0; i < 12; i++ )
        {
            rect(2 + (i * 17), g - 26, 8, 26, COL_FERRY_MOON);
            rect(4 + (i * 17), g - 30, 4, 4, COL_FERRY_MOON);
        }
        rect(0, g - 16, 206, 3, COL_FERRY_MOON);
        rect(126, g - 44, 4, 44, COL_FERRY_LOG_LOW);
        rect(116, g - 56, 24, 14, COL_TOMATO);
        /* The lamp over the door, and what flies round it. */
        disc(346, g - 76, 14, COL_ROOM_GLOW);
        rect(342, g - 80, 8, 8, COL_SUN);
        for ( i = 0; i < 3; i++ )
        {
            rect(346 + (int32_t)(cosf((f * 0.3f) + (float)(i * 2)) * 14.0f), (g - 76) + (int32_t)(sinf((f * 0.4f) + (float)(i * 2)) * 10.0f), 2, 2, KODE_WHITE);
        }
    }
    else if ( 10 == scene )
    {
        /* A hill under the whole sky: a river of stars, the lights of a far town, one tree, grass in the wind. */
        for ( i = 0; i < 46; i++ )
        {
            const int32_t x = (i * 9);

            rect(x, 60 + ((x * 2) / 5) + ((i * 37) % 46), 2, 2, (0U == (((s_game.frame / 7U) + (uint32_t)i) % 6U)) ? COL_SKYBLUE : KODE_WHITE);
        }
        disc(330, 96, 22, COL_PEARL);
        disc(340, 90, 20, sky_at(90));
        hills_draw(g, 70, 2.9f, far);
        for ( i = 0; i < 16; i++ )
        {
            if ( 0U != (((s_game.frame / 14U) + (uint32_t)i) % 4U) )
            {
                rect(6 + (i * 25), g - 34 - ((i * 7) % 14), 3, 3, COL_CITY_LIT);
            }
        }
        rect(292, g - 150, 8, 82, COL_CHASE_GROUND);
        disc(296, g - 160, 30, COL_CHASE_GROUND);
        disc(274, g - 146, 18, COL_CHASE_GROUND);
        for ( i = 0; i < 12; i++ )
        {
            rect(132 + (i * 12) + (int32_t)(sinf((f * 0.1f) + (float)i) * 2.0f), g - 80, 2, 10, COL_CHASE_EDGE);
        }
    }
    else if ( 11 == scene )
    {
        /* A clearing in the wood: trees all round, shafts of moonlight, mushrooms that glow, petals in the air. */
        for ( i = 0; i < 3; i++ )
        {
            rect(150 + (i * 40), 140, 14, g - 140, COL_CHASE_EDGE);
        }
        for ( i = 0; i < 4; i++ )
        {
            fir_draw(24 + (i * 26), g, 150 + ((i * 31) % 70), COL_CHASE_GROUND);
            fir_draw(386 - (i * 26), g, 160 + ((i * 43) % 60), COL_CHASE_GROUND);
        }
        for ( i = 0; i < 5; i++ )
        {
            const int32_t x = 60 + (i * 70);

            rect(x + 3, g - 8, 3, 8, COL_PEARL);
            rect(x, g - 13, 9, 6, (0U == (((s_game.frame / 10U) + (uint32_t)i) % 3U)) ? COL_AQUA : COL_PINK);
        }
        for ( i = 0; i < 10; i++ )
        {
            rect(100 + ((i * 53) % 210) + (int32_t)(sinf((f * 0.07f) + (float)i) * 16.0f), ((i * 41) + t) % g, 4, 3, (0 == (i % 2)) ? COL_PINK : COL_PALE);
        }
    }
    else if ( 12 == scene )
    {
        /* Over the market: roofs under snow behind it, a church tower with a lit clock, smoke from the stalls. */
        for ( i = 0; i < 5; i++ )
        {
            rect((i * 86) - 10, g - 200 - ((i * 29) % 40), 76, 110, far);
            rect((i * 86) - 14, g - 208 - ((i * 29) % 40), 84, 10, KODE_WHITE);
            panes_draw((i * 86) + 2, g - 186 - ((i * 29) % 40), 4, 2, i * 7, near);
        }
        rect(196, g - 300, 30, 110, far);
        rect(200, g - 322, 22, 24, far);
        rect(208, g - 340, 6, 20, far);
        disc(211, g - 276, 9, COL_CITY_LIT);
        rect(210, g - 282, 2, 7, COL_FERRY_VOID);
        for ( i = 0; i < 6; i++ )
        {
            const int32_t up = (t + (i * 17)) % 90;

            rect(40 + ((i % 3) * 118) + (int32_t)(sinf(((float)up * 0.08f) + (float)i) * 8.0f), (g - 120) - up, 5 + (up / 14), 5 + (up / 14), near);
        }
    }
    else
    {
        /* The last shore: a light far out that turns, the moon's road on the water, dead trees, crows, reeds. */
        disc(210, 120, 30, COL_FERRY_MOON);
        rect(196, g - 96, 10, 96, COL_FERRY_FAR);
        rect(192, g - 106, 18, 12, COL_FERRY_FAR);
        if ( (t % 60) < 30 )
        {
            rect(210, g - 104, 20 + ((t % 30) * 4), 6, COL_FERRY_GLOW);
        }
        else
        {
            rect(192 - (20 + (((t % 60) - 30) * 4)), g - 104, 20 + (((t % 60) - 30) * 4), 6, COL_FERRY_GLOW);
        }
        rect(198, g - 102, 6, 6, COL_SUN);
        for ( i = 0; i < 6; i++ )
        {
            rect(196 + (int32_t)(sinf((f * 0.2f) + (float)i) * 10.0f), g + 10 + (i * 12), 28 - (i * 3), 3, COL_FERRY_MOON);
        }
        for ( i = 0; i < 2; i++ )
        {
            const int32_t x = 24 + (i * 54);

            rect(x, g - 110, 7, 110, COL_FERRY_VOID);
            rect(x - 20, g - 84, 22, 4, COL_FERRY_VOID);
            rect(x - 20, g - 100, 4, 18, COL_FERRY_VOID);
            rect(x + 5, g - 64, 26, 4, COL_FERRY_VOID);
            rect(x + 28, g - 84, 4, 22, COL_FERRY_VOID);
        }
        for ( i = 0; i < 3; i++ )
        {
            draw_px((0U == (((s_game.frame / 6U) + (uint32_t)i) % 2U)) ? &s_spr_bird_a : &s_spr_bird_b, ((t * 2) + (i * 120)) % (GLASS_W + 40) - 20, 150 + (i * 22), 2,
                    true, COL_FERRY_VOID);
        }
        for ( i = 0; i < 6; i++ )
        {
            rect(110 + (i * 6), g - 34 - ((i * 7) % 12) + (int32_t)(sinf((f * 0.08f) + (float)i) * 2.0f), 3, 40, COL_MARSH_REED);
        }
    }
}

/**
 * @brief Draw what is in front of the owls of a scene, nearest the eye.
 * @param scene Which scene, 0 to 13.
 * @param t     Its frame.
 */
static void chase_front_draw(int32_t scene, int32_t t)
{
    const int32_t g = CHASE_GROUND;
    const float f = (float)t;
    int32_t i;

    if ( (0 == scene) || (7 == scene) || (10 == scene) || (11 == scene) )
    {
        /* Tall grass, close, moving in the wind. */
        for ( i = 0; i < 22; i++ )
        {
            const int32_t x = (i * 19) + ((i * 7) % 9);
            const int32_t tall = 16 + ((i * 13) % 20);

            rect(x + (int32_t)(sinf((f * 0.09f) + (float)i) * 3.0f), (g + 44) - tall, 3, tall, COL_CHASE_EDGE);
            rect(x, g + 40, 3, 20, COL_CHASE_EDGE);
        }
    }
    else if ( (1 == scene) || (8 == scene) )
    {
        /* Leaves blown across, near. */
        for ( i = 0; i < 6; i++ )
        {
            rect(((i * 83) + (t * 4)) % (GLASS_W + 20) - 10, (g - 60) + ((i * 37) % 110) + (int32_t)(sinf((f * 0.2f) + (float)i) * 8.0f), 8, 5,
                 (0 == (i % 2)) ? COL_ORANGE : COL_SUN);
        }
    }
    else if ( 3 == scene )
    {
        /* Big flakes, near. */
        for ( i = 0; i < 10; i++ )
        {
            rect(((i * 71) + (t * 2)) % GLASS_W, ((i * 59) + (t * 5)) % GLASS_H, 6, 6, KODE_WHITE);
        }
    }
    else if ( 7 == scene )
    {
        /* Nothing nearer than the grass. */
    }
    else if ( 13 == scene )
    {
        /* Reeds at the water's edge, near. */
        for ( i = 0; i < 5; i++ )
        {
            rect(4 + (i * 9) + (int32_t)(sinf((f * 0.08f) + (float)i) * 3.0f), g - 20 - ((i * 11) % 20), 4, 80, COL_FERRY_VOID);
        }
    }
    else
    {
        /* Nothing in front. */
    }
}

/**
 * @brief Draw a frame of one of the fourteen scenes: where the pale owl is, and how near the owl gets.
 * @param scene Which scene, 0 to 13.
 * @param t     Its frame.
 */
static void chase_scene_draw(int32_t scene, int32_t t)
{
    const int32_t g = CHASE_GROUND;
    const int32_t fy = CHASE_GROUND - (HERO_PX * CHASE_SCALE);
    const int32_t sway = (int32_t)(sinf((float)t * 0.12f) * 4.0f);
    int32_t i;

    if ( 0 == scene )
    {
        /* She flies over and lets a feather fall; the owl runs to it and picks it up. */
        const int32_t hx = chase_walk(t, -160, 4, 196);
        int32_t feather_y = 236 + ((t - 36) * 3);

        if ( feather_y > (g - 20) )
        {
            feather_y = g - 20;
        }
        pale_owl_draw((GLASS_W + 20) - (t * 5), 190 + (sway * 3), CHASE_SCALE);
        if ( (t >= 36) && (t < 92) )
        {
            draw_px(&s_spr_feather, 236 + (int32_t)(sinf((float)t * 0.2f) * 10.0f), feather_y, 2, false, 0U);
        }
        if ( 92 == t )
        {
            sparks_burst(244, g - 16, 16, 34U, COL_SUN);
            sfx(SFX_PICK);
        }
        chase_hero_draw(t, hx, fy, hx < 196, false);
    }
    else if ( 1 == scene )
    {
        /* They walk side by side, until she stays behind in the mist; the owl turns, and she waves, and is gone. */
        const int32_t hx = chase_walk(t, -40, 3, 250);
        const int32_t gx = chase_walk(t, -100, 3, 96);

        if ( t < 112 )
        {
            pale_owl_draw(gx, fy + ((gx < 96) ? -(((t / 4) % 2) * 3) : (sway / 2)), CHASE_SCALE);
            if ( (t > 98) && (0 == ((t / 4) % 2)) )
            {
                rect(gx + 44, fy + 8, 10, 6, COL_PALE);
            }
        }
        else if ( 112 == t )
        {
            sparks_burst(gx + 24, fy + 20, 20, 40U, COL_PALE);
            sfx(SFX_PICK);
        }
        else
        {
            /* Only the mist. */
        }
        chase_hero_draw(t, hx, fy, hx < 250, (t > 104) && (0 == ((t / 8) % 2)));
        if ( t > 60 )
        {
            chase_mist_draw(t, (t > 90) ? 4 : 2);
        }
    }
    else if ( 2 == scene )
    {
        /* Two roofs over the city: she sits on the far one, and flies off when the owl reaches the gap. */
        const int32_t hx = chase_walk(t, -50, 4, 124);
        const int32_t away = (t > 60) ? (t - 60) : 0;

        rect(0, g - 70, 176, 70, COL_CHASE_ROOF);
        rect(252, g - 70, 158, 70, COL_CHASE_ROOF);
        rect(0, g - 70, 176, 4, COL_CHASE_EDGE);
        rect(252, g - 70, 158, 4, COL_CHASE_EDGE);
        for ( i = 0; i < 6; i++ )
        {
            rect(14 + ((i % 3) * 54), (g - 52) + ((i / 3) * 24), 14, 10, (0 == ((i + (t / 30)) % 4)) ? COL_CHASE_ROOF : COL_SUN);
            rect(268 + ((i % 3) * 46), (g - 52) + ((i / 3) * 24), 14, 10, (1 == ((i + (t / 40)) % 3)) ? COL_CHASE_ROOF : COL_SUN);
        }
        if ( (away > 0) && (0 == (t % 3)) )
        {
            spark_add((float)(300 + (away * 4)), (float)((fy - 46) - (away * 3)), -0.6f, 0.6f, 12, 3, COL_PALE);
        }
        pale_owl_draw(290 + (away * 4), ((fy - 70) + ((0 == away) ? sway : 0)) - (away * 3), CHASE_SCALE);
        chase_hero_draw(t, hx, (fy - 70) - (((t > 70) && (t < 100)) ? (((t / 5) % 2) * 10) : 0), hx < 124, false);
    }
    else if ( 3 == scene )
    {
        /* Snow: her footprints glow ahead of the owl and then end; she is up on the moon. */
        const int32_t hx = chase_walk(t, -50, 3, 250);

        disc(318, 112, 40, COL_PEARL);
        if ( t > 92 )
        {
            pale_owl_draw(302, 94, 2);
        }
        for ( i = 0; i < 24; i++ )
        {
            rect(((i * 61) + (t / 2)) % GLASS_W, ((i * 47) + (t * (2 + (i % 2)))) % g, 3, 3, KODE_WHITE);
        }
        for ( i = 0; i < 6; i++ )
        {
            if ( (t > (i * 9)) && (hx < (104 + (i * 34))) )
            {
                rect(120 + (i * 34), g - 8, 8, 5, COL_AQUA);
                rect(132 + (i * 34), g - 6, 8, 5, COL_AQUA);
            }
        }
        chase_hero_draw(t, hx, fy, hx < 250, (t > 100) && (0 == ((t / 8) % 2)));
    }
    else if ( 4 == scene )
    {
        /* Through the owl's own eyes: she stands in a light far ahead, grows near, and is gone a wing's reach away. */
        const int32_t scale = 2 + (t / 16);
        const int32_t bob = (int32_t)(sinf((float)t * 0.3f) * 4.0f);
        int32_t reach = t + 20;

        if ( reach > 150 )
        {
            reach = 150;
        }
        rect(205 - (20 + (t / 2)), 120, 40 + t, 280, COL_FERRY_GLOW);
        rect(205 - (12 + (t / 3)), 150, 24 + ((2 * t) / 3), 250, COL_CHASE_LIGHT);
        if ( t < 102 )
        {
            pale_owl_draw(205 - (8 * scale), (268 - (8 * scale)) + bob, scale);
        }
        else if ( 102 == t )
        {
            sparks_burst(205, 260, 30, 60U, COL_PALE);
            sfx(SFX_PICK);
        }
        else
        {
            /* Only the light is left. */
        }
        rect(30, (GLASS_H - reach) - bob, 74, reach + 10, COL_CHASE_WING);
        rect(306, (GLASS_H - reach) + bob, 74, reach + 10, COL_CHASE_WING);
        for ( i = 0; i < 3; i++ )
        {
            /* Three feathers at the tip of each wing, the inner ones longer. */
            rect(36 + (i * 24), (GLASS_H - reach - 10 - (i * 8)) - bob, 18, 12 + (i * 8), COL_CHASE_WING_LIT);
            rect(356 - (i * 24), (GLASS_H - reach - 10 - (i * 8)) + bob, 18, 12 + (i * 8), COL_CHASE_WING_LIT);
        }
    }
    else if ( 5 == scene )
    {
        /* Breakfast on the grass; the owl sits down right beside her; then the rain, and where she sat a stone. */
        const int32_t hx = chase_walk(t, -50, 4, 196);
        const bool storm = (t >= 84);

        if ( !storm )
        {
            disc(80, 110, 34, COL_SUN);
        }
        for ( i = 0; i < 9; i++ )
        {
            rect(196 + (i * 18), g - 5, 18, 8, (0 == (i % 2)) ? COL_TOMATO : KODE_WHITE);
        }
        rect(318, g - 17, 14, 12, KODE_WHITE);
        rect(332, g - 13, 4, 6, KODE_WHITE);
        rect(300, g - 9, 12, 4, COL_PEARL);
        rect(302, g - 13, 8, 5, COL_ORANGE);
        if ( !storm )
        {
            rect(322 + ((t / 6) % 3), g - 30, 2, 8, KODE_WHITE);
            pale_owl_draw(252, (fy - 2) + (sway / 2), CHASE_SCALE);
            if ( (t > 62) && (t < 84) )
            {
                const int32_t y = (fy - 14) - (t - 62);

                rect(244, y, 4, 4, COL_PINK);
                rect(250, y, 4, 4, COL_PINK);
                rect(244, y + 3, 10, 4, COL_PINK);
                rect(246, y + 7, 6, 2, COL_PINK);
            }
        }
        else
        {
            rect(258, fy + 10, 36, 38, COL_GREY);
            rect(262, fy + 4, 28, 6, COL_GREY);
            rect(266, fy, 20, 4, COL_GREY);
            rect(274, fy + 14, 4, 18, COL_CHASE_ROOF);
            rect(268, fy + 19, 16, 4, COL_CHASE_ROOF);
            chase_flower_draw(246, g - 12);
            for ( i = 0; i < 30; i++ )
            {
                rect(((i * 37) + (GLASS_W * 4) - (t * 3)) % GLASS_W, ((i * 53) + (t * 15)) % g, 2, 9, COL_SKYBLUE);
            }
        }
        chase_hero_draw(t, hx, fy, hx < 196, storm && (t > 96));
    }
    else if ( 6 == scene )
    {
        /* A dark street in the mist: she waits under the last lamp, and the lamps go out one by one. */
        const int32_t hx = chase_walk(t, -50, 3, 236);

        for ( i = 0; i < 3; i++ )
        {
            const int32_t x = 70 + (i * 130);
            const bool lit = (t < (30 + (i * 30))) || ((2 == i) && (t > 106));

            if ( lit )
            {
                disc(x + 2, g - 150, 34, COL_FERRY_GLOW);
            }
            rect(x, g - 150, 4, 150, COL_FERRY_FAR);
            rect(x - 8, g - 160, 20, 12, lit ? COL_SUN : COL_FERRY_FAR);
            rect(x - 12, g - 164, 28, 4, COL_FERRY_FAR);
        }
        if ( t < 90 )
        {
            pale_owl_draw(318, fy + (sway / 2), CHASE_SCALE);
        }
        else if ( 90 == t )
        {
            sfx(SFX_TICK);
        }
        else
        {
            chase_flower_draw(336, g - 12);
        }
        chase_hero_draw(t, hx, fy, hx < 236, (t > 110) && (0 == ((t / 8) % 2)));
        chase_mist_draw(t, 4);
    }
    else if ( 7 == scene )
    {
        /* A pond: in the water she stands beside the owl; beside the owl on the bank stands no one. */
        const int32_t hx = chase_walk(t, -50, 5, 150);
        const int32_t wave = (int32_t)(sinf((float)t * 0.25f) * 3.0f);

        rect(110, g, 240, 70, COL_CHASE_POND);
        for ( i = 0; i < 4; i++ )
        {
            rect(126 + (i * 56) + wave, g + 10 + (i * 12), 30, 2, COL_FERRY_RIPPLE);
        }
        if ( hx >= 150 )
        {
            draw_px(&s_spr_owl, hx + wave, g + 6, CHASE_SCALE, true, COL_CHASE_ROOF);
            if ( (t > 56) && (t < 100) )
            {
                draw_px(&s_spr_owl, 212 - wave, g + 6, CHASE_SCALE, true, (0 == ((t / 3) % 4)) ? COL_PALE_LOW : COL_PALE);
            }
            if ( 100 == t )
            {
                sparks_burst(236, g + 26, 12, 30U, COL_PALE);
                sfx(SFX_TICK);
            }
        }
        chase_hero_draw(t, hx, fy, hx < 150, (t > 86) && (0 == ((t / 8) % 2)));
    }
    else if ( 8 == scene )
    {
        /* Two swings under a tree: she swings on one; when the owl sits on the other, hers swings on empty. */
        const float lean = sinf((float)t * 0.11f) * 0.5f;
        const int32_t sx = 270 + (int32_t)(sinf(lean) * 104.0f);
        const int32_t sy = (g - 160) + (int32_t)(cosf(lean) * 104.0f);
        const int32_t hx = chase_walk(t, -50, 4, 150);

        rect(336, g - 170, 22, 170, COL_FERRY_LOG_LOW);
        rect(130, g - 166, 220, 8, COL_FERRY_LOG_LOW);
        disc(346, g - 196, 54, COL_GRASS_LOW);
        disc(300, g - 176, 34, COL_GRASS_LOW);
        for ( i = 1; i <= 6; i++ )
        {
            rect(270 + (((sx - 270) * i) / 6), (g - 160) + (((sy - (g - 160)) * i) / 6), 2, 14, COL_PEARL);
            rect(190, (g - 160) + (i * 15), 2, 14, COL_PEARL);
        }
        rect(sx - 20, sy + 10, 42, 5, COL_FERRY_LOG);
        rect(170, g - 54, 42, 5, COL_FERRY_LOG);
        if ( t < 84 )
        {
            pale_owl_draw(sx - 23, sy - 36, CHASE_SCALE);
        }
        else if ( 84 == t )
        {
            sparks_burst(sx, sy - 10, 18, 36U, COL_PALE);
            sfx(SFX_PICK);
        }
        else
        {
            /* Her swing goes on alone. */
        }
        chase_hero_draw(t, (hx < 150) ? hx : 167, (hx < 150) ? fy : (g - 100), hx < 150, (t > 100) && (0 == ((t / 8) % 2)));
    }
    else if ( 9 == scene )
    {
        /* A house at night: her shape in the lit window; the owl knocks, and the light goes out. */
        const int32_t hx = chase_walk(t, -50, 4, 150);
        const bool lit = (t < 92);

        rect(210, g - 170, 176, 170, COL_CHASE_ROOF);
        rect(198, g - 188, 200, 18, COL_FERRY_ROBE);
        rect(330, g - 64, 32, 64, COL_FERRY_ROBE);
        rect(354, g - 34, 4, 4, COL_SUN);
        rect(236, g - 136, 68, 68, COL_FERRY_ROBE);
        rect(240, g - 132, 60, 60, lit ? COL_SUN : COL_FERRY_VOID);
        if ( lit )
        {
            draw_px(&s_spr_owl, 254 + (sway / 2), g - 104, 2, true, COL_CHASE_ROOF);
            rect(279 + (sway / 2), g - 102, 6, 6, COL_PINK);
        }
        rect(268, g - 132, 4, 60, COL_FERRY_ROBE);
        if ( (62 == t) || (72 == t) || (82 == t) )
        {
            sfx(SFX_TICK);
        }
        chase_hero_draw(t, hx + (((t > 60) && (t < 88)) ? (((t / 5) % 2) * 8) : 0), fy, hx < 150, (t > 104) && (0 == ((t / 8) % 2)));
    }
    else if ( 10 == scene )
    {
        /* On a hill she sits down beside the owl to watch a star fall; when it has fallen, a flower lies there. */
        const int32_t top = g - 70;

        rect(60, g - 30, 290, 30, COL_CHASE_ROOF);
        rect(96, g - 54, 218, 24, COL_CHASE_ROOF);
        rect(130, top, 150, 16, COL_CHASE_ROOF);
        rect(130, top, 150, 3, COL_CHASE_EDGE);
        if ( (t > 48) && (t < 84) )
        {
            const int32_t x = GLASS_W - ((t - 48) * 13);
            const int32_t y = 50 + ((t - 48) * 3);

            rect(x, y, 6, 6, KODE_WHITE);
            rect(x + 6, y - 2, 30, 3, COL_PALE);
            rect(x + 36, y - 5, 30, 2, COL_PALE_LOW);
        }
        if ( 24 == t )
        {
            sparks_burst(232, top - 20, 14, 30U, COL_PALE);
        }
        if ( (t >= 24) && (t < 96) )
        {
            pale_owl_draw(208, (top - 48) + (sway / 3), CHASE_SCALE);
        }
        else if ( t >= 96 )
        {
            chase_flower_draw(224, top - 10);
        }
        else
        {
            /* She has not come yet. */
        }
        chase_hero_draw(t, 148, top - 48, false, (t > 106) && (0 == ((t / 8) % 2)));
    }
    else if ( 11 == scene )
    {
        /* A dance in the moonlight, round and round; she fades in the middle of a turn, and the owl turns on alone. */
        const float turn = (float)((t < 112) ? t : 112) * 0.09f;
        const int32_t dx = (int32_t)(cosf(turn) * 74.0f);
        const int32_t dy = (int32_t)(sinf(turn) * 12.0f);

        disc(205, 110, 36, COL_PEARL);
        disc(205, g + 10, 110, COL_CHASE_EDGE);
        rect(0, g + 40, GLASS_W, GLASS_H - (g + 40), COL_CHASE_GROUND);
        if ( t < 86 )
        {
            if ( 0 == (t % 4) )
            {
                spark_add((float)(205 - dx), (float)((fy + 30) - dy), 0.0f, -0.6f, 14, 3, COL_PALE);
            }
            if ( dy > 0 )
            {
                pale_owl_draw((181 - dx), fy - dy, CHASE_SCALE);
                chase_hero_draw(t, 181 + dx, fy + dy, false, false);
            }
            else
            {
                chase_hero_draw(t, 181 + dx, fy + dy, false, false);
                pale_owl_draw((181 - dx), fy - dy, CHASE_SCALE);
            }
        }
        else
        {
            if ( 86 == t )
            {
                sparks_burst(205 - dx, fy + 20, 24, 44U, COL_PALE);
                sfx(SFX_PICK);
            }
            chase_hero_draw(t, 181 + dx, fy + dy, false, (t > 112) && (0 == ((t / 8) % 2)));
        }
    }
    else if ( 12 == scene )
    {
        /* A Christmas market: lights, stalls, a crowd eating and drinking, and she in the middle of it. This once the owl
         * gets all the way to her. Then the lights flare, and she is snow. */
        static const kode_color_t coats[5] = { 0x6A4A7AU, 0x3F6A5AU, 0x7A4A3AU, 0x4A5A8AU, 0x8A6A3AU };
        const int32_t hx = chase_walk(t, -50, 4, 196);
        const bool flare = (t >= 104);

        /* A tree at the back, and three stalls with striped roofs and lit counters. */
        for ( i = 0; i < 4; i++ )
        {
            rect(352 - (i * 9), (g - 190) + (i * 30), 36 + (i * 18), 32, COL_GRASS_LOW);
            rect(360 + ((i * 23) % 30) - (i * 6), (g - 178) + (i * 30), 4, 4, (0U == (((s_game.frame / 8U) + (uint32_t)i) % 2U)) ? COL_SUN : COL_TOMATO);
        }
        rect(366, g - 198, 8, 8, COL_SUN);
        for ( i = 0; i < 3; i++ )
        {
            const int32_t x = 6 + (i * 118);
            int32_t k;

            rect(x, g - 96, 104, 96, COL_FERRY_LOG_LOW);
            rect(x + 8, g - 74, 88, 38, COL_SUN);
            rect(x + 8, g - 40, 88, 6, COL_FERRY_LOG);
            for ( k = 0; k < 7; k++ )
            {
                rect((x - 6) + (k * 17), g - 116, 17, 20, (0 == (k % 2)) ? COL_TOMATO : KODE_WHITE);
            }
            for ( k = 0; k < 4; k++ )
            {
                rect(x + 16 + (k * 20), g - 52, 10, 12, coats[(i + k) % 5]);
            }
        }
        /* Strings of lights from side to side, sagging in the middle. */
        for ( i = 0; i < 21; i++ )
        {
            const int32_t sag = 30 - (((i - 10) * (i - 10)) / 4);
            const bool on = flare || (0U != (((s_game.frame / 7U) + (uint32_t)i) % 3U));
            kode_color_t bulb = COL_FERRY_FAR;

            if ( flare )
            {
                bulb = KODE_WHITE;
            }
            else if ( on )
            {
                bulb = (0 == (i % 3)) ? COL_SUN : ((1 == (i % 3)) ? COL_TOMATO : COL_AQUA);
            }
            else
            {
                /* This one is dark for a moment. */
            }
            rect(i * 20, (g - 182) + sag, 20, 1, COL_FERRY_FAR);
            rect((i * 20) + 6, (g - 181) + sag, 6, 7, bulb);
        }
        /* Snow, and the crowd: owls in winter coats who eat and drink and do not see her. */
        for ( i = 0; i < 18; i++ )
        {
            rect(((i * 61) + (t / 2)) % GLASS_W, ((i * 47) + (t * (1 + (i % 2)))) % g, 3, 3, KODE_WHITE);
        }
        for ( i = 0; i < 6; i++ )
        {
            const int32_t x = 14 + (i * 66) + ((i > 2) ? 44 : 0);
            const int32_t sip = (int32_t)(((s_game.frame / 12U) + (uint32_t)i) % 3U) * 4;

            draw_px(&s_spr_owl, x, (g - 34) - ((i % 2) * 4), 2, true, coats[i % 5]);
            rect(x + 4, (g - 16) - ((i % 2) * 4), 24, 5, coats[(i + 2) % 5]);
            rect(x + 26, (g - 18) - sip, 8, 9, (0 == (i % 2)) ? KODE_WHITE : COL_ORANGE);
        }
        if ( !flare )
        {
            disc(276, fy + 24, 34 + ((hx >= 196) ? 10 : 0), COL_FERRY_GLOW);
            pale_owl_draw(252, fy + (sway / 2), CHASE_SCALE);
            if ( (hx >= 196) && (t < 104) )
            {
                const int32_t y = (fy - 12) - ((t % 40) / 2);

                rect(244, y, 4, 4, COL_PINK);
                rect(250, y, 4, 4, COL_PINK);
                rect(244, y + 3, 10, 4, COL_PINK);
                rect(246, y + 7, 6, 2, COL_PINK);
            }
        }
        else
        {
            if ( 104 == t )
            {
                sparks_burst(276, fy + 20, 30, 50U, KODE_WHITE);
                sfx(SFX_LETTER);
            }
            /* Where she stood, a warm cup. */
            rect(270, g - 14, 12, 14, KODE_WHITE);
            rect(282, g - 10, 4, 6, KODE_WHITE);
            rect(273 + ((t / 5) % 3), g - 26, 2, 8, COL_PEARL);
        }
        chase_hero_draw(t, hx, fy, hx < 196, flare && (t > 112) && (0 == ((t / 8) % 2)));
    }
    else
    {
        /* A shore: she waits across the water, and there is no way over. Then a raft comes out of the mist. */
        const int32_t hx = chase_walk(t, -50, 3, 84);
        int32_t rx = GLASS_W - ((t - 50) * 4);

        if ( rx < 150 )
        {
            rx = 150;
        }
        rect(0, g, 140, GLASS_H - g, COL_FERRY_FAR);
        rect(0, g, 140, 3, COL_CHASE_EDGE);
        rect(326, g - 8, 84, 12, COL_FERRY_FAR);
        disc(366, fy + 10, 40, COL_FERRY_GLOW);
        bride_owl_draw(342, (fy - 8) + (sway / 2), CHASE_SCALE);
        for ( i = 0; i < 5; i++ )
        {
            rect(GLASS_W - (((t * 2) + (i * 83)) % (GLASS_W - 120)), g + 12 + ((i % 3) * 10), 24, 2, COL_FERRY_RIPPLE);
        }
        if ( t > 50 )
        {
            /* The raft and the one who poles it. */
            rect(rx, g + 2, 150, 10, COL_FERRY_LOG);
            rect(rx, g + 2, 150, 3, COL_FERRY_LOG_LIT);
            rect(rx + 136, g - 108, 4, 130, COL_FERRY_LOG_LOW);
            rect(rx + 108, g - 112, 32, 5, COL_PEARL);
            rect(rx + 100, g - 108, 12, 5, COL_PEARL);
            rect(rx + 96, g - 103, 8, 6, COL_PEARL);
            rect(rx + 90, g - 66, 40, 68, COL_FERRY_ROBE);
            rect(rx + 84, g - 50, 52, 40, COL_FERRY_ROBE);
            rect(rx + 94, g - 92, 32, 28, COL_FERRY_ROBE);
            rect(rx + 84, g - 50, 3, 40, COL_FERRY_ROBE_LIT);
            rect(rx + 99, g - 86, 22, 16, COL_FERRY_VOID);
            rect(rx + 102, g - 80, 5, 4, COL_AQUA);
            rect(rx + 112, g - 80, 5, 4, COL_AQUA);
        }
        groom_owl_draw(hx, fy - (((hx >= 84) && (t < 60)) ? (((t / 5) % 2) * 8) : (((hx < 84) ? ((t / 4) % 2) : 0) * 3)), CHASE_SCALE, false);
        chase_mist_draw(t, 3);
    }
}

/**
 * @brief Write the first letters of a line of words in the middle of the glass.
 * @param text  The line.
 * @param y     Top.
 * @param limit How many letters to write; none when not above 0.
 * @param color Its colour.
 */
static void words_centred(const char *text, int32_t y, int32_t limit, kode_color_t color)
{
    int32_t w = 0;
    int32_t i;

    for ( i = 0; '\0' != text[i]; i++ )
    {
        const px_shape_t * const shape = font_of(text[i]);

        w += (NULL == shape) ? (FERRY_SPACE * LABEL_SCALE) : (((int32_t)shape->w + 1) * LABEL_SCALE);
    }
    if ( limit > 0 )
    {
        (void)text_draw(text, (GLASS_W - w) / 2, y, limit, color);
    }
}

/**
 * @brief Before a level of the story: a scene in which the owl comes near the pale owl, and she is gone again. The place
 *        is shown, its story is told, and two lines of words say what it means.
 * @param level The level about to begin, 2 to LEVELS; each has a scene of its own.
 */
static void show_chase(int32_t level)
{
    static const kode_color_t * const skies[CHASE_SCENES] = { s_night, s_dusk_sea, s_dusk_sea, s_ice, s_hall, s_day, s_mist,
                                                              s_garden, s_dusk_sea, s_night, s_night, s_gloom_sky, s_night,
                                                              s_mist };
    static const kode_color_t grounds[CHASE_SCENES] = { COL_CHASE_GROUND, 0x1A1430U, 0x0A0714U, 0xDCEBFAU, COL_CHASE_GROUND,
                                                        COL_GRASS_LIT, 0x0C0F16U, 0x0E2A24U, 0x143A2CU, COL_CHASE_GROUND,
                                                        COL_CHASE_GROUND, COL_CHASE_GROUND, 0x2A2438U, COL_FERRY_WATER };
    static const kode_color_t edges[CHASE_SCENES] = { COL_CHASE_EDGE, 0x4A3A7AU, 0x0A0714U, KODE_WHITE, COL_CHASE_EDGE,
                                                      COL_GRASS_LOW, 0x2A3442U, 0x1E5A3CU, 0x1E5A3CU, COL_CHASE_EDGE,
                                                      COL_CHASE_EDGE, COL_CHASE_GROUND, 0xDCEBFAU, COL_FERRY_RIPPLE };
    /* Where and when a sign shows over the owl's head, scene by scene. */
    static const struct { uint8_t scene; uint8_t from; uint8_t to; uint8_t mark; int16_t x; int16_t dy; } marks[CHASE_MARKS] = {
        { 0U, 94U, 130U, MARK_HEART, 214, 0 }, { 1U, 104U, 130U, MARK_TEAR, 268, 20 }, { 2U, 46U, 62U, MARK_ALERT, 142, -70 },
        { 2U, 100U, 130U, MARK_ASK, 142, -70 }, { 3U, 84U, 96U, MARK_ASK, 268, 0 }, { 3U, 96U, 130U, MARK_ALERT, 268, 0 },
        { 5U, 100U, 130U, MARK_TEAR, 214, 20 }, { 6U, 90U, 106U, MARK_ALERT, 254, 0 }, { 6U, 110U, 130U, MARK_TEAR, 254, 20 },
        { 7U, 58U, 84U, MARK_ALERT, 168, 0 }, { 7U, 100U, 130U, MARK_ASK, 168, 0 }, { 8U, 100U, 130U, MARK_TEAR, 185, -32 },
        { 9U, 92U, 130U, MARK_ASK, 168, 0 }, { 10U, 30U, 90U, MARK_HEART, 166, -70 }, { 10U, 106U, 130U, MARK_TEAR, 166, -50 },
        { 12U, 112U, 130U, MARK_TEAR, 214, 20 }, { 13U, 52U, 80U, MARK_ALERT, 102, 0 }
    };
    /* What is heard in each scene, and how the lamp on top glows in it. */
    static const uint8_t airs[CHASE_SCENES] = { AMB_NIGHT, AMB_WIND, AMB_WIND, AMB_WIND, AMB_NONE, AMB_NONE, AMB_RAIN, AMB_NIGHT, AMB_WIND,
                                                AMB_NIGHT, AMB_NIGHT, AMB_NIGHT, AMB_NONE, AMB_WATER };
    static const uint8_t glows[CHASE_SCENES] = { GLOW_NIGHT, GLOW_SUNSET, GLOW_CITY, GLOW_SNOW, GLOW_STONE, GLOW_NONE, GLOW_RAIN, GLOW_MARSH,
                                                 GLOW_SUNSET, GLOW_NIGHT, GLOW_NIGHT, GLOW_STONE, GLOW_MARKET, GLOW_NIGHT };
    /* The music of each scene. */
    static const track_t * const tunes[CHASE_SCENES] = { &s_trk_longing, &s_trk_warm, &s_trk_dread, &s_trk_longing, &s_trk_dread,
                                                         &s_trk_warm, &s_trk_dread, &s_trk_longing, &s_trk_longing, &s_trk_dread,
                                                         &s_trk_hope, &s_trk_waltz, &s_trk_hope, &s_trk_dread };
    /* What each scene says: as it opens, and at its heart. True for his eyes and for hers. */
    static const char * const words[CHASE_SCENES][2] = {
        { "A FEATHER FROM THE DARK.", "IT IS STILL WARM." },
        { "FOR A WHILE, SIDE BY SIDE.", "THE MIST KEEPS ONE OF THEM." },
        { "A CITY SLEEPS BETWEEN THEM.", "TOO WIDE TO JUMP. NOT YET." },
        { "STEPS GLOWING IN THE SNOW.", "THEY END. LOOK UP." },
        { "A LIGHT DOWN THE HALL.", "A WING AWAY. NO CLOSER." },
        { "BREAKFAST, AS BEFORE.", "THE STONE BEARS A NAME." },
        { "LAMP AFTER LAMP, AHEAD.", "THE LAST LAMP GOES OUT." },
        { "THE WATER SHOWS TWO OWLS.", "THE SHORE HOLDS ONLY ONE." },
        { "TWO SWINGS. ONE MOVES.", "NOBODY PUSHED IT." },
        { "A LIGHT IN THE OLD WINDOW.", "WHO LEFT IT ON?" },
        { "THEY COUNTED STARS HERE.", "ONE FALLS. MAKE THE WISH." },
        { "ONE DANCE, THE WAY IT WAS.", "THE MUSIC STOPS FIRST." },
        { "LIGHTS, VOICES, WARM BREAD.", "IN THE CROWD, A HAND." },
        { "THE ROAD ENDS AT THE WATER.", "THE FERRYMAN IS WAITING." }
    };
    int32_t scene = level - 2;
    bool skip = false;
    int32_t t = 0;
    int32_t f;
    int32_t i;

    if ( scene < 0 )
    {
        scene = 0;
    }
    scene %= CHASE_SCENES;
    snd_ambience(airs[scene]);
    led_glow(glows[scene]);
    snd_music(tunes[scene]);
    led_dark();
    sparks_reset();
    s_game.clip_top = 0;
    sky_set(skies[scene]);
    buttons_flush();
    for ( f = 0; (f < (CHASE_LEAD + CHASE_FRAMES + CHASE_TAIL)) && (!skip); f++ )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const bool moved = (f > CHASE_LEAD) && (f <= (CHASE_LEAD + CHASE_FRAMES));
        const bool stars = (0 == scene) || (9 == scene) || (10 == scene) || (11 == scene) || (12 == scene);
        bool storm;
        int32_t bars = 0;

        /* The place is shown first, then its story is told, then it closes. */
        t = f - CHASE_LEAD;
        if ( t < 0 )
        {
            t = 0;
        }
        if ( t >= CHASE_FRAMES )
        {
            t = CHASE_FRAMES - 1;
        }
        storm = (5 == scene) && (t >= 84);
        exit_if_asked();
        if ( (5 == scene) && (84 == t) && moved )
        {
            /* The weather turns in a breath, and the music with it. */
            sky_set(s_gloom_sky);
            snd_ambience(AMB_RAIN);
            led_glow(GLOW_RAIN);
            snd_music(&s_trk_dread);
            snd_thunder();
        }
        if ( storm && (t > 84) && (0 == (t % 40)) && moved )
        {
            /* Each flash of lightning is heard and seen on the lamp too. */
            snd_thunder();
        }
        sparks_move();
        chase_stage_draw(storm ? 0x1F4A33U : grounds[scene], storm ? 0x143424U : edges[scene], stars);
        chase_back_draw(scene, t);
        chase_scene_draw(scene, t);
        chase_front_draw(scene, t);
        for ( i = 0; i < CHASE_MARKS; i++ )
        {
            /* What the owl feels, shown over its head at the moment it feels it. */
            if ( ((int32_t)marks[i].scene == scene) && (t >= (int32_t)marks[i].from) && ((t < (int32_t)marks[i].to) || (130U == marks[i].to))
                 && (!s_game.her_eyes) )
            {
                mark_draw((int32_t)marks[i].x, (CHASE_GROUND - (HERO_PX * CHASE_SCALE) - 30) + (int32_t)marks[i].dy, marks[i].mark, t);
            }
        }
        sparks_draw();
        /* What the scene says, under it: a line as it opens, another at its heart. Letter by letter. */
        rect(0, CHASE_WORDS_Y - 12, GLASS_W, GLASS_H - (CHASE_WORDS_Y - 12), COL_FERRY_VOID);
        rect(0, CHASE_WORDS_Y - 12, GLASS_W, 2, COL_FERRY_MOON);
        if ( t < CHASE_SECOND )
        {
            words_centred(words[scene][0], CHASE_WORDS_Y, (f - 10) / 2, COL_PEARL);
        }
        else
        {
            words_centred(words[scene][0], CHASE_WORDS_Y, 99, COL_FERRY_INK);
            words_centred(words[scene][1], CHASE_WORDS_Y + FERRY_LINE, (t - CHASE_SECOND) / 2, COL_PEARL);
        }
        /* It opens out of the dark and closes into it. */
        if ( f < 12 )
        {
            bars = ((12 - f) * (GLASS_H / 2)) / 12;
        }
        if ( f > (CHASE_LEAD + CHASE_FRAMES) )
        {
            bars = ((f - (CHASE_LEAD + CHASE_FRAMES)) * (GLASS_H / 2)) / CHASE_TAIL;
        }
        if ( bars > 0 )
        {
            rect(0, 0, GLASS_W, bars, 0x000000U);
            rect(0, GLASS_H - bars, GLASS_W, bars, 0x000000U);
        }
        /* Only the top button ends a scene early, and not in its first moments: never a stray touch. */
        if ( kode_button_was_pressed("top") && (f > CHASE_SKIP_AFTER) )
        {
            skip = true;
        }
        led_service();
        hold(CHASE_SLOW_MS);
        frame_end(frame_start + CHASE_SLOW_MS);
    }
    sparks_reset();
    snd_ambience(AMB_NONE);
    led_glow(GLOW_NONE);
    led_dark();
}

/**
 * @brief After the last level: on the far shore the owl reaches her at last, and she rises to the stars.
 */
static void show_reunion(void)
{
    const int32_t floor_y = CHASE_GROUND - (HERO_PX * CHASE_SCALE);
    bool skip = false;
    int32_t t;
    int32_t i;

    snd_music(&s_trk_hope);
    led_dark();
    sparks_reset();
    s_game.clip_top = 0;
    sky_set(s_mist);
    buttons_flush();
    for ( t = 0; (t < REUNION_FRAMES) && (!skip); t++ )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const int32_t step = ((t / 4) % 2) * 3;
        int32_t hx = -60 + (t * 3);
        int16_t touch_x = 0;
        int16_t touch_y = 0;

        exit_if_asked();
        sparks_move();
        chase_stage_draw(COL_CHASE_GROUND, COL_CHASE_EDGE, true);
        if ( hx > 150 )
        {
            hx = 150;
        }
        if ( t < 150 )
        {
            /* Side by side for a while. */
            bride_owl_draw(210, (floor_y - 4) + (int32_t)(sinf((float)t * 0.1f) * 3.0f), CHASE_SCALE);
            for ( i = 0; i < 3; i++ )
            {
                const int32_t age = (t - 78) - (i * 20);

                if ( (age > 0) && (age < 50) )
                {
                    const int32_t x = 190 + (i * 14);
                    const int32_t y = (floor_y - 10) - age;

                    rect(x, y, 4, 4, COL_PINK);
                    rect(x + 6, y, 4, 4, COL_PINK);
                    rect(x, y + 3, 10, 4, COL_PINK);
                    rect(x + 2, y + 7, 6, 2, COL_PINK);
                    rect(x + 4, y + 9, 2, 2, COL_PINK);
                }
            }
        }
        else
        {
            /* She rises, and where she went a star stays. */
            const int32_t up = (t - 150) * 4;

            if ( 150 == t )
            {
                sparks_burst(230, floor_y + 20, 26, 44U, COL_PALE);
                sfx(SFX_LETTER);
                led_flash(COL_AQUA, 500U);
            }
            if ( ((floor_y + 10) - up) > 70 )
            {
                rect(226, (floor_y + 10) - up, 8, 8, COL_PALE);
                rect(228, (floor_y + 12) - up, 4, 4, KODE_WHITE);
                spark_add(230.0f, (float)((floor_y + 18) - up), 0.0f, 1.0f, 10, 2, COL_PALE);
            }
            else
            {
                const int32_t ray = 3 + (int32_t)((s_game.frame / 6U) % 3U);

                rect(230 - ray, 68, (2 * ray) + 2, 2, KODE_WHITE);
                rect(230, 68 - ray, 2, (2 * ray) + 2, KODE_WHITE);
            }
        }
        groom_owl_draw(hx, (hx < 150) ? (floor_y - step) : floor_y, CHASE_SCALE, (t > 160) && (0 == ((t / 12) % 2)));
        sparks_draw();
        (void)touch_x;
        (void)touch_y;
        if ( (t > CHASE_SKIP_AFTER) && kode_button_was_pressed("top") )
        {
            skip = true;
        }
        led_service();
        frame_end(frame_start);
    }
    sparks_reset();
    led_dark();
}

/* ---- The opening: a room, a visitor, an offer ---- */

/**
 * @brief Draw the ferryman standing, as he is seen in a room.
 * @param fx   Left edge of his robe.
 * @param base The row his robe ends on.
 * @param eyes Colour of his eyes.
 */
static void reaper_draw(int32_t fx, int32_t base, kode_color_t eyes)
{
    const int32_t hem = (int32_t)((s_game.frame / 8U) % 2U) * 2;

    rect(fx + 62, base - 150, 4, 150, COL_FERRY_LOG_LOW);
    rect(fx + 30, base - 154, 36, 5, COL_PEARL);
    rect(fx + 20, base - 150, 14, 5, COL_PEARL);
    rect(fx + 14, base - 145, 9, 6, COL_PEARL);
    rect(fx + 8, base - 86, 44, 86, COL_FERRY_ROBE);
    rect(fx, base - 68, 60, 52, COL_FERRY_ROBE);
    rect(fx, base - 68, 3, 52, COL_FERRY_ROBE_LIT);
    rect(fx + 2, base - 16, 10, 12 + hem, COL_FERRY_ROBE);
    rect(fx + 22, base - 6, 12, 6 - hem, COL_FERRY_ROBE);
    rect(fx + 44, base - 16, 12, 14 + hem, COL_FERRY_ROBE);
    rect(fx + 12, base - 118, 36, 34, COL_FERRY_ROBE);
    rect(fx + 18, base - 125, 24, 7, COL_FERRY_ROBE);
    rect(fx + 12, base - 118, 3, 34, COL_FERRY_ROBE_LIT);
    rect(fx + 17, base - 111, 26, 20, COL_FERRY_VOID);
    rect(fx + 21, base - 104, 6, 5, eyes);
    rect(fx + 33, base - 104, 6, 5, eyes);
    rect(fx + 54, base - 62, 14, 7, COL_PEARL);
}

/**
 * @brief Draw the owl of the opening film, with the face of the moment.
 * @param x    Left edge.
 * @param y    Top.
 * @param mood MOOD_TIRED, MOOD_SHOCK, MOOD_WARY, MOOD_LONGING or MOOD_RESOLVED.
 * @param t    The frame of the film.
 */
static void film_owl_draw(int32_t x, int32_t y, uint8_t mood, int32_t t)
{
    const int32_t s = FILM_OWL;
    const bool blink = (MOOD_TIRED == mood) && (0 == ((t / 46) % 4));

    draw_px(blink ? &s_spr_owl_blink : &s_spr_owl, x, y, s, false, 0U);
    /* Ruffled feathers, and under each eye the purple of too many nights. */
    rect(x + (5 * s), y - s, s, s, COL_FILM_FEATHER);
    rect(x + (9 * s), y - (2 * s), s, 2 * s, COL_FILM_FEATHER);
    rect(x + (11 * s), y - s, s, s, COL_FILM_FEATHER);
    rect(x + (2 * s), y + (8 * s), 5 * s, s, COL_FILM_BAGS);
    rect(x + (9 * s), y + (8 * s), 5 * s, s, COL_FILM_BAGS);
    rect(x + (3 * s), y + (9 * s), 3 * s, s / 2, COL_FILM_BAGS);
    rect(x + (10 * s), y + (9 * s), 3 * s, s / 2, COL_FILM_BAGS);
    if ( (MOOD_TIRED == mood) && (!blink) )
    {
        /* Lids half down. */
        rect(x + (2 * s), y + (4 * s), 5 * s, (3 * s) / 2, COL_FILM_FEATHER);
        rect(x + (9 * s), y + (4 * s), 5 * s, (3 * s) / 2, COL_FILM_FEATHER);
        rect(x + (2 * s), y + (5 * s) + (s / 2), 5 * s, s / 3, COL_FERRY_VOID);
        rect(x + (9 * s), y + (5 * s) + (s / 2), 5 * s, s / 3, COL_FERRY_VOID);
    }
    else if ( MOOD_SHOCK == mood )
    {
        /* Eyes wide, pupils small, a drop of sweat. */
        rect(x + (3 * s), y + (5 * s), 3 * s, 2 * s, KODE_WHITE);
        rect(x + (10 * s), y + (5 * s), 3 * s, 2 * s, KODE_WHITE);
        rect(x + (4 * s), y + (5 * s) + (s / 2), s, s, COL_FERRY_VOID);
        rect(x + (11 * s), y + (5 * s) + (s / 2), s, s, COL_FERRY_VOID);
        rect(x + (15 * s), y + (3 * s) + ((t / 2) % (2 * s)), s, (3 * s) / 2, COL_SKYBLUE);
    }
    else if ( MOOD_WARY == mood )
    {
        /* One lid down, the other eye sidelong at the visitor. */
        rect(x + (9 * s), y + (4 * s), 5 * s, 2 * s, COL_FILM_FEATHER);
        rect(x + (9 * s), y + (6 * s) - (s / 3), 5 * s, s / 3, COL_FERRY_VOID);
        rect(x + (3 * s), y + (5 * s), 3 * s, 2 * s, KODE_WHITE);
        rect(x + (3 * s), y + (5 * s), (3 * s) / 2, 2 * s, COL_FERRY_VOID);
        rect(x + (2 * s), y + (3 * s), 5 * s, s / 2, COL_FERRY_VOID);
    }
    else if ( MOOD_LONGING == mood )
    {
        /* Looking up at her picture, and a tear. */
        rect(x + (3 * s), y + (5 * s), 3 * s, 2 * s, KODE_WHITE);
        rect(x + (10 * s), y + (5 * s), 3 * s, 2 * s, KODE_WHITE);
        rect(x + (3 * s), y + (5 * s), (3 * s) / 2, (3 * s) / 2, COL_FERRY_VOID);
        rect(x + (10 * s), y + (5 * s), (3 * s) / 2, (3 * s) / 2, COL_FERRY_VOID);
        rect(x + (2 * s), y + (3 * s), 2 * s, s / 2, COL_FERRY_VOID);
        rect(x + (4 * s), y + (3 * s) - (s / 2), 3 * s, s / 2, COL_FERRY_VOID);
        rect(x + (9 * s), y + (3 * s) - (s / 2), 3 * s, s / 2, COL_FERRY_VOID);
        rect(x + (12 * s), y + (3 * s), 2 * s, s / 2, COL_FERRY_VOID);
        rect(x + (5 * s), y + (8 * s) + ((t / 2) % (3 * s)), s, (3 * s) / 2, COL_SKYBLUE);
    }
    else if ( MOOD_RESOLVED == mood )
    {
        /* Brows drawn down: made up its mind. */
        rect(x + (2 * s), y + (3 * s), 2 * s, s, COL_FERRY_VOID);
        rect(x + (4 * s), y + (4 * s), 3 * s, s, COL_FERRY_VOID);
        rect(x + (9 * s), y + (4 * s), 3 * s, s, COL_FERRY_VOID);
        rect(x + (12 * s), y + (3 * s), 2 * s, s, COL_FERRY_VOID);
    }
    else
    {
        /* Eyes shut for a blink. */
    }
}

/**
 * @brief Draw a pizza box.
 * @param x    Left edge.
 * @param y    Top of the box.
 * @param open true for a box left open, with what is left of the pizza in it.
 */
static void pizza_draw(int32_t x, int32_t y, bool open)
{
    rect(x, y, 46, 9, COL_FILM_BOX);
    rect(x, y, 46, 2, COL_FILM_BOX_LIT);
    rect(x + 18, y + 3, 10, 4, COL_TOMATO);
    if ( open )
    {
        rect(x - 2, y - 30, 4, 30, COL_FILM_BOX);
        rect(x - 4, y - 32, 6, 4, COL_FILM_BOX_LIT);
        rect(x + 8, y - 4, 22, 4, COL_SUN);
        rect(x + 12, y - 7, 14, 3, COL_SUN);
        rect(x + 14, y - 5, 4, 3, COL_TOMATO);
        rect(x + 22, y - 4, 4, 3, COL_TOMATO);
        rect(x + 30, y - 4, 6, 4, COL_FILM_BOX_LIT);
    }
}

/**
 * @brief Draw a frame of the owl's room: a room nobody has tidied in a long time, and the owl in the middle of it.
 * @param t     The frame of the film.
 * @param dark  true once the lamp has gone out.
 * @param mood  The owl's face.
 * @param idle  true while the owl still drinks and smokes; false once it has put both down.
 */
static void room_draw(int32_t t, bool dark, uint8_t mood, bool idle)
{
    const bool flash = (!dark) && ((t % 170) > 164);
    const kode_color_t wall = flash ? COL_ROOM_FLASH : (dark ? COL_ROOM_WALL_LOW : COL_ROOM_WALL);
    const int32_t sip = (idle && ((t % 130) > 96)) ? 1 : 0;
    const int32_t ball_x = 66 + (((t % 72) < 36) ? (t % 36) : (36 - (t % 36)));
    const int32_t ball_y = 224 + ((((t * 2) % 60) < 30) ? ((t * 2) % 30) : (30 - ((t * 2) % 30)));
    const int32_t swing = dark ? (int32_t)(sinf((float)t * 0.25f) * 10.0f) : (int32_t)(sinf((float)t * 0.05f) * 2.0f);
    const int32_t back = (MOOD_SHOCK == mood) ? 6 : 0;
    const int32_t rise = (MOOD_RESOLVED == mood) ? 8 : 0;
    const int32_t drip = (t * 3) % 150;
    int32_t i;

    rect(0, FILM_TOP, GLASS_W, 250, wall);
    /* Paper coming off the wall, a stain, a web in the corner. */
    for ( i = 0; i < 6; i++ )
    {
        rect(i * 70, FILM_TOP, 2, 250, COL_ROOM_EDGE);
    }
    rect(160, FILM_TOP + 20, 30, 44, COL_ROOM_WALL_LOW);
    rect(166, FILM_TOP + 60, 18, 12, COL_ROOM_WALL_LOW);
    for ( i = 0; i < 6; i++ )
    {
        rect(i * 7, FILM_TOP + 34 - (i * 6), 8, 1, COL_GREY);
        rect(i * 7, FILM_TOP, 1, 36 - (i * 6), COL_GREY);
    }
    rect(0, FILM_TOP + 250, GLASS_W, FILM_BOTTOM - (FILM_TOP + 250), COL_ROOM_FLOOR);
    rect(0, FILM_TOP + 250, GLASS_W, 3, COL_ROOM_EDGE);
    for ( i = 0; i < 5; i++ )
    {
        rect(i * 90, FILM_TOP + 253, 2, FILM_BOTTOM - (FILM_TOP + 253), COL_ROOM_WALL_LOW);
    }
    /* The window: night, far lights, rain, now and then lightning; a curtain that stirs. */
    rect(36, 86, 118, 128, COL_FERRY_VOID);
    rect(42, 92, 106, 116, flash ? KODE_WHITE : COL_ROOM_NIGHT);
    for ( i = 0; i < 6; i++ )
    {
        rect(48 + ((i * 37) % 92), 176 + ((i * 13) % 26), 4, 4, (0U == (((s_game.frame / 20U) + (uint32_t)i) % 4U)) ? COL_ROOM_NIGHT : COL_CITY_LIT);
    }
    for ( i = 0; i < 12; i++ )
    {
        rect(46 + ((i * 23) % 98), 94 + (((i * 41) + (t * 9)) % 104), 2, 8, COL_SKYBLUE);
    }
    rect(93, 92, 4, 116, COL_FERRY_VOID);
    rect(42, 146, 106, 4, COL_FERRY_VOID);
    rect(30, 80, 130, 6, COL_FERRY_LOG_LOW);
    for ( i = 0; i < 4; i++ )
    {
        rect(134 + (i * 6) + ((i * (int32_t)(sinf((float)t * 0.07f) * 3.0f)) / 3), 86, 6, 120 + (i * 4), (0 == (i % 2)) ? COL_ROOM_CHAIR : COL_ROOM_CHAIR_LIT);
    }
    /* Her picture, hanging a little crooked, and a calendar with the days crossed off. */
    rect(196, 96, 60, 66, COL_FERRY_LOG);
    rect(201, 101, 50, 56, (MOOD_LONGING == mood) ? COL_ROOM_GLOW : COL_ROOM_NIGHT);
    pale_owl_paint(210, 112, 2);
    rect(224, 90, 4, 6, COL_GREY);
    rect(370, 96, 30, 40, KODE_WHITE);
    rect(370, 96, 30, 8, COL_TOMATO);
    for ( i = 0; i < 12; i++ )
    {
        rect(373 + ((i % 4) * 7), 108 + ((i / 4) * 9), 4, 4, COL_FERRY_VOID);
    }
    /* A clock whose weight still swings. */
    rect(272, 108, 22, 22, COL_FERRY_LOG_LOW);
    rect(275, 111, 16, 16, COL_PEARL);
    rect(282, 113, 2, 7, COL_FERRY_VOID);
    rect(282, 118, 6, 2, COL_FERRY_VOID);
    rect(282 + (int32_t)(sinf((float)t * 0.2f) * 6.0f), 130, 2, 16, COL_FERRY_LOG_LOW);
    rect(280 + (int32_t)(sinf((float)t * 0.2f) * 8.0f), 146, 6, 6, COL_SUN);
    /* The lamp, on a cord that swings when the door opens. */
    rect(318 + (swing / 3), FILM_TOP, 2, 30, COL_FERRY_VOID);
    rect(304 + swing, FILM_TOP + 30, 30, 12, dark ? COL_FERRY_VOID : COL_SUN);
    if ( (!dark) && (0U != ((s_game.frame / 3U) % 23U)) )
    {
        rect(294 + swing, FILM_TOP + 42, 50, 4, COL_ROOM_GLOW);
        rect(284 + swing, FILM_TOP + 46, 70, 2, COL_ROOM_GLOW);
    }
    /* A drip from the ceiling into a pan. */
    rect(186, FILM_TOP + drip, 2, 6, COL_SKYBLUE);
    rect(176, 330, 24, 8, COL_GREY);
    if ( drip > 140 )
    {
        rect(172, 326, 4, 3, COL_SKYBLUE);
        rect(200, 326, 4, 3, COL_SKYBLUE);
    }
    /* The old set on its crate: two bats and a ball; when he comes in, only snow. Its light on the floor. */
    rect(46, 272, 92, 38, COL_FERRY_LOG_LOW);
    rect(52, 210, 80, 64, COL_ROOM_SET);
    rect(60, 218, 52, 46, COL_BLACK);
    if ( dark )
    {
        for ( i = 0; i < 14; i++ )
        {
            rect(60 + (int32_t)kode_random(0U, 46U), 218 + (int32_t)kode_random(0U, 42U), 6, 2, (0 == (i % 2)) ? KODE_WHITE : COL_GREY);
        }
    }
    else
    {
        rect(63, ball_y - 4, 3, 12, KODE_WHITE);
        rect(106, (254 - (ball_y - 224)) - 4, 3, 12, KODE_WHITE);
        rect(ball_x, ball_y, 3, 3, KODE_WHITE);
    }
    rect(118, 224, 8, 8, COL_GREY);
    rect(118, 240, 8, 8, COL_GREY);
    rect(70, 196, 2, 14, COL_GREY);
    rect(98, 192, 2, 18, COL_GREY);
    if ( 0U == ((s_game.frame / 5U) % 2U) )
    {
        rect(40, 314, 110, 10, COL_ROOM_EDGE);
    }
    /* The floor: pizza boxes, bottles, cans, paper, a sock, a heap of clothes; flies over the pizza. */
    pizza_draw(20, 356, false);
    pizza_draw(24, 346, false);
    pizza_draw(120, 366, true);
    pizza_draw(300, 372, true);
    for ( i = 0; i < 2; i++ )
    {
        rect(140 + (int32_t)(cosf(((float)t * 0.3f) + (float)(i * 3)) * 16.0f), 344 + (int32_t)(sinf(((float)t * 0.4f) + (float)(i * 2)) * 8.0f), 2, 2,
             COL_FERRY_VOID);
    }
    rect(176, 300, 8, 22, COL_ROOM_BOTTLE);
    rect(178, 292, 4, 8, COL_ROOM_BOTTLE);
    rect(204, 336, 24, 8, COL_ROOM_BOTTLE);
    rect(228, 338, 8, 4, COL_ROOM_BOTTLE);
    rect(90, 380, 8, 20, COL_ROOM_BOTTLE);
    rect(92, 372, 4, 8, COL_ROOM_BOTTLE);
    rect(250, 378, 10, 14, COL_GREY);
    rect(266, 384, 14, 10, COL_GREY);
    rect(196, 380, 7, 7, KODE_WHITE);
    rect(70, 338, 6, 6, KODE_WHITE);
    rect(240, 352, 6, 6, COL_PEARL);
    rect(364, 344, 8, 8, KODE_WHITE);
    rect(380, 350, 22, 30, COL_FERRY_FAR);
    rect(374, 362, 34, 20, COL_CITY_FAR);
    rect(384, 344, 16, 8, COL_TOMATO);
    rect(210, 364, 18, 6, COL_AQUA);
    rect(224, 358, 6, 8, COL_AQUA);
    /* The chair, worn through at one arm, and the owl in it. */
    rect(232, 190, 120, 80, COL_ROOM_CHAIR);
    rect(222, 250, 140, 66, COL_ROOM_CHAIR);
    rect(222, 236, 22, 60, COL_ROOM_CHAIR_LIT);
    rect(340, 236, 22, 60, COL_ROOM_CHAIR_LIT);
    rect(346, 244, 10, 8, COL_PEARL);
    rect(240, 198, 16, 3, COL_ROOM_CHAIR_LIT);
    rect(232, 316, 10, 12, COL_FERRY_VOID);
    rect(342, 316, 10, 12, COL_FERRY_VOID);
    film_owl_draw(260 + back, 208 - rise, mood, t);
    if ( MOOD_SHOCK == mood )
    {
        mark_draw(300, 170, MARK_ALERT, t);
    }
    else if ( MOOD_WARY == mood )
    {
        mark_draw(300, 172, MARK_ASK, t);
    }
    else
    {
        /* Nothing to say. */
    }
    if ( idle )
    {
        const bool held = (MOOD_TIRED == mood);

        rect((330 + back) - (sip * 22), 236 - (sip * 14), 9, 24, COL_ROOM_BOTTLE);
        rect((332 + back) - (sip * 22), 226 - (sip * 14), 5, 10, COL_ROOM_BOTTLE);
        if ( held )
        {
            rect(240, 262, 18, 3, KODE_WHITE);
            rect(236, 262, 4, 3, (0U == ((s_game.frame / 6U) % 3U)) ? COL_SUN : COL_TOMATO);
        }
        else
        {
            /* Dropped at the knock; it smoulders on the floor. */
            rect(214, 326, 18, 3, KODE_WHITE);
            rect(210, 326, 4, 3, COL_TOMATO);
        }
        for ( i = 0; i < 6; i++ )
        {
            const int32_t up = (t + (i * 19)) % 114;

            rect((held ? 234 : 208) + (int32_t)(sinf(((float)up * 0.08f) + (float)i) * 8.0f), (held ? 256 : 320) - up, 4 + (up / 16), 4 + (up / 16),
                 (up < 60) ? COL_ROOM_SMOKE : COL_ROOM_SMOKE_LOW);
        }
    }
    else
    {
        /* Put down, for good. */
        rect(366, 300, 9, 24, COL_ROOM_BOTTLE);
        rect(368, 290, 5, 10, COL_ROOM_BOTTLE);
        rect(214, 326, 18, 3, KODE_WHITE);
    }
    /* A side table with an ashtray that was full long ago. */
    rect(366, 262, 40, 6, COL_FERRY_LOG_LOW);
    rect(382, 268, 6, 48, COL_FERRY_LOG_LOW);
    rect(372, 254, 26, 8, COL_GREY);
    for ( i = 0; i < 4; i++ )
    {
        rect(374 + (i * 6), 248 + ((i % 2) * 2), 3, 7, KODE_WHITE);
    }
    if ( dark )
    {
        /* Cold comes in along the floor with him. */
        for ( i = 0; i < 4; i++ )
        {
            const int32_t w = 120 + (i * 30);

            rect(GLASS_W - (((t * (2 + i)) + (i * 90)) % (GLASS_W + w)), 300 + (i * 22), w, 6, (0 == (i % 2)) ? COL_FERRY_FOG : COL_FERRY_FOG_LOW);
        }
    }
}

/**
 * @brief The film the game opens with: the owl alone in its room, the ferryman at the door, and what he offers.
 *
 * The top button or a tap goes on to the next part; the game begins when it ends.
 */
static void show_opening(void)
{
    /* What is written under the picture, and from which frame on. */
    static const struct { int16_t from; const char *a; const char *b; } lines[FILM_LINES] = {
        { 20, "SINCE SHE WENT, EVERY", "NIGHT IS THE SAME NIGHT." },
        { 200, "KNOCK. KNOCK.", NULL },
        { 300, "LITTLE OWL. I FERRY", "WHAT IS LOST." },
        { 420, "COME BACK WITH ME. BACK", "THROUGH THE OLD GAMES." },
        { 540, "WIN THEM ALL, AND WHAT YOU", "LOST IS YOURS AGAIN." },
        { 660, "THE OWL PUT DOWN ITS GLASS.", NULL }
    };
    int32_t line = -1;
    int32_t t;
    int32_t i;

    snd_music(&s_trk_ferry);
    led_dark();
    snd_ambience(AMB_RAIN);
    led_glow(GLOW_FIRE);
    sparks_reset();
    s_game.daysun = false;
    s_game.clip_top = 0;
    rect(0, 0, GLASS_W, GLASS_H, COL_BLACK);
    buttons_flush();
    for ( t = 0; t < FILM_FRAMES; t++ )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const bool knock = (200 == t) || (216 == t) || (236 == t) || (252 == t);
        const bool dark = (t >= 268);
        int16_t touch_x = 0;
        int16_t touch_y = 0;

        exit_if_asked();
        if ( t < 720 )
        {
            uint8_t mood = MOOD_TIRED;

            if ( t >= 660 )
            {
                mood = MOOD_RESOLVED;
            }
            else if ( t >= 540 )
            {
                mood = MOOD_LONGING;
            }
            else if ( t >= 300 )
            {
                mood = MOOD_WARY;
            }
            else if ( t >= 200 )
            {
                mood = MOOD_SHOCK;
            }
            else
            {
                /* Alone still. */
            }
            if ( (!dark) && (165 == (t % 170)) )
            {
                snd_thunder();
            }
            if ( 268 == t )
            {
                /* The lamp goes out, in the room and on top of the board. */
                led_glow(GLOW_RAIN);
            }
            room_draw(t, dark, mood, t < 660);
            if ( knock )
            {
                sfx(SFX_BRICK);
                buzz("click");
            }
            if ( t >= 262 )
            {
                /* The door opens on a pale light, and he comes in out of it. */
                int32_t fx = GLASS_W - ((t - 262) * 3);

                if ( fx < 330 )
                {
                    fx = 330;
                }
                rect(372, 150, 38, 164, COL_FERRY_MOON);
                rect(366, 150, 6, 164, COL_FERRY_LOG_LOW);
                if ( t >= 540 )
                {
                    /* His hand, held out with the offer. */
                    rect(206, 256, 26, 7, COL_FERRY_ROBE);
                    rect(232, 256, 10, 6, COL_PEARL);
                    rect(242, 254, 5, 3, COL_PEARL);
                }
                reaper_draw(fx - ((t >= 300) ? 192 : ((t > 262) ? (((t - 262) * 192) / 38) : 0)), 318,
                            ((t >= 300) && (0U == ((s_game.frame / 4U) % 2U)) && (t < 660)) ? KODE_WHITE : COL_AQUA);
            }
        }
        else
        {
            /* The old set fills the glass: snow, then white, then nothing. */
            const int32_t grow = t - 720;

            if ( grow < 40 )
            {
                rect(86 - (grow * 3), 241 - (grow * 5), 6 + (grow * 12), 6 + (grow * 10), KODE_WHITE);
                for ( i = 0; i < 40; i++ )
                {
                    rect((int32_t)kode_random(0U, (uint32_t)GLASS_W - 8U), (int32_t)kode_random((uint32_t)FILM_TOP, (uint32_t)FILM_BOTTOM - 4U), 8, 3,
                         (0 == (i % 2)) ? COL_BLACK : COL_GREY);
                }
                if ( 0 == grow )
                {
                    sfx(SFX_WHOOSH);
                    led_flash(KODE_WHITE, 600U);
                }
            }
            else
            {
                rect(0, FILM_TOP, GLASS_W, FILM_BOTTOM - FILM_TOP, (grow < 52) ? KODE_WHITE : COL_BLACK);
            }
        }
        /* The black above and below, as in a film, and the words. */
        rect(0, 0, GLASS_W, FILM_TOP, COL_BLACK);
        rect(0, FILM_BOTTOM, GLASS_W, GLASS_H - FILM_BOTTOM, COL_BLACK);
        for ( i = 0; i < FILM_LINES; i++ )
        {
            if ( t >= (int32_t)lines[i].from )
            {
                line = i;
            }
        }
        if ( (line >= 0) && (t < 720) )
        {
            (void)text_draw(lines[line].a, 24, FILM_BOTTOM + 14, (t - (int32_t)lines[line].from) * 2, COL_PEARL);
            if ( NULL != lines[line].b )
            {
                (void)text_draw(lines[line].b, 24, FILM_BOTTOM + 38, ((t - (int32_t)lines[line].from) * 2) - 24, COL_PEARL);
            }
        }
        if ( (t > 10) && (kode_button_was_pressed("top") || kode_touch_read(&touch_x, &touch_y)) )
        {
            /* On to the next words, or out of the film from its last part. */
            int32_t next = FILM_FRAMES;

            for ( i = FILM_LINES - 1; i >= 0; i-- )
            {
                if ( (int32_t)lines[i].from > t )
                {
                    next = (int32_t)lines[i].from;
                }
            }
            if ( (next < FILM_FRAMES) && (next >= 262) && (t < 262) )
            {
                next = 200;
            }
            t = (next > t) ? (next - 1) : t;
            buttons_flush();
            hold(120U);
        }
        frame_end(frame_start);
    }
    snd_ambience(AMB_NONE);
    led_glow(GLOW_NONE);
    led_dark();
}

/* ---- The nest: what feathers buy, and what the owl wears at home ---- */

/**
 * @brief Draw the nest: the hollow, what was bought for it, and the owl in the outfit it wears at home.
 * @param shut true for the owl's eyes shut.
 */
static void nest_draw(bool shut)
{
    const int32_t have = s_game.nest;
    int32_t i;

    rect(18, 64, 374, 326, COL_NEST_WOOD);
    rect(32, 78, 346, 298, COL_NEST_WALL);
    rect(32, 330, 346, 46, COL_NEST_FLOOR);
    if ( have > 5 )
    {
        /* A window on the night. */
        rect(146, 88, 118, 58, COL_NEST_WOOD);
        rect(152, 94, 106, 46, COL_ROOM_NIGHT);
        rect(232, 100, 12, 12, COL_PEARL);
        for ( i = 0; i < 6; i++ )
        {
            rect(158 + ((i * 29) % 66), 100 + ((i * 17) % 32), 2, 2, KODE_WHITE);
        }
        rect(203, 94, 4, 46, COL_NEST_WOOD);
    }
    if ( have > 3 )
    {
        /* A shelf of books. */
        rect(296, 136, 70, 6, COL_NEST_WOOD);
        for ( i = 0; i < 6; i++ )
        {
            rect(300 + (i * 10), 112 + ((i % 3) * 3), 8, 24 - ((i % 3) * 3), (0 == (i % 3)) ? COL_TOMATO : ((1 == (i % 3)) ? COL_AQUA : COL_SUN));
        }
    }
    if ( have > 4 )
    {
        /* A record player on a ledge; the record turns. */
        rect(42, 136, 60, 6, COL_NEST_WOOD);
        rect(48, 118, 46, 18, COL_FERRY_ROBE);
        rect(56, 112, 26, 6, COL_BLACK);
        rect(66 + ((int32_t)((s_game.frame / 6U) % 2U) * 4), 113, 4, 4, COL_TOMATO);
        rect(86, 106, 2, 12, COL_PEARL);
    }
    if ( have > 7 )
    {
        /* Her portrait. */
        rect(42, 160, 52, 60, COL_FERRY_LOG);
        rect(46, 164, 44, 52, COL_ROOM_NIGHT);
        pale_owl_paint(52, 174, 2);
    }
    if ( have > 6 )
    {
        /* A fireplace, lit. */
        rect(300, 196, 70, 104, COL_NEST_WOOD);
        rect(308, 214, 54, 86, COL_BLACK);
        for ( i = 0; i < 4; i++ )
        {
            const int32_t tall = 18 + (int32_t)(((s_game.frame / 4U) + (uint32_t)(i * 3)) % 4U) * 8;

            rect(314 + (i * 11), 298 - tall, 9, tall, (0 == (i % 2)) ? COL_ORANGE : COL_SUN);
        }
        rect(296, 190, 78, 8, COL_FERRY_LOG_LIT);
    }
    if ( have > 0 )
    {
        /* A rug. */
        rect(96, 338, 218, 16, COL_TOMATO);
        rect(96, 343, 218, 2, COL_SUN);
        rect(96, 349, 218, 2, COL_SUN);
    }
    if ( have > 1 )
    {
        /* A lamp. */
        rect(64, 240, 4, 92, COL_FERRY_VOID);
        rect(52, 330, 28, 6, COL_FERRY_VOID);
        rect(48, 228, 36, 8, COL_ROOM_GLOW);
        rect(52, 236, 28, 20, COL_SUN);
    }
    if ( have > 2 )
    {
        /* A fern in a pot. */
        rect(322, 312, 30, 24, COL_BNC_BRICK);
        for ( i = 0; i < 5; i++ )
        {
            rect(318 + (i * 8), 284 + ((i % 2) * 8) + (((i * 3) % 4) * 2), 6, 30 - ((i % 2) * 8), (0 == (i % 2)) ? COL_GRASS_LIT : COL_GRASS_LOW);
        }
    }
    big_owl_draw((GLASS_W - ((int32_t)s_big_owl.w * 4)) / 2, 150, 4, s_looks[s_game.wear], shut);
}

/**
 * @brief The nest: spend feathers on the next thing for it, and choose what the owl wears at home.
 *
 * The top button buys; Left and Right go through the outfits of the games that have a star. The bottom button leaves.
 */
static void show_nest(void)
{
    static const char * const things[NEST_THINGS] = { "A RUG", "A LAMP", "A FERN", "A SHELF OF BOOKS", "A RECORD PLAYER", "A WINDOW",
                                                      "A FIREPLACE", "HER PORTRAIT" };
    static const uint16_t costs[NEST_THINGS] = { 20U, 40U, 60U, 90U, 120U, 160U, 220U, 300U };
    bool fresh = true;

    s_game.daysun = false;
    s_game.clip_top = 0;
    snd_music(&s_trk_menu);
    if ( s_game.nest > 6 )
    {
        snd_ambience(AMB_FIRE);
        led_glow(GLOW_FIRE);
    }
    sky_set(s_night);
    draw_centred(&s_txt_nest, 22, 3, COL_PEARL);
    buttons_flush();
    s_game.touch_was = true;
    for ( ;; )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const bool shut = ((s_game.frame % (uint32_t)BLINK_EVERY) < (uint32_t)BLINK_FRAMES);
        int32_t step = 0;
        bool buy = kode_button_was_pressed("top");
        int16_t touch_x = 0;
        int16_t touch_y = 0;

        exit_if_asked();
        if ( kode_button_was_pressed("left") )
        {
            step = -1;
        }
        if ( kode_button_was_pressed("right") )
        {
            step = 1;
        }
        if ( touch_began(&touch_x, &touch_y) )
        {
            if ( (int32_t)touch_y > 396 )
            {
                buy = true;
            }
            else
            {
                step = ((int32_t)touch_x < (GLASS_W / 2)) ? -1 : 1;
            }
        }
        if ( 0 != step )
        {
            /* On to the next outfit that is open: a game's own, once the game has a star. */
            int32_t tries;

            for ( tries = 0; tries < LEVELS; tries++ )
            {
                s_game.wear = (s_game.wear + step + LEVELS) % LEVELS;
                if ( (0 == s_game.wear) || (stars_of(s_game.wear + 1, NULL) > 0) )
                {
                    break;
                }
            }
            save_write();
            sfx(SFX_TICK);
            fresh = true;
        }
        if ( buy && (s_game.nest < NEST_THINGS) )
        {
            if ( s_game.feathers >= (uint32_t)costs[s_game.nest] )
            {
                s_game.feathers -= (uint32_t)costs[s_game.nest];
                s_game.nest++;
                if ( s_game.nest > 6 )
                {
                    snd_ambience(AMB_FIRE);
                    led_glow(GLOW_FIRE);
                }
                save_write();
                buzz("success");
                sfx(SFX_LETTER);
                led_flash(COL_SUN, 400U);
            }
            else
            {
                buzz("error");
                sfx(SFX_HIT);
            }
            fresh = true;
        }
        nest_draw(shut);
        if ( fresh )
        {
            sky_fill(0, 394, GLASS_W, GLASS_H - 394);
            draw_px(&s_spr_feather, 52, 402, 2, false, 0U);
            (void)draw_number(s_game.feathers, 52 + 22 + (14 * 5), 404, LABEL_SCALE, COL_SUN);
            if ( s_game.nest < NEST_THINGS )
            {
                (void)text_draw(things[s_game.nest], 160, 404, 99, COL_PEARL);
                (void)text_draw("COSTS", 100, 430, 99, COL_FERRY_INK);
                (void)draw_number((uint32_t)costs[s_game.nest], 250, 430, LABEL_SCALE, (s_game.feathers >= (uint32_t)costs[s_game.nest]) ? COL_LIME : COL_TOMATO);
            }
            else
            {
                text_centred("THE NEST IS WHOLE", 430, COL_SUN);
            }
            fresh = false;
        }
        led_service();
        frame_end(frame_start);
    }
}

/* ---- The first game: two bats and a ball, in black and white ---- */

/**
 * @brief Play a stage of the first game: first to OLD_POINTS wins it; every point let through costs a life.
 * @return true when the player won the stage.
 */
static bool old_play(void)
{
    const float serve = 4.6f + (0.6f * (float)(s_game.round - 1));
    const float wit = 2.6f + (0.5f * (float)(s_game.round - 1));
    float bat = 260.0f;
    float foe = 260.0f;
    float x = (float)(GLASS_W / 2);
    float y = 280.0f;
    float vx = serve;
    float vy = 2.0f;
    int32_t mine = 0;
    int32_t wait = 30;
    int32_t i;

    snd_music(NULL);
    lives_begin();
    s_game.daysun = false;
    s_game.clip_top = 0;
    led_dark();
    buttons_flush();
    while ( (s_game.lives > 0) && (mine < OLD_POINTS) )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const kode_buttons_t pad = kode_button_read_all();
        int16_t touch_x = 0;
        int16_t touch_y = 0;

        exit_if_asked();
        if ( pad.up )
        {
            bat -= 6.0f;
        }
        if ( pad.down )
        {
            bat += 6.0f;
        }
        if ( kode_touch_read(&touch_x, &touch_y) )
        {
            bat += (((float)touch_y - ((float)OLD_BAT_H / 2.0f)) - bat) * 0.4f;
        }
        if ( bat < (float)OLD_TOP )
        {
            bat = (float)OLD_TOP;
        }
        if ( bat > (float)(OLD_BOTTOM - OLD_BAT_H) )
        {
            bat = (float)(OLD_BOTTOM - OLD_BAT_H);
        }
        if ( wait > 0 )
        {
            wait--;
        }
        else
        {
            const float aim = (y + ((float)OLD_BALL / 2.0f)) - ((float)OLD_BAT_H / 2.0f);

            /* The other bat follows the ball when it comes its way, no faster than its wit. */
            if ( vx > 0.0f )
            {
                if ( aim > (foe + wit) )
                {
                    foe += wit;
                }
                else if ( aim < (foe - wit) )
                {
                    foe -= wit;
                }
                else
                {
                    foe = aim;
                }
            }
            if ( foe < (float)OLD_TOP )
            {
                foe = (float)OLD_TOP;
            }
            if ( foe > (float)(OLD_BOTTOM - OLD_BAT_H) )
            {
                foe = (float)(OLD_BOTTOM - OLD_BAT_H);
            }
            x += vx;
            y += vy;
            if ( (y < (float)OLD_TOP) || (y > (float)(OLD_BOTTOM - OLD_BALL)) )
            {
                vy = -vy;
                y += vy;
                sfx(SFX_TICK);
            }
            if ( (vx < 0.0f) && (x < 32.0f) && (x > 14.0f) && ((y + (float)OLD_BALL) > bat) && (y < (bat + (float)OLD_BAT_H)) )
            {
                /* Off the player's bat: the further from its middle, the steeper, and a little faster each time. */
                vx = -vx * 1.04f;
                vy = (((y + ((float)OLD_BALL / 2.0f)) - (bat + ((float)OLD_BAT_H / 2.0f))) / ((float)OLD_BAT_H / 2.0f)) * 5.0f;
                x = 32.0f;
                s_game.score += 2U * (uint32_t)s_game.round;
                sfx(SFX_BOUNCE);
                buzz("tick");
            }
            if ( (vx > 0.0f) && ((x + (float)OLD_BALL) > (float)(GLASS_W - 32)) && (x < (float)(GLASS_W - 14)) && ((y + (float)OLD_BALL) > foe)
                 && (y < (foe + (float)OLD_BAT_H)) )
            {
                vx = -vx;
                vy += (float)((int32_t)kode_random(0U, 20U) - 10) / 10.0f;
                x = (float)(GLASS_W - 32 - OLD_BALL);
                sfx(SFX_BOUNCE);
            }
            if ( (x < -20.0f) || (x > (float)(GLASS_W + 20)) )
            {
                if ( x < 0.0f )
                {
                    s_game.lives--;
                    buzz("error");
                    sfx(SFX_HIT);
                }
                else
                {
                    mine++;
                    s_game.score += 40U * (uint32_t)s_game.round;
                    buzz("double");
                    sfx(SFX_PICK);
                }
                vx = (x < 0.0f) ? serve : -serve;
                x = (float)(GLASS_W / 2);
                y = 280.0f;
                vy = (float)((int32_t)kode_random(0U, 60U) - 30) / 10.0f;
                wait = 30;
            }
        }
        /* The court: white on black, and nothing else. */
        rect(0, 0, GLASS_W, GLASS_H, COL_BLACK);
        rect(0, OLD_TOP - 6, GLASS_W, 4, KODE_WHITE);
        rect(0, OLD_BOTTOM + 2, GLASS_W, 4, KODE_WHITE);
        for ( i = 0; i < 12; i++ )
        {
            rect((GLASS_W / 2) - 2, OLD_TOP + 4 + (i * 30), 4, 16, COL_GREY);
        }
        (void)draw_number((uint32_t)mine, (GLASS_W / 2) - 40, 40, 5, KODE_WHITE);
        (void)draw_number((uint32_t)(LIVES - s_game.lives), (GLASS_W / 2) + 80, 40, 5, KODE_WHITE);
        (void)draw_number(s_game.score, GLASS_W - 30, 84, LABEL_SCALE, COL_GREY);
        rect(20, (int32_t)bat, OLD_BAT_W, OLD_BAT_H, KODE_WHITE);
        rect(GLASS_W - 20 - OLD_BAT_W, (int32_t)foe, OLD_BAT_W, OLD_BAT_H, KODE_WHITE);
        if ( (0 == wait) || (0 == ((wait / 5) % 2)) )
        {
            rect((int32_t)x, (int32_t)y, OLD_BALL, OLD_BALL, KODE_WHITE);
        }
        frame_end(frame_start);
    }
    return (mine >= OLD_POINTS);
}

/**
 * @brief The first game from the menu: stage after stage until the lives run out, then its own plain ending.
 */
static void old_arcade(void)
{
    for ( ;; )
    {
        uint32_t waited = 0U;

        s_game.mode = MODE_ARCADE;
        s_game.level = OLD_GAME;
        s_game.score = 0U;
        s_game.round = 1;
        s_game.clip_top = 0;
        rect(0, 0, GLASS_W, GLASS_H, COL_BLACK);
        text_centred("THE FIRST GAME", 200, KODE_WHITE);
        text_centred("BEFORE THE OWL,", 250, COL_GREY);
        text_centred("THERE WAS THIS.", 274, COL_GREY);
        hold(1800U);
        while ( old_play() )
        {
            s_game.round++;
        }
        if ( s_game.score > s_game.old_best )
        {
            s_game.old_best = s_game.score;
        }
        s_game.feathers += s_game.score / 20U;
        save_write();
        rect(0, 0, GLASS_W, GLASS_H, COL_BLACK);
        text_centred("GAME OVER", 160, KODE_WHITE);
        number_centred(s_game.score, 210, 5, KODE_WHITE);
        text_centred("BEST", 290, COL_GREY);
        number_centred(s_game.old_best, 316, 3, COL_GREY);
        text_centred("TOP BUTTON, AGAIN", 400, COL_GREY);
        buttons_flush();
        while ( (waited < 600U) || (!go_on_pressed()) )
        {
            const uint32_t frame_start = kode_uptime_ms();

            exit_if_asked();
            frame_end(frame_start);
            waited += FRAME_MS;
        }
    }
}

/* ---- A rush: three games in a row on one set of lives ---- */

/**
 * @brief A rush: three games picked by chance, one stage of each, the lives carried from one into the next.
 */
static void rush_play(void)
{
    int32_t games[3] = { 0, 0, 0 };
    uint32_t waited = 0U;
    bool alive = true;
    int32_t i;

    for ( i = 0; i < 3; i++ )
    {
        bool again = true;

        while ( again )
        {
            /* Only games the story has reached; with fewer than three of them, one may come twice. */
            games[i] = (int32_t)kode_random(1U, (uint32_t)s_game.reached);
            again = (s_game.reached >= 3) && (((i > 0) && (games[i] == games[0])) || ((i > 1) && (games[i] == games[1])));
        }
    }
    s_game.score = 0U;
    s_game.round = 1;
    for ( i = 0; (i < 3) && alive; i++ )
    {
        s_game.level = games[i];
        s_game.mode = MODE_ARCADE;
        show_intro(games[i], false);
        /* Played as in the story, where every game has an end. */
        s_game.mode = MODE_STORY;
        s_game.keep_lives = (i > 0);
        alive = level_play(games[i]);
        s_game.keep_lives = false;
    }
    s_game.mode = MODE_ARCADE;
    if ( alive )
    {
        s_game.score += 100U * (uint32_t)s_game.lives;
    }
    if ( s_game.score > s_game.rush_best )
    {
        s_game.rush_best = s_game.score;
    }
    s_game.feathers += s_game.score / 10U;
    save_write();
    snd_music(NULL);
    led_dark();
    s_game.clip_top = 0;
    sky_set(s_night);
    draw_centred(&s_txt_rush, 50, 4, COL_PEARL);
    text_centred(alive ? "ALL THREE" : "DOWN", 130, alive ? COL_LIME : COL_TOMATO);
    number_centred(s_game.score, 180, 5, COL_PEARL);
    text_centred("BEST", 262, COL_AQUA);
    number_centred(s_game.rush_best, 288, 3, COL_AQUA);
    draw_px(&s_spr_feather, 150, 348, 3, false, 0U);
    (void)draw_number(s_game.score / 10U, 270, 352, 3, COL_SUN);
    sfx(alive ? SFX_LETTER : SFX_OVER);
    buttons_flush();
    while ( (waited < 800U) || (!go_on_pressed()) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        frame_end(frame_start);
        waited += FRAME_MS;
    }
}

/**
 * @brief The last scene: the owl comes home, tidies the room it had let go, sits down, and looks up at her star in peace.
 */
static void show_home(void)
{
    /* What lies about the room, in the order the owl clears it away: where, and what. */
    static const struct { int16_t x; int16_t y; uint8_t kind; } things[HOME_THINGS] = {
        { 20, 356, HOME_BOX }, { 90, 380, HOME_BOTTLE }, { 120, 366, HOME_PIZZA }, { 176, 300, HOME_BOTTLE }, { 176, 330, HOME_PAN },
        { 204, 336, HOME_FLAT }, { 250, 378, HOME_CAN }, { 300, 372, HOME_PIZZA }, { 364, 344, HOME_PAPER }, { 374, 356, HOME_HEAP }
    };
    /* What is written under the picture, and from which frame on. */
    static const struct { int16_t from; const char *a; const char *b; } lines[HOME_LINES] = {
        { 14, "HOME. THE SAME ROOM.", "NOT THE SAME OWL." },
        { 110, "ONE THING AT A TIME.", NULL },
        { 420, "THE RAIN HAS STOPPED.", NULL },
        { 520, "SHE IS UP THERE.", "HE KNOWS WHICH ONE." },
        { 640, "GOOD NIGHT, LITTLE STAR.", NULL }
    };
    bool skip = false;
    int32_t t;
    int32_t i;

    snd_music(&s_trk_warm);
    snd_ambience(AMB_NIGHT);
    led_glow(GLOW_NIGHT);
    led_dark();
    sparks_reset();
    s_game.daysun = false;
    s_game.clip_top = 0;
    buttons_flush();
    for ( t = 0; (t < HOME_FRAMES) && (!skip); t++ )
    {
        const uint32_t frame_start = kode_uptime_ms();
        const int32_t slot = (t - HOME_CLEAN_FROM) / HOME_SLOT;
        const int32_t into = (t - HOME_CLEAN_FROM) % HOME_SLOT;
        const bool lit = (t >= HOME_LAMP_AT);
        const bool open = (t >= HOME_WINDOW_AT);
        const bool sits = (t >= HOME_SIT_AT);
        const kode_color_t wall = lit ? 0x3E4258U : color_mix(COL_ROOM_WALL_LOW, COL_ROOM_WALL, (t > 300) ? 300 : t, 300);
        const kode_color_t floor = lit ? 0x2E2620U : COL_ROOM_FLOOR;
        int32_t gone = 0;
        int32_t owl_x = -70;
        bool walks = true;
        int32_t line = -1;
        int32_t bars = 0;

        exit_if_asked();
        /* Where the owl is: in at the door, from one thing to the next, to the lamp, to the window, and to its chair. */
        if ( t < HOME_CLEAN_FROM )
        {
            owl_x = -70 + ((t * ((int32_t)things[0].x + 60)) / HOME_CLEAN_FROM);
        }
        else if ( slot < HOME_THINGS )
        {
            const int32_t from = (0 == slot) ? ((int32_t)things[0].x - 10) : ((int32_t)things[slot - 1].x - 30);
            const int32_t to = (int32_t)things[slot].x - 30;

            gone = slot + ((into >= HOME_REACH) ? 1 : 0);
            owl_x = (into >= HOME_REACH) ? to : (from + (((to - from) * into) / HOME_REACH));
            walks = (into < HOME_REACH);
            if ( HOME_REACH == into )
            {
                /* Picked up: gone into the sack by the door. */
                sparks_burst((int32_t)things[slot].x + 12, (int32_t)things[slot].y + 6, 8, 26U, COL_PEARL);
                sfx(SFX_TICK);
                (void)kode_haptic_play("tick");
            }
        }
        else if ( t < HOME_WINDOW_AT )
        {
            const int32_t from = (int32_t)things[HOME_THINGS - 1].x - 30;
            int32_t step = t - (HOME_CLEAN_FROM + (HOME_THINGS * HOME_SLOT));

            gone = HOME_THINGS;
            if ( step > 50 )
            {
                step = 50;
            }
            owl_x = from + (((64 - from) * step) / 50);
            walks = (step < 50);
        }
        else if ( !sits )
        {
            int32_t step = t - HOME_WINDOW_AT - 20;

            gone = HOME_THINGS;
            if ( step < 0 )
            {
                step = 0;
            }
            owl_x = 64 + (((260 - 64) * step) / (HOME_SIT_AT - HOME_WINDOW_AT - 20));
            walks = (step > 0);
        }
        else
        {
            gone = HOME_THINGS;
        }
        if ( HOME_LAMP_AT == t )
        {
            /* The lamp is on again, steady and warm. */
            led_glow(GLOW_FIRE);
            led_flash(COL_SUN, 300U);
            sfx(SFX_TWO);
        }
        if ( HOME_WINDOW_AT == t )
        {
            /* The glass is wiped and the curtain drawn back: the sky is clear, and one star is new. */
            sparks_burst(95, 150, 20, 40U, KODE_WHITE);
            sfx(SFX_PICK);
            snd_music(&s_trk_hope);
        }
        sparks_move();

        /* The wall and the floor: darker and stained at first, clean and warm once the lamp is on. */
        rect(0, 0, GLASS_W, FILM_TOP, COL_BLACK);
        rect(0, FILM_TOP, GLASS_W, 250, wall);
        for ( i = 0; i < 6; i++ )
        {
            rect(i * 70, FILM_TOP, 2, 250, lit ? 0x4A4E66U : COL_ROOM_EDGE);
        }
        if ( gone < 5 )
        {
            /* The stain and the web go with the rest. */
            rect(160, FILM_TOP + 20, 30, 44, COL_ROOM_WALL_LOW);
            for ( i = 0; i < 6; i++ )
            {
                rect(i * 7, FILM_TOP + 34 - (i * 6), 8, 1, COL_GREY);
                rect(i * 7, FILM_TOP, 1, 36 - (i * 6), COL_GREY);
            }
        }
        rect(0, FILM_TOP + 250, GLASS_W, FILM_BOTTOM - (FILM_TOP + 250), floor);
        rect(0, FILM_TOP + 250, GLASS_W, 3, lit ? 0x5A4A3AU : COL_ROOM_EDGE);
        for ( i = 0; i < 5; i++ )
        {
            rect(i * 90, FILM_TOP + 253, 2, FILM_BOTTOM - (FILM_TOP + 253), lit ? 0x3A3028U : COL_ROOM_WALL_LOW);
        }
        if ( lit )
        {
            /* A rug under the chair. */
            rect(206, 322, 176, 50, 0x5A2E3AU);
            rect(212, 328, 164, 38, 0x7A4450U);
            rect(206, 344, 176, 2, COL_SUN);
        }
        /* The window: dull glass at first; then a clear night, small stars, and hers, bright among them. */
        rect(36, 86, 118, 128, COL_FERRY_VOID);
        rect(42, 92, 106, 116, open ? COL_ROOM_NIGHT : 0x1A2230U);
        if ( open )
        {
            const int32_t pulse = (int32_t)(sinf((float)t * 0.12f) * 3.0f);

            for ( i = 0; i < 9; i++ )
            {
                if ( 0U != (((s_game.frame / 14U) + (uint32_t)i) % 5U) )
                {
                    rect(48 + ((i * 37) % 92), 98 + ((i * 29) % 70), 2, 2, COL_PEARL);
                }
            }
            for ( i = 0; i < 5; i++ )
            {
                rect(46 + (i * 20), 190 + ((i * 7) % 10), 18, 18, COL_FERRY_FAR);
                rect(52 + (i * 20), 196 + ((i * 7) % 10), 3, 3, COL_CITY_LIT);
            }
            /* Her star. */
            rect(112 - pulse, 118, 12 + (2 * pulse), 2, COL_FERRY_GLOW);
            rect(117, 113 - pulse, 2, 12 + (2 * pulse), COL_FERRY_GLOW);
            rect(114, 115, 8, 8, COL_PALE);
            rect(116, 117, 4, 4, KODE_WHITE);
            if ( 0 == (t % 16) )
            {
                spark_add(118.0f, 119.0f, 0.0f, 0.5f, 18, 2, COL_PALE);
            }
        }
        else
        {
            rect(50, 100, 30, 3, 0x2A3444U);
            rect(96, 150, 40, 3, 0x2A3444U);
            rect(60, 180, 24, 3, 0x2A3444U);
        }
        rect(93, 92, 4, 116, COL_FERRY_VOID);
        rect(42, 146, 106, 4, COL_FERRY_VOID);
        rect(30, 80, 130, 6, COL_FERRY_LOG_LOW);
        for ( i = 0; i < 4; i++ )
        {
            /* The curtain: hanging across half the glass, then tied back to the side. */
            rect((open ? 146 : 110) + (i * (open ? 4 : 10)), 86, open ? 4 : 10, 124 + (i * 2), (0 == (i % 2)) ? COL_ROOM_CHAIR : COL_ROOM_CHAIR_LIT);
        }
        /* Her picture, straight now, and lit; a flower on a small shelf under it once the room is done. */
        rect(196, 94, 60, 66, COL_FERRY_LOG);
        rect(201, 99, 50, 56, lit ? COL_ROOM_GLOW : COL_ROOM_NIGHT);
        pale_owl_paint(210, 110, 2);
        if ( lit )
        {
            rect(196, 166, 60, 4, COL_FERRY_LOG);
            chase_flower_draw(214, 157);
        }
        /* The calendar: the crossed-off days torn away, a clean page. */
        rect(370, 96, 30, 40, KODE_WHITE);
        rect(370, 96, 30, 8, COL_TOMATO);
        if ( !lit )
        {
            for ( i = 0; i < 12; i++ )
            {
                rect(373 + ((i % 4) * 7), 108 + ((i / 4) * 9), 4, 4, COL_FERRY_VOID);
            }
        }
        else
        {
            rect(380, 114, 10, 10, COL_PINK);
        }
        /* The clock. */
        rect(272, 108, 22, 22, COL_FERRY_LOG_LOW);
        rect(275, 111, 16, 16, COL_PEARL);
        rect(282, 113, 2, 7, COL_FERRY_VOID);
        rect(282, 118, 6, 2, COL_FERRY_VOID);
        rect(282 + (int32_t)(sinf((float)t * 0.2f) * 6.0f), 130, 2, 16, COL_FERRY_LOG_LOW);
        rect(280 + (int32_t)(sinf((float)t * 0.2f) * 8.0f), 146, 6, 6, COL_SUN);
        /* The lamp. */
        rect(318, FILM_TOP, 2, 30, COL_FERRY_VOID);
        rect(304, FILM_TOP + 30, 30, 12, lit ? COL_SUN : COL_FERRY_VOID);
        if ( lit )
        {
            rect(294, FILM_TOP + 42, 50, 4, COL_ROOM_GLOW);
            rect(284, FILM_TOP + 46, 70, 2, COL_ROOM_GLOW);
            rect(270, FILM_TOP + 48, 98, 2, 0x4A4636U);
        }
        /* The old set, switched off, and dusted. */
        rect(46, 272, 92, 38, COL_FERRY_LOG_LOW);
        rect(52, 210, 80, 64, COL_ROOM_SET);
        rect(60, 218, 52, 46, COL_BLACK);
        rect(64, 222, 10, 3, 0x2A2A32U);
        rect(118, 224, 8, 8, COL_GREY);
        rect(118, 240, 8, 8, COL_GREY);
        rect(70, 196, 2, 14, COL_GREY);
        rect(98, 192, 2, 18, COL_GREY);
        /* The chair, mended. */
        rect(232, 190, 120, 80, COL_ROOM_CHAIR);
        rect(222, 250, 140, 66, COL_ROOM_CHAIR);
        rect(222, 236, 22, 60, COL_ROOM_CHAIR_LIT);
        rect(340, 236, 22, 60, COL_ROOM_CHAIR_LIT);
        rect(232, 316, 10, 12, COL_FERRY_VOID);
        rect(342, 316, 10, 12, COL_FERRY_VOID);
        /* What still lies about. */
        for ( i = gone; i < HOME_THINGS; i++ )
        {
            const int32_t x = (int32_t)things[i].x;
            const int32_t y = (int32_t)things[i].y;

            if ( (HOME_BOX == things[i].kind) || (HOME_PIZZA == things[i].kind) )
            {
                pizza_draw(x, y, (HOME_PIZZA == things[i].kind));
            }
            else if ( HOME_BOTTLE == things[i].kind )
            {
                rect(x, y, 8, 22, COL_ROOM_BOTTLE);
                rect(x + 2, y - 8, 4, 8, COL_ROOM_BOTTLE);
            }
            else if ( HOME_FLAT == things[i].kind )
            {
                rect(x, y, 24, 8, COL_ROOM_BOTTLE);
                rect(x + 24, y + 2, 8, 4, COL_ROOM_BOTTLE);
            }
            else if ( HOME_PAN == things[i].kind )
            {
                rect(x, y, 24, 8, COL_GREY);
            }
            else if ( HOME_CAN == things[i].kind )
            {
                rect(x, y, 10, 14, COL_GREY);
                rect(x + 16, y + 6, 14, 10, COL_GREY);
            }
            else if ( HOME_PAPER == things[i].kind )
            {
                rect(x, y, 8, 8, KODE_WHITE);
                rect(x - 120, y + 8, 6, 6, COL_PEARL);
            }
            else
            {
                rect(x + 6, y - 6, 22, 30, COL_FERRY_FAR);
                rect(x, y + 6, 34, 20, COL_CITY_FAR);
                rect(x + 10, y - 12, 16, 8, COL_TOMATO);
            }
        }
        /* The sack by the door fills as the room empties; when all is done it is put out. */
        if ( (gone > 0) && (t < HOME_WINDOW_AT) )
        {
            rect(4, 388 - (gone * 4), 24 + gone, (gone * 4) + 8, 0x20262EU);
            rect(6, 388 - (gone * 4), 3, (gone * 4) + 8, 0x34404CU);
            rect(12 + (gone / 2), 382 - (gone * 4), 6, 6, 0x20262EU);
        }
        /* The owl: at work with its broom, or in its chair with a warm cup, looking up. */
        if ( sits )
        {
            const bool rests = (2 == ((t / 56) % 3));

            draw_px(rests ? &s_spr_owl_blink : &s_spr_owl, 260, 208, FILM_OWL, false, 0U);
            rect(344, 228, 14, 10, COL_PEARL);
            rect(358, 230, 4, 6, COL_PEARL);
            rect(347 + (int32_t)(sinf((float)t * 0.2f) * 2.0f), 218 - ((t / 3) % 8), 2, 6, COL_ROOM_SMOKE);
            rect(353 - (int32_t)(sinf((float)t * 0.2f) * 2.0f), 214 - ((t / 4) % 8), 2, 6, COL_ROOM_SMOKE_LOW);
            if ( (t > (HOME_SIT_AT + 40)) && (t < (HOME_FRAMES - 60)) )
            {
                mark_draw(300, 172, MARK_HEART, t);
            }
        }
        else
        {
            const int32_t bob = walks ? (((t / 4) % 2) * 4) : 0;
            const int32_t sweep = (int32_t)(sinf((float)t * 0.5f) * 4.0f);

            draw_px(&s_spr_owl, owl_x, 318 - bob, FILM_OWL, false, 0U);
            if ( t < HOME_LAMP_AT )
            {
                rect(owl_x + 66, 322, 3, 52, COL_FERRY_LOG);
                rect((owl_x + 60) + sweep, 374, 16, 8, COL_SUN);
                rect((owl_x + 60) + sweep, 382, 16, 3, COL_FERRY_LOG_LOW);
            }
        }
        sparks_draw();
        /* The words, in the black under the picture. */
        rect(0, FILM_BOTTOM, GLASS_W, GLASS_H - FILM_BOTTOM, COL_BLACK);
        for ( i = 0; i < HOME_LINES; i++ )
        {
            if ( t >= (int32_t)lines[i].from )
            {
                line = i;
            }
        }
        if ( line >= 0 )
        {
            words_centred(lines[line].a, FILM_BOTTOM + 22, (t - (int32_t)lines[line].from) / 2, COL_PEARL);
            if ( NULL != lines[line].b )
            {
                words_centred(lines[line].b, FILM_BOTTOM + 22 + FERRY_LINE, ((t - (int32_t)lines[line].from) / 2) - 22, COL_PEARL);
            }
        }
        /* It opens out of the dark and closes into it. */
        if ( t < 14 )
        {
            bars = ((14 - t) * (GLASS_H / 2)) / 14;
        }
        if ( t > (HOME_FRAMES - 30) )
        {
            bars = ((t - (HOME_FRAMES - 30)) * (GLASS_H / 2)) / 30;
        }
        if ( bars > 0 )
        {
            rect(0, 0, GLASS_W, bars, COL_BLACK);
            rect(0, GLASS_H - bars, GLASS_W, bars, COL_BLACK);
        }
        if ( kode_button_was_pressed("top") && (t > CHASE_SKIP_AFTER) )
        {
            skip = true;
        }
        led_service();
        hold(CHASE_SLOW_MS);
        frame_end(frame_start + CHASE_SLOW_MS);
    }
    sparks_reset();
    snd_ambience(AMB_NONE);
    led_glow(GLOW_NONE);
    led_dark();
}

/**
 * @brief A few words on black, between two parts of the story.
 * @param a The first line.
 * @param b The second.
 */
static void show_card(const char *a, const char *b)
{
    snd_music(&s_trk_longing);
    s_game.clip_top = 0;
    rect(0, 0, GLASS_W, GLASS_H, COL_BLACK);
    text_centred(a, 220, COL_PEARL);
    text_centred(b, 250, COL_PALE);
    hold(3200U);
}

/**
 * @brief The story: level after level from the one chosen, a letter for each level won, and the beach after the last.
 *
 * It never returns: the bottom button leaves it.
 */
static void story_play(void)
{
    s_game.mode = MODE_STORY;
    s_game.her_eyes = false;
    /* Begun again at the furthest level reached, the story goes on with the score it was kept with. */
    s_game.score = ((s_game.level > 1) && (s_game.level == (s_game.letters + 1))) ? s_game.story_score : 0U;
    s_game.round = 1;
    if ( s_game.level > 1 )
    {
        /* The story begins at a later level: the owl dresses for it first. */
        show_intro(s_game.level, false);
    }
    for ( ;; )
    {
        bool done;

        /* A level begins: the score to go back to is kept. */
        s_game.level_score = s_game.score;
        done = level_play(s_game.level);
        if ( !done )
        {
            /* Out of lives: the same level again, with the score it began with. */
            show_game_over();
            s_game.score = s_game.level_score;
        }
        else
        {
            /* The level is won: the first time, it is worth a letter, and the letter is kept. */
            const bool award = (s_game.letters < s_game.level);

            if ( award )
            {
                s_game.letters = s_game.level;
                if ( s_game.reached < LEVELS )
                {
                    s_game.reached = s_game.letters + 1;
                }
            }
            s_game.feathers += 10U;
            if ( s_game.level == s_game.letters )
            {
                /* The furthest level so far is behind: the game is kept here, score and all. */
                s_game.story_score = s_game.score;
                save_write();
                s_game.just_saved = true;
            }
            if ( s_game.level < LEVELS )
            {
                s_game.level++;
                show_chase(s_game.level);
                show_intro(s_game.level, award);
            }
            else
            {
                show_reunion();
                show_home();
                show_beach();
                s_game.round++;
                if ( !s_game.her_eyes )
                {
                    /* The second time round, the scenes between the levels are hers. */
                    s_game.her_eyes = true;
                    show_card("THE SAME ROAD AGAIN.", "THIS TIME, THROUGH HER EYES.");
                }
                s_game.level = 1;
            }
        }
    }
}

/**
 * @brief A game from the menu, in full: it goes on, harder and harder, until the lives run out.
 * @param game The game, 1 to GAMES.
 */
static void arcade_play(int32_t game)
{
    bool again = true;

    s_game.mode = MODE_ARCADE;
    s_game.level = game;
    show_intro(game, false);
    while ( again )
    {
        bool alive = true;

        s_game.score = 0U;
        s_game.round = 1;
        while ( alive )
        {
            /* A stage won: the next one is harder, and a life comes back. */
            alive = level_play(game);
            if ( alive )
            {
                s_game.round++;
                show_stage();
            }
        }
        again = show_score(game);
    }
}

/**
 * @brief ESP-IDF's entry point.
 */
void app_main(void)
{
    /* First, always: it starts the board. */
    kode_init();

    (void)kode_screen_new(NULL);
    s_game.canvas = kode_screen_add_canvas(KODE_CANVAS_WIDTH_MAX, KODE_CANVAS_HEIGHT_MAX);
    if ( NULL == s_page.list )
    {
        page_open();
    }
    if ( 0U == s_game.canvas )
    {
        kode_print("retro owl: no canvas: %s", kode_error());
        kode_delay(2000U);
        kode_exit();
    }
    save_read();
    s_game.last_game = 1;
    snd_open();
    if ( !s_game.seen_film )
    {
        /* The first time the game is opened, it opens with its film; never again after that. */
        s_game.seen_film = true;
        save_write();
        if ( 0 == setjmp(s_back) )
        {
            show_opening();
        }
    }

    /* The bottom button, pressed anywhere but in the first menu, comes back here. */
    if ( 0 != setjmp(s_back) )
    {
        led_dark();
    }
    for ( ;; )
    {
        int32_t picked;

        s_game.at_menu = true;
        s_game.in_level = false;
        s_brk_kept = false;
        s_scn_count = 0;
        snd_ambience(AMB_NONE);
        led_glow(GLOW_NONE);
        s_game.mode = MODE_STORY;
        snd_music(&s_trk_menu);
        picked = menu_main();
        s_game.at_menu = false;
        if ( 0 == picked )
        {
            show_story();
            story_play();
        }
        else
        {
            const int32_t game = (1 == picked) ? menu_games() : 0;

            if ( 2 == picked )
            {
                rush_play();
            }
            else if ( 3 == picked )
            {
                show_nest();
            }
            else if ( game > GAMES )
            {
                old_arcade();
            }
            else if ( game > 0 )
            {
                arcade_play(game);
            }
            else
            {
                /* Back from the games' menu. */
            }
        }
    }
}
