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

// -----------------------------------------------------------------------------
// DEFINICIONES
// -----------------------------------------------------------------------------
#define SCREEN_WIDTH 	320
#define SCREEN_HEIGHT 	240
#define PLAYER_WIDTH 	16
#define PLAYER_HEIGHT 	16
// -----------------------------------------------------------------------------
// TYPEDEFS
// -----------------------------------------------------------------------------
enum mask_layers{
	GROUND
};

typedef struct{
	uint16_t minX;
	uint16_t minY;
	uint16_t maxX;
	uint16_t maxY;
	uint16_t LayerMask;
} Box;

typedef struct{
	float 	g;
	float 	x;
	float 	y;
	float 	horizontalSpeed;
	float 	jumpSpeed;
} Player;

typedef struct{
	float x;
	float y;
} Vector2;

// -----------------------------------------------------------------------------
// PROTOTIPOS DE FUNCIONES
// -----------------------------------------------------------------------------
uint8_t checkAABBCollission(Box A, Box B);

#endif /* INC_GAME_ENGINE_H_ */
