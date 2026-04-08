/*
 * MOTOR DE VIDEOJUEGOS
 * DESARROLLADO POR: Mario Betancourt (23440)
 * DESCRIPCIÓN: Implementa físicas y movimiento de jugador
 * game_engine.c
 *
 *  Created on: 26/03/2026
 *      Author: mario
 */

#include "game_engine.h"

// -----------------------------------------------------------------------------
// VARIABLES INTERNAS
// -----------------------------------------------------------------------------

Box PlayerBox = {
	.minX = 1,
	.minY = 1,
	.maxX = 16,
	.maxY = 16
};

// Estructuras de Jugador
Player player1 = {
    .g = 9,
	.x = 0,
	.y = 0,
	.horizontalSpeed = 0,
    .jumpSpeed = 0,
};

// Vector de velocidad de jugador
Vector2 velocity = {
    .x = 0.0f,
    .y = 0.0f
};

// ENTRADAS DE ADC
uint8_t xInput = 0; 	// Entrada X de Joystick
uint8_t yInput = 0;		// Entrada Y de Joystick
uint8_t JumpInput = 0;	// Botón A

// -----------------------------------------------------------------------------
// COLISIONES
// -----------------------------------------------------------------------------s
uint8_t checkAABBCollission(Box A, Box B){
	/*
	 * DETECCIÓN DE COLISIONES AABB
	 * Retorna 1 si una caja A y una caja B se traslapan, y 0 si no.
	 * A [Box] : Caja 1
	 * B [Box] : Caja 2
	 */

	// Si las cajas están en capas diferentes que no deben interactuar, retornar 0
	if ((A.LayerMask & B.LayerMask) == 0) return 0;

	// Revisar colisiones
	uint8_t AisToTheRigthOfB 	= (uint8_t)(A.minX > B.maxX);
	uint8_t AisToTheLeftOfB 	= (uint8_t)(A.maxX < B.minX);
	uint8_t AisAboveB 			= (uint8_t)(A.minY < B.maxY);
	uint8_t AisBelowB 			= (uint8_t)(A.maxY > B.minY);
	return !(AisToTheRigthOfB || AisToTheLeftOfB || AisAboveB || AisBelowB);
}

//void UpdatePlayerBox(Player *p) {
//    p->playerBox.minX = (uint16_t)p->x;
//    p->playerBox.minY = (uint16_t)p->y;
//    p->playerBox.maxX = (uint16_t)p->x + PLAYER_WIDTH;
//    p->playerBox.maxY = (uint16_t)p->y + PLAYER_HEIGHT;
//}

// -----------------------------------------------------------------------------
// CONTROLES
// -----------------------------------------------------------------------------
void ProcessInputs(void){
	// Movimiento horizontal del jugador
	if(xInput > 128) 	velocity.x = player1.horizontalSpeed;
	else 				velocity.x = -player1.horizontalSpeed;

	// Salto del jugador
    if(JumpInput)       velocity.y = player1.jumpSpeed;
}

// -----------------------------------------------------------------------------
// FÍSICAS
// -----------------------------------------------------------------------------

