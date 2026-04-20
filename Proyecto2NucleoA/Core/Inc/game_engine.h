/*
 * game_engine.h
 *
 *  Created on: 26/03/2026
 *      Author: mario
 */

#ifndef INC_GAME_ENGINE_H_
#define INC_GAME_ENGINE_H_

// -----------------------------------------------------------------------------
// LIBRERÍAS EXTERNAS
// -----------------------------------------------------------------------------
#include <stdint.h>
#include "ili9341.h"

// -----------------------------------------------------------------------------
// DEFINICIONES
// -----------------------------------------------------------------------------
// Dimensiones de pantalla
#define TILE_SIZE 			16
#define SCREEN_WIDTH_PX 	320
#define SCREEN_HEIGHT_PX	240
#define SCREEN_WIDTH_TILES  20
#define SCREEN_HEIGHT_TILES 15

// Definición de colores (RGB565)
#define COLOR_SKY        0x07FF  // Celeste
#define COLOR_GROUND     0x0400  // Verde oscuro (Suelo)
#define COLOR_BLOCK      0xF800  // Rojo (Bloques tipo 2)
#define COLOR_DECO1      0xFFE0  // Amarillo (Decoración 3)
#define COLOR_DECO2      0xF81F  // Magenta (Decoración 4)

//#define COLOR_RED        0xF800  // Rojo (Bloques tipo 2)
//#define COLOR_YELLOW     0xFFE0
//#define COLOR_GREEN      0x0700
//#define COLOR_BLUE       0x03D0

#define COLOR_PLAYER     0x0000  // Jugador

// Llaves de control
#define KEY_UP			 1
#define KEY_DOWN		 2
#define KEY_LEFT		 4
#define KEY_RIGHT		 8
#define KEY_FIRE		 16

// Dimensiones de Tilemap
#define TMP_X_TILES   20
#define TMP_Y_TILES   15

// Valores Booleanos
#define TRUE	1
#define FALSE	0

#define MAX_PROJECTILES 100


// -----------------------------------------------------------------------------
// TYPEDEFS
// -----------------------------------------------------------------------------
typedef struct
{
	float xo;
	float yo;
    float x;
    float y;
    float w;
    float h;
} Sprite;

typedef struct {
    Sprite sprite;      // Posición y dimensiones
    uint8_t alive;      // 1 si está activo, 0 si está libre
    int8_t direction;   // 1 derecha, -1 izquierda
    uint8_t speed;      // Velocidad horizontal
} Projectile;

// -----------------------------------------------------------------------------
// CONSTANTES
// -----------------------------------------------------------------------------
extern const int8_t jump_deltay[];
extern const float delta_x;
extern const float terminal_speed;
extern Projectile p1_bullets[MAX_PROJECTILES];

// -----------------------------------------------------------------------------
// PROTOTIPOS DE FUNCIONES
// -----------------------------------------------------------------------------
Sprite Input(uint8_t serial_input, Sprite player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES], uint16_t *jump_index);
void renderTilemap(uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES], const uint16_t tile_colors[]);
void renderPlayer(Sprite player);
void renderProjectiles(void);
uint8_t isGrounded(Sprite player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES]);
uint8_t sidewaysCollissionCheck(Sprite player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES]);
uint8_t mapCollissionCheck(Sprite player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES]);
void initProjectiles(void);
void createProjectile(Sprite player, int8_t dir);
void updateProjectiles(void);

#endif /* INC_GAME_ENGINE_H_ */
