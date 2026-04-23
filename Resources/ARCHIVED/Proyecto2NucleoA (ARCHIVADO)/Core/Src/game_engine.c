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
Player Input(uint8_t serial_input, Player player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES], uint16_t* jump_index)
{
	// Creamos una copia temporal de la estructura del jugador
	Sprite next_player = player.sprite;

	// Entradas seriales
	uint8_t key_up 	  = player.keyset.up;
	// uint8_t key_down  = player.keyset.down;
	uint8_t key_left  = player.keyset.left;
	uint8_t key_right = player.keyset.right;
	uint8_t key_fire  = player.keyset.fire;


	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	// MOVIMIENTO VERTICAL
	// Condición A. El jugador está tocando el suelo
	if(isGrounded(next_player, tilemap))
	{
		// A.1. Si la tecla UP está presionada, saltar
		if(serial_input & key_up)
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
	if(serial_input & key_left)
	{
		next_player.x -= delta_x;
		next_player.direction = DIRECTION_LEFT;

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
	if(serial_input & key_right)
	{
		next_player.x += delta_x;
		next_player.direction = DIRECTION_RIGHT;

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
	if (serial_input & key_fire){
	  // Creamos proyectil saliendo del jugador hacia la derecha (dirección 1)
	  createProjectile(next_player, next_player.direction);

	  // Opcional: Limpiar el bit de disparo para evitar ráfaga infinita
	  // uart_input[0] &= ~KEY_FIRE;
	}
	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	// Actualizar posición del jugador antes de renderizarlo.
	Player output = player;
	output.sprite = next_player;
	return output;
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

			// Animación
			HAL_Delay(10 * j / SCREEN_HEIGHT_TILES);
		}
	}
}

void renderPlayer(Player *p)
{
	float xo = p->sprite.xo;
	float yo = p->sprite.yo;
	float x  = p->sprite.x;
	float y  = p->sprite.y;
	float w  = p->sprite.w;
	float h  = p->sprite.h;
	uint16_t color = p -> style.color;

	FillRect(xo,yo,w,h,COLOR_SKY);

	FillRect(x,y,w,h,color);
}

void renderPlayerOptimized(Player *p) {
    float x  = p->sprite.x;
    float y  = p->sprite.y;
    float xo = p->sprite.xo;
    float yo = p->sprite.yo;
    float w  = p->sprite.w;
    float h  = p->sprite.h;
    uint16_t color = p->style.color;

    // 1. Si no se ha movido nada, no gastamos ciclos de CPU
    if (x == xo && y == yo) return;

    // 2. CASO ESPECIAL: Si el salto es muy grande (teletransportación)
    // o no hay traslape, es mejor borrar todo y redibujar.
    if (abs(x - xo) >= w || abs(y - yo) >= h) {
        FillRect(xo, yo, w, h, COLOR_SKY); // Borrar viejo
        FillRect(x, y, w, h, color);       // Dibujar nuevo
        return;
    }

    // 3. OPTIMIZACIÓN POR FRANJAS (Solo actualizamos los bordes)

    // --- MOVIMIENTO HORIZONTAL ---
    if (x > xo) {
        // Se movió a la derecha: borrar franja izquierda, dibujar franja derecha
        FillRect(xo, yo, x - xo, h, COLOR_SKY);
        FillRect(xo + w, y, x - xo, h, color);
    }
    else if (x < xo) {
        // Se movió a la izquierda: borrar franja derecha, dibujar franja izquierda
        FillRect(x + w, yo, xo - x, h, COLOR_SKY);
        FillRect(x, y, xo - x, h, color);
    }

    // --- MOVIMIENTO VERTICAL ---
    if (y > yo) {
        // Se movió hacia abajo: borrar franja superior, dibujar franja inferior
        // Usamos el nuevo 'x' para evitar dejar pixeles huérfanos en diagonal
        FillRect(x, yo, w, y - yo, COLOR_SKY);
        FillRect(x, yo + h, w, y - yo, color);
    }
    else if (y < yo) {
        // Se movió hacia arriba: borrar franja inferior, dibujar franja superior
        FillRect(x, y + h, w, yo - y, COLOR_SKY);
        FillRect(x, y, w, yo - y, color);
    }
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

void renderPlayerAnimated(Player *p, uint16_t jump_idx) {
    // 1. DIMENSIONES BASE
    float x = p->sprite.x;
    float y = p->sprite.y;
    float w = p->sprite.w;
    float h = p->sprite.h;

    // 2. LÓGICA DE DEFORMACIÓN (Calculamos el nuevo tamaño)
    float draw_w = w;
    float draw_h = h;
    float offset_x = 0;

    if (jump_idx > 0 && jump_idx < 12) { // Subiendo (Estiramiento)
        draw_h += 4;
        draw_w -= 2;
        offset_x = 1;
    }
    else if (jump_idx >= 12) { // Cayendo (Se estira un poco menos)
        draw_h += 2;
        draw_w -= 1;
        offset_x = 0.5;
    }

    // 3. EL BORRADO CRÍTICO
    // Borramos un área un poco más grande (p.ej. +4 píxeles por lado)
    // en la posición ANTERIOR para asegurar que no queden restos.
    FillRect(p->sprite.xo - 2, p->sprite.yo - 2, w + 6, h + 6, COLOR_SKY);

    // 4. EL DIBUJO NUEVO
    FillRect(x + offset_x, y, draw_w, draw_h, p->style.color);

    // 5. OJO: Los "Ojos" (Opcional para dar dirección)
    uint16_t eye_color = COLOR_BLACK;
    float eye_w = 2;
    float eye_h = 2;
    if(p->sprite.direction == DIRECTION_RIGHT) {
        FillRect(x + offset_x + draw_w - 4, y + 4, eye_w, eye_h, eye_color);
    } else {
        FillRect(x + offset_x + 2, y + 4, eye_w, eye_h, eye_color);
    }
}

// Dibujar barra de vida
void RenderHPBar(float current, float max, BarStyle style) {
    float ratio = current / max;
    if (ratio < 0) ratio = 0;

    uint16_t green_w = (uint16_t)(style.w * ratio);
    uint16_t red_w   = style.w - green_w;

    if (!style.inverted) {
        // Normal: Verde izquierda, Rojo derecha
        FillRect(style.x, style.y, green_w, style.h, style.color_full);
        FillRect(style.x + green_w, style.y, red_w, style.h, style.color_empty);
    } else {
        // Invertida (para el lado derecho de la pantalla)
        FillRect(style.x, style.y, red_w, style.h, style.color_empty);
        FillRect(style.x + red_w, style.y, green_w, style.h, style.color_full);
    }
}

// --------------------------------------------------------------------------------------------
// COLISIONES
// --------------------------------------------------------------------------------------------
uint8_t isGrounded(Sprite sprite, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES])
{
	// 1. Aproximar la posición de las esquinas del jugador en el tilemap
	uint16_t left 	= sprite.x / TILE_SIZE;
	uint16_t right 	= (sprite.x + sprite.w) / TILE_SIZE;
	uint16_t down 	= (sprite.y + sprite.h) / TILE_SIZE;

	// 2. Si alguna de las esquinas está en el lugar de un tile != 0 devolver TRUE
	if(tilemap[down][left]  != 0) return TRUE;
	if(tilemap[down][right] != 0) return TRUE;

	// 3. En caso contrario, devolver false
	return FALSE;
}

uint8_t sidewaysCollissionCheck(Sprite sprite, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES])
{
	// 1. Aproximar la posición de las esquinas del jugador en el tilemap
	uint16_t left 	= sprite.x / TILE_SIZE;
	uint16_t right 	= (sprite.x + sprite.w) / TILE_SIZE;
	uint16_t up		= sprite.y / TILE_SIZE;

	// 2. Si alguna de las esquinas está en el lugar de un tile != 0 devolver TRUE
	if(tilemap[up][left]  != 0) 	return TRUE;
	if(tilemap[up][right] != 0) 	return TRUE;

	// 3. En caso contrario, devolver false
	return FALSE;
}

uint8_t mapCollissionCheck(Sprite sprite, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES])
{
	// 1. Aproximar la posición de las esquinas del jugador en el tilemap
	uint16_t left 	= sprite.x / TILE_SIZE;
	uint16_t right 	= (sprite.x + sprite.w) / TILE_SIZE;
	uint16_t up		= sprite.y / TILE_SIZE;
	uint16_t down 	= (sprite.y + sprite.h) / TILE_SIZE;

	// 2. Si alguna de las esquinas está en el lugar de un tile != 0 devolver TRUE
	if(tilemap[up][left]  != 0) 	return TRUE;
	if(tilemap[up][right] != 0) 	return TRUE;
	if(tilemap[down][left]  != 0) 	return TRUE;
	if(tilemap[down][right] != 0) 	return TRUE;

	// 3. En caso contrario, devolver false
	return FALSE;
}

uint8_t CheckCollisionAABB(Sprite s1, Sprite s2) {
    return (s1.x < s2.x + s2.w &&
            s1.x + s1.w > s2.x &&
            s1.y < s2.y + s2.h &&
            s1.y + s1.h > s2.y);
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
void createProjectile(Sprite sprite, int8_t dir) {
    for(int i = 0; i < MAX_PROJECTILES; i++) {
    	// Si se encuentra un espacio libre (alive = 0) llenarlo de datos
        if(p1_bullets[i].alive == 0) {
            p1_bullets[i].sprite.x = sprite.x + (dir > 0 ? sprite.w : -4);
            p1_bullets[i].sprite.y = sprite.y + (sprite.h / 2);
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
void updateProjectiles(Player *p1, Player *p2, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES]) {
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

            // 4. Detectar colisión con el oponente (ejemplo: p2)
			if (CheckCollisionAABB(p1_bullets[i].sprite, p2->sprite)) {
				p2->health.current -= 10; // Restar vida
				p1_bullets[i].alive = 0;  // Destruir bala

				// Limitar que la vida no sea menor a 0
				if (p2->health.current < 0) p2->health.current = 0;
			}

			// 5. Detectar colisión con el mapa
			if (mapCollissionCheck(p1_bullets[i].sprite, tilemap))
			{
				p1_bullets[i].alive = 0;  // Destruir bala
			}
        }
    }
}


// --------------------------------------------------------------------------------------------
// GENERAL
// --------------------------------------------------------------------------------------------
void updatePlayerPos(Player *p)
{
	p->sprite.xo = p->sprite.x;
	p->sprite.yo = p->sprite.y;
}
