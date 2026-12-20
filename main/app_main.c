/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file app_main.c
 * @brief Hop and Rain: a little microchip hops across the sky, flies through a meteor shower and lands on an island.
 *
 * Level 1, Sky Hop: hold a button to charge a jump, let go to hop from box to
 * box across a living sky, and pick up the four letters of KODE.
 * Level 2, Meteor Flight: the hero's wings open; fly through a rain of
 * meteors and pick up the ten letters of SCHEMATRIX in order.
 * Level 3, Island Landing: come down on the jet and land softly on three
 * pads, each narrower than the last.
 * The end: a beach at sunset, sunglasses on, and both names side by side.
 *
 * The whole game runs in app_main()'s task with the blocking calls of kode.h:
 * a loop that reads the buttons and the touch panel, paints the ground back
 * where something moved, moves it and draws it again, on a canvas the size of
 * the glass.
 */
#include "kode.h"

#include "game_art.h"

/* The name on the launcher's pill and its category. */
KODE_APP_MANIFEST("Hop and Rain", "games");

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
#define KODE_LEN     4     /**< Letters of KODE. */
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

#define WORD_LEN     10    /**< Letters of SCHEMATRIX. */
#define FLYWORD_SCALE 4    /**< Pixels of glass to one of SCHEMATRIX at the top. */
#define FLYWORD_Y    42    /**< Its top. */
#define FLYWORD_MARK_H 4   /**< Height of the mark under the next letter. */
#define STARS        34    /**< Stars streaming past. */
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
#define POINTS_LAND  20U   /**< Points of a landing, times the round, before the fuel left is added. */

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
    int32_t prize;   /**< The letter of KODE over it, 0 to KODE_LEN - 1; -1 for none. */
    bool    taken;   /**< Whether the letter was picked up. */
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
    bool    thrust;   /**< Whether the jet burns this frame. */
} land_t;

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
    int32_t       round;            /**< How many times the two levels were begun, from 1. */
    uint32_t      score;            /**< The score. */
    uint32_t      frame;            /**< Frames drawn, for everything that keeps time. */
    uint32_t      led_off_at;       /**< When to switch the LED off, in kode_uptime_ms(); 0 for never. */
} game_t;

static game_t s_game;   /**< The one game. */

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
    if ( (w > 0) && (h > 0) )
    {
        (void)kode_fill_rect(s_game.canvas, x, y, w, h, color);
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
 * @brief Paint the sky's bands back over a rectangle, and the day's sun if the rectangle touched it.
 * @param x Left edge.
 * @param y Top.
 * @param w Width.
 * @param h Height.
 */
static void sky_fill(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t band;

    for ( band = 0; band < BANDS; band++ )
    {
        int32_t top = band * BAND_H;
        int32_t bottom = top + BAND_H;

        if ( (BANDS - 1) == band )
        {
            bottom = GLASS_H;
        }
        if ( top < y )
        {
            top = y;
        }
        if ( bottom > (y + h) )
        {
            bottom = y + h;
        }
        rect(x, top, w, bottom - top, s_game.band[band]);
    }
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
        (void)kode_fill_circle(s_game.canvas, DAYSUN_X, DAYSUN_Y, DAYSUN_HALO, COL_HALO);
        (void)kode_fill_circle(s_game.canvas, DAYSUN_X, DAYSUN_Y, DAYSUN_R, COL_DAYSUN);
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
        kode_color_t c = ground;

        if ( i < s_game.lives )
        {
            c = color;
        }
        (void)kode_fill_circle(s_game.canvas, LIFE_X + (i * LIFE_PITCH), HUD_Y + (HUD_H / 2), LIFE_R, c);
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
        }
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
 * @brief Leave the app if the bottom button was pressed.
 */
static void exit_if_asked(void)
{
    if ( kode_button_was_pressed("bottom") )
    {
        led_dark();
        kode_exit();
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
    const uint32_t spent = kode_uptime_ms() - frame_start;

    if ( spent < FRAME_MS )
    {
        kode_delay(FRAME_MS - spent);
    }
    else
    {
        kode_delay(1U);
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
    const px_shape_t *shape = &s_spr_chip;

    if ( (s_game.frame % (uint32_t)BLINK_EVERY) < (uint32_t)BLINK_FRAMES )
    {
        shape = &s_spr_chip_blink;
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
            const px_shape_t * const g = s_gly_kode[b->prize];

            draw_px(g, (x + (b->w / 2)) - (((int32_t)g->w * PRIZE_SCALE) / 2), prize_top(b), PRIZE_SCALE, true, KODE_WHITE);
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
        sky_erase(b->wx - s_game.hop.cam, (b->top - PRIZE_RISE) - 6, b->w, (GLY_KODE_H * PRIZE_SCALE) + 8);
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
 * @brief Draw KODE at the top: the letters picked up in yellow, the rest a shade over the sky.
 */
static void hopword_draw(void)
{
    const int32_t x = (GLASS_W - (GLY_KODE_W * HOPWORD_SCALE)) / 2;
    int32_t i;

    for ( i = 0; i < KODE_LEN; i++ )
    {
        kode_color_t color = COL_DIM_DAY;

        if ( i < s_game.hop.taken )
        {
            color = COL_YELLOW;
        }
        /* Above the clip row, so drawn without it. */
        s_game.clip_top = 0;
        draw_px(s_gly_kode[i], x + ((int32_t)s_gly_kode_x[i] * HOPWORD_SCALE), HOPWORD_Y, HOPWORD_SCALE, true, color);
        s_game.clip_top = FIELD_TOP;
    }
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

    s_game.lives = LIVES;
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
        (void)kode_haptic_play("click");
        led_flash(COL_YELLOW, 200U);
    }
    else
    {
        (void)kode_haptic_play("tick");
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
        (void)kode_haptic_play("error");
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

/**
 * @brief Between the levels: night falls, the hero's wings open, and the next level is named.
 */
static void show_wings(void)
{
    const int32_t steps = 12;
    const box_t * const last = &s_game.hop.boxes[HOP_BOXES - 1];
    const int32_t hx = (int32_t)s_game.hop.x - s_game.hop.cam;
    const int32_t hy = (int32_t)s_game.hop.y;
    uint32_t waited = 0U;
    bool asked = false;
    int32_t step;
    int32_t i;

    (void)kode_haptic_play("success");
    s_game.daysun = false;

    /* Night falls: every band walks from its day colour to its night colour. */
    for ( step = 1; step <= steps; step++ )
    {
        for ( i = 0; i < BANDS; i++ )
        {
            s_game.band[i] = color_mix(s_day[i], s_night[i], step, steps);
        }
        sky_fill(0, FIELD_TOP, GLASS_W, GLASS_H - FIELD_TOP);
        box_draw(last);
        draw_px(&s_spr_chip, hx, hy, HERO_SCALE, false, 0U);
        (void)kode_led_set_color(color_mix(COL_YELLOW, COL_AQUA, step, steps));
        kode_delay(70U);
    }
    /* The word stays, whole and lit, over the night. */
    sky_fill(0, 0, GLASS_W, FIELD_TOP);
    hopword_draw();

    draw_centred(&s_txt_level2, 138, 3, COL_PEARL);
    draw_centred(&s_txt_meteor, 180, LABEL_SCALE, COL_SKYBLUE);

    /* The wings open and beat, with sparks, until the player goes on. */
    (void)kode_haptic_play("double");
    sparks_reset();
    sparks_burst(hx + (HERO_SIZE / 2), hy + (HERO_SIZE / 2), 18, 28U, COL_AQUA);
    buttons_flush();
    while ( (waited < 9000U) && ((waited < 1200U) || (!go_on_pressed())) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        sparks_erase();
        sky_erase(hx - (WING_PX * HERO_SCALE) - 1, hy - 1, ((HERO_PX + (2 * WING_PX)) * HERO_SCALE) + 2, HERO_SIZE + 2);
        sparks_move();
        box_draw(last);
        hero_winged_draw(hx, hy, HERO_SCALE, false);
        sparks_draw();
        if ( (!asked) && (waited >= 1200U) )
        {
            draw_centred(&s_txt_press, PRESS_Y, LABEL_SCALE, COL_PEARL);
            asked = true;
        }
        frame_end(frame_start);
        waited += FRAME_MS;
    }
    led_dark();
    buttons_flush();
}

/* ---- Level 2, Meteor Flight ---- */

/**
 * @brief Left edge of SCHEMATRIX at the top.
 * @return The column.
 */
static int32_t flyword_x(void)
{
    return (GLASS_W - (GLY_SCHEMATRIX_W * FLYWORD_SCALE)) / 2;
}

/**
 * @brief Draw SCHEMATRIX at the top: the letters picked up each in its colour, the rest dim, a mark under the next.
 */
static void flyword_draw(void)
{
    const int32_t x = flyword_x();
    const int32_t mark_y = FLYWORD_Y + (GLY_SCHEMATRIX_H * FLYWORD_SCALE) + 5;
    int32_t i;

    s_game.clip_top = 0;
    for ( i = 0; i < WORD_LEN; i++ )
    {
        const px_shape_t * const g = s_gly_schematrix[i];
        const int32_t gx = x + ((int32_t)s_gly_schematrix_x[i] * FLYWORD_SCALE);
        kode_color_t color = COL_DIM_NIGHT;

        if ( i < s_game.fly.progress )
        {
            color = s_word_colors[i];
        }
        draw_px(g, gx, FLYWORD_Y, FLYWORD_SCALE, true, color);
        if ( i == s_game.fly.progress )
        {
            rect(gx, mark_y, (int32_t)g->w * FLYWORD_SCALE, FLYWORD_MARK_H, COL_PEARL);
        }
        else
        {
            sky_fill(gx, mark_y, (int32_t)g->w * FLYWORD_SCALE, FLYWORD_MARK_H);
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
 * @brief The picture of the letter to pick up.
 * @return The letter's picture.
 */
static const px_shape_t *pick_shape(void)
{
    return s_gly_schematrix[s_game.fly.progress];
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
                (void)kode_haptic_play("error");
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
            (void)kode_haptic_play("click");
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

    s_game.lives = LIVES;
    s_game.daysun = false;
    s_game.clip_top = FIELD_TOP;
    f->x = (float)((GLASS_W - FLY_SIZE) / 2);
    f->y = (float)(FLY_MAX_Y - 40);
    f->pick_live = false;
    f->pick_wait = PICK_WAIT_MAX;
    f->progress = 0;
    f->shield = 0;
    f->spawn_wait = 30;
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

    fly_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && (f->progress < WORD_LEN) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        fly_erase();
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
        (void)kode_haptic_play("success");
        kode_delay(500U);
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
    const land_t * const l = &s_game.land;

    ambient_draw();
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
    land_hero_start();
    sparks_reset();

    sky_set(s_dusk_sea);
    pips_draw();
    lives_draw(COL_TOMATO, s_dusk_sea[1]);
    score_draw(COL_PEARL);
    land_draw();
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

    s_game.lives = LIVES;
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
                (void)kode_haptic_play("click");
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
                (void)kode_haptic_play("error");
                led_flash(KODE_RED, 300U);
                lives_draw(COL_TOMATO, s_dusk_sea[1]);
                land_hero_start();
            }
        }
        else if ( (l->y + (float)FLY_SIZE) >= (float)(PAD_TOP + SINK_DEPTH) )
        {
            /* Missed the pad: into the sea. */
            s_game.lives--;
            sparks_burst(middle_was, PAD_TOP + 4, 18, 40U, COL_SKYBLUE);
            (void)kode_haptic_play("error");
            led_flash(KODE_RED, 300U);
            lives_draw(COL_TOMATO, s_dusk_sea[1]);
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

/**
 * @brief Between levels 2 and 3: dusk comes up under the hero, and the next level is named.
 */
static void show_descent(void)
{
    const int32_t steps = 12;
    const int32_t hx = (GLASS_W - FLY_SIZE) / 2;
    const int32_t hy = 262;
    uint32_t waited = 0U;
    bool asked = false;
    int32_t step;
    int32_t i;

    s_game.daysun = false;
    s_game.clip_top = 0;
    sparks_reset();
    for ( step = 1; step <= steps; step++ )
    {
        for ( i = 0; i < BANDS; i++ )
        {
            s_game.band[i] = color_mix(s_night[i], s_dusk_sea[i], step, steps);
        }
        sky_fill(0, 0, GLASS_W, GLASS_H);
        hero_winged_draw(hx, hy, FLY_SCALE, true);
        (void)kode_led_set_color(color_mix(COL_AQUA, COL_PINK, step, steps));
        kode_delay(70U);
        s_game.frame++;
    }
    draw_centred(&s_txt_level3, 120, 3, COL_PEARL);
    draw_centred(&s_txt_island, 162, LABEL_SCALE, COL_SUN);
    draw_centred(&s_txt_thrust, 198, LABEL_SCALE, COL_SKYBLUE);
    (void)kode_haptic_play("double");

    buttons_flush();
    while ( (waited < 9000U) && ((waited < 1200U) || (!go_on_pressed())) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        sky_fill(hx - (WING_PX * FLY_SCALE) - 1, hy - 1, ((HERO_PX + (2 * WING_PX)) * FLY_SCALE) + 2,
                 FLY_SIZE + (5 * FLY_SCALE) + 2);
        hero_winged_draw(hx, hy, FLY_SCALE, true);
        if ( (!asked) && (waited >= 1200U) )
        {
            draw_centred(&s_txt_press, PRESS_Y - 60, LABEL_SCALE, COL_PEARL);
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
 * @brief The end: the hero stretched out on the beach with a drink, and both names, centred and alike.
 *
 * The scene is left alone for a few seconds. Then a PLAY AGAIN button comes up,
 * and nothing starts again until the player presses a button.
 */
static void show_beach(void)
{
    const int32_t mid = GLASS_W / 2;
    const kode_color_t pearl = COL_PEARL;
    const kode_color_t sun = COL_SUN;
    int32_t i;

    beach_draw();
    lounger_draw(false);
    (void)kode_haptic_play("success");
    (void)beach_idle(30U, false);

    /* The names, one line at a time: the same letters, the same colour, each line centred. */
    draw_word(s_gly_kode, s_gly_kode_x, KODE_LEN, mid - ((GLY_KODE_W * BEACH_TEXT_SCALE) / 2), BEACH_KODE_Y,
              BEACH_TEXT_SCALE, &pearl, false);
    (void)kode_haptic_play("tick");
    (void)beach_idle(10U, false);
    for ( i = 0; i < CROSS_BLOCKS; i++ )
    {
        const int32_t left = mid - ((CROSS_BLOCKS * CROSS_BLOCK) / 2);

        rect(left + (i * CROSS_BLOCK), BEACH_CROSS_Y + (i * CROSS_BLOCK), CROSS_BLOCK, CROSS_BLOCK, sun);
        rect(left + (((CROSS_BLOCKS - 1) - i) * CROSS_BLOCK), BEACH_CROSS_Y + (i * CROSS_BLOCK), CROSS_BLOCK, CROSS_BLOCK, sun);
    }
    (void)kode_haptic_play("tick");
    (void)beach_idle(10U, false);
    draw_word(s_gly_schematrix, s_gly_schematrix_x, WORD_LEN, mid - ((GLY_SCHEMATRIX_W * BEACH_TEXT_SCALE) / 2), BEACH_WORD_Y,
              BEACH_TEXT_SCALE, &pearl, false);
    (void)kode_haptic_play("double");

    /* The scene by itself for a while: a press in these seconds does nothing. */
    (void)beach_idle(BEACH_REST_FRAMES, false);

    /* The button, and then for as long as it takes: only a press goes on. */
    rect(mid - (AGAIN_W / 2), AGAIN_Y, AGAIN_W, AGAIN_H, COL_NAVY);
    rect(mid - (AGAIN_W / 2), AGAIN_Y, AGAIN_W, 3, COL_SUN);
    draw_centred(&s_txt_again, AGAIN_Y + 9, LABEL_SCALE, COL_PEARL);
    (void)kode_haptic_play("tick");
    buttons_flush();
    while ( !beach_idle(30U, true) )
    {
        /* The sea goes on until the player does. */
    }
    led_dark();
    buttons_flush();
}

/* ---- The first screen and the end of a game ---- */

/**
 * @brief The first screen: the title, the hero on a box under a night sky, and how to begin.
 */
static void show_title(void)
{
    const int32_t mid = GLASS_W / 2;
    const int32_t scale = 6;
    const int32_t hero_x = mid - ((HERO_PX * scale) / 2);
    const int32_t hero_y = 178;
    bool go = false;
    int32_t i;

    s_game.daysun = false;
    s_game.clip_top = 0;
    sky_set(s_night);
    for ( i = 0; i < 26; i++ )
    {
        rect((int32_t)kode_random(24U, 386U), (int32_t)kode_random(30U, 470U), 2, 2, 0xA9B2DCU);
    }
    draw_px(&s_txt_title, mid - (((int32_t)s_txt_title.w * 3) / 2), 92, 3, true, COL_PEARL);
    rect(hero_x - 24, hero_y + (HERO_PX * scale), (HERO_PX * scale) + 48, 6, KODE_WHITE);
    rect(hero_x - 24, hero_y + (HERO_PX * scale) + 6, (HERO_PX * scale) + 48, 20, COL_YELLOW);
    rect(hero_x - 24, hero_y + (HERO_PX * scale) + 26, (HERO_PX * scale) + 48, 6, COL_YELLOW_LOW);
    draw_centred(&s_txt_press, 368, LABEL_SCALE, COL_SUN);

    buttons_flush();
    while ( !go )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        /* The hero blinks while it waits. */
        draw_px(hero_shape(), hero_x, hero_y, scale, false, 0U);
        if ( go_on_pressed() )
        {
            go = true;
        }
        frame_end(frame_start);
    }
}

/**
 * @brief Say the game is over, with the score, and wait for the player.
 */
static void show_game_over(void)
{
    const int32_t mid = GLASS_W / 2;
    int32_t left;

    led_dark();
    s_game.daysun = false;
    s_game.clip_top = 0;
    sky_set(s_night);
    draw_px(&s_spr_chip_blink, mid - ((HERO_PX * 5) / 2), 96, 5, false, 0U);
    draw_centred(&s_txt_over, 204, 4, COL_TOMATO);
    /* The score, centred: drawn once off the glass's edge to learn its width, then in place. */
    left = draw_number(s_game.score, 0, GLASS_H, 3, COL_PEARL);
    (void)draw_number(s_game.score, mid + ((0 - left) / 2), 262, 3, COL_PEARL);
    draw_centred(&s_txt_press, 340, LABEL_SCALE, COL_SKYBLUE);
    kode_delay(600U);
    buttons_flush();
    while ( !go_on_pressed() )
    {
        exit_if_asked();
        kode_delay(FRAME_MS);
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
    if ( 0U == s_game.canvas )
    {
        kode_print("hop and rain: no canvas: %s", kode_error());
        kode_delay(2000U);
        kode_exit();
    }

    show_title();
    for ( ;; )
    {
        bool alive = true;

        s_game.score = 0U;
        s_game.round = 1;
        while ( alive )
        {
            alive = hop_play();
            if ( alive )
            {
                show_wings();
                alive = fly_play();
            }
            if ( alive )
            {
                show_descent();
                alive = land_play();
            }
            if ( alive )
            {
                show_beach();
                s_game.round++;
            }
        }
        show_game_over();
    }
}
