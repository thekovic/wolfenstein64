/* SPDX-License-Identifier: MIT */
/*
 * Copyright (c) 2026 daevangelion
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
/* perfov_font.h -- the overlay's font: ASCII 32..95 (digits, capitals, punctuation; lower case is
 * shown as capitals), 5 x 7 pixels in a 6 x 8 cell. Drawn for this project; one row per byte, the
 * five low bits, bit 4 the left pixel. */
#ifndef N64_PERFOV_FONT_H
#define N64_PERFOV_FONT_H

#include <stdint.h>

#define PEROV_FONT_FIRST	32
#define PEROV_FONT_COUNT	64
#define PEROV_CELL_W		6
#define PEROV_CELL_H		8
#define PEROV_GLYPH_H		7

static const uint8_t perfov_font[PEROV_FONT_COUNT][PEROV_GLYPH_H] = {
	{  0,  0,  0,  0,  0,  0,  0 },	/* space */
	{  4,  4,  4,  4,  4,  0,  4 },	/* ! */
	{ 10, 10, 10,  0,  0,  0,  0 },	/* " */
	{ 10, 10, 31, 10, 31, 10, 10 },	/* # */
	{  4, 15, 20, 14,  5, 30,  4 },	/* $ */
	{ 24, 25,  2,  4,  8, 19,  3 },	/* % */
	{ 12, 18, 20,  8, 21, 18, 13 },	/* & */
	{ 12,  4,  8,  0,  0,  0,  0 },	/* ' */
	{  2,  4,  8,  8,  8,  4,  2 },	/* ( */
	{  8,  4,  2,  2,  2,  4,  8 },	/* ) */
	{  0,  4, 21, 14, 21,  4,  0 },	/* * */
	{  0,  4,  4, 31,  4,  4,  0 },	/* + */
	{  0,  0,  0,  0, 12,  4,  8 },	/* , */
	{  0,  0,  0, 31,  0,  0,  0 },	/* - */
	{  0,  0,  0,  0,  0, 12, 12 },	/* . */
	{  0,  1,  2,  4,  8, 16,  0 },	/* / */
	{ 14, 17, 19, 21, 25, 17, 14 },	/* 0 */
	{  4, 12,  4,  4,  4,  4, 14 },	/* 1 */
	{ 14, 17,  1,  2,  4,  8, 31 },	/* 2 */
	{ 31,  2,  4,  2,  1, 17, 14 },	/* 3 */
	{  2,  6, 10, 18, 31,  2,  2 },	/* 4 */
	{ 31, 16, 30,  1,  1, 17, 14 },	/* 5 */
	{  6,  8, 16, 30, 17, 17, 14 },	/* 6 */
	{ 31,  1,  2,  4,  8,  8,  8 },	/* 7 */
	{ 14, 17, 17, 14, 17, 17, 14 },	/* 8 */
	{ 14, 17, 17, 15,  1,  2, 12 },	/* 9 */
	{  0, 12, 12,  0, 12, 12,  0 },	/* : */
	{  0, 12, 12,  0, 12,  4,  8 },	/* ; */
	{  2,  4,  8, 16,  8,  4,  2 },	/* < */
	{  0,  0, 31,  0, 31,  0,  0 },	/* = */
	{  8,  4,  2,  1,  2,  4,  8 },	/* > */
	{ 14, 17,  1,  2,  4,  0,  4 },	/* ? */
	{ 14, 17,  1, 13, 21, 21, 14 },	/* @ */
	{ 14, 17, 17, 31, 17, 17, 17 },	/* A */
	{ 30, 17, 17, 30, 17, 17, 30 },	/* B */
	{ 14, 17, 16, 16, 16, 17, 14 },	/* C */
	{ 28, 18, 17, 17, 17, 18, 28 },	/* D */
	{ 31, 16, 16, 30, 16, 16, 31 },	/* E */
	{ 31, 16, 16, 30, 16, 16, 16 },	/* F */
	{ 14, 17, 16, 23, 17, 17, 15 },	/* G */
	{ 17, 17, 17, 31, 17, 17, 17 },	/* H */
	{ 14,  4,  4,  4,  4,  4, 14 },	/* I */
	{  7,  2,  2,  2,  2, 18, 12 },	/* J */
	{ 17, 18, 20, 24, 20, 18, 17 },	/* K */
	{ 16, 16, 16, 16, 16, 16, 31 },	/* L */
	{ 17, 27, 21, 21, 17, 17, 17 },	/* M */
	{ 17, 17, 25, 21, 19, 17, 17 },	/* N */
	{ 14, 17, 17, 17, 17, 17, 14 },	/* O */
	{ 30, 17, 17, 30, 16, 16, 16 },	/* P */
	{ 14, 17, 17, 17, 21, 18, 13 },	/* Q */
	{ 30, 17, 17, 30, 20, 18, 17 },	/* R */
	{ 15, 16, 16, 14,  1,  1, 30 },	/* S */
	{ 31,  4,  4,  4,  4,  4,  4 },	/* T */
	{ 17, 17, 17, 17, 17, 17, 14 },	/* U */
	{ 17, 17, 17, 17, 17, 10,  4 },	/* V */
	{ 17, 17, 17, 21, 21, 21, 10 },	/* W */
	{ 17, 17, 10,  4, 10, 17, 17 },	/* X */
	{ 17, 17, 10,  4,  4,  4,  4 },	/* Y */
	{ 31,  1,  2,  4,  8, 16, 31 },	/* Z */
	{ 14,  8,  8,  8,  8,  8, 14 },	/* [ */
	{  0, 16,  8,  4,  2,  1,  0 },	/* \ */
	{ 14,  2,  2,  2,  2,  2, 14 },	/* ] */
	{  4, 10, 17,  0,  0,  0,  0 },	/* ^ */
	{  0,  0,  0,  0,  0,  0, 31 },	/* _ */
};

/* The glyph index of a character: lower case folds to capitals, anything else is `?`. */
static inline unsigned perfov_glyph_index(unsigned char c)
{
	if (c >= 'a' && c <= 'z')
		c = (unsigned char)(c - 32);
	return c >= PEROV_FONT_FIRST && c < PEROV_FONT_FIRST + PEROV_FONT_COUNT ? c - PEROV_FONT_FIRST : '?' - PEROV_FONT_FIRST;
}

#endif
