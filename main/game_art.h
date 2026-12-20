/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file game_art.h
 * @brief The pictures of the game as coloured rectangles: the hero, the birds, the sun, the palm and the lettering.
 *
 * Generated on a computer. Each picture is a grid of its own pixels, stored as
 * the filled rectangles that cover it, so the app draws it at any whole scale
 * with kode_fill_rect() and carries no image file and no font. The lettering
 * is Tektur ExtraBold at nine pixels high: Tektur is Copyright 2023 The Tektur
 * Project Authors, under the SIL Open Font License 1.1.
 */
#ifndef GAME_ART_H_
#define GAME_ART_H_

#include <stdint.h>

/** @brief One filled rectangle of a picture, in the picture's own pixels. */
typedef struct {
    uint8_t x;   /**< Left edge. */
    uint8_t y;   /**< Top. */
    uint8_t w;   /**< Width. */
    uint8_t h;   /**< Height. */
    uint8_t c;   /**< Its colour, a place in s_art_palette. */
} px_rect_t;

/** @brief A picture: its size in its own pixels, and its rectangles. */
typedef struct {
    uint8_t           w;   /**< Width. */
    uint8_t           h;   /**< Height. */
    uint16_t          n;   /**< Rectangles. */
    const px_rect_t  *r;   /**< The rectangles, top to bottom. */
} px_shape_t;

/** @brief The colours the pictures use, 0xRRGGBB; place 0 is never drawn. */
static const uint32_t s_art_palette[] = {
    0x000000U, 0x191919U, 0x3A3A40U, 0xFFFFFFU, 0x101014U, 0xFFAC00U, 0xD08A00U, 0xC6FF00U, 0xFF95F2U, 0x8CCBFFU, 0x2FD3E8U, 0xFF4930U, 0x050508U, 0xF1EBDCU, 0x151F45U, 0xFFE36AU, 0xFFC24DU, 0xFF9A5AU
};

static const px_rect_t s_spr_chip_r[] = {
    {6,1,2,1,7}, {6,2,2,1,2}, {2,3,12,1,1}, {1,4,14,1,1}, {0,5,1,2,5}, {1,5,2,3,1}, {3,5,3,1,3}, {6,5,4,3,1},
    {10,5,3,1,3}, {13,5,2,3,1}, {15,5,1,2,5}, {3,6,1,2,3}, {4,6,2,2,4}, {10,6,1,2,3}, {11,6,2,2,4}, {0,8,1,2,5},
    {1,8,14,1,1}, {15,8,1,2,5}, {1,9,1,1,1}, {2,9,1,1,8}, {3,9,3,1,1}, {6,9,1,1,4}, {7,9,2,1,1}, {9,9,1,1,4},
    {10,9,3,1,1}, {13,9,1,1,8}, {14,9,1,1,1}, {1,10,6,1,1}, {7,10,2,1,4}, {9,10,6,1,1}, {0,11,1,2,5}, {1,11,2,1,1},
    {3,11,10,1,2}, {13,11,2,1,1}, {15,11,1,2,5}, {2,12,12,1,1}, {4,13,2,2,5}, {10,13,2,2,5}, {3,15,3,1,6}, {9,15,3,1,6},
};
/** @brief The hero, a little microchip, eyes open. */
static const px_shape_t s_spr_chip = { 16, 16, 40, s_spr_chip_r };

static const px_rect_t s_spr_chip_blink_r[] = {
    {6,1,2,1,7}, {6,2,2,1,2}, {2,3,12,1,1}, {1,4,14,2,1}, {0,5,1,2,5}, {15,5,1,2,5}, {1,6,2,1,1}, {3,6,3,1,4},
    {6,6,4,1,1}, {10,6,3,1,4}, {13,6,2,1,1}, {1,7,14,2,1}, {0,8,1,2,5}, {15,8,1,2,5}, {1,9,1,1,1}, {2,9,1,1,8},
    {3,9,3,1,1}, {6,9,1,1,4}, {7,9,2,1,1}, {9,9,1,1,4}, {10,9,3,1,1}, {13,9,1,1,8}, {14,9,1,1,1}, {1,10,6,1,1},
    {7,10,2,1,4}, {9,10,6,1,1}, {0,11,1,2,5}, {1,11,2,1,1}, {3,11,10,1,2}, {13,11,2,1,1}, {15,11,1,2,5}, {2,12,12,1,1},
    {4,13,2,2,5}, {10,13,2,2,5}, {3,15,3,1,6}, {9,15,3,1,6},
};
/** @brief The hero, eyes shut. */
static const px_shape_t s_spr_chip_blink = { 16, 16, 36, s_spr_chip_blink_r };

static const px_rect_t s_spr_chip_shades_r[] = {
    {6,1,2,1,7}, {6,2,2,1,2}, {2,3,12,1,1}, {1,4,14,1,1}, {0,5,1,2,5}, {1,5,1,3,1}, {2,5,12,1,13}, {14,5,1,3,1},
    {15,5,1,2,5}, {2,6,1,2,13}, {3,6,1,1,12}, {4,6,1,1,10}, {5,6,2,1,12}, {7,6,2,2,13}, {9,6,1,1,12}, {10,6,1,1,10},
    {11,6,2,1,12}, {13,6,1,2,13}, {3,7,2,1,12}, {5,7,1,1,10}, {6,7,1,1,12}, {9,7,2,1,12}, {11,7,1,1,10}, {12,7,1,1,12},
    {0,8,1,2,5}, {1,8,2,1,1}, {3,8,4,1,13}, {7,8,2,1,1}, {9,8,4,1,13}, {13,8,2,1,1}, {15,8,1,2,5}, {1,9,1,1,1},
    {2,9,1,1,8}, {3,9,10,1,1}, {13,9,1,1,8}, {14,9,1,1,1}, {1,10,4,1,1}, {5,10,1,1,4}, {6,10,4,1,1}, {10,10,1,1,4},
    {11,10,4,1,1}, {0,11,1,2,5}, {1,11,2,1,1}, {3,11,3,1,2}, {6,11,4,1,4}, {10,11,3,1,2}, {13,11,2,1,1}, {15,11,1,2,5},
    {2,12,12,1,1}, {4,13,2,2,5}, {10,13,2,2,5}, {3,15,3,1,6}, {9,15,3,1,6},
};
/** @brief The hero in sunglasses. */
static const px_shape_t s_spr_chip_shades = { 16, 16, 53, s_spr_chip_shades_r };

static const px_rect_t s_spr_wing_up_l_r[] = {
    {0,3,2,1,10}, {0,4,2,1,9}, {2,4,2,1,10}, {1,5,3,1,9}, {4,5,2,1,10}, {2,6,4,1,9}, {6,6,2,1,10}, {0,7,1,1,7},
    {1,7,7,1,9}, {8,7,2,1,10}, {2,8,6,1,9}, {8,8,1,1,10}, {0,9,1,1,7}, {3,9,4,1,9}, {7,9,1,1,10}, {5,10,2,1,10},
};
/** @brief The left wing, raised. */
static const px_shape_t s_spr_wing_up_l = { 10, 16, 16, s_spr_wing_up_l_r };

static const px_rect_t s_spr_wing_up_r_r[] = {
    {8,3,2,1,10}, {6,4,2,1,10}, {8,4,2,1,9}, {4,5,2,1,10}, {6,5,3,1,9}, {2,6,2,1,10}, {4,6,4,1,9}, {0,7,2,1,10},
    {2,7,7,1,9}, {9,7,1,1,7}, {1,8,1,1,10}, {2,8,6,1,9}, {2,9,1,1,10}, {3,9,4,1,9}, {9,9,1,1,7}, {3,10,2,1,10},
};
/** @brief The right wing, raised. */
static const px_shape_t s_spr_wing_up_r = { 10, 16, 16, s_spr_wing_up_r_r };

static const px_rect_t s_spr_wing_dn_l_r[] = {
    {5,6,2,1,10}, {0,7,1,1,7}, {3,7,4,1,9}, {7,7,1,1,10}, {2,8,6,1,9}, {8,8,1,1,10}, {0,9,1,1,7}, {1,9,7,1,9},
    {8,9,2,1,10}, {2,10,4,1,9}, {6,10,2,1,10}, {1,11,3,1,9}, {4,11,2,1,10}, {0,12,2,1,9}, {2,12,2,1,10}, {0,13,2,1,10},
};
/** @brief The left wing, lowered. */
static const px_shape_t s_spr_wing_dn_l = { 10, 16, 16, s_spr_wing_dn_l_r };

static const px_rect_t s_spr_wing_dn_r_r[] = {
    {3,6,2,1,10}, {2,7,1,1,10}, {3,7,4,1,9}, {9,7,1,1,7}, {1,8,1,1,10}, {2,8,6,1,9}, {0,9,2,1,10}, {2,9,7,1,9},
    {9,9,1,1,7}, {2,10,2,1,10}, {4,10,4,1,9}, {4,11,2,1,10}, {6,11,3,1,9}, {6,12,2,1,10}, {8,12,2,1,9}, {8,13,2,1,10},
};
/** @brief The right wing, lowered. */
static const px_shape_t s_spr_wing_dn_r = { 10, 16, 16, s_spr_wing_dn_r_r };

static const px_rect_t s_spr_bird_a_r[] = {
    {0,0,1,1,14}, {6,0,1,1,14}, {1,1,1,1,14}, {5,1,1,1,14}, {2,2,1,1,14}, {4,2,1,1,14}, {3,3,1,1,14},
};
/** @brief A bird, wings up. */
static const px_shape_t s_spr_bird_a = { 7, 4, 7, s_spr_bird_a_r };

static const px_rect_t s_spr_bird_b_r[] = {
    {0,1,2,1,14}, {5,1,2,1,14}, {2,2,3,1,14}, {3,3,1,1,14},
};
/** @brief A bird, wings level. */
static const px_shape_t s_spr_bird_b = { 7, 4, 4, s_spr_bird_b_r };

static const px_rect_t s_spr_sun_r[] = {
    {73,1,26,1,15}, {68,2,36,1,15}, {64,3,44,1,15}, {61,4,50,1,15}, {58,5,56,1,15}, {55,6,62,1,15}, {53,7,66,1,15}, {50,8,72,1,15},
    {48,9,76,1,15}, {46,10,80,1,15}, {44,11,84,1,15}, {43,12,86,1,15}, {41,13,90,1,15}, {39,14,94,1,15}, {38,15,96,1,15}, {37,16,98,1,15},
    {35,17,102,1,15}, {34,18,104,1,15}, {33,19,106,1,15}, {31,20,110,1,15}, {30,21,112,1,15}, {29,22,114,1,15}, {28,23,116,1,15}, {27,24,118,1,15},
    {26,25,120,1,15}, {25,26,122,1,15}, {24,27,124,1,15}, {23,28,126,1,15}, {22,29,128,1,15}, {21,30,130,1,15}, {20,31,132,2,15}, {19,33,134,1,15},
    {18,34,136,1,15}, {17,35,138,2,16}, {16,37,140,1,16}, {15,38,142,1,16}, {14,39,144,2,16}, {13,41,146,2,16}, {12,43,148,1,16}, {11,44,150,1,16},
    {10,47,152,1,16}, {9,48,154,2,16}, {8,50,156,3,16}, {7,53,158,2,16}, {6,55,160,1,16}, {5,60,162,1,16}, {4,61,164,1,16}, {4,62,164,2,17},
    {3,64,166,4,17}, {1,73,170,7,17},
};
/** @brief The sun of the last screen: its upper half, striped towards the horizon. */
static const px_shape_t s_spr_sun = { 172, 86, 50, s_spr_sun_r };

static const px_rect_t s_spr_palm_r[] = {
    {17,0,7,1,14}, {30,0,7,1,14}, {17,1,8,1,14}, {28,1,9,1,14}, {17,2,20,1,14}, {21,3,11,1,14}, {18,4,16,1,14}, {15,5,22,1,14},
    {12,6,28,2,14}, {9,8,7,1,14}, {18,8,16,1,14}, {36,8,7,1,14}, {9,9,13,1,14}, {24,9,4,9,14}, {30,9,7,2,14}, {39,9,4,1,14},
    {9,10,4,1,14}, {15,10,4,2,14}, {39,10,7,1,14}, {6,11,7,1,14}, {33,11,4,1,14}, {42,11,4,2,14}, {6,12,4,2,14}, {12,12,4,3,14},
    {33,12,7,1,14}, {36,13,4,3,14}, {45,13,4,3,14}, {3,14,4,3,14}, {9,15,4,3,14}, {39,16,4,3,14}, {0,18,4,3,14}, {25,18,3,6,14},
    {6,19,4,3,14}, {42,20,4,3,14}, {3,23,4,4,14}, {25,24,4,21,14}, {26,45,3,9,14},
};
/** @brief The palm of the last screen, at a third of its size. */
static const px_shape_t s_spr_palm = { 49, 54, 37, s_spr_palm_r };

static const px_rect_t s_gly_schematrix_0_r[] = {
    {1,0,5,1,13}, {0,1,6,1,13}, {0,2,2,1,13}, {0,3,5,1,13}, {0,4,6,1,13}, {2,5,4,1,13}, {4,6,2,1,13}, {0,7,6,1,13},
    {0,8,5,1,13},
};
/** @brief S of SCHEMATRIX. */
static const px_shape_t s_gly_schematrix_0 = { 6, 9, 9, s_gly_schematrix_0_r };

static const px_rect_t s_gly_schematrix_1_r[] = {
    {1,0,5,1,13}, {0,1,6,1,13}, {0,2,2,5,13}, {0,7,6,1,13}, {1,8,5,1,13},
};
/** @brief C of SCHEMATRIX. */
static const px_shape_t s_gly_schematrix_1 = { 6, 9, 5, s_gly_schematrix_1_r };

static const px_rect_t s_gly_schematrix_2_r[] = {
    {0,0,2,3,13}, {5,0,2,3,13}, {0,3,7,2,13}, {0,5,2,4,13}, {5,5,2,4,13},
};
/** @brief H of SCHEMATRIX. */
static const px_shape_t s_gly_schematrix_2 = { 7, 9, 5, s_gly_schematrix_2_r };

static const px_rect_t s_gly_schematrix_3_r[] = {
    {0,0,6,2,13}, {0,2,2,2,13}, {0,4,6,2,13}, {0,6,2,1,13}, {0,7,6,2,13},
};
/** @brief E of SCHEMATRIX. */
static const px_shape_t s_gly_schematrix_3 = { 6, 9, 5, s_gly_schematrix_3_r };

static const px_rect_t s_gly_schematrix_4_r[] = {
    {0,0,3,2,13}, {5,0,3,2,13}, {0,2,8,3,13}, {0,5,2,4,13}, {3,5,2,1,13}, {6,5,2,4,13}, {4,6,1,1,13},
};
/** @brief M of SCHEMATRIX. */
static const px_shape_t s_gly_schematrix_4 = { 8, 9, 7, s_gly_schematrix_4_r };

static const px_rect_t s_gly_schematrix_5_r[] = {
    {2,0,4,1,13}, {1,1,5,1,13}, {1,2,6,1,13}, {1,3,2,2,13}, {4,3,3,1,13}, {5,4,2,1,13}, {1,5,6,2,13}, {0,7,3,2,13},
    {5,7,3,2,13},
};
/** @brief A of SCHEMATRIX. */
static const px_shape_t s_gly_schematrix_5 = { 8, 9, 9, s_gly_schematrix_5_r };

static const px_rect_t s_gly_schematrix_6_r[] = {
    {0,0,6,2,13}, {2,2,2,7,13},
};
/** @brief T of SCHEMATRIX. */
static const px_shape_t s_gly_schematrix_6 = { 6, 9, 2, s_gly_schematrix_6_r };

static const px_rect_t s_gly_schematrix_7_r[] = {
    {0,0,6,1,13}, {0,1,7,1,13}, {0,2,2,3,13}, {5,2,2,3,13}, {0,5,7,1,13}, {0,6,6,1,13}, {0,7,2,2,13}, {4,7,3,2,13},
};
/** @brief R of SCHEMATRIX. */
static const px_shape_t s_gly_schematrix_7 = { 7, 9, 8, s_gly_schematrix_7_r };

static const px_rect_t s_gly_schematrix_8_r[] = {
    {0,0,4,2,13}, {1,2,2,5,13}, {0,7,4,2,13},
};
/** @brief I of SCHEMATRIX. */
static const px_shape_t s_gly_schematrix_8 = { 4, 9, 3, s_gly_schematrix_8_r };

static const px_rect_t s_gly_schematrix_9_r[] = {
    {0,0,3,1,13}, {5,0,3,1,13}, {1,1,2,1,13}, {5,1,2,1,13}, {1,2,6,1,13}, {2,3,4,2,13}, {1,5,6,1,13}, {1,6,2,1,13},
    {5,6,2,2,13}, {0,7,3,2,13}, {5,8,3,1,13},
};
/** @brief X of SCHEMATRIX. */
static const px_shape_t s_gly_schematrix_9 = { 8, 9, 11, s_gly_schematrix_9_r };

/** @brief The letters of SCHEMATRIX, in order. */
static const px_shape_t * const s_gly_schematrix[10] = { &s_gly_schematrix_0, &s_gly_schematrix_1, &s_gly_schematrix_2, &s_gly_schematrix_3, &s_gly_schematrix_4, &s_gly_schematrix_5, &s_gly_schematrix_6, &s_gly_schematrix_7, &s_gly_schematrix_8, &s_gly_schematrix_9 };
/** @brief Where each letter of SCHEMATRIX starts, from the left of the word. */
static const uint8_t s_gly_schematrix_x[10] = { 0, 9, 17, 26, 34, 43, 53, 61, 70, 75 };
#define GLY_SCHEMATRIX_W 83   /**< Width of SCHEMATRIX, in its own pixels. */
#define GLY_SCHEMATRIX_H 9   /**< Its height. */

static const px_rect_t s_gly_kode_0_r[] = {
    {0,0,2,4,13}, {4,0,3,2,13}, {4,2,2,1,13}, {3,3,3,1,13}, {0,4,5,1,13}, {0,5,6,1,13}, {0,6,2,3,13}, {4,6,2,1,13},
    {4,7,3,1,13}, {5,8,2,1,13},
};
/** @brief K of KODE. */
static const px_shape_t s_gly_kode_0 = { 7, 9, 10, s_gly_kode_0_r };

static const px_rect_t s_gly_kode_1_r[] = {
    {1,0,5,1,13}, {0,1,7,1,13}, {0,2,2,5,13}, {5,2,2,5,13}, {0,7,7,1,13}, {1,8,5,1,13},
};
/** @brief O of KODE. */
static const px_shape_t s_gly_kode_1 = { 7, 9, 6, s_gly_kode_1_r };

static const px_rect_t s_gly_kode_2_r[] = {
    {0,0,5,1,13}, {0,1,6,1,13}, {0,2,2,5,13}, {4,2,2,5,13}, {0,7,6,1,13}, {0,8,5,1,13},
};
/** @brief D of KODE. */
static const px_shape_t s_gly_kode_2 = { 6, 9, 6, s_gly_kode_2_r };

static const px_rect_t s_gly_kode_3_r[] = {
    {0,0,6,2,13}, {0,2,2,2,13}, {0,4,6,2,13}, {0,6,2,1,13}, {0,7,6,2,13},
};
/** @brief E of KODE. */
static const px_shape_t s_gly_kode_3 = { 6, 9, 5, s_gly_kode_3_r };

/** @brief The letters of KODE, in order. */
static const px_shape_t * const s_gly_kode[4] = { &s_gly_kode_0, &s_gly_kode_1, &s_gly_kode_2, &s_gly_kode_3 };
/** @brief Where each letter of KODE starts, from the left of the word. */
static const uint8_t s_gly_kode_x[4] = { 0, 9, 18, 27 };
#define GLY_KODE_W 33   /**< Width of KODE, in its own pixels. */
#define GLY_KODE_H 9   /**< Its height. */

static const px_rect_t s_txt_title_r[] = {
    {0,0,2,3,13}, {5,0,2,3,13}, {10,0,5,1,13}, {18,0,6,1,13}, {32,0,4,1,13}, {40,0,3,2,13}, {45,0,2,4,13}, {49,0,5,1,13},
    {62,0,6,1,13}, {72,0,4,1,13}, {80,0,4,2,13}, {86,0,3,2,13}, {91,0,2,4,13}, {9,1,7,1,13}, {18,1,7,1,13}, {31,1,5,1,13},
    {49,1,6,1,13}, {62,1,7,1,13}, {71,1,5,1,13}, {9,2,2,5,13}, {14,2,2,5,13}, {18,2,2,3,13}, {23,2,2,3,13}, {31,2,6,1,13},
    {40,2,4,2,13}, {49,2,2,5,13}, {53,2,2,5,13}, {62,2,2,3,13}, {67,2,2,3,13}, {71,2,6,1,13}, {81,2,2,5,13}, {86,2,4,2,13},
    {0,3,7,2,13}, {31,3,2,2,13}, {34,3,3,1,13}, {71,3,2,2,13}, {74,3,3,1,13}, {35,4,2,1,13}, {40,4,7,1,13}, {75,4,2,1,13},
    {86,4,7,1,13}, {0,5,2,4,13}, {5,5,2,4,13}, {18,5,7,1,13}, {31,5,6,2,13}, {40,5,2,4,13}, {43,5,4,1,13}, {62,5,7,1,13},
    {71,5,6,2,13}, {86,5,2,4,13}, {89,5,4,1,13}, {18,6,6,1,13}, {44,6,3,2,13}, {62,6,6,1,13}, {90,6,3,2,13}, {9,7,7,1,13},
    {18,7,2,2,13}, {30,7,3,2,13}, {35,7,3,2,13}, {49,7,6,1,13}, {62,7,2,2,13}, {66,7,3,2,13}, {70,7,3,2,13}, {75,7,3,2,13},
    {80,7,4,2,13}, {10,8,5,1,13}, {45,8,2,1,13}, {49,8,5,1,13}, {91,8,2,1,13},
};
/** @brief The title, HOP AND RAIN. */
static const px_shape_t s_txt_title = { 93, 9, 69, s_txt_title_r };

#endif /* GAME_ART_H_ */
