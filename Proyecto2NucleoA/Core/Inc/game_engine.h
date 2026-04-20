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

// Definición de colores de tilemap (RGB565)
#define COLOR_SKY        0x07FF  // Celeste
#define COLOR_GROUND     0x0400  // Verde oscuro (Suelo)
#define COLOR_BLOCK      0xF800  // Rojo (Bloques tipo 2)
#define COLOR_DECO1      0xFFE0  // Amarillo (Decoración 3)
#define COLOR_DECO2      0xF81F  // Magenta (Decoración 4)
#define COLOR_PLAYER     0x0000  // Jugador

// Definición de colores de uso general (RGB565)
#define COLOR_RED       0xF800
#define COLOR_BLUE      0x001F
#define COLOR_BLACK     0x0000
#define COLOR_WHITE     0xFFFF
#define COLOR_GREEN     0x0400
#define COLOR_YELLOW    0xFFE0

// Dimensiones de Tilemap
#define TMP_X_TILES   20
#define TMP_Y_TILES   15

// Valores Booleanos
#define TRUE	1
#define FALSE	0

// Direcciones
#define DIRECTION_LEFT	-1
#define DIRECTION_RIGHT	 1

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
    int	  direction;
} Sprite;


// Solo los datos que cambian
typedef struct {
    float current;
    float max;
} Health;

// La configuración visual (puedes tener una para P1 y otra para P2)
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

typedef struct{
	uint8_t up;
	uint8_t down;
	uint8_t left;
	uint8_t right;
	uint8_t fire;
} Keyset;

typedef struct {
	uint16_t color;
} PlayerStyle;

typedef struct {
    uint16_t id;
    Sprite sprite;
    Health health;
    Keyset keyset;
    PlayerStyle style;
} Player;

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
Player Input(uint8_t serial_input, Player player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES], uint16_t* jump_index);
void renderTilemap(uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES], const uint16_t tile_colors[]);
void renderPlayer(Player *p);
void renderPlayerOptimized(Player *p);
void renderPlayerAnimated(Player *p, uint16_t jump_idx);
void renderProjectiles(void);
void RenderHPBar(float current, float max, BarStyle style);
uint8_t isGrounded(Sprite player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES]);
uint8_t sidewaysCollissionCheck(Sprite player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES]);
uint8_t mapCollissionCheck(Sprite player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES]);
void initProjectiles(void);
void createProjectile(Sprite player, int8_t dir);
void updateProjectiles(Player *p1, Player *p2, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES]);
void updatePlayerPos(Player *player);

#endif /* INC_GAME_ENGINE_H_ */
