/*
 * damark_lib.c
 *
 *  Created on: 20/04/2026
 *      Author: mario
 */


/*
 * game_engine.c
 *
 *  Created on: 19/04/2026
 *      Author: mario
 */

#include "damark_lib.h"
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
Projectile projectile_pool[MAX_PROJECTILES];

//// --------------------------------------------------------------------------------------------
//// INPUT
//// --------------------------------------------------------------------------------------------
//Player Input(uint8_t serial_input, Player player, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES], uint16_t* jump_index)
//{
//	// Creamos una copia temporal de la estructura del jugador
//	Sprite next_player = player.sprite;
//
//	// Entradas seriales
//	uint8_t key_up 	  = player.keyset.up;
//	// uint8_t key_down  = player.keyset.down;
//	uint8_t key_left  = player.keyset.left;
//	uint8_t key_right = player.keyset.right;
//	uint8_t key_fire  = player.keyset.fire;
//
//
//	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//	// MOVIMIENTO VERTICAL
//	// Condición A. El jugador está tocando el suelo
//	if(IsGrounded(next_player, tilemap))
//	{
//		// A.1. Si la tecla UP está presionada, saltar
//		if(serial_input & key_up)
//		{
//			*jump_index = 1;
//			next_player.y += jump_deltay[1];
//		}
//
//		// A.2. Si la tecla UP no está presionada, pegarse al suelo
//		else
//		{
//			*jump_index = 0;
//			// next_player.y = next_player.y;
//		}
//	}
//
//	// Condición B. El jugador no está tocando el suelo (en el aire)
//	else
//	{
//		// B.1. Lógica de Salto (Subiendo)
//		if(*jump_index != 0 && *jump_index < (sizeof(jump_deltay)/sizeof(jump_deltay[0])) - 1)
//		{
//			*jump_index = *jump_index + 1;
//			int16_t dy = jump_deltay[*jump_index];
//			next_player.y += dy;
//
//			// --- DETECCIÓN DE TECHO ---
//			// Si estamos subiendo (dy < 0) y chocamos la cabeza
//			if(dy < 0 && MapCollissionCheck(next_player, tilemap))
//			{
//				// 1. Calculamos la fila del bloque que golpeamos con la cabeza
//				uint16_t fila_techo = next_player.y / TILE_SIZE;
//
//				// 2. Snap: Alinear la cabeza al borde inferior del bloque (fila + 1)
//				next_player.y = (fila_techo + 1) * TILE_SIZE;
//
//				// 3. Cancelar impulso: Forzamos a que empiece a caer
//				// Buscamos en la LUT el punto donde jump_deltay ya no sea negativo
//				// o simplemente saltamos al final de la LUT para caer.
//				*jump_index = 12; // Suponiendo que en el index 12 empieza la caída
//			}
//
//			// --- DETECCIÓN DE SUELO ---
//			if(IsGrounded(next_player, tilemap))
//			{
//				uint16_t fila_suelo = (next_player.y + next_player.h) / TILE_SIZE;
//				next_player.y = (fila_suelo * TILE_SIZE) - next_player.h;
//				*jump_index = 0;
//			}
//		}
//		// B.2. Caída libre (Bajando)
//		else
//		{
//			next_player.y += terminal_speed;
//
//			// --- DETECCIÓN DE SUELO ---
//			if(IsGrounded(next_player, tilemap))
//			{
//				uint16_t fila_suelo = (next_player.y + next_player.h) / TILE_SIZE;
//				next_player.y = (fila_suelo * TILE_SIZE) - next_player.h;
//				*jump_index = 0;
//			}
//		}
//	}
//	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
//	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//	// MOVIMIENTO HORIZONTAL
//
//	// 1. Movimiento a la izquierda
//	if(serial_input & key_left)
//	{
//		next_player.x -= delta_x;
//		next_player.direction = DIRECTION_LEFT;
//
//		// Si al movernos a la izquierda chocamos con algo...
//		if(SidewaysCollissionCheck(next_player, tilemap))
//		{
//			// Calculamos la columna del tilemap donde está el lado IZQUIERDO del jugador
//			uint16_t col_pared = next_player.x / TILE_SIZE;
//
//			// Alineamos el jugador al borde DERECHO de ese tile (columna + 1)
//			next_player.x = (col_pared + 1) * TILE_SIZE;
//		}
//	}
//
//	// 2. Movimiento a la derecha
//	if(serial_input & key_right)
//	{
//		next_player.x += delta_x;
//		next_player.direction = DIRECTION_RIGHT;
//
//		// Si al movernos a la derecha chocamos con algo...
//		if(SidewaysCollissionCheck(next_player, tilemap))
//		{
//			// Calculamos la columna donde está el lado DERECHO del jugador
//			uint16_t col_pared = (next_player.x + next_player.w) / TILE_SIZE;
//
//			// Alineamos el lado derecho del jugador al borde IZQUIERDO de ese tile
//			// Restamos el ancho del jugador (w) para que no se meta en el bloque
//			next_player.x = (col_pared * TILE_SIZE) - next_player.w;
//		}
//	}
//
//	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
//	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//	// DISPARAR PROYECTILES
//	if (serial_input & key_fire){
//	  // Creamos proyectil saliendo del jugador hacia la derecha (dirección 1)
//	  createProjectile(next_player, next_player.direction);
//
//	  // Opcional: Limpiar el bit de disparo para evitar ráfaga infinita
//	  // uart_input[0] &= ~KEY_FIRE;
//	}
//	// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
//	// Actualizar posición del jugador antes de renderizarlo.
//	Player output = player;
//	output.sprite = next_player;
//	return output;
//}

// --------------------------------------------------------------------------------------------
// RENDERING
// --------------------------------------------------------------------------------------------
// Render Tilemap
void RenderTilemap(uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES], const uint16_t tile_colors[])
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

// Renderizar Proyectiles
void RenderProjectiles(void) {
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (pool_proyectiles[i].alive) {
            // 1. Borrar rastro anterior (Optimización de Mario)
            // Si la bala se movió, pintamos de "cielo" el área vieja
            if (pool_proyectiles[i].x != pool_proyectiles[i].prev_x) {
                FillRect((int)pool_proyectiles[i].prev_x, (int)pool_proyectiles[i].prev_y,
                         (int)pool_proyectiles[i].w, (int)pool_proyectiles[i].h, COLOR_SKY);
            }

            // 2. Dibujar rectángulo sólido en la posición actual
            FillRect((int)pool_proyectiles[i].x, (int)pool_proyectiles[i].y,
                     (int)pool_proyectiles[i].w, (int)pool_proyectiles[i].h, pool_proyectiles[i].color);
        }
        else {
            // 3. Limpieza de salida: Si el proyectil acaba de morir (colisión o límite)
            // Usamos una marca (como -1) para saber que hay que borrar por última vez
            if (pool_proyectiles[i].prev_x != -1) {
                FillRect((int)pool_proyectiles[i].prev_x, (int)pool_proyectiles[i].prev_y,
                         (int)pool_proyectiles[i].w, (int)pool_proyectiles[i].h, COLOR_SKY);
                pool_proyectiles[i].prev_x = -1; // Marcador de "limpieza terminada"
            }
        }
    }
}

// --------------------------------------------------------------------------------------------
// COLISIONES
// --------------------------------------------------------------------------------------------
uint8_t IsGrounded(Sprite sprite, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES])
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

uint8_t SidewaysCollissionCheck(Sprite sprite, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES])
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

uint8_t MapCollissionCheck(Sprite sprite, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES])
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
void InitProjectiles(void) {
	// Iterar sobre el arreglo de Projectiles, ponerlos todos en not alive.
    for(int i = 0; i < MAX_PROJECTILES; i++) {
        projectile_pool[i].alive = 0;
    }
}

// CREAR PROYECTIL - Buscar un espacio vacío en el pool y activarlo
void CreateProjectile(Sprite sprite, int8_t dir) {
    for(int i = 0; i < MAX_PROJECTILES; i++) {
    	// Si se encuentra un espacio libre (alive = 0) llenarlo de datos
        if(projectile_pool[i].alive == 0) {
            projectile_pool[i].sprite.x = sprite.x + (dir > 0 ? sprite.w : -4);
            projectile_pool[i].sprite.y = sprite.y + (sprite.h / 2);
            projectile_pool[i].sprite.w = 4; // Tamaño fijo del proyectil
            projectile_pool[i].sprite.h = 4;
            projectile_pool[i].direction = dir;
            projectile_pool[i].speed = 5;
            projectile_pool[i].alive = 1;
            break; // Salimos
        }
    }
}

// ACTUALIZAR Y RENDERIZAR
void UpdateProjectiles(Player *p1, Player *p2, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES]) {
	// Iterar por cada proyectil en el pool
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        // Si la bala está "viva"
    	if (projectile_pool[i].alive) {
            // 1. Guardar posición actual como "vieja" antes de mover
            projectile_pool[i].sprite.xo = projectile_pool[i].sprite.x;
            projectile_pool[i].sprite.yo = projectile_pool[i].sprite.y;

            // 2. Aplicar movimiento horizontal
            projectile_pool[i].sprite.x += (projectile_pool[i].direction * projectile_pool[i].speed);

            // 3. Check de límites (Destruir si sale de pantalla)
            if (projectile_pool[i].sprite.x > SCREEN_WIDTH_PX || projectile_pool[i].sprite.x < -10) {
                projectile_pool[i].alive = 0;
            }

            // 4. Detectar colisión con el oponente - P2 recibe el balazo
			if (CheckCollisionAABB(projectile_pool[i].sprite, p2->sprite)) {
				p2->health.current -= 10; // Restar vida
				projectile_pool[i].alive = 0;  // Destruir bala

				// Limitar que la vida no sea menor a 0
				if (p2->health.current < 0) p2->health.current = 0;
			}

			// 4. Detectar colisión con el oponente - P1 recibe el balazo
			if (CheckCollisionAABB(projectile_pool[i].sprite, p1->sprite)) {
				p1->health.current -= 10; // Restar vida
				projectile_pool[i].alive = 0;  // Destruir bala

				// Limitar que la vida no sea menor a 0
				if (p1->health.current < 0) p1->health.current = 0;
			}

			// 5. Detectar colisión con el mapa
			if (MapCollissionCheck(projectile_pool[i].sprite, tilemap))
			{
				projectile_pool[i].alive = 0;  // Destruir bala
			}
        }
    }
}
// Todo lo que va de aquí en adelante fue hecho por David
// Lo anterior fue hecho por Mario

// --------------------------------------------------------------------------------------------
// TARJETA SD
// --------------------------------------------------------------------------------------------
// --- Obtener dirección en tarjeta SD
void GetPathSD(int player_ID, int alien_ID, char* path) {
	// En general switch-case es más rápido que if-else
    switch (player_ID) {
        case P_BEN:
            switch (alien_ID) {
                case A_HUMAN: strcpy(path, "/BEN/"); break;
                case A_FUEGO: strcpy(path, "/B_F/"); break;
                case A_DIAM:  strcpy(path, "/B_D/"); break;
                case A_4BRAZ: strcpy(path, "/B_C/"); break;
                case A_XLR8:  strcpy(path, "/B_X/"); break;
                default:      strcpy(path, "/");     break; // Opcional: ruta por defecto
            }
            break;

		case P_ALBEDO: // Aquí entra cualquier pID que no sea P_BEN (como Albedo)
            switch (alien_ID) {
                case A_HUMAN: strcpy(path, "/ALB/"); break;
                case A_FUEGO: strcpy(path, "/A_F/"); break;
                case A_DIAM:  strcpy(path, "/A_D/"); break;
                case A_4BRAZ: strcpy(path, "/A_C/"); break;
                case A_XLR8:  strcpy(path, "/A_X/"); break;
                default:      strcpy(path, "/");     break;
            }
            break;
    }
}


// Dibujar un frame invertido
void LCDDrawSlicedRAMFlip(int x, int y, int w_frame, int h, uint16_t *bitmap, int total_cols, int index, uint16_t trans_color, int flip) {
	// 1. Cantidad de pixeles por fila
	int stride = w_frame * total_cols;

	// 2. Iterar verticalmente sobre los pixeles de la secuencia de frames
    for (int j = 0; j < h; j++) {

    	// 3. Inicio de fila de frame en índice index
    	// j * stride -> Número de filas
    	// index * w_frame -> Cantidad de pixeles hasta fila del frame deseado
    	int base_row_frame = (j * stride) + (index * w_frame);

    	// 4. Iterar horizontalmente sobre un frame
    	for (int i = 0; i < w_frame; i++) {

        	// Si flip es 1, leer la columna de derecha a izquierda
            int read_x = flip ? (w_frame - 1 - i) : i;

            // Obtener bit
            uint16_t color = bitmap[base_row_frame + read_x];

            // Si el pixel no es del color transparente, dibujarlo
            if (color != trans_color) {
                // Dibujo rápido pixel a pixel
//                LCD_CS_L();
//                SetWindows(x + i, y + j, x + i, y + j);
//                LCD_CMD(0x2C);
//                LCD_RS_H();
//                LCD_DATA(color >> 8);
//                LCD_DATA(color & 0xFF);
//                LCD_CS_H();

                // Insertar aquí lógica para SPI
            }
        }
    }
}


// Cargar sprite a pool de jugador
// Entrada: Índice de jugador
// Cargar frame a buffer
void PreloadSpriteBuffer(int pID) {

	// 1. Variables iternas
    JugadorState *j = &jugadores[pID]; // Es como la estructura Player
    char path_base[40];
    char nombre_archivo[15] = "";
    SpriteMeta meta; // Metadata de Sprite

    j->anim_dir = 1; // Resetear el Boomerang

    // --- A. OBTENER DIRECCIÓN DE ARCHIVO DE SPRITES ---
    // 1. Mapeo de archivos por índice de acción del jugador
	switch(j->accion_id) {
		case ST_IDLE:   strcpy(nombre_archivo, "IDLE.BIN");  break; // Idle
		case ST_WALK:   strcpy(nombre_archivo, "WALK.BIN");  break; // Caminar
		case ST_JUMP:   strcpy(nombre_archivo, "JUMP.BIN");  break; // Saltar
		case ST_CROUCH: strcpy(nombre_archivo, "CROU.BIN");  break;
		case ST_ATK_S:  strcpy(nombre_archivo, "ATK_S.BIN"); break;
		case ST_ATK_H:  strcpy(nombre_archivo, "ATK_H.BIN"); break;
		case ST_SPEC:   strcpy(nombre_archivo, "SPEC.BIN");  break;
		case ST_DEF:    strcpy(nombre_archivo, "DEFS.BIN");  break;
		case ST_TRANS:  strcpy(nombre_archivo, "TRAN.BIN");  break;
		default:        strcpy(nombre_archivo, "IDLE.BIN");  break;
	}


    // 2. Obtener carpeta de jugador y archivo de alien
    ObtenerCarpeta(pID, j->alien_id, path_base);

    // 3. Copiar dirección base a path de archivo
    strcpy(j->path_archivo, path_base);

    // 4. Concatenar nombre de archivo a dirección
    strcat(j->path_archivo, nombre_archivo);

    // !!!! Separar Lógica de disparo de PrepararAccion

    // --- B. PREPARAR DISPARO ---
    // Condición A. Si el id de la acción es un ataque especial
    if (j->accion_id == ST_SPEC) {
        // A.1. El alien del jugador es fuego o diamante
    	if (j->alien_id == A_FUEGO || j->alien_id == A_DIAM) {
    		// Velocidad de movimiento del proyectil
            int vel = j->mirando_izq ? -10 : 10;

            // Mandamos a crear la bala (El tamaño es el que recortaste en Python: ej 17x17)
            // Considerar hacer por cuadritos -> Esto equivale a mi código para createProjectile
            DispararProyectil(pID, (j->alien_id == A_FUEGO) ? "/FX/FUEG.BIN" : "/FX/DIAM.BIN", vel, 17, 17);
        }
    }

    // --- C. ABRIR ARCHIVO Y CARGAR FRAME AL BUFFER ---
    if (f_open(&fil_char, j->path_archivo, FA_READ) == FR_OK) {

    	// Buffer para lectura de datos
    	uint8_t h[5];
        f_read(&fil_char, h, 5, &bytesRead);

        // Crear variable tipo Metadata adentro de este código

        // Metadata de sprite
        meta.w = (h[0] << 8) | h[1];
        meta.h = (h[2] << 8) | h[3];
        meta.frames = h[4];

        // Asignación de datos de metadata al jugador
        j->w = meta.w;
        j->h = meta.h; j->total_frames = meta.frames;
        uint32_t pixels_totales = j->w * j->total_frames * j->h;

        // SISTEMA HÍBRIDO DE MEMORIA
        // Si el número de pixeles totales excede los 14000 (¿Por qué?)
        if (pixels_totales <= 14000) { // Una macro definida arriba (revisar)
        	// Es pequeño: Carga todo al ARRAY POOL (Ultra rápido)

        	// Mario: No entiendo qué hace esta parte
        	f_read(&fil_char, ram_pool[pID], pixels_totales * 2, &bytesRead);
            for (uint32_t p = 0; p < pixels_totales; p++) {
                ram_pool[pID][p] = (ram_pool[pID][p] >> 8) | (ram_pool[pID][p] << 8);
            }
            j->en_ram = 1; // Marcamos que está seguro en la RAM
        }

        else {
            // Es GIGANTE (Ej: Diamante): Lo dejamos en la SD
            // No leemos los píxeles ahora. Se leerán 1 a 1 en DrawSingleAnimation
            printf("[SYS] Animacion %s muy grande (%lu px). Usando Streaming SD.\r\n", j->path_archivo, pixels_totales);
            j->en_ram = 0;
        }

        // Cerrar archivo
        f_close(&fil_char);

        // Cambia el número de frames -> ¿Por qué?
        j->frame_actual = 0;
    }
}

// Dibujar una animación
void DrawSingleAnimation(int pID) {
	// Esta función es el análogo de Input hecho por david
	// Obtener estado de jugador
	JugadorState *j = &jugadores[pID];

	// --- A. APLICAR DELAY ---
	// 1. Delay -> Solo para speed modifier (speed_mod)
    uint32_t delay = (j->speed_mod > 0) ? (40 / j->speed_mod) : 40;
    // Dado que solo es útil para XLR8, ¿Por qué no usar otra constante?
    // En caso de ser verdadero, ¿El delay aumenta o disminuye?

    // 2. Si no ha transcurrido más tiempo que delay desde la última animación, salir
    // HAL_GetTick() devuelve la cantidad de tiempo en ms desde el último reset
    if (HAL_GetTick() - j->ultimo_tick < delay) return;

    // 3. Si no pasa lo anterior, guardar tiempo actual
    j->ultimo_tick = HAL_GetTick();

    // --- B. CALCULAR POSICIÓN NUEVA AL CAMINAR Y SALTAR ---
    // 1. Calcular nueva posición
    if (j->accion_id == ST_WALK || j->accion_id == ST_JUMP) {
        // Esta parte equivale a la parte de movimiento horizonal de Input()

    	// Velodidad de movimiento horizontal por Frame
    	int velocidad_caminar = 6;

        // Si mira a la izquierda, restamos X. Si mira a la derecha, sumamos X.
        if (j->mirando_izq) j->pos_x -= velocidad_caminar;
        else j->pos_x += velocidad_caminar;

        // Límites de pantalla para que no se salgan del LCD (320 píxeles de ancho)
        if (j->pos_x < 0) j->pos_x = 0;
        if (j->pos_x > (320 - j->w)) j->pos_x = 320 - j->w;
    }

    // 2. Dibujar un rectángulo con el color del fondo en la posición anterior
    LCD_Fill(j->prev_x, j->prev_y, j->w, j->h, 0x001F); // Borrar rastro

    // --- C. DECISIÓN DE DIBUJO (RAM O SD STREAMING) ---
    // Si hay un frame guardado en el buffer del jugador, mostrarlo
    if (j->en_ram) {
        // MODO 1: Rápido desde la RAM (El array de toda la vida)
        LCD_Draw_Sliced_RAM_Flip(j->pos_x, j->pos_y, j->w, j->h, ram_pool[pID], j->total_frames, j->frame_actual, MAGENTA, j->mirando_izq);
    } else {
        // MODO 2: Streaming desde la SD (Para Diamante y sprites gigantes)
    	// Mario: ¡Esta parte es lenta y debemos modificarla! -> Deberíamos solo tener la primera parte
        if (f_open(&fil_char, j->path_archivo, FA_READ) == FR_OK) {
            uint32_t offset_archivo = 5 + (j->frame_actual * j->w * j->h * 2);
            f_lseek(&fil_char, offset_archivo);
            f_read(&fil_char, buffer_streaming_gigante, j->w * j->h * 2, &bytesRead);
            f_close(&fil_char);

            // Swap de color
            for (uint32_t p = 0; p < (j->w * j->h); p++) {
                buffer_streaming_gigante[p] = (buffer_streaming_gigante[p] >> 8) | (buffer_streaming_gigante[p] << 8);
            }

            // Dibujar el frame recién leído (Siempre index 0 y total_cols 1 porque es un solo frame)
            LCD_Draw_Sliced_RAM_Flip(j->pos_x, j->pos_y, j->w, j->h, buffer_streaming_gigante, 1, 0, MAGENTA, j->mirando_izq);
        }
    }

    // --- D. ACTUALIZAR POSICIÓN PREVIA ---
    j->prev_x = j->pos_x;
    j->prev_y = j->pos_y;

    // --- E. DEFENSA ---
    // Mario: No entiendo mucho esta parte
    // Animación en loop
    if (j->accion_id == ST_DEF) {
        j->frame_actual += j->anim_dir;
        if (j->frame_actual >= j->total_frames - 1) j->anim_dir = -1;
        if (j->frame_actual < 0) {
            j->frame_actual = 0;
            j->accion_id = ST_IDLE;
            PrepararAccion(pID);
        }
    }

    else {
        j->frame_actual++;
        if (j->frame_actual >= j->total_frames) {
            j->frame_actual = 0;
            if (j->accion_id != ST_IDLE && j->accion_id != ST_WALK) {
                j->accion_id = ST_IDLE;
                PrepararAccion(pID);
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

// UNIFICACIÓN

void UpdatePlayerPhysics(uint8_t serial_input, UnifiedPlayer *p, uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES], uint16_t* jump_index)
{
    // 1. Guardar la posición antes de mover para la limpieza de pantalla
    p->prev_x = p->x;
    p->prev_y = p->y;

    // Creamos copia temporal para simular física (Tu técnica)
    UnifiedPlayer next_p = *p;

    // Entradas
    uint8_t key_up    = p->keyset.up;
    uint8_t key_left  = p->keyset.left;
    uint8_t key_right = p->keyset.right;

    // --- LÓGICA DE SALTO Y GRAVEDAD (Exactamente tu código Mario) ---
    if(IsGrounded(next_p, tilemap)) {
        if(serial_input & key_up) {
            *jump_index = 1;
            next_p.y += jump_deltay[1];
            next_p.action_id = ST_JUMP; // Actualizamos el estado para la animación de David
        } else {
            *jump_index = 0;
            if(next_p.action_id == ST_JUMP) next_p.action_id = ST_IDLE;
        }
    } else {
        // ... (Aquí va tu bloque exacto de "Condición B. En el aire" con MapCollissionCheck) ...
    }

    // --- MOVIMIENTO HORIZONTAL Y COLISIONES ---
    // Reemplazamos el "j->pos_x += velocidad_caminar" ciego de David por tu física
    if(serial_input & key_left) {
        next_p.x -= delta_x;
        next_p.direction = DIRECTION_LEFT;
        if(IsGrounded(next_p, tilemap)) next_p.action_id = ST_WALK; // Disparar animación

        if(SidewaysCollissionCheck(next_p, tilemap)) {
            uint16_t col_pared = next_p.x / TILE_SIZE;
            next_p.x = (col_pared + 1) * TILE_SIZE;
        }
    }
    else if(serial_input & key_right) {
        next_p.x += delta_x;
        next_p.direction = DIRECTION_RIGHT;
        if(IsGrounded(next_p, tilemap)) next_p.action_id = ST_WALK; // Disparar animación

        if(SidewaysCollissionCheck(next_p, tilemap)) {
            uint16_t col_pared = (next_p.x + next_p.w) / TILE_SIZE;
            next_p.x = (col_pared * TILE_SIZE) - next_p.w;
        }
    }
    else if (IsGrounded(next_p, tilemap) && next_p.action_id == ST_WALK) {
        // Si soltó las teclas y estaba caminando, regresa a Idle
        next_p.action_id = ST_IDLE;
    }

    // Actualizamos el puntero real
    *p = next_p;
}

void RenderPlayerAnimation(int pID, UnifiedPlayer *p)
{
    // --- 1. APLICAR DELAY DE FRAME ---
    uint32_t delay = (p->speed_mod > 0) ? (40 / p->speed_mod) : 40;
    if (HAL_GetTick() - p->ultimo_tick < delay) return;
    p->ultimo_tick = HAL_GetTick();

    // --- 2. BORRAR RASTRO ANTERIOR ---
    // Usamos cast a (int) porque la LCD no entiende floats
    // Y usamos la lógica de borrado de David, o tu FillRect optimizado
    FillRect((int)p->prev_x, (int)p->prev_y, (int)p->w, (int)p->h, COLOR_SKY);

    // Adaptamos tu 'direction' al 'flip' de David (1 = Izquierda, 0 = Derecha)
    int flip = (p->direction == DIRECTION_LEFT) ? 1 : 0;

    // --- 3. DIBUJAR NUEVO FRAME ---
    if (p->en_ram) {
        // Array de SRAM
        LCDDrawSlicedRAMFlip((int)p->x, (int)p->y, (int)p->w, (int)p->h,
                             ram_pool[pID], p->total_frames, p->frame_actual, MAGENTA, flip);
    } else {
        // Streaming de SD para sprites gigantes
        if (f_open(&fil_char, p->path_archivo, FA_READ) == FR_OK) {
            uint32_t offset = 5 + (p->frame_actual * p->w * p->h * 2);
            f_lseek(&fil_char, offset);
            f_read(&fil_char, buffer_streaming_gigante, p->w * p->h * 2, &bytesRead);
            f_close(&fil_char);

            for (uint32_t i = 0; i < (p->w * p->h); i++) {
                buffer_streaming_gigante[i] = (buffer_streaming_gigante[i] >> 8) | (buffer_streaming_gigante[i] << 8);
            }
            LCDDrawSlicedRAMFlip((int)p->x, (int)p->y, (int)p->w, (int)p->h,
                                 buffer_streaming_gigante, 1, 0, MAGENTA, flip);
        }
    }

    // --- 4. ACTUALIZAR CONTADOR DE FRAMES ---
    if (p->action_id == ST_DEF) {
        p->frame_actual += p->anim_dir;
        if (p->frame_actual >= p->total_frames - 1) p->anim_dir = -1;
        if (p->frame_actual <= 0) {
            p->frame_actual = 0;
            p->action_id = ST_IDLE; // Finaliza la defensa
        }
    } else {
        p->frame_actual++;
        if (p->frame_actual >= p->total_frames) {
            p->frame_actual = 0; // Loop de animación
        }
    }
}


