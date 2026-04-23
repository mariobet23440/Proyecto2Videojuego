/*
OMNITRIX GAME ENGINE
Creador: Mario Betancourt
*/

// -----------------------------------------------------------------------------
// LIBRERÍAS
// -----------------------------------------------------------------------------
#include <stdint.h>

// -----------------------------------------------------------------------------
// DEFINICIONES
// -----------------------------------------------------------------------------
#define ScreenWidth 	320
#define ScreenHeight 	240

// -----------------------------------------------------------------------------
// DEFINICIONES DE TIPOS
// -----------------------------------------------------------------------------
typedef struct{
	uint16_t minX;
	uint16_t minY;
	uint16_t maxX;
	uint16_t maxY;
} Box;

typedef struct{
	float g;
	float x;
	float y;
	float HorizontalSpeed;
	float JumpSpeed;
} Player;

typedef struct{
	float x;
	float y;
} Vector2;


// -----------------------------------------------------------------------------
// VARIABLES
// -----------------------------------------------------------------------------
// ESTRUCTURAS DE JUGADOR
Player Player1 = {
    .g = 9,
	.x = 0,
	.y = 0,
	.HorizontalSpeed = 0,
    .JumpSpeed = 0
};

// Vector de velocidad de jugador
Vector2 velocity = {
    .x = 0.0f,
    .y = 0.0f
};

// ENTRADAS
/*
NOTA DE PROGRAMADOR: Las entradas provienen de 
*/
uint8_t xInput      = 0;    // Entrada X de Joystick
uint8_t yInput      = 0;	// Entrada Y de Joystick
uint8_t JumpInput   = 0;	// Botón de Salto


// -----------------------------------------------------------------------------
// PROTOTIPOS DE FUNCIONES
// -----------------------------------------------------------------------------
// private PFP
uint8_t checkAABBCollission(Box A, Box B);
void ProcessInputs(void)

// -----------------------------------------------------------------------------
// FUNCIONES
// -----------------------------------------------------------------------------
// USER CODE BEGIN 0
// Detección de colisiones
uint8_t checkAABBCollission(Box A, Box B){
	/*
	 * DETECCIÓN DE COLISIONES AABB
	 * Retorna 1 si una caja A y una caja B se traslapan, y 0 si no.
	 * A [Box] : Caja 1
	 * B [Box] : Caja 2
	 */
	uint8_t AisToTheRigthOfB 	= (uint8_t)(A.minX > B.maxX);
	uint8_t AisToTheLeftOfB 	= (uint8_t)(A.maxX < B.minX);
	uint8_t AisAboveB 			= (uint8_t)(A.minY < B.maxY);
	uint8_t AisBelowB 			= (uint8_t)(A.maxY > B.minY);
	return !(AisToTheRigthOfB || AisToTheLeftOfB || AisAboveB || AisBelowB);
}


void ProcessInputs(void)
{
	// Movimiento horizontal del jugador
	if(xInput > 128) 	velocity.x = player.HorizontalSpeed;
	else 				velocity.x = -player.HorizontalSpeed;

	// Salto del jugador
    if(JumpInput)       velocity.y = player.JumpSpeed;
}