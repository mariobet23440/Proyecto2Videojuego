/*
 * damark_lib.c
 *
 *  Created on: 20/04/2026
 *      Author: mario
 */

#ifndef INC_DAMARK_LIB_C_
#define INC_DAMARK_LIB_C_

#include <stdint.h>
#include "ili9341.h"
#include "fatfs_sd.h"
#include <stdio.h>
#include <string.h>

// DEFINICIONES

#define P_BEN    0
#define P_ALBEDO 1

#define A_HUMAN  0
#define A_FUEGO  1
#define A_DIAM   2
#define A_4BRAZ  3
#define A_XLR8   4

#define ST_IDLE   0
#define ST_WALK   1
#define ST_JUMP   2
#define ST_CROUCH 3
#define ST_ATK_S  4
#define ST_ATK_H  5
#define ST_SPEC   6
#define ST_DEF    7
#define ST_ULTI   8
#define ST_TRANS  9

// -----------------------------------------------------------------------------
// ESTRUCTURAS
// -----------------------------------------------------------------------------

// Sprite General
typedef struct
{
	float xo;
	float yo;
    float x;
    float y;
    float w;
    float h;
    int	  direction;
} Sprite;

// Barras de vida
typedef struct {
    float current;
    float max;
} Health;

typedef struct {
    uint16_t x, y, w, h;
    uint16_t color_full;
    uint16_t color_empty;
    uint8_t inverted;
} BarStyle;

typedef struct {
	char *text;
	int x;
	int y;
	int fontSize;
	int color;
	int background;
} BarFont;

// Controles
typedef struct{
	uint8_t up;
	uint8_t down;
	uint8_t left;
	uint8_t right;
	uint8_t fire;
} Keyset;

// Proyectil
typedef struct {
    uint8_t alive;        // 1 activo, 0 libre
    Sprite sprite;
    int8_t direction;     // 1 derecha, -1 izquierda
    uint8_t speed;
    uint16_t color;       // Color del rectángulo (ej: COLOR_RED)
} Projectile;


// Animaciones
typedef struct {
	int alien_id;			// ID de alien
	ActionState action_id;	// Id de acción
	char path_archivo[40];	// Path de archivo
	int frame_actual;		// Frame actual
	int total_frames;		// Número total de frames
	uint32_t ultimo_tick;	// Instante de último frame
	int speed_mod;			// Modificador de animación
	int anim_dir;     		// Boomerang (1 adelante, -1 atrás) para defensas
	uint8_t en_ram;   		// 1 = Array de SRAM, 0 = Streaming de SD
} PlayerAnimation;

// Estructura de jugador
typedef struct {
    Health 			health;
    Keyset 			keyset;
    Sprite 			sprite;
    PlayerAnimation anim;
} UnifiedPlayer;

// Metadata de sprite
typedef struct {
    uint16_t w;
    uint16_t h;
    uint8_t frames;
} SpriteMeta;

extern FATFS fs;
extern FIL fil_char;

Projectile pool_proyectiles[MAX_PROJECTILES];


#endif /* INC_DAMARK_LIB_C_ */
