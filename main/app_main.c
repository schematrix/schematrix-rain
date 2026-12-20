/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file app_main.c
 * @brief Schematrix Rain: catch the falling letters of SCHEMATRIX in order.
 *
 * The whole game runs in app_main()'s task with the blocking calls of kode.h:
 * one loop that reads the pad and the touch panel, moves the letters and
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

/* ---- Colours ---- */

#define COL_BG      0x000000U   /**< The page: black, free on an AMOLED. */
#define COL_MATRIX  0x00FF41U   /**< The green of a falling letter and of a caught one. */
#define COL_DIM     0x0F5A1EU   /**< A letter of the word still to catch. */
#define COL_STREAK  0x063A0EU   /**< The rain behind the letters. */
#define COL_MARK    0xD8FFE0U   /**< The mark under the next letter, and the flash of a full word. */
#define COL_CATCHER 0xD8FFE0U   /**< The catcher. */
#define COL_LIFE    0xFF3B3BU   /**< A life. */
#define COL_TEXT    0x7CFF9AU   /**< The score and the messages. */

/* ---- The colours of schematrix.com.tr, for the screen of a full word ---- */

#define SITE_NAVY      0x1E2A5EU   /**< The site's ink, the ground of the card. */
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

#define JOY_COLORS     5      /**< Colours of the site's strip. */
#define BIG_LETTER_MS  240U   /**< How long each large letter stays. */
#define CARD_X         26     /**< Left edge of the card's word and strips. */
#define CARD_STRIP_H   10     /**< Height of a colour strip. */
#define CARD_STRIP_TOP 152    /**< Top of the strip over the word. */
#define CARD_WORD_Y    188    /**< Top of the word. */
#define CARD_SHADOW    4      /**< The word's hard shadow, right and down. */
#define CARD_STRIP_BOT 256    /**< Top of the strip under the word. */
#define CARD_WAIT_MS   8000U  /**< How long the card waits for a button before the game goes on. */
#define CARD_LED_MS    (FRAME_MS * 12U)   /**< How long the LED keeps each colour while the card is up; whole frames. */

/* ---- The font: 5 x 7 blocks a letter ---- */

#define GLYPH_COLS 5   /**< Blocks across a letter. */
#define GLYPH_ROWS 7   /**< Blocks down a letter. */

/* ---- The word at the top ---- */

#define WORD_LEN     10    /**< Letters of SCHEMATRIX. */
#define WORD_SCALE   5     /**< Pixels a block of a letter of the word. */
#define WORD_PITCH   34    /**< From one letter of the word to the next. */
#define WORD_X       39    /**< Left edge of the word, which centres it. */
#define WORD_Y       46    /**< Top of the word. */
#define WORD_MARK_Y  (WORD_Y + (GLYPH_ROWS * WORD_SCALE) + 5)   /**< Top of the mark under a letter. */
#define WORD_MARK_H  4     /**< Height of the mark. */

/* ---- The line under the word: lives on the left, score on the right ---- */

#define HUD_Y        98    /**< Top of the line. */
#define HUD_H        26    /**< Its height, enough for the body font. */
#define LIFE_X       48    /**< Centre of the first life. */
#define LIFE_PITCH   22    /**< From one life to the next. */
#define LIFE_R       7     /**< Radius of a life. */
#define SCORE_X      372   /**< Right edge of the score. */
#define SCORE_W      200   /**< Width cleared before the score is written again. */

/* ---- The field the letters fall through ---- */

#define FIELD_TOP    132   /**< Where a letter appears. */
#define DROP_SCALE   5     /**< Pixels a block of a falling letter. */
#define DROP_W       (GLYPH_COLS * DROP_SCALE)   /**< Width of a falling letter. */
#define DROP_H       (GLYPH_ROWS * DROP_SCALE)   /**< Its height. */
#define COLUMNS      7     /**< Columns a letter can fall in. */
#define COLUMN_X     35    /**< Left edge of the first column. */
#define COLUMN_PITCH 52    /**< From one column to the next. */
#define DROPS_MAX    6     /**< Letters falling at once. */

/* ---- The catcher ---- */

#define CATCH_Y      448   /**< Top of the catcher. */
#define CATCH_W      76    /**< Its width. */
#define CATCH_H      10    /**< Its height. */
#define CATCH_MIN_X  34    /**< Its left limit, clear of the glass's round corner. */
#define CATCH_MAX_X  (GLASS_W - 34 - CATCH_W)   /**< Its right limit. */
#define CATCH_STEP   12    /**< Pixels a frame while a pad button is held. */

/* ---- The rain behind ---- */

#define STREAKS      12    /**< Streaks of rain. */
#define STREAK_W     2     /**< Width of a streak. */
#define STREAK_H     18    /**< Its length. */
#define STREAK_END   (CATCH_Y - 8 - STREAK_H)   /**< The lowest top of a streak. */

/* ---- The pace ---- */

#define FRAME_MS        33U   /**< One frame. */
#define LIVES           3     /**< Lives of a game. */
#define SPEED_BASE      3     /**< Pixels a frame a letter falls on level 1. */
#define SPEED_MAX       11    /**< The fastest a letter falls. */
#define SPAWN_BASE      26    /**< Frames between two letters on level 1. */
#define SPAWN_MIN       9     /**< The least frames between two letters. */
#define WANTED_PERCENT  45U   /**< How often the letter that appears is the one to catch. */
#define POINTS_LETTER   10U   /**< Points of a right letter, times the level. */
#define POINTS_WORD     100U  /**< Points of a full word, times the level. */
#define FLASH_MS        140U  /**< Half a blink of a full word. */
#define FLASH_BLINKS    3     /**< Blinks of a full word. */

/** @brief One letter of the font: its rows from the top, bit 4 the left block. */
typedef struct {
    char    ch;                 /**< The letter. */
    uint8_t rows[GLYPH_ROWS];   /**< Its seven rows. */
} glyph_t;

/** @brief The font: the ten letters of SCHEMATRIX in the word's order, which are all different. */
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

/** @brief The site's strip of colours, in its order. */
static const kode_color_t s_joy[JOY_COLORS] = { SITE_LIME, SITE_PINK, SITE_TOMATO, SITE_SKY, SITE_SUN };

/** @brief The colour of each large letter: ten letters, ten colours, no two alike. */
static const kode_color_t s_big_colors[WORD_LEN] = {
    SITE_LIME, SITE_PINK, SITE_SKY, SITE_TOMATO, SITE_SUN,
    MORE_VIOLET, MORE_MINT, MORE_ORANGE, SITE_PEARL, MORE_AQUA
};

/** @brief A falling letter. */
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
    drop_t        drops[DROPS_MAX];   /**< The falling letters. */
    streak_t      streaks[STREAKS];   /**< The rain behind. */
    int32_t       catcher_x;          /**< Left edge of the catcher. */
    int32_t       progress;           /**< Letters of the word caught so far. */
    int32_t       lives;              /**< Lives left. */
    int32_t       level;              /**< The level, from 1. */
    int32_t       spawn_wait;         /**< Frames until the next letter. */
    uint32_t      score;              /**< The score. */
    uint32_t      led_off_at;         /**< When to switch the LED off, in kode_uptime_ms(); 0 for never. */
} game_t;

static game_t s_game;   /**< The one game. */

/* ---- Drawing ---- */

/**
 * @brief Draw a letter, every block of it, so it covers what was there.
 * @param letter Its place in the font.
 * @param x      Left edge.
 * @param y      Top.
 * @param scale  Pixels a block.
 * @param color  Colour of its lit blocks; the others are painted black.
 */
static void draw_glyph(uint8_t letter, int32_t x, int32_t y, int32_t scale, kode_color_t color)
{
    int32_t row;
    int32_t col;

    for ( row = 0; row < GLYPH_ROWS; row++ )
    {
        for ( col = 0; col < GLYPH_COLS; col++ )
        {
            kode_color_t block = COL_BG;

            if ( 0U != (s_font[letter].rows[row] & (uint8_t)(0x10U >> (uint32_t)col)) )
            {
                block = color;
            }
            (void)kode_fill_rect(s_game.canvas, x + (col * scale), y + (row * scale), scale, scale, block);
        }
    }
}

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
        draw_glyph((uint8_t)i, x, WORD_Y, WORD_SCALE, letter_color);
        (void)kode_fill_rect(s_game.canvas, x, WORD_MARK_Y, GLYPH_COLS * WORD_SCALE, WORD_MARK_H, mark_color);
    }
}

/**
 * @brief Draw the lives left, and black where one was lost.
 */
static void draw_lives(void)
{
    int32_t i;

    for ( i = 0; i < LIVES; i++ )
    {
        kode_color_t color = COL_BG;

        if ( i < s_game.lives )
        {
            color = COL_LIFE;
        }
        (void)kode_fill_circle(s_game.canvas, LIFE_X + (i * LIFE_PITCH), HUD_Y + (HUD_H / 2), LIFE_R, color);
    }
}

/**
 * @brief Write the score and the level again.
 */
static void draw_score(void)
{
    char text[48];

    (void)snprintf(text, sizeof(text), "L%ld   %lu", (long)s_game.level, (unsigned long)s_game.score);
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

/* ---- Feedback ---- */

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

/* ---- The rain behind ---- */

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

/* ---- The falling letters ---- */

/**
 * @brief Pixels a frame a letter falls on this level.
 * @return The speed.
 */
static int32_t drop_speed(void)
{
    int32_t speed = SPEED_BASE + (s_game.level - 1);

    if ( speed > SPEED_MAX )
    {
        speed = SPEED_MAX;
    }
    return speed;
}

/**
 * @brief Frames between two letters on this level.
 * @return The frames.
 */
static int32_t spawn_interval(void)
{
    int32_t frames = SPAWN_BASE - ((s_game.level - 1) * 3);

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
 * @brief Draw the site's strip: its five colours side by side.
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
 * @brief The screen of a full word: each letter large in a colour of the site, then the word on navy.
 */
static void show_word_screen(void)
{
    const int32_t mid = GLASS_W / 2;
    char text[64];
    uint32_t waited = 0U;
    uint32_t led_step = 0U;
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

    /* The card: the word in pearl with a hard tomato shadow, between two strips, on navy. */
    (void)kode_canvas_fill(s_game.canvas, SITE_NAVY);
    draw_strip(CARD_STRIP_TOP);
    draw_shape(&s_art_word, CARD_X + CARD_SHADOW, CARD_WORD_Y + CARD_SHADOW, SITE_TOMATO);
    draw_shape(&s_art_word, CARD_X, CARD_WORD_Y, SITE_PEARL);
    draw_strip(CARD_STRIP_BOT);
    (void)kode_haptic_play("success");

    (void)snprintf(text, sizeof(text), "Level %ld complete   Score %lu", (long)s_game.level, (unsigned long)s_game.score);
    (void)kode_draw_text(s_game.canvas, mid, 296, "Technology the crowd doesn't use.", SITE_PEARL, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 346, text, SITE_LIME, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 420, "Press a button to go on", SITE_NAVY_TEXT, KODE_ALIGN_CENTER);

    buttons_flush();
    while ( (waited < CARD_WAIT_MS) && (!go_on_pressed()) )
    {
        if ( kode_button_was_pressed("bottom") )
        {
            (void)kode_led_off();
            kode_exit();
        }
        /* The LED walks the letters' colours for as long as the card is up. */
        if ( 0U == (waited % CARD_LED_MS) )
        {
            (void)kode_led_set_color(s_big_colors[led_step % (uint32_t)WORD_LEN]);
            led_step++;
        }
        kode_delay(FRAME_MS);
        waited += FRAME_MS;
    }
    (void)kode_led_off();
    s_game.led_off_at = 0U;
}

/**
 * @brief Put the game's own screen back after another one covered it.
 */
static void field_restore(void)
{
    const int32_t x = s_game.catcher_x;

    (void)kode_canvas_fill(s_game.canvas, COL_BG);
    /* Off the glass, so move_catcher() paints the whole catcher again. */
    s_game.catcher_x = -(2 * CATCH_W);
    move_catcher(x);
    draw_word(COL_MATRIX);
    draw_lives();
    draw_score();
}

/**
 * @brief A full word: blink it, score it, show the word's screen and go up a level.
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

    s_game.score += POINTS_WORD * (uint32_t)s_game.level;
    show_word_screen();

    s_game.level++;
    s_game.progress = 0;
    s_game.spawn_wait = spawn_interval();
    field_restore();
    buttons_flush();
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
        s_game.score += POINTS_LETTER * (uint32_t)s_game.level;
        (void)kode_haptic_play("click");
        led_flash(COL_MATRIX, 120U);
        if ( s_game.progress >= WORD_LEN )
        {
            word_complete();
        }
        else
        {
            draw_word(COL_MATRIX);
            draw_score();
        }
    }
    else
    {
        s_game.lives--;
        (void)kode_haptic_play("error");
        led_flash(KODE_RED, 250U);
        draw_lives();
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
                draw_glyph(d->letter, x, new_y, DROP_SCALE, COL_MATRIX);
                (void)kode_fill_rect(s_game.canvas, x, d->y, DROP_W, speed, COL_BG);
                d->y = new_y;
            }
        }
    }
}

/* ---- The player ---- */

/**
 * @brief Move the catcher with the pad's left and right, or to the finger on the glass.
 */
static void player_step(void)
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

/* ---- A game ---- */

/**
 * @brief Wait for the player: any button of the pad or the top button to go on, the bottom one to leave.
 *
 * Leaves the app on the bottom button, so it returns only to go on.
 */
static void wait_for_start(void)
{
    bool go = false;

    buttons_flush();
    while ( !go )
    {
        if ( kode_button_was_pressed("bottom") )
        {
            (void)kode_led_off();
            kode_exit();
        }
        if ( go_on_pressed() )
        {
            go = true;
        }
        kode_delay(FRAME_MS);
    }
}

/**
 * @brief Clear the glass and set a new game up.
 */
static void game_reset(void)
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
    s_game.lives = LIVES;
    s_game.level = 1;
    s_game.score = 0U;
    s_game.spawn_wait = spawn_interval();
    s_game.led_off_at = 0U;

    /* Off the glass, so the first move_catcher() paints the whole catcher. */
    s_game.catcher_x = -(2 * CATCH_W);
    move_catcher((GLASS_W - CATCH_W) / 2);

    draw_word(COL_MATRIX);
    draw_lives();
    draw_score();
}

/**
 * @brief Play until the lives run out.
 */
static void game_play(void)
{
    buttons_flush();
    while ( s_game.lives > 0 )
    {
        const uint32_t frame_start = kode_uptime_ms();
        uint32_t spent;

        if ( kode_button_was_pressed("bottom") )
        {
            (void)kode_led_off();
            kode_exit();
        }

        player_step();
        streaks_step();
        drops_step();

        s_game.spawn_wait--;
        if ( s_game.spawn_wait <= 0 )
        {
            drop_spawn();
            s_game.spawn_wait = spawn_interval();
        }

        /* The catcher last: a streak's black may have crossed nothing of it, but a letter's can. */
        (void)kode_fill_rect(s_game.canvas, s_game.catcher_x, CATCH_Y, CATCH_W, CATCH_H, COL_CATCHER);
        led_service();

        spent = kode_uptime_ms() - frame_start;
        if ( spent < FRAME_MS )
        {
            kode_delay(FRAME_MS - spent);
        }
        else
        {
            kode_delay(1U);
        }
    }
}

/**
 * @brief Say how to play, under the word.
 */
static void show_title(void)
{
    const int32_t mid = GLASS_W / 2;

    (void)kode_draw_text(s_game.canvas, mid, 190, "Catch the letters in order", COL_TEXT, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 226, "Left / Right or touch to move", COL_TEXT, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 290, "Press a button to start", COL_MARK, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 326, "Bottom button to exit", COL_DIM + 0x203020U, KODE_ALIGN_CENTER);
}

/**
 * @brief Say the game is over, with the score.
 */
static void show_game_over(void)
{
    const int32_t mid = GLASS_W / 2;
    char text[64];

    (void)kode_led_off();
    s_game.led_off_at = 0U;
    drops_clear();
    (void)kode_fill_rect(s_game.canvas, 0, FIELD_TOP, GLASS_W, CATCH_Y - FIELD_TOP, COL_BG);
    (void)snprintf(text, sizeof(text), "Score %lu   Level %ld", (unsigned long)s_game.score, (long)s_game.level);
    (void)kode_draw_text(s_game.canvas, mid, 200, "GAME OVER", COL_LIFE, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 240, text, COL_TEXT, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 300, "Press a button to play again", COL_MARK, KODE_ALIGN_CENTER);
    (void)kode_draw_text(s_game.canvas, mid, 336, "Bottom button to exit", COL_DIM + 0x203020U, KODE_ALIGN_CENTER);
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

    game_reset();
    show_title();
    wait_for_start();

    for ( ;; )
    {
        game_reset();
        game_play();
        show_game_over();
        kode_delay(600U);
        wait_for_start();
    }
}
