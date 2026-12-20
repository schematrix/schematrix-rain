/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file app_main.c
 * @brief Schematrix Rain: two levels, one for each name of the collaboration.
 *
 * Level 1, Sky Hop: hold a button to charge a jump, let go to hop from box to
 * box across a blue sky, and pick up the four letters of KODE.
 * Level 2, Matrix Rain: catch the falling letters of SCHEMATRIX in order.
 *
 * The whole game runs in app_main()'s task with the blocking calls of kode.h:
 * a loop that reads the buttons and the touch panel, moves what moves and
 * draws what changed on a canvas the size of the glass.
 */
#include "kode.h"

#include <stdio.h>

#include "schematrix_art.h"

/* The name on the launcher's pill and its category. */
KODE_APP_MANIFEST("Schematrix Rain", "games");

/* ---- The glass ---- */

#define GLASS_W 410   /**< Width of the canvas, the whole glass. */
#define GLASS_H 502   /**< Height of the canvas. */

/* ---- The colours of level 2, the rain ---- */

#define COL_BG      0x000000U   /**< The page: black, free on an AMOLED. */
#define COL_MATRIX  0x00FF41U   /**< The green of a falling letter and of a caught one. */
#define COL_DIM     0x0F5A1EU   /**< A letter of the word still to catch. */
#define COL_STREAK  0x063A0EU   /**< The rain behind the letters. */
#define COL_MARK    0xD8FFE0U   /**< The mark under the next letter, and the flash of a full word. */
#define COL_CATCHER 0xD8FFE0U   /**< The catcher. */
#define COL_LIFE    0xFF3B3BU   /**< A life. */
#define COL_TEXT    0x7CFF9AU   /**< The score and the messages. */
#define COL_QUIET   0x2A6A32U   /**< A message that matters less. */

/* ---- The colours of schematrix.com.tr ---- */

#define SITE_NAVY      0x1E2A5EU   /**< The site's ink, the ground of its card. */
#define SITE_NAVY_TEXT 0xB8C0DCU   /**< Quiet text on navy. */
#define SITE_PEARL     0xF1EBDCU   /**< The headline's pearl white. */
#define SITE_LIME      0xC6FF00U   /**< Joy: lime. */
#define SITE_PINK      0xFF95F2U   /**< Joy: pink. */
#define SITE_TOMATO    0xFF4930U   /**< Joy: tomato, the accent. */
#define SITE_SKY       0x8CCBFFU   /**< Joy: sky. */
#define SITE_SUN       0xFFD84DU   /**< Joy: sun. */

#define MORE_VIOLET    0xB48CFFU   /**< Beside the site's colours: violet. */
#define MORE_MINT      0x5CF2C0U   /**< Beside the site's colours: mint. */
#define MORE_ORANGE    0xFF9A3CU   /**< Beside the site's colours: orange. */
#define MORE_AQUA      0x2FD3E8U   /**< Beside the site's colours: aqua. */

/* ---- The colours of the Kode Dot's own palette (kode_colors.h) ---- */

#define DOT_BLACK      KODE_SOFT_BLACK   /**< Soft Black, the ground of its card. */
#define DOT_PAPER      KODE_LIGHT_GREY   /**< Light Grey, its letters. */
#define DOT_GREY       KODE_GREY         /**< Medium Grey. */
#define DOT_YELLOW     KODE_YELLOW       /**< Bold Yellow. */
#define DOT_BLUE       KODE_BLUE         /**< Its blue. */
#define DOT_YELLOW_LOW 0xD08A00U         /**< The yellow in shade, under a box. */

/* ---- The font: 5 x 7 blocks a letter ---- */

#define GLYPH_COLS 5   /**< Blocks across a letter. */
#define GLYPH_ROWS 7   /**< Blocks down a letter. */

/* ---- Both levels ---- */

#define FRAME_MS     33U   /**< One frame. */
#define LIVES        3     /**< Lives of a level. */
#define HUD_Y        98    /**< Top of the line with the lives and the score. */
#define HUD_H        26    /**< Its height, enough for the body font. */
#define LIFE_X       48    /**< Centre of the first life. */
#define LIFE_PITCH   22    /**< From one life to the next. */
#define LIFE_R       7     /**< Radius of a life. */
#define SCORE_X      372   /**< Right edge of the score. */
#define SCORE_W      180   /**< Width cleared before the score is written again. */
#define CARD_WAIT_MS 9000U /**< How long a card waits for a button before the game goes on. */
#define CARD_LED_MS  (FRAME_MS * 12U)   /**< How long the LED keeps each colour while a card is up; whole frames. */

/* ---- Level 1, Sky Hop: the sky ---- */

#define SKY_BANDS    6     /**< Bands of blue, top to bottom. */
#define SKY_BAND_H   84    /**< Height of a band; the last one runs to the bottom. */
#define CLOUDS       3     /**< Clouds. */
#define CLOUD_H      16    /**< Height of a cloud's body. */

/* ---- Level 1: the boxes ---- */

#define HOP_BOXES    9     /**< Boxes of the level: the first and eight hops. */
#define KODE_LEN     4     /**< Letters of KODE. */
#define BOX_H        28    /**< Height of a box. */
#define BOX_EDGE     4     /**< Height of a box's light top and of its shade. */
#define BOX_W_FIRST  84    /**< Width of the first box. */
#define BOX_W_STEP   5     /**< How much narrower each next box is. */
#define BOX_W_MIN    44    /**< The narrowest box. */
#define BOX_TOP_MIN  292   /**< The highest a box's top goes. */
#define BOX_TOP_MAX  388   /**< The lowest. */
#define BOX_TOP_STEP 58    /**< The most a box sits above or below the one before. */
#define BOX_ANCHOR_X 44    /**< Where the box the player stands on sits on the glass. */
#define GAP_MIN      46    /**< The least gap between two boxes. */
#define GAP_BASE     104   /**< The widest gap of the first hop. */
#define GAP_STEP     8     /**< How much wider the gap may get each hop. */
#define GAP_MAX      168   /**< The widest gap. */
#define PRIZE_SCALE  4     /**< Pixels a block of a letter over a box. */
#define PRIZE_RISE   50    /**< How far over the box the letter's top floats. */
#define SLIDE_FRAMES 10    /**< Frames the sky takes to slide to the next box. */

/* ---- Level 1: the player ---- */

#define HOPPER_SIZE   26    /**< Width and height of the player. */
#define HOPPER_SQUASH 9     /**< How much shorter the player gets at a full charge. */
#define LAND_SLACK    8     /**< How far past a box's edge the player's middle may land. */
#define FALL_Y        432   /**< A player whose top is under this has fallen. */
#define CHARGE_STEP   0.032f   /**< Charge gained a frame, of 1. */
#define POWER_MIN     0.15f    /**< The power of the shortest press, of 1. */
#define JUMP_VX_BASE  2.5f     /**< Pixels a frame forward at no power. */
#define JUMP_VX_GAIN  6.0f     /**< Added at full power. */
#define JUMP_VY_BASE  10.0f    /**< Pixels a frame up at no power. */
#define JUMP_VY_GAIN  5.0f     /**< Added at full power. */
#define GRAVITY       0.9f     /**< Pixels a frame, a frame. */

/* ---- Level 1: the power bar and the word ---- */

#define BAR_X        60    /**< Left edge of the power bar. */
#define BAR_Y        456   /**< Its top. */
#define BAR_W        290   /**< Its width. */
#define BAR_H        12    /**< Its height. */
#define BAR_TRACK    0x0A5A8EU   /**< The bar where it is empty. */
#define HOPWORD_SCALE 6    /**< Pixels a block of a letter of KODE at the top. */
#define HOPWORD_PITCH 44   /**< From one of its letters to the next. */
#define HOPWORD_X    124   /**< Its left edge, which centres it. */
#define HOPWORD_Y    40    /**< Its top. */
#define HOPWORD_DIM  0x3D9BD6U   /**< A letter not picked up yet: a shade over the sky. */
#define HINT_Y       150   /**< Top of the hint under the word. */
#define POINTS_HOP    5U   /**< Points of a hop, times the round. */
#define POINTS_PRIZE  25U  /**< Points of a letter of KODE, times the round. */

/* ---- Level 2, Matrix Rain: the word at the top ---- */

#define WORD_LEN     10    /**< Letters of SCHEMATRIX. */
#define WORD_SCALE   5     /**< Pixels a block of a letter of the word. */
#define WORD_PITCH   34    /**< From one letter of the word to the next. */
#define WORD_X       39    /**< Left edge of the word, which centres it. */
#define WORD_Y       46    /**< Top of the word. */
#define WORD_MARK_Y  (WORD_Y + (GLYPH_ROWS * WORD_SCALE) + 5)   /**< Top of the mark under a letter. */
#define WORD_MARK_H  4     /**< Height of the mark. */

/* ---- Level 2: the field the letters fall through ---- */

#define FIELD_TOP    132   /**< Where a letter appears. */
#define DROP_SCALE   5     /**< Pixels a block of a falling letter. */
#define DROP_W       (GLYPH_COLS * DROP_SCALE)   /**< Width of a falling letter. */
#define DROP_H       (GLYPH_ROWS * DROP_SCALE)   /**< Its height. */
#define COLUMNS      7     /**< Columns a letter can fall in. */
#define COLUMN_X     35    /**< Left edge of the first column. */
#define COLUMN_PITCH 52    /**< From one column to the next. */
#define DROPS_MAX    6     /**< Letters falling at once. */

/* ---- Level 2: the catcher ---- */

#define CATCH_Y      448   /**< Top of the catcher. */
#define CATCH_W      76    /**< Its width. */
#define CATCH_H      10    /**< Its height. */
#define CATCH_MIN_X  34    /**< Its left limit, clear of the glass's round corner. */
#define CATCH_MAX_X  (GLASS_W - 34 - CATCH_W)   /**< Its right limit. */
#define CATCH_STEP   12    /**< Pixels a frame while a pad button is held. */

/* ---- Level 2: the rain behind ---- */

#define STREAKS      12    /**< Streaks of rain. */
#define STREAK_W     2     /**< Width of a streak. */
#define STREAK_H     18    /**< Its length. */
#define STREAK_END   (CATCH_Y - 8 - STREAK_H)   /**< The lowest top of a streak. */

/* ---- Level 2: the pace ---- */

#define SPEED_BASE      3     /**< Pixels a frame a letter falls in round 1. */
#define SPEED_STEP      2     /**< Added each round. */
#define SPEED_MAX       11    /**< The fastest a letter falls. */
#define SPAWN_BASE      26    /**< Frames between two letters in round 1. */
#define SPAWN_STEP      4     /**< Fewer each round. */
#define SPAWN_MIN       9     /**< The least frames between two letters. */
#define WANTED_PERCENT  45U   /**< How often the letter that appears is the one to catch. */
#define POINTS_LETTER   10U   /**< Points of a right letter, times the round. */
#define POINTS_WORD     100U  /**< Points of a full word, times the round. */
#define FLASH_MS        140U  /**< Half a blink of a full word. */
#define FLASH_BLINKS    3     /**< Blinks of a full word. */

/* ---- The screens between the levels ---- */

#define JOY_COLORS      5      /**< Colours of the site's strip. */
#define BIG_LETTER_MS   240U   /**< How long each large letter of SCHEMATRIX stays. */
#define DOT_LETTER_MS   320U   /**< How long each large letter of KODE stays. */
#define DOT_BIG_SCALE   42     /**< Pixels a block of a large letter of KODE. */
#define DOT_WORD_SCALE  14     /**< Pixels a block of a letter of KODE on its card. */
#define DOT_WORD_PITCH  88     /**< From one of its letters to the next. */
#define DOT_WORD_X      38     /**< Its left edge, which centres it. */
#define DOT_WORD_Y      150    /**< Its top. */
#define CARD_X          26     /**< Left edge of the site's word and strips. */
#define CARD_STRIP_H    10     /**< Height of a colour strip. */
#define CARD_SHADOW     4      /**< A word's hard shadow, right and down. */
#define DUO_SEAM_Y      236    /**< Where the last card turns from navy to soft black. */
#define DUO_RING_R      30     /**< Radius of the disc on the seam. */
#define DUO_KODE_SCALE  12     /**< Pixels a block of a letter of KODE on the last card. */
#define DUO_KODE_PITCH  76     /**< From one of its letters to the next. */
#define DUO_KODE_X      61     /**< Its left edge, which centres it. */
#define DUO_KODE_Y      296    /**< Its top. */
#define EMBLEM_Y        92     /**< Top of the emblem on the first screen. */
#define EMBLEM_K_SCALE  21     /**< Pixels a block of the emblem's K. */

/** @brief One letter of the block font: its rows from the top, bit 4 the left block. */
typedef struct {
    char    ch;                 /**< The letter. */
    uint8_t rows[GLYPH_ROWS];   /**< Its seven rows. */
} glyph_t;

/** @brief The ten letters of SCHEMATRIX in the word's order, which are all different. */
static const glyph_t s_font[WORD_LEN] = {
    { 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } },
    { 'C', { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E } },
    { 'H', { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
    { 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } },
    { 'M', { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 } },
    { 'A', { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
    { 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } },
    { 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
    { 'I', { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { 'X', { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 } }
};

/** @brief The four letters of KODE, in order. */
static const glyph_t s_dot_font[KODE_LEN] = {
    { 'K', { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 } },
    { 'O', { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'D', { 0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E } },
    { 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } }
};

/** @brief The small cross between the two names. */
static const glyph_t s_cross = { 'x', { 0x00, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x00 } };

/** @brief The site's strip of colours, in its order. */
static const kode_color_t s_joy[JOY_COLORS] = { SITE_LIME, SITE_PINK, SITE_TOMATO, SITE_SKY, SITE_SUN };

/** @brief The colour of each large letter of SCHEMATRIX: ten letters, ten colours, no two alike. */
static const kode_color_t s_big_colors[WORD_LEN] = {
    SITE_LIME, SITE_PINK, SITE_SKY, SITE_TOMATO, SITE_SUN,
    MORE_VIOLET, MORE_MINT, MORE_ORANGE, SITE_PEARL, MORE_AQUA
};

/** @brief The colour of each large letter of KODE, from the Kode Dot's palette. */
static const kode_color_t s_dot_colors[KODE_LEN] = { DOT_YELLOW, DOT_PAPER, DOT_BLUE, DOT_YELLOW };

/** @brief The sky's bands of blue, top to bottom. */
static const kode_color_t s_sky[SKY_BANDS] = {
    0x0B74B8U, 0x1485C8U, 0x2296D6U, 0x38A7E2U, 0x55B8ECU, 0x78C9F4U
};

/** @brief A cloud: the left edge and the top of its body, and its width. */
typedef struct {
    int16_t x;   /**< Left edge. */
    int16_t y;   /**< Top of the body. */
    int16_t w;   /**< Width. */
} cloud_t;

/** @brief The clouds, which stay where they are: they are far away. */
static const cloud_t s_clouds[CLOUDS] = { { 44, 196, 92 }, { 262, 168, 104 }, { 170, 252, 78 } };

/** @brief A box of level 1. */
typedef struct {
    int32_t wx;      /**< Left edge, in the level's own coordinates. */
    int32_t w;       /**< Width. */
    int32_t top;     /**< Top. */
    int32_t prize;   /**< The letter of KODE over it, 0 to KODE_LEN - 1; -1 for none. */
    bool    taken;   /**< Whether the letter was picked up. */
} box_t;

/** @brief What the player of level 1 is doing. */
typedef enum {
    HOP_IDLE = 0,   /**< Standing on a box. */
    HOP_CHARGING,   /**< A button is held: the charge runs up and down. */
    HOP_FLYING      /**< In the air. */
} hop_mode_t;

/** @brief Level 1. */
typedef struct {
    box_t      boxes[HOP_BOXES];   /**< The boxes, left to right. */
    int32_t    cam;                /**< The level's x at the glass's left edge. */
    int32_t    on;                 /**< The box the player stands on, or last stood on. */
    int32_t    taken;              /**< Letters of KODE picked up. */
    float      x;                  /**< The player's left edge, in the level's coordinates. */
    float      y;                  /**< The player's top. */
    float      vx;                 /**< Pixels a frame forward. */
    float      vy;                 /**< Pixels a frame down. */
    float      charge;             /**< The charge, 0 to 1. */
    float      charge_dir;         /**< +1 while the charge runs up, -1 while it runs down. */
    hop_mode_t mode;               /**< What the player is doing. */
    bool       armed;              /**< Whether the buttons were let go since the last landing. */
    bool       hint;               /**< Whether the hint is still on the glass. */
} hop_t;

/** @brief A falling letter of level 2. */
typedef struct {
    bool    live;     /**< Whether it is falling. */
    uint8_t letter;   /**< Its place in the word and in the font, 0 to WORD_LEN - 1. */
    uint8_t column;   /**< Its column. */
    int32_t y;        /**< Its top. */
} drop_t;

/** @brief A streak of the rain behind. */
typedef struct {
    int32_t x;       /**< Its left edge. */
    int32_t y;       /**< Its top. */
    int32_t speed;   /**< Pixels a frame. */
} streak_t;

/** @brief The whole game. */
typedef struct {
    kode_canvas_t canvas;             /**< The canvas, the size of the glass. */
    hop_t         hop;                /**< Level 1. */
    drop_t        drops[DROPS_MAX];   /**< Level 2: the falling letters. */
    streak_t      streaks[STREAKS];   /**< Level 2: the rain behind. */
    int32_t       catcher_x;          /**< Level 2: left edge of the catcher. */
    int32_t       progress;           /**< Level 2: letters of the word caught so far. */
    int32_t       spawn_wait;         /**< Level 2: frames until the next letter. */
    bool          word_done;          /**< Level 2: the word is whole. */
    int32_t       lives;              /**< Lives left in this level. */
    int32_t       round;              /**< How many times the two levels were begun, from 1. */
    uint32_t      score;              /**< The score. */
    uint32_t      led_off_at;         /**< When to switch the LED off, in kode_uptime_ms(); 0 for never. */
} game_t;

static game_t s_game;   /**< The one game. */

/* ---- Drawing, for both levels ---- */

/**
 * @brief Draw a letter of a block font.
 * @param glyph  The letter.
 * @param x      Left edge.
 * @param y      Top.
 * @param scale  Pixels a block.
 * @param color  Colour of its lit blocks.
 * @param ground true to paint the other blocks too, so the letter covers what was there.
 * @param back   Colour of the other blocks when @p ground is true.
 */
static void draw_glyph(const glyph_t *glyph, int32_t x, int32_t y, int32_t scale, kode_color_t color, bool ground,
                       kode_color_t back)
{
    int32_t row;
    int32_t col;

    for ( row = 0; row < GLYPH_ROWS; row++ )
    {
        for ( col = 0; col < GLYPH_COLS; col++ )
        {
            const bool lit = (0U != (glyph->rows[row] & (uint8_t)(0x10U >> (uint32_t)col)));

            if ( lit )
            {
                (void)kode_fill_rect(s_game.canvas, x + (col * scale), y + (row * scale), scale, scale, color);
            }
            else if ( ground )
            {
                (void)kode_fill_rect(s_game.canvas, x + (col * scale), y + (row * scale), scale, scale, back);
            }
            else
            {
                /* Left as it is. */
            }
        }
    }
}

/**
 * @brief Draw a shape of schematrix_art.h.
 * @param shape The shape.
 * @param x     Left edge.
 * @param y     Top.
 * @param color Its colour.
 */
static void draw_shape(const art_shape_t *shape, int32_t x, int32_t y, kode_color_t color)
{
    uint32_t i;

    for ( i = 0U; i < (uint32_t)shape->count; i++ )
    {
        const art_rect_t * const r = &shape->rects[i];

        (void)kode_fill_rect(s_game.canvas, x + (int32_t)r->x, y + (int32_t)r->y, (int32_t)r->w, (int32_t)r->h, color);
    }
}

/**
 * @brief Draw the site's strip: its five colours side by side, as wide as the site's word.
 * @param y Top of the strip.
 */
static void draw_strip(int32_t y)
{
    const int32_t total = (int32_t)s_art_word.w;
    int32_t i;

    for ( i = 0; i < JOY_COLORS; i++ )
    {
        const int32_t x0 = (total * i) / JOY_COLORS;
        const int32_t x1 = (total * (i + 1)) / JOY_COLORS;

        (void)kode_fill_rect(s_game.canvas, CARD_X + x0, y, x1 - x0, CARD_STRIP_H, s_joy[i]);
    }
}

/**
 * @brief Draw the lives left, and the ground's colour where one was lost.
 * @param color  Colour of a life.
 * @param ground Colour where a life was lost.
 */
static void draw_lives(kode_color_t color, kode_color_t ground)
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
 * @brief Wait for the player to go on, for as long as it takes; the bottom button leaves the app.
 */
static void wait_for_go(void)
{
    buttons_flush();
    while ( !go_on_pressed() )
    {
        exit_if_asked();
        kode_delay(FRAME_MS);
    }
}

/**
 * @brief Keep a card up until the player goes on or CARD_WAIT_MS pass, the LED walking a list of colours.
 * @param colors The colours.
 * @param count  How many.
 */
static void card_wait(const kode_color_t *colors, uint32_t count)
{
    uint32_t waited = 0U;
    uint32_t step = 0U;

    buttons_flush();
    while ( (waited < CARD_WAIT_MS) && (!go_on_pressed()) )
    {
        exit_if_asked();
        if ( 0U == (waited % CARD_LED_MS) )
        {
            (void)kode_led_set_color(colors[step % count]);
            step++;
        }
        kode_delay(FRAME_MS);
        waited += FRAME_MS;
    }
    led_dark();
    buttons_flush();
}

/**
 * @brief Sleep what is left of a frame.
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
}

/* ---- Level 1, Sky Hop: the sky ---- */

/**
 * @brief Paint a rectangle of sky again, each band in its own blue.
 * @param x Left edge.
 * @param y Top.
 * @param w Width.
 * @param h Height.
 */
static void sky_fill(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t band;

    for ( band = 0; band < SKY_BANDS; band++ )
    {
        int32_t top = band * SKY_BAND_H;
        int32_t bottom = top + SKY_BAND_H;

        if ( (SKY_BANDS - 1) == band )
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
        if ( bottom > top )
        {
            (void)kode_fill_rect(s_game.canvas, x, top, w, bottom - top, s_sky[band]);
        }
    }
}

/**
 * @brief Draw the clouds: a body and two bumps each.
 */
static void clouds_draw(void)
{
    int32_t i;

    for ( i = 0; i < CLOUDS; i++ )
    {
        const int32_t x = (int32_t)s_clouds[i].x;
        const int32_t y = (int32_t)s_clouds[i].y;
        const int32_t w = (int32_t)s_clouds[i].w;

        (void)kode_fill_rect(s_game.canvas, x, y, w, CLOUD_H, KODE_WHITE);
        (void)kode_fill_rect(s_game.canvas, x + 14, y - 12, w - 44, 12, KODE_WHITE);
        (void)kode_fill_rect(s_game.canvas, x + w - 44, y - 6, 26, 6, KODE_WHITE);
    }
}

/* ---- Level 1: the boxes ---- */

/**
 * @brief Draw a box, and its letter over it if it still has one.
 * @param b The box.
 */
static void box_draw(const box_t *b)
{
    const int32_t x = b->wx - s_game.hop.cam;

    if ( ((x + b->w) > 0) && (x < GLASS_W) )
    {
        kode_color_t body = DOT_PAPER;
        kode_color_t shade = DOT_GREY;

        if ( b->prize >= 0 )
        {
            body = DOT_YELLOW;
            shade = DOT_YELLOW_LOW;
        }
        (void)kode_fill_rect(s_game.canvas, x, b->top, b->w, BOX_EDGE, KODE_WHITE);
        (void)kode_fill_rect(s_game.canvas, x, b->top + BOX_EDGE, b->w, BOX_H - (2 * BOX_EDGE), body);
        (void)kode_fill_rect(s_game.canvas, x, (b->top + BOX_H) - BOX_EDGE, b->w, BOX_EDGE, shade);
        if ( (b->prize >= 0) && (!b->taken) )
        {
            draw_glyph(&s_dot_font[b->prize], (x + (b->w / 2)) - ((GLYPH_COLS * PRIZE_SCALE) / 2), b->top - PRIZE_RISE,
                       PRIZE_SCALE, KODE_WHITE, false, 0U);
        }
    }
}

/**
 * @brief Paint sky over a box and over the letter above it.
 * @param b The box.
 */
static void box_erase(const box_t *b)
{
    const int32_t x = b->wx - s_game.hop.cam;

    if ( ((x + b->w) > 0) && (x < GLASS_W) )
    {
        sky_fill(x, b->top - PRIZE_RISE, b->w, PRIZE_RISE + BOX_H);
    }
}

/**
 * @brief Draw every box.
 */
static void boxes_draw(void)
{
    int32_t i;

    for ( i = 0; i < HOP_BOXES; i++ )
    {
        box_draw(&s_game.hop.boxes[i]);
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

/* ---- Level 1: what is on the glass ---- */

/**
 * @brief Draw KODE at the top: the letters picked up in yellow, the rest a shade over the sky.
 */
static void hopword_draw(void)
{
    int32_t i;

    for ( i = 0; i < KODE_LEN; i++ )
    {
        kode_color_t color = HOPWORD_DIM;

        if ( i < s_game.hop.taken )
        {
            color = DOT_YELLOW;
        }
        draw_glyph(&s_dot_font[i], HOPWORD_X + (i * HOPWORD_PITCH), HOPWORD_Y, HOPWORD_SCALE, color, false, 0U);
    }
}

/**
 * @brief Write the score again, on the sky.
 */
static void hop_score_draw(void)
{
    char text[24];

    (void)snprintf(text, sizeof(text), "%lu", (unsigned long)s_game.score);
    sky_fill(SCORE_X - SCORE_W, HUD_Y, SCORE_W, HUD_H);
    (void)kode_draw_text(s_game.canvas, SCORE_X, HUD_Y, text, KODE_WHITE, KODE_ALIGN_RIGHT);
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
    (void)kode_fill_rect(s_game.canvas, BAR_X, BAR_Y, lit, BAR_H, DOT_YELLOW);
    (void)kode_fill_rect(s_game.canvas, BAR_X + lit, BAR_Y, BAR_W - lit, BAR_H, BAR_TRACK);
}

/**
 * @brief Draw the player: a soft black square with two eyes, shorter the more it is charged.
 */
static void hopper_draw(void)
{
    const int32_t x = (int32_t)s_game.hop.x - s_game.hop.cam;
    int32_t squash = 0;
    int32_t y;

    if ( HOP_CHARGING == s_game.hop.mode )
    {
        squash = (int32_t)(s_game.hop.charge * (float)HOPPER_SQUASH);
    }
    y = (int32_t)s_game.hop.y + squash;
    (void)kode_fill_rect(s_game.canvas, x, y, HOPPER_SIZE, HOPPER_SIZE - squash, DOT_BLACK);
    (void)kode_fill_rect(s_game.canvas, x + 6, y + 6, 5, 7, KODE_WHITE);
    (void)kode_fill_rect(s_game.canvas, x + 16, y + 6, 5, 7, KODE_WHITE);
    (void)kode_fill_rect(s_game.canvas, x + 9, y + 9, 2, 4, DOT_BLACK);
    (void)kode_fill_rect(s_game.canvas, x + 19, y + 9, 2, 4, DOT_BLACK);
}

/**
 * @brief Paint sky where the player is.
 */
static void hopper_erase(void)
{
    sky_fill(((int32_t)s_game.hop.x - s_game.hop.cam) - 1, (int32_t)s_game.hop.y - 1, HOPPER_SIZE + 2, HOPPER_SIZE + 2);
}

/**
 * @brief Stand the player in the middle of the box it is on.
 */
static void hopper_stand(void)
{
    const box_t * const b = &s_game.hop.boxes[s_game.hop.on];

    s_game.hop.x = (float)(b->wx + ((b->w - HOPPER_SIZE) / 2));
    s_game.hop.y = (float)(b->top - HOPPER_SIZE);
    s_game.hop.vx = 0.0f;
    s_game.hop.vy = 0.0f;
    s_game.hop.charge = 0.0f;
    s_game.hop.charge_dir = 1.0f;
    s_game.hop.mode = HOP_IDLE;
    s_game.hop.armed = false;
}

/**
 * @brief Draw what stands still in a frame of level 1, then the player over it.
 */
static void hop_scene_draw(void)
{
    clouds_draw();
    boxes_draw();
    hopper_draw();
}

/**
 * @brief Slide the sky until the box the player is on sits at the anchor.
 */
static void hop_slide(void)
{
    const int32_t target = s_game.hop.boxes[s_game.hop.on].wx - BOX_ANCHOR_X;
    int32_t frame;

    for ( frame = SLIDE_FRAMES; frame > 0; frame-- )
    {
        const uint32_t frame_start = kode_uptime_ms();
        int32_t i;

        for ( i = 0; i < HOP_BOXES; i++ )
        {
            box_erase(&s_game.hop.boxes[i]);
        }
        hopper_erase();
        /* What is left, split over the frames that are left: it ends exactly on the target. */
        s_game.hop.cam += (target - s_game.hop.cam) / frame;
        hop_scene_draw();
        frame_end(frame_start);
    }
}

/**
 * @brief Set level 1 up and draw its first frame.
 */
static void hop_reset(void)
{
    const int32_t mid = GLASS_W / 2;

    s_game.lives = LIVES;
    s_game.hop.cam = 0;
    s_game.hop.on = 0;
    s_game.hop.taken = 0;
    s_game.hop.hint = true;
    boxes_make();
    hopper_stand();
    led_dark();

    sky_fill(0, 0, GLASS_W, GLASS_H);
    hopword_draw();
    draw_lives(KODE_WHITE, s_sky[1]);
    hop_score_draw();
    (void)kode_draw_text(s_game.canvas, mid, HINT_Y - 26, "Hold a button to charge", KODE_WHITE, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, HINT_Y, "Let go to jump", KODE_WHITE, KODE_ALIGN_CENTER);
    hop_scene_draw();
    bar_draw();
}

/**
 * @brief The player came down on the box after the one it was on.
 * @return true when that was the last box: the level is done.
 */
static bool hop_landed_ahead(void)
{
    box_t * const b = &s_game.hop.boxes[s_game.hop.on];
    bool done = false;

    s_game.score += POINTS_HOP * (uint32_t)s_game.round;
    if ( (b->prize >= 0) && (!b->taken) )
    {
        b->taken = true;
        s_game.hop.taken++;
        s_game.score += POINTS_PRIZE * (uint32_t)s_game.round;
        box_erase(b);
        hopword_draw();
        (void)kode_haptic_play("click");
        led_flash(DOT_YELLOW, 200U);
    }
    else
    {
        (void)kode_haptic_play("tick");
    }
    hop_score_draw();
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
 * @brief One frame of the player in the air: move, then land on a box or fall.
 * @return true when the level is done.
 */
static bool hop_fly(void)
{
    hop_t * const h = &s_game.hop;
    const float old_bottom = h->y + (float)HOPPER_SIZE;
    float bottom;
    float middle;
    bool done = false;
    int32_t i;

    h->vy += GRAVITY;
    h->x += h->vx;
    h->y += h->vy;
    bottom = h->y + (float)HOPPER_SIZE;
    middle = h->x + ((float)HOPPER_SIZE / 2.0f);

    /* Coming down through a box's top, with the player's middle over the box: a landing. */
    for ( i = h->on; (i < HOP_BOXES) && (i <= (h->on + 1)) && (HOP_FLYING == h->mode); i++ )
    {
        const box_t * const b = &h->boxes[i];
        const float top = (float)b->top;

        if ( (h->vy > 0.0f) && (old_bottom <= top) && (bottom >= top)
             && (middle >= (float)(b->wx - LAND_SLACK)) && (middle <= (float)(b->wx + b->w + LAND_SLACK)) )
        {
            const bool ahead = (i > h->on);

            h->on = i;
            h->y = top - (float)HOPPER_SIZE;
            h->vx = 0.0f;
            h->vy = 0.0f;
            h->charge = 0.0f;
            h->charge_dir = 1.0f;
            h->mode = HOP_IDLE;
            h->armed = false;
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
        draw_lives(KODE_WHITE, s_sky[1]);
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
        hopper_erase();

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
                    sky_fill(0, HINT_Y - 26, GLASS_W, 2 * 26);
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

        hop_scene_draw();
        bar_draw();
        led_service();
        frame_end(frame_start);
    }
    return done;
}

/* ---- Level 2, Matrix Rain: what is on the glass ---- */

/**
 * @brief Left edge of a column.
 * @param column The column, 0 to COLUMNS - 1.
 * @return Its left edge.
 */
static int32_t column_x(uint8_t column)
{
    return COLUMN_X + ((int32_t)column * COLUMN_PITCH);
}

/**
 * @brief Draw the word at the top: caught letters lit, the rest dim, a mark under the next one.
 * @param color Colour of the caught letters.
 */
static void draw_word(kode_color_t color)
{
    int32_t i;

    for ( i = 0; i < WORD_LEN; i++ )
    {
        const int32_t x = WORD_X + (i * WORD_PITCH);
        kode_color_t letter_color = COL_DIM;
        kode_color_t mark_color = COL_BG;

        if ( i < s_game.progress )
        {
            letter_color = color;
        }
        if ( i == s_game.progress )
        {
            mark_color = COL_MARK;
        }
        draw_glyph(&s_font[i], x, WORD_Y, WORD_SCALE, letter_color, true, COL_BG);
        (void)kode_fill_rect(s_game.canvas, x, WORD_MARK_Y, GLYPH_COLS * WORD_SCALE, WORD_MARK_H, mark_color);
    }
}

/**
 * @brief Write the score again, on black.
 */
static void rain_score_draw(void)
{
    char text[24];

    (void)snprintf(text, sizeof(text), "%lu", (unsigned long)s_game.score);
    (void)kode_fill_rect(s_game.canvas, SCORE_X - SCORE_W, HUD_Y, SCORE_W, HUD_H, COL_BG);
    (void)kode_draw_text(s_game.canvas, SCORE_X, HUD_Y, text, COL_TEXT, KODE_ALIGN_RIGHT);
}

/**
 * @brief Move the catcher on the glass: paint the new place, then black what it left.
 * @param new_x Its new left edge.
 */
static void move_catcher(int32_t new_x)
{
    const int32_t old_x = s_game.catcher_x;

    if ( new_x != old_x )
    {
        (void)kode_fill_rect(s_game.canvas, new_x, CATCH_Y, CATCH_W, CATCH_H, COL_CATCHER);
        if ( new_x > old_x )
        {
            int32_t gap = new_x - old_x;

            if ( gap > CATCH_W )
            {
                gap = CATCH_W;
            }
            (void)kode_fill_rect(s_game.canvas, old_x, CATCH_Y, gap, CATCH_H, COL_BG);
        }
        else
        {
            int32_t gap = old_x - new_x;

            if ( gap > CATCH_W )
            {
                gap = CATCH_W;
            }
            (void)kode_fill_rect(s_game.canvas, (old_x + CATCH_W) - gap, CATCH_Y, gap, CATCH_H, COL_BG);
        }
        s_game.catcher_x = new_x;
    }
}

/* ---- Level 2: the rain behind ---- */

/**
 * @brief Put a streak at the top of a random column of pixels.
 * @param s     The streak.
 * @param first true to start it anywhere down the field, so the rain does not begin as one line.
 */
static void streak_reset(streak_t *s, bool first)
{
    s->x = (int32_t)kode_random(24U, (uint32_t)(GLASS_W - 24 - STREAK_W));
    s->speed = (int32_t)kode_random(5U, 13U);
    s->y = FIELD_TOP;
    if ( first )
    {
        s->y = (int32_t)kode_random((uint32_t)FIELD_TOP, (uint32_t)STREAK_END);
    }
}

/**
 * @brief Move every streak one frame down.
 */
static void streaks_step(void)
{
    int32_t i;

    for ( i = 0; i < STREAKS; i++ )
    {
        streak_t * const s = &s_game.streaks[i];

        (void)kode_fill_rect(s_game.canvas, s->x, s->y, STREAK_W, STREAK_H, COL_BG);
        s->y += s->speed;
        if ( s->y > STREAK_END )
        {
            streak_reset(s, false);
        }
        (void)kode_fill_rect(s_game.canvas, s->x, s->y, STREAK_W, STREAK_H, COL_STREAK);
    }
}

/* ---- Level 2: the falling letters ---- */

/**
 * @brief Pixels a frame a letter falls in this round.
 * @return The speed.
 */
static int32_t drop_speed(void)
{
    int32_t speed = SPEED_BASE + ((s_game.round - 1) * SPEED_STEP);

    if ( speed > SPEED_MAX )
    {
        speed = SPEED_MAX;
    }
    return speed;
}

/**
 * @brief Frames between two letters in this round.
 * @return The frames.
 */
static int32_t spawn_interval(void)
{
    int32_t frames = SPAWN_BASE - ((s_game.round - 1) * SPAWN_STEP);

    if ( frames < SPAWN_MIN )
    {
        frames = SPAWN_MIN;
    }
    return frames;
}

/**
 * @brief Whether a column has room at the top for a new letter.
 * @param column The column.
 * @return true when no letter is still near its top.
 */
static bool column_is_free(uint8_t column)
{
    bool is_free = true;
    int32_t i;

    for ( i = 0; i < DROPS_MAX; i++ )
    {
        const drop_t * const d = &s_game.drops[i];

        if ( d->live && (d->column == column) && (d->y < (FIELD_TOP + (2 * DROP_H))) )
        {
            is_free = false;
        }
    }
    return is_free;
}

/**
 * @brief Start a new letter at the top, if a slot and a column are free.
 */
static void drop_spawn(void)
{
    int32_t slot = -1;
    int32_t i;

    for ( i = 0; i < DROPS_MAX; i++ )
    {
        if ( (!s_game.drops[i].live) && (slot < 0) )
        {
            slot = i;
        }
    }
    if ( slot >= 0 )
    {
        const uint8_t column = (uint8_t)kode_random(0U, (uint32_t)(COLUMNS - 1));

        if ( column_is_free(column) )
        {
            drop_t * const d = &s_game.drops[slot];

            d->letter = (uint8_t)kode_random(0U, (uint32_t)(WORD_LEN - 1));
            if ( kode_random(0U, 99U) < WANTED_PERCENT )
            {
                d->letter = (uint8_t)s_game.progress;
            }
            d->column = column;
            d->y = FIELD_TOP;
            d->live = true;
        }
    }
}

/**
 * @brief Take a letter off the glass.
 * @param d The letter.
 */
static void drop_remove(drop_t *d)
{
    (void)kode_fill_rect(s_game.canvas, column_x(d->column), d->y, DROP_W, DROP_H, COL_BG);
    d->live = false;
}

/**
 * @brief Take every letter off the glass.
 */
static void drops_clear(void)
{
    int32_t i;

    for ( i = 0; i < DROPS_MAX; i++ )
    {
        if ( s_game.drops[i].live )
        {
            drop_remove(&s_game.drops[i]);
        }
    }
}

/**
 * @brief A full word: blink it, score it and end the level.
 */
static void word_complete(void)
{
    int32_t i;

    (void)kode_haptic_play("success");
    (void)kode_led_set_color(COL_MATRIX);
    drops_clear();
    for ( i = 0; i < FLASH_BLINKS; i++ )
    {
        draw_word(COL_MARK);
        kode_delay(FLASH_MS);
        draw_word(COL_MATRIX);
        kode_delay(FLASH_MS);
    }
    led_dark();
    s_game.score += POINTS_WORD * (uint32_t)s_game.round;
    s_game.word_done = true;
}

/**
 * @brief A letter reached the catcher: right or wrong.
 * @param d The letter, already taken off the glass.
 */
static void drop_caught(const drop_t *d)
{
    if ( (int32_t)d->letter == s_game.progress )
    {
        s_game.progress++;
        s_game.score += POINTS_LETTER * (uint32_t)s_game.round;
        (void)kode_haptic_play("click");
        led_flash(COL_MATRIX, 120U);
        if ( s_game.progress >= WORD_LEN )
        {
            word_complete();
        }
        else
        {
            draw_word(COL_MATRIX);
            rain_score_draw();
        }
    }
    else
    {
        s_game.lives--;
        (void)kode_haptic_play("error");
        led_flash(KODE_RED, 250U);
        draw_lives(COL_LIFE, COL_BG);
    }
}

/**
 * @brief Move every letter one frame down; catch it or let it go at the bottom.
 */
static void drops_step(void)
{
    const int32_t speed = drop_speed();
    int32_t i;

    for ( i = 0; i < DROPS_MAX; i++ )
    {
        drop_t * const d = &s_game.drops[i];

        if ( d->live )
        {
            const int32_t x = column_x(d->column);
            const int32_t new_y = d->y + speed;

            if ( (new_y + DROP_H) >= CATCH_Y )
            {
                const int32_t middle = x + (DROP_W / 2);
                const bool caught = (middle >= s_game.catcher_x) && (middle <= (s_game.catcher_x + CATCH_W));

                drop_remove(d);
                if ( caught )
                {
                    drop_caught(d);
                }
            }
            else
            {
                /* The new place first, then the strip the letter left above it. */
                draw_glyph(&s_font[d->letter], x, new_y, DROP_SCALE, COL_MATRIX, true, COL_BG);
                (void)kode_fill_rect(s_game.canvas, x, d->y, DROP_W, speed, COL_BG);
                d->y = new_y;
            }
        }
    }
}

/**
 * @brief Move the catcher with the pad's left and right, or to the finger on the glass.
 */
static void catcher_step(void)
{
    const kode_buttons_t pad = kode_button_read_all();
    int32_t x = s_game.catcher_x;
    int16_t touch_x = 0;
    int16_t touch_y = 0;

    if ( kode_touch_read(&touch_x, &touch_y) )
    {
        x = (int32_t)touch_x - (CATCH_W / 2);
    }
    if ( pad.left )
    {
        x -= CATCH_STEP;
    }
    if ( pad.right )
    {
        x += CATCH_STEP;
    }
    if ( x < CATCH_MIN_X )
    {
        x = CATCH_MIN_X;
    }
    if ( x > CATCH_MAX_X )
    {
        x = CATCH_MAX_X;
    }
    move_catcher(x);
}

/**
 * @brief Set level 2 up and draw its first frame.
 */
static void rain_reset(void)
{
    int32_t i;

    (void)kode_canvas_fill(s_game.canvas, COL_BG);
    for ( i = 0; i < DROPS_MAX; i++ )
    {
        s_game.drops[i].live = false;
    }
    for ( i = 0; i < STREAKS; i++ )
    {
        streak_reset(&s_game.streaks[i], true);
    }
    s_game.progress = 0;
    s_game.word_done = false;
    s_game.lives = LIVES;
    s_game.spawn_wait = spawn_interval();
    led_dark();

    /* Off the glass, so the first move_catcher() paints the whole catcher. */
    s_game.catcher_x = -(2 * CATCH_W);
    move_catcher((GLASS_W - CATCH_W) / 2);

    draw_word(COL_MATRIX);
    draw_lives(COL_LIFE, COL_BG);
    rain_score_draw();
}

/**
 * @brief Play level 2 until SCHEMATRIX is whole or the lives run out.
 * @return true when the word is whole.
 */
static bool rain_play(void)
{
    rain_reset();
    buttons_flush();
    while ( (s_game.lives > 0) && (!s_game.word_done) )
    {
        const uint32_t frame_start = kode_uptime_ms();

        exit_if_asked();
        catcher_step();
        streaks_step();
        drops_step();

        if ( !s_game.word_done )
        {
            s_game.spawn_wait--;
            if ( s_game.spawn_wait <= 0 )
            {
                drop_spawn();
                s_game.spawn_wait = spawn_interval();
            }
            /* The catcher last: a letter's black may have crossed it. */
            (void)kode_fill_rect(s_game.canvas, s_game.catcher_x, CATCH_Y, CATCH_W, CATCH_H, COL_CATCHER);
        }
        led_service();
        frame_end(frame_start);
    }
    return s_game.word_done;
}

/* ---- The screens between the levels ---- */

/**
 * @brief Draw KODE in block letters with a hard shadow.
 * @param x      Left edge.
 * @param y      Top.
 * @param scale  Pixels a block.
 * @param pitch  From one letter to the next.
 * @param color  Colour of the letters.
 * @param shadow Colour of the shadow.
 */
static void draw_dot_word(int32_t x, int32_t y, int32_t scale, int32_t pitch, kode_color_t color, kode_color_t shadow)
{
    int32_t i;

    for ( i = 0; i < KODE_LEN; i++ )
    {
        draw_glyph(&s_dot_font[i], x + (i * pitch) + CARD_SHADOW + 1, y + CARD_SHADOW + 1, scale, shadow, false, 0U);
    }
    for ( i = 0; i < KODE_LEN; i++ )
    {
        draw_glyph(&s_dot_font[i], x + (i * pitch), y, scale, color, false, 0U);
    }
}

/**
 * @brief The first screen: the emblem of the two names, and how to play.
 */
static void show_title(void)
{
    const int32_t mid = GLASS_W / 2;
    const int32_t k_w = GLYPH_COLS * EMBLEM_K_SCALE;
    const int32_t k_h = GLYPH_ROWS * EMBLEM_K_SCALE;
    const int32_t cross_w = GLYPH_COLS * 8;
    const int32_t total = (int32_t)s_art_emblem_s.w + 26 + cross_w + 26 + k_w;
    const int32_t x = (GLASS_W - total) / 2;
    const int32_t s_y = EMBLEM_Y + ((k_h - (int32_t)s_art_emblem_s.h) / 2);
    const int32_t cross_x = x + (int32_t)s_art_emblem_s.w + 26;
    const int32_t k_x = cross_x + cross_w + 26;

    (void)kode_canvas_fill(s_game.canvas, COL_BG);

    /* S in the site's letter and colours, K in blocks and the Kode Dot's colours. */
    draw_shape(&s_art_emblem_s, x + 5, s_y + 5, SITE_TOMATO);
    draw_shape(&s_art_emblem_s, x, s_y, SITE_LIME);
    draw_glyph(&s_cross, cross_x, EMBLEM_Y + ((k_h - (GLYPH_ROWS * 8)) / 2), 8, SITE_PEARL, false, 0U);
    draw_glyph(&s_dot_font[0], k_x + 5, EMBLEM_Y + 5, EMBLEM_K_SCALE, DOT_BLUE, false, 0U);
    draw_glyph(&s_dot_font[0], k_x, EMBLEM_Y, EMBLEM_K_SCALE, DOT_YELLOW, false, 0U);

    (void)kode_draw_text(s_game.canvas, mid, 272, "Level 1   Sky Hop", DOT_YELLOW, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 300, "Level 2   Matrix Rain", COL_MATRIX, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 352, "Press a button to start", SITE_PEARL, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 384, "Bottom button to exit", SITE_NAVY_TEXT, KODE_ALIGN_CENTER);
}

/**
 * @brief The screen of level 1 done: each letter of KODE large, then the word in the Kode Dot's colours.
 */
static void show_dot_screen(void)
{
    const int32_t mid = GLASS_W / 2;
    const int32_t big_w = GLYPH_COLS * DOT_BIG_SCALE;
    const int32_t big_h = GLYPH_ROWS * DOT_BIG_SCALE;
    const int32_t strip_w = (KODE_LEN - 1) * DOT_WORD_PITCH + (GLYPH_COLS * DOT_WORD_SCALE);
    const int32_t strip_y = DOT_WORD_Y + (GLYPH_ROWS * DOT_WORD_SCALE) + 26;
    char text[48];
    int32_t i;

    (void)kode_haptic_play("success");
    for ( i = 0; i < KODE_LEN; i++ )
    {
        (void)kode_canvas_fill(s_game.canvas, COL_BG);
        draw_glyph(&s_dot_font[i], (GLASS_W - big_w) / 2, (GLASS_H - big_h) / 2, DOT_BIG_SCALE, s_dot_colors[i], false, 0U);
        (void)kode_led_set_color(s_dot_colors[i]);
        (void)kode_haptic_play("tick");
        kode_delay(DOT_LETTER_MS);
    }

    (void)kode_canvas_fill(s_game.canvas, DOT_BLACK);
    draw_dot_word(DOT_WORD_X, DOT_WORD_Y, DOT_WORD_SCALE, DOT_WORD_PITCH, DOT_PAPER, DOT_YELLOW);
    (void)kode_fill_rect(s_game.canvas, DOT_WORD_X, strip_y, strip_w / 2, CARD_STRIP_H, DOT_YELLOW);
    (void)kode_fill_rect(s_game.canvas, DOT_WORD_X + (strip_w / 2), strip_y, strip_w - (strip_w / 2), CARD_STRIP_H, DOT_BLUE);

    (void)snprintf(text, sizeof(text), "Level 1 complete   Score %lu", (unsigned long)s_game.score);
    (void)kode_draw_text(s_game.canvas, mid, strip_y + 30, text, DOT_YELLOW, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, strip_y + 74, "Next   Level 2   Matrix Rain", DOT_PAPER, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, strip_y + 100, "Catch the letters in order", DOT_PAPER, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, strip_y + 126, "Left / Right or touch to move", DOT_PAPER, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 436, "Press a button to go on", DOT_GREY, KODE_ALIGN_CENTER);
    card_wait(s_dot_colors, (uint32_t)KODE_LEN);
}

/**
 * @brief The screen of level 2 done: each letter of SCHEMATRIX large, then both names on one card.
 */
static void show_duo_screen(void)
{
    const int32_t mid = GLASS_W / 2;
    const int32_t cross_scale = 5;
    char text[48];
    int32_t i;

    /* Each letter, as large as the glass takes, in a colour of its own, on black: the AMOLED's own black. */
    for ( i = 0; i < WORD_LEN; i++ )
    {
        const art_shape_t * const big = &s_art_big[i];
        const kode_color_t color = s_big_colors[i];

        (void)kode_canvas_fill(s_game.canvas, COL_BG);
        draw_shape(big, (GLASS_W - (int32_t)big->w) / 2, (GLASS_H - (int32_t)big->h) / 2, color);
        (void)kode_led_set_color(color);
        (void)kode_haptic_play("tick");
        kode_delay(BIG_LETTER_MS);
    }

    /* The card: the site's word on its navy above, KODE on soft black below, a cross on the seam. */
    (void)kode_canvas_fill(s_game.canvas, SITE_NAVY);
    (void)kode_fill_rect(s_game.canvas, 0, DUO_SEAM_Y, GLASS_W, GLASS_H - DUO_SEAM_Y, DOT_BLACK);
    draw_strip(96);
    draw_shape(&s_art_word, CARD_X + CARD_SHADOW, 128 + CARD_SHADOW, SITE_TOMATO);
    draw_shape(&s_art_word, CARD_X, 128, SITE_PEARL);
    draw_strip(190);
    (void)kode_fill_circle(s_game.canvas, mid, DUO_SEAM_Y, DUO_RING_R, SITE_PEARL);
    draw_glyph(&s_cross, mid - ((GLYPH_COLS * cross_scale) / 2), DUO_SEAM_Y - ((GLYPH_ROWS * cross_scale) / 2), cross_scale,
               SITE_NAVY, false, 0U);
    draw_dot_word(DUO_KODE_X, DUO_KODE_Y, DUO_KODE_SCALE, DUO_KODE_PITCH, DOT_PAPER, DOT_YELLOW);
    (void)kode_haptic_play("success");

    (void)snprintf(text, sizeof(text), "Round %ld complete   Score %lu", (long)s_game.round, (unsigned long)s_game.score);
    (void)kode_draw_text(s_game.canvas, mid, 404, text, DOT_YELLOW, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 436, "Press a button for a faster round", DOT_GREY, KODE_ALIGN_CENTER);
    card_wait(s_big_colors, (uint32_t)WORD_LEN);
}

/**
 * @brief Say the game is over, with the score.
 */
static void show_game_over(void)
{
    const int32_t mid = GLASS_W / 2;
    char text[48];

    led_dark();
    (void)kode_canvas_fill(s_game.canvas, COL_BG);
    (void)snprintf(text, sizeof(text), "Score %lu   Round %ld", (unsigned long)s_game.score, (long)s_game.round);
    (void)kode_draw_text(s_game.canvas, mid, 200, "GAME OVER", COL_LIFE, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 240, text, COL_TEXT, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 300, "Press a button to play again", COL_MARK, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 336, "Bottom button to exit", COL_QUIET, KODE_ALIGN_CENTER);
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
        kode_print("schematrix_rain: no canvas: %s", kode_error());
        kode_delay(2000U);
        kode_exit();
    }

    show_title();
    wait_for_go();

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
                kode_delay(350U);
                show_dot_screen();
                alive = rain_play();
            }
            if ( alive )
            {
                show_duo_screen();
                s_game.round++;
            }
        }
        show_game_over();
        kode_delay(600U);
        wait_for_go();
    }
}
