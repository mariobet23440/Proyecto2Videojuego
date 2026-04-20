/*
 * game_engine.c
 *
 *  Created on: 19/04/2026
 *      Author: mario
 */

#include "game_engine.h"
#include <stdlib.h>

// --------------------------------------------------------------------------------------------
// CONSTANTES
// --------------------------------------------------------------------------------------------
const int8_t jump_deltay[] = {
	 0,												// El primer índice es cero
    -9, -8, -7, -6, -5, -4, -3, -2, -1, -1, -1, 0,  // Subida potente (12 pasos)
     0,                                             // Ápice (punto muerto)
     0,  1,  1,  1,  2,  3,  4,  5,  6,  7,  8,  9  // Bajada acelerada (12 pasos)
};

const float delta_x = 5;
const float terminal_speed = 9;
Projectile p1_bullets[MAX_PROJECTILES];

// --------------------------------------------------------------------------------------------
// INPUT
// --------------------------------------------------------------------------------------------
Sprite Input(uint8_t serial_input, Sprite player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES], uint16_t* jump_index)
{
	// Creamos una copia temporal de la estructura del jugador
	Sprite next_player = player;

	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	// MOVIMIENTO VERTICAL
	// Condición A. El jugador está tocando el suelo
	if(isGrounded(next_player, tilemap))
	{
		// A.1. Si la tecla UP está presionada, saltar
		if(serial_input & KEY_UP)
		{
			*jump_index = 1;
			next_player.y += jump_deltay[1];
		}

		// A.2. Si la tecla UP no está presionada, pegarse al suelo
		else
		{
			*jump_index = 0;
			// next_player.y = next_player.y;
		}
	}

	// Condición B. El jugador no está tocando el suelo (en el aire)
	else
	{
		// B.1. Lógica de Salto (Subiendo)
		if(*jump_index != 0 && *jump_index < (sizeof(jump_deltay)/sizeof(jump_deltay[0])) - 1)
		{
			*jump_index = *jump_index + 1;
			int16_t dy = jump_deltay[*jump_index];
			next_player.y += dy;

			// --- DETECCIÓN DE TECHO ---
			// Si estamos subiendo (dy < 0) y chocamos la cabeza
			if(dy < 0 && mapCollissionCheck(next_player, tilemap))
			{
				// 1. Calculamos la fila del bloque que golpeamos con la cabeza
				uint16_t fila_techo = next_player.y / TILE_SIZE;

				// 2. Snap: Alinear la cabeza al borde inferior del bloque (fila + 1)
				next_player.y = (fila_techo + 1) * TILE_SIZE;

				// 3. Cancelar impulso: Forzamos a que empiece a caer
				// Buscamos en la LUT el punto donde jump_deltay ya no sea negativo
				// o simplemente saltamos al final de la LUT para caer.
				*jump_index = 12; // Suponiendo que en el index 12 empieza la caída
			}

			// --- DETECCIÓN DE SUELO ---
			if(isGrounded(next_player, tilemap))
			{
				uint16_t fila_suelo = (next_player.y + next_player.h) / TILE_SIZE;
				next_player.y = (fila_suelo * TILE_SIZE) - next_player.h;
				*jump_index = 0;
			}
		}
		// B.2. Caída libre (Bajando)
		else
		{
			next_player.y += terminal_speed;

			// --- DETECCIÓN DE SUELO ---
			if(isGrounded(next_player, tilemap))
			{
				uint16_t fila_suelo = (next_player.y + next_player.h) / TILE_SIZE;
				next_player.y = (fila_suelo * TILE_SIZE) - next_player.h;
				*jump_index = 0;
			}
		}
	}
	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	// MOVIMIENTO HORIZONTAL

	// 1. Movimiento a la izquierda
	if(serial_input & KEY_LEFT)
	{
		next_player.x -= delta_x;

		// Si al movernos a la izquierda chocamos con algo...
		if(sidewaysCollissionCheck(next_player, tilemap))
		{
			// Calculamos la columna del tilemap donde está el lado IZQUIERDO del jugador
			uint16_t col_pared = next_player.x / TILE_SIZE;

			// Alineamos el jugador al borde DERECHO de ese tile (columna + 1)
			next_player.x = (col_pared + 1) * TILE_SIZE;
		}
	}

	// 2. Movimiento a la derecha
	if(serial_input & KEY_RIGHT)
	{
		next_player.x += delta_x;

		// Si al movernos a la derecha chocamos con algo...
		if(sidewaysCollissionCheck(next_player, tilemap))
		{
			// Calculamos la columna donde está el lado DERECHO del jugador
			uint16_t col_pared = (next_player.x + next_player.w) / TILE_SIZE;

			// Alineamos el lado derecho del jugador al borde IZQUIERDO de ese tile
			// Restamos el ancho del jugador (w) para que no se meta en el bloque
			next_player.x = (col_pared * TILE_SIZE) - next_player.w;
		}
	}

	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	// DISPARAR PROYECTILES
	if (serial_input & KEY_FIRE){
	  // Creamos proyectil saliendo del jugador hacia la derecha (dirección 1)
	  createProjectile(player, 1);

	  // Opcional: Limpiar el bit de disparo para evitar ráfaga infinita
	  // uart_input[0] &= ~KEY_FIRE;
	}
	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	// Actualizar posición del jugador antes de renderizarlo.
	return next_player;
}

// --------------------------------------------------------------------------------------------
// RENDERING
// --------------------------------------------------------------------------------------------
void renderTilemap(uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES], const uint16_t tile_colors[])
{
	uint16_t i, j;

	// Iterar por filas, luego por columnas
	for (j = 0; j < SCREEN_HEIGHT_TILES; j++){
		for (i = 0; i < SCREEN_WIDTH_TILES; i++){
			// Obtener coordenadas e índice de tile
			uint16_t x = i*TILE_SIZE;
			uint16_t y = j*TILE_SIZE;
			uint16_t tile_id = tilemap[j][i];

			// Dibujar tile (Por el momento es un rectángulo)
			FillRect(x, y, TILE_SIZE, TILE_SIZE, tile_colors[tile_id]);
		}
	}
}

void renderPlayer(Sprite player)
{
	float xo = player.xo;
	float yo = player.yo;
	float x  = player.x;
	float y  = player.y;
	float w  = player.w;
	float h  = player.h;

	FillRect(xo,yo,w,h,COLOR_SKY);

	FillRect(x,y,w,h,COLOR_PLAYER);
}

// Renderizar Proyectiles
void renderProjectiles(void) {
	// Iterar por cada proyectil en el pool
    for (int i = 0; i < MAX_PROJECTILES; i++) {

    	// Si el proyectil está vivo
    	if (p1_bullets[i].alive) {
            // 1. Borrar rastro anterior (usando las coordenadas xo, yo)
            FillRect(p1_bullets[i].sprite.xo, p1_bullets[i].sprite.yo,
                     p1_bullets[i].sprite.w, p1_bullets[i].sprite.h, COLOR_SKY);

            // 2. Dibujar nueva posición
            FillRect(p1_bullets[i].sprite.x, p1_bullets[i].sprite.y,
                     p1_bullets[i].sprite.w, p1_bullets[i].sprite.h, COLOR_BLOCK);
        }
        else if (p1_bullets[i].sprite.xo != 0) {
            // Limpieza final: Si el proyectil acaba de morir, borramos su último rastro
            FillRect(p1_bullets[i].sprite.xo, p1_bullets[i].sprite.yo,
                     p1_bullets[i].sprite.w, p1_bullets[i].sprite.h, COLOR_SKY);
            p1_bullets[i].sprite.xo = 0; // Evitar que siga borrando en cada frame
        }
    }
}

// --------------------------------------------------------------------------------------------
// COLISIONES
// --------------------------------------------------------------------------------------------
uint8_t isGrounded(Sprite player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES])
{
    // Usamos un pequeño margen (offset) de 2 píxeles para no tocar las paredes laterales
    uint16_t left_foot  = (player.x + 2) / TILE_SIZE;
    uint16_t right_foot = (player.x + player.w - 2) / TILE_SIZE;

    // Revisamos exactamente el píxel debajo de los pies
    uint16_t down = (player.y + player.h + 1) / TILE_SIZE;

    // Si el sensor de los pies detecta un bloque sólido...
    if(tilemap[down][left_foot] & 1)  return TRUE;
    if(tilemap[down][right_foot] & 1) return TRUE;

    return FALSE;
}

uint8_t sidewaysCollissionCheck(Sprite player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES])
{
	// 1. Aproximar la posición de las esquinas del jugador en el tilemap
	uint16_t left 	= player.x / TILE_SIZE;
	uint16_t right 	= (player.x + player.w) / TILE_SIZE;
	uint16_t up		= player.y / TILE_SIZE;

	// 2. Si alguna de las esquinas está en el lugar de un tile != 0 devolver TRUE
	if(tilemap[up][left]  != 0) 	return TRUE;
	if(tilemap[up][right] != 0) 	return TRUE;

	// 3. En caso contrario, devolver false
	return FALSE;
}

uint8_t mapCollissionCheck(Sprite player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES])
{
	// 1. Aproximar la posición de las esquinas del jugador en el tilemap
	uint16_t left 	= player.x / TILE_SIZE;
	uint16_t right 	= (player.x + player.w) / TILE_SIZE;
	uint16_t up		= player.y / TILE_SIZE;
	uint16_t down 	= (player.y + player.h) / TILE_SIZE;

	// 2. Si alguna de las esquinas está en el lugar de un tile != 0 devolver TRUE
	if(tilemap[up][left]  != 0) 	return TRUE;
	if(tilemap[up][right] != 0) 	return TRUE;
	if(tilemap[down][left]  != 0) 	return TRUE;
	if(tilemap[down][right] != 0) 	return TRUE;

	// 3. En caso contrario, devolver false
	return FALSE;
}

// --------------------------------------------------------------------------------------------
// PROYECTILES
// --------------------------------------------------------------------------------------------

// Inicializar pool de proyectiles
void initProjectiles(void) {
	// Iterar sobre el arreglo de Projectiles, ponerlos todos en not alive.
    for(int i = 0; i < MAX_PROJECTILES; i++) {
        p1_bullets[i].alive = 0;
    }
}

// CREAR PROYECTIL - Buscar un espacio vacío en el pool y activarlo
void createProjectile(Sprite player, int8_t dir) {
    for(int i = 0; i < MAX_PROJECTILES; i++) {
    	// Si se encuentra un espacio libre (alive = 0) llenarlo de datos
        if(p1_bullets[i].alive == 0) {
            p1_bullets[i].sprite.x = player.x + (dir > 0 ? player.w : -4);
            p1_bullets[i].sprite.y = player.y + (player.h / 2);
            p1_bullets[i].sprite.w = 4; // Tamaño fijo del proyectil
            p1_bullets[i].sprite.h = 4;
            p1_bullets[i].direction = dir;
            p1_bullets[i].speed = 5;
            p1_bullets[i].alive = 1;
            break; // Salimor
        }
    }
}

// ACTUALIZAR Y RENDERIZAR
void updateProjectiles(void) {
	// Iterar por cada proyectil en el pool
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        // Si la bala está "viva"
    	if (p1_bullets[i].alive) {
            // 1. Guardar posición actual como "vieja" antes de mover
            p1_bullets[i].sprite.xo = p1_bullets[i].sprite.x;
            p1_bullets[i].sprite.yo = p1_bullets[i].sprite.y;

            // 2. Aplicar movimiento horizontal
            p1_bullets[i].sprite.x += (p1_bullets[i].direction * p1_bullets[i].speed);

            // 3. Check de límites (Destruir si sale de pantalla)
            if (p1_bullets[i].sprite.x > SCREEN_WIDTH_PX || p1_bullets[i].sprite.x < -10) {
                p1_bullets[i].alive = 0;
            }

            // Aquí podrías agregar colisiones con el mapa en el futuro
        }
    }
}
