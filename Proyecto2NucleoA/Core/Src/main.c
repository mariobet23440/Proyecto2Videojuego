/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2024 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "fatfs.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ili9341.h"
#include "fatfs_sd.h"
#include "game_stats.h"
#include <stdio.h>      // Para manejo de strings con sprintf
#include <string.h>     // Para manejar nombres de aliens y acciones
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
// ¡Estructura recuperada para manejo correcto de cabeceras!
typedef struct {
    uint16_t w;
    uint16_t h;
    uint8_t frames;
} SpriteMeta;


// --- ESTRUCTURA DE PROYECTILES (Desacoplados) ---
typedef struct {
    uint8_t activo;
    int x, y;
    int prev_x, prev_y;
    int vx; // Velocidad en X (positiva = derecha, negativa = izquierda)
    int w, h;
    uint8_t frames;        // Cantidad de frames de la animación (Ej: 4)
    uint8_t frame_actual;  // Frame en reproducción
    uint8_t tipo;          // 0: Bala, 1: Ataque Pesado, 2: Escudo
    uint32_t tiempo_vida;  // Tiempo que el escudo/ráfaga dura en pantalla
    uint16_t buffer[4096]; // Espacio ampliado para guardar animaciones (32x32x4)
} ProyectilState;


/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define MAGENTA 0xF81F

// IDs coincidentes con tu ESP32
/*#define P_BEN    0
#define P_ALBEDO 1

#define A_HUMAN  0
#define A_FUEGO  1
#define A_DIAM   2
#define A_4BRAZ  3
#define A_XLR8   4*/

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
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
SPI_HandleTypeDef hspi1;
SPI_HandleTypeDef hspi2;

UART_HandleTypeDef huart5;
UART_HandleTypeDef huart2;
UART_HandleTypeDef huart3;

/* USER CODE BEGIN PV */
// Definiciones de comandos para el audio
#define CMD_STOP      0x00
#define CMD_ALIEN_X   0x01
#define CMD_BEN10_CL  0x02
#define CMD_OMNIVERSE 0x03

uint8_t musica_actual = CMD_STOP;

FATFS fs;
FIL fil_char;
//FIL fil_fx;
UINT bytesRead;
FRESULT fres;
// --- GESTIÓN DE MEMORIA SRAM ---
// --- (POOL DE ARRAYS) ---
// Usamos este Array Bidimensional para cargar rápido los personajes
uint16_t ram_pool[2][22000];

// Variables de Control de Estado

uint32_t partida_inicio_tick;
int menu_opcion = 1;
uint8_t actualizar_pantalla_menu = 1;

// --- FÍSICA PRECALCULADA (Look-Up Table) ---
// Arreglo que define cuántos píxeles se mueve en Y por frame durante un salto.
const int8_t jump_deltay[] = {
     0,                                             // Inicio
    -12, -10, -8, -6, -4, -2, -1, -1,               // Subida
     0,  0,                                         // Ápice (Flota un instante)
     1,  1,  2,  4,  6,  8, 10, 12                  // Caída
};

#define MAX_JUMP_FRAMES (sizeof(jump_deltay)/sizeof(jump_deltay[0]))
const int terminal_speed = 12; // Velocidad máxima de caída

JugadorState jugadores[2];
ProyectilState proyectiles[2]; // Un proyectil activo por jugador a la vez

// Manejadores UART (Ajusta según tu CubeMX)
extern UART_HandleTypeDef huart5;  // Ben (CN7)
extern UART_HandleTypeDef huart3;  // Albedo (CN7)
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_UART5_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_SPI2_Init(void);
/* USER CODE BEGIN PFP */
void PrepararAccion(int pID);
void ObtenerCarpeta(int pID, int aID, char* path);
void LCD_Draw_Sliced_RAM_Flip(int x, int y, int w_frame, int h, uint16_t *bitmap, int total_cols, int index, uint16_t trans_color, int flip);
void DrawSingleAnimation(int pID);
void DispararProyectil(int pID, char* filename, int vel, int w, int h, int tipo);
void ActualizarProyectiles(void);
void LCD_Draw_Background_SD(const char* path);
void InicializarJugadoresParaCombate(void);
void Audio_EnviarComando(uint8_t cmd);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// Retargeting de printf para enviar datos por USART2
#ifdef __GNUC__
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif

PUTCHAR_PROTOTYPE
{
  HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}


// --- ENRUTADOR DE CARPETAS ---
void ObtenerCarpeta(int pID, int aID, char* path) {
    if (pID == P_BEN) {
        if (aID == A_HUMAN) strcpy(path, "/BEN/");
        else if (aID == A_FUEGO) strcpy(path, "/B_F/");
        else if (aID == A_DIAM)  strcpy(path, "/B_D/");
        else if (aID == A_4BRAZ) strcpy(path, "/B_C/");
        else if (aID == A_XLR8)  strcpy(path, "/B_X/");
    } else {
        if (aID == A_HUMAN) strcpy(path, "/ALB/");
        else if (aID == A_FUEGO) strcpy(path, "/A_F/");
        else if (aID == A_DIAM)  strcpy(path, "/A_D/");
        else if (aID == A_4BRAZ) strcpy(path, "/A_C/");
        else if (aID == A_XLR8)  strcpy(path, "/A_X/");
    }
}

// ====================================================================
// FUNCIÓN PARA CARGAR FONDOS DEL MENÚ (Sin gastar RAM)
// ====================================================================
void LCD_Draw_Background_SD(const char* path) {
    uint16_t line_buffer[320]; // Solo gastamos 640 bytes de RAM
    UINT br;
    if (f_open(&fil_char, path, FA_READ) == FR_OK) {
        f_lseek(&fil_char, 5); // Saltamos la cabecera de Python

        LCD_CS_L();
        SetWindows(0, 0, 319, 239);
        LCD_CMD(0x2C);

        for (int y = 0; y < 240; y++) {
            f_read(&fil_char, line_buffer, 640, &br);
            for (int x = 0; x < 320; x++) {
                uint16_t color = line_buffer[x];
                color = (color >> 8) | (color << 8); // Swap Endianness
                LCD_DATA(color >> 8);
                LCD_DATA(color & 0xFF);
            }
        }
        LCD_CS_H();
        f_close(&fil_char);
    }
}

// ====================================================================
// FUNCIÓN FLIP INTEGRADA (Espejado por lectura inversa)
// ====================================================================
void LCD_Draw_Sliced_RAM_Flip(int x, int y, int w_frame, int h, uint16_t *bitmap, int total_cols, int index, uint16_t trans_color, int flip) {
    int stride = w_frame * total_cols;
    for (int j = 0; j < h; j++) {
        int base_row_frame = (j * stride) + (index * w_frame);
        for (int i = 0; i < w_frame; i++) {
            // Si flip es 1, leemos la columna de derecha a izquierda
            int read_x = flip ? (w_frame - 1 - i) : i;
            uint16_t color = bitmap[base_row_frame + read_x];

            if (color != trans_color) {
                // Dibujo rápido pixel a pixel
                LCD_CS_L();
                SetWindows(x + i, y + j, x + i, y + j);
                LCD_CMD(0x2C);
                LCD_RS_H();
                LCD_DATA(color >> 8);
                LCD_DATA(color & 0xFF);
                LCD_CS_H();
            }
        }
    }
}

// ====================================================================
// INICIALIZACIÓN RÁPIDA DE JUGADORES (Para no repetir código)
// ====================================================================
void InicializarJugadoresParaCombate(void) {
    for(int k=0; k<2; k++) {
        jugadores[k].suelo_y = 160;
        jugadores[k].pos_y = 160;
        jugadores[k].vy = 0;
        jugadores[k].en_suelo = 1;
        jugadores[k].alien_id = A_HUMAN;
        jugadores[k].prev_alien_id = A_HUMAN;
        jugadores[k].rx_alien = A_HUMAN;
        jugadores[k].accion_id = ST_IDLE;
        jugadores[k].rx_accion = ST_IDLE;
        jugadores[k].en_castigo = 0;
        jugadores[k].alien_forzado_previo = A_HUMAN;
        jugadores[k].pos_x = (k == P_BEN) ? 30 : 260;
        jugadores[k].mirando_izq = (k == P_BEN) ? 0 : 1;

        // Inicializar Stats de Combate
        jugadores[k].stats.vida = 100;
        jugadores[k].stats.ulti_charge = 0;
        ConfigurarDañoAlien(&jugadores[k].stats.damage_mult, A_HUMAN);

        PrepararAccion(k);
    }
}

// ====================================================================
// CARGA A RAM POOL Y LÓGICA DE PROYECTILES
// ====================================================================
void PrepararAccion(int pID) {
    JugadorState *j = &jugadores[pID];
    char path_base[40];
    char nombre_archivo[15] = "";
    SpriteMeta meta;

    j->anim_dir = 1; // Resetear el Boomerang

    // =======================================================
    // NUEVA LÓGICA DE CARPETAS PARA TRANSFORMACIONES
    // =======================================================
    if (j->accion_id == ST_TRANS) {
    	if (j->prev_alien_id == A_HUMAN && j->alien_id != A_HUMAN) {
        // 1. HUMANO -> ALIEN (Ej: /BEN/T_C.BIN)
        strcpy(path_base, (pID == P_BEN) ? "/BEN/" : "/ALB/");
        if (j->alien_id == A_FUEGO) strcpy(nombre_archivo, "T_F.BIN");
        else if (j->alien_id == A_DIAM) strcpy(nombre_archivo, "T_D.BIN");
        else if (j->alien_id == A_4BRAZ) strcpy(nombre_archivo, "T_C.BIN");
        else if (j->alien_id == A_XLR8) strcpy(nombre_archivo, "T_X.BIN");

        // Actualizar multiplicador de daño al transformarse
        ConfigurarDañoAlien(&j->stats.damage_mult, j->alien_id);
    	}
    	else if (j->prev_alien_id != A_HUMAN && j->alien_id == A_HUMAN) {
    		// 2. ALIEN -> HUMANO (Destransformación) (Ej: /B_C/TRAN.BIN)
            ObtenerCarpeta(pID, j->prev_alien_id, path_base); // Buscar en la carpeta del alien anterior
            strcpy(nombre_archivo, "TRAN.BIN");
            ConfigurarDañoAlien(&j->stats.damage_mult, A_HUMAN);
            }
    	else if (j->prev_alien_id != A_HUMAN && j->alien_id != A_HUMAN && j->prev_alien_id != j->alien_id) {
        // 3. ALIEN -> ALIEN (Control Maestro) (Ej: /FX/BC.BIN)
        strcpy(path_base, "/FX/");
        char p_char = (pID == P_BEN) ? 'B' : 'A'; // Quién es
        char a_char = 'C';                        // Hacia qué alien va
        if (j->alien_id == A_FUEGO) a_char = 'F';
        else if (j->alien_id == A_DIAM) a_char = 'D';
        else if (j->alien_id == A_4BRAZ) a_char = 'C';
        else if (j->alien_id == A_XLR8) a_char = 'X';
        sprintf(nombre_archivo, "%c%c.BIN", p_char, a_char);
        ConfigurarDañoAlien(&j->stats.damage_mult, j->alien_id);
    	}
        else {
        	// Seguridad si algo falla
            ObtenerCarpeta(pID, j->alien_id, path_base);
            strcpy(nombre_archivo, "TRAN.BIN");
            }
    	// FIX 3: Re-evaluar suelo forzando una pequeña caída al transformarse
    	        j->en_suelo = 0;
    	        j->vy = 1;

        }



    // Acciones normales (Walk, Atk, Jump, etc.)
    else {
        switch(j->accion_id) {
            case ST_IDLE:   strcpy(nombre_archivo, "IDLE.BIN"); break;
            case ST_WALK:   strcpy(nombre_archivo, "WALK.BIN"); break;
            case ST_JUMP:   strcpy(nombre_archivo, "JUMP.BIN"); break;
            case ST_CROUCH: strcpy(nombre_archivo, "CROU.BIN"); break;
            case ST_ATK_S:  strcpy(nombre_archivo, "ATK_S.BIN"); break;
            case ST_ATK_H:  strcpy(nombre_archivo, "ATK_H.BIN"); break;
            case ST_SPEC:   strcpy(nombre_archivo, "SPEC.BIN"); break;
            case ST_DEF:    strcpy(nombre_archivo, "DEFS.BIN"); break;
            case ST_ULTI:   strcpy(nombre_archivo, "ULTI.BIN"); break;
            default:        strcpy(nombre_archivo, "IDLE.BIN"); break;
        }
        ObtenerCarpeta(pID, j->alien_id, path_base);
    }
    strcpy(j->path_archivo, path_base);
    strcat(j->path_archivo, nombre_archivo);

    // --- INICIO DE SALTO ---
        if (j->accion_id == ST_JUMP && j->en_suelo == 1) {
            j->jump_index = 1; // Arranca el salto en el índice 1
            j->en_suelo = 0;   // Despega
            j->vy = -12;       // Impulso inicial
        }

        // =======================================================
        // MOTOR DE HABILIDADES Y PROYECTILES
        // =======================================================
        int dir_x = j->mirando_izq ? -1 : 1; // -1 Izquierda, 1 Derecha

        // 1. SPEC: Proyectiles normales (Bolas de fuego, diamantes simples, tornados)
        if (j->accion_id == ST_SPEC) {
            if (j->alien_id == A_FUEGO) DispararProyectil(pID, "/FX/F_SPEC.BIN", dir_x * 10, 32, 32, 0);
            if (j->alien_id == A_DIAM)  DispararProyectil(pID, "/FX/D_SPEC.BIN", dir_x * 12, 32, 32, 0);
            if (j->alien_id == A_XLR8)  DispararProyectil(pID, "/FX/X_TORN.BIN", dir_x * 18, 32, 32, 0); // Muy rápido
        }

        // 2. ATK_H: Ataques Pesados (Picos y Ráfagas)
        else if (j->accion_id == ST_ATK_H) {
            if (j->alien_id == A_FUEGO) DispararProyectil(pID, "/FX/F_ATKH.BIN", dir_x, 64, 32, 1); // Tipo 1: Estático
            if (j->alien_id == A_DIAM)  DispararProyectil(pID, "/FX/D_ATKH.BIN", dir_x, 64, 32, 1);
        }

        // 3. DEFS: Escudos
        else if (j->accion_id == ST_DEF) {
            if (j->alien_id == A_FUEGO) DispararProyectil(pID, "/FX/F_SHLD.BIN", dir_x, 32, 64, 2); // Tipo 2: Escudo
            if (j->alien_id == A_DIAM)  DispararProyectil(pID, "/FX/D_SHLD.BIN", dir_x, 32, 64, 2);
        }

        // 4. ULTIMATE: Daño masivo de área (Supernova / Terremoto de Diamantes)
        if (j->accion_id == ST_ULTI) {
            if (j->stats.ulti_charge >= 100) {
                j->stats.ulti_charge = 0;
                printf("[ULTI] P%d activa su Habilidad Definitiva!\r\n", pID+1);

                // Daño en área instantáneo e inesquivable
                int rival_id = (pID == P_BEN) ? P_ALBEDO : P_BEN;
                jugadores[rival_id].stats.vida -= 35;
                if(jugadores[rival_id].stats.vida < 0) jugadores[rival_id].stats.vida = 0;

                // Efectos visuales instantáneos (Sin gastar SD)
                if (j->alien_id == A_FUEGO) {
                    // Supernova: Flash Rojo
                    LCD_Fill(0, 0, 320, 240, 0xF800);
                    HAL_Delay(50);
                } else if (j->alien_id == A_DIAM) {
                    // Terremoto: Destello Cyan en el piso
                    LCD_Fill(0, 180, 320, 60, 0x07FF);
                    HAL_Delay(50);
                }
            } else {
                j->accion_id = ST_IDLE; // No tiene carga suficiente
            }
        }

    // --- CARGA DE SD A RAM ---
    if (f_open(&fil_char, j->path_archivo, FA_READ) == FR_OK) {
        uint8_t h[5];
        f_read(&fil_char, h, 5, &bytesRead);
        meta.w = (h[0] << 8) | h[1];
        meta.h = (h[2] << 8) | h[3];
        meta.frames = h[4];
        j->w = meta.w;
        j->h = meta.h;
        j->total_frames = meta.frames;

        uint32_t pixels_totales = j->w * j->total_frames * j->h;

        // NUEVA LÍNEA DE SEGURIDAD (Corta archivos que pesen más que nuestra RAM)
        if (pixels_totales > 22000) pixels_totales = 22000;

        /// Como todo es 32x32, siempre cargará en RAM (Anti-congelamiento)
        f_read(&fil_char, ram_pool[pID], pixels_totales * 2, &bytesRead);
        for (uint32_t p = 0; p < pixels_totales; p++) {
            ram_pool[pID][p] = (ram_pool[pID][p] >> 8) | (ram_pool[pID][p] << 8);
        }
        j->en_ram = 1;
        f_close(&fil_char);
        j->frame_actual = 0;
    } else {
        printf("[ERROR] Falta %s. Regresando a IDLE.\r\n", j->path_archivo);
        if (j->accion_id != ST_IDLE) {
            j->accion_id = ST_IDLE;
            PrepararAccion(pID); // Evita el deslizamiento si falla un archivo
        }
    }
}


// ====================================================================
// MOTOR DE ANIMACIÓN PERSONAJES (Con Boomerang y Flip)
// ====================================================================
void DrawSingleAnimation(int pID) {
    JugadorState *j = &jugadores[pID];

    uint32_t delay = (j->speed_mod > 0) ? (40 / j->speed_mod) : 40;
    if (HAL_GetTick() - j->ultimo_tick < delay) return;
    j->ultimo_tick = HAL_GetTick();

    // Borrar rastro (Usar color de fondo según nivel)
    uint16_t color_fondo = 0x001F; // Default Azul
    if (nivel_actual == LVL_DIAGONAL) color_fondo = 0x0000;
    else if (nivel_actual == LVL_ARENA) color_fondo = 0x3A2A;

    LCD_Fill(j->prev_x, j->prev_y, j->w, j->h, color_fondo);

    // ==========================================
    // Lógica de Movimiento Físico
    // ==========================================
    if (j->accion_id == ST_WALK || j->accion_id == ST_JUMP) {
    	int vel_caminar = (j->alien_id == A_XLR8) ? 10 : 6;

        if (j->mirando_izq) {
            j->pos_x -= vel_caminar;
        } else {
            j->pos_x += vel_caminar;
        }

        if (j->pos_x < 0) j->pos_x = 0;
        if (j->pos_x > (320 - j->w)) j->pos_x = 320 - j->w;
    }

    // ==========================================
    // MOVIMIENTO EN Y (Gravedad y Salto LUT)
    // ==========================================
    if (!j->en_suelo) {
        // A. Está ejecutando la curva de salto precalculada
        if (j->jump_index > 0 && j->jump_index < MAX_JUMP_FRAMES) {
            j->vy = jump_deltay[j->jump_index];
            j->pos_y += j->vy;
            j->jump_index++;
        }
        // B. Caída libre
        else {
            j->vy = terminal_speed;
            j->pos_y += terminal_speed;
        }

        // FIX 3: Suelo dinámico basado en altura 'h'
                int piso_real = 192 - j->h;
                if (j->pos_y >= piso_real) {
                    j->pos_y = piso_real;
                    j->jump_index = 0;
                    j->vy = 0;
                    j->en_suelo = 1;

                    if (j->accion_id == ST_JUMP) {
                        j->accion_id = ST_IDLE;
                        PrepararAccion(pID);
                    }
        }
    }

    // Aplicar Colisiones con Plataformas del Nivel
    AplicarColisionesPlataformas(j);

    // Dibujar Sprite
    if (j->en_ram) {
        LCD_Draw_Sliced_RAM_Flip(j->pos_x, j->pos_y, j->w, j->h, ram_pool[pID], j->total_frames, j->frame_actual, MAGENTA, j->mirando_izq);
    }

    j->prev_x = j->pos_x;
    j->prev_y = j->pos_y;

    // --- MANEJO DE FRAMES Y TRANSICIONES ---
    if (j->accion_id == ST_DEF) {
        j->frame_actual += j->anim_dir;
        if (j->frame_actual >= j->total_frames - 1) j->anim_dir = -1;
        if (j->frame_actual < 0) {
            j->frame_actual = 0;
            j->accion_id = ST_IDLE;
            PrepararAccion(pID);
        }
    } else {
        j->frame_actual++;
        if (j->frame_actual >= j->total_frames) {
            j->frame_actual = 0;
            // Si la animación terminó, volver a IDLE
            if (j->accion_id != ST_IDLE && j->accion_id != ST_WALK && j->accion_id != ST_JUMP) {
                j->accion_id = ST_IDLE;
                PrepararAccion(pID);
            }
        }
    }
}

// ====================================================================
// MOTOR DE PROYECTILES DESACOPLADOS (CON DAÑO Y ULTI)
// ====================================================================
void DispararProyectil(int pID, char* filename, int vel, int w, int h, int tipo) {
    if (!proyectiles[pID].activo) {
        proyectiles[pID].activo = 1;
        proyectiles[pID].tipo = tipo;

        // Posicionamiento según el tipo de ataque
        if (tipo == 1 || tipo == 2) {
            // ATK_H y ESCUDOS nacen desde los pies y NO avanzan (vx = 0)
            proyectiles[pID].y = jugadores[pID].pos_y + (jugadores[pID].h - h);
            proyectiles[pID].x = jugadores[pID].pos_x + (vel > 0 ? jugadores[pID].w : -w);
            proyectiles[pID].vx = 0;
            proyectiles[pID].tiempo_vida = (tipo == 2) ? 30 : 10; // El escudo dura 30 frames, el golpe 10
        } else {
            // BALAS NORMALES (Se mueven con vx)
            proyectiles[pID].y = jugadores[pID].pos_y + 10;
            proyectiles[pID].x = jugadores[pID].pos_x + (vel > 0 ? jugadores[pID].w : -w);
            proyectiles[pID].vx = vel;
            proyectiles[pID].tiempo_vida = 255;
        }

        // Cargar el proyectil y sus frames
        if (f_open(&fil_char, filename, FA_READ) == FR_OK) {
            uint8_t header[5];
            f_read(&fil_char, header, 5, &bytesRead);
            proyectiles[pID].w = (header[0] << 8) | header[1];
            proyectiles[pID].h = (header[2] << 8) | header[3];
            proyectiles[pID].frames = header[4]; // LEEMOS LOS 4 FRAMES
            proyectiles[pID].frame_actual = 0;

            uint32_t total_pixels = proyectiles[pID].w * proyectiles[pID].h * proyectiles[pID].frames;
            if (total_pixels <= 4096) { // Límite de nuestro buffer
                f_read(&fil_char, proyectiles[pID].buffer, total_pixels * 2, &bytesRead);
                for (uint32_t p = 0; p < total_pixels; p++) {
                    proyectiles[pID].buffer[p] = (proyectiles[pID].buffer[p] >> 8) | (proyectiles[pID].buffer[p] << 8);
                }
            }
            f_close(&fil_char);
        }
    }
}

void ActualizarProyectiles(void) {
    for (int i = 0; i < 2; i++) {
        if (proyectiles[i].activo) {
            // 1. Borrar rastro anterior
            uint16_t color_fondo = 0x001F;
            if (nivel_actual == LVL_DIAGONAL) color_fondo = 0x0000;
            else if (nivel_actual == LVL_ARENA) color_fondo = 0x3A2A;
            LCD_Fill(proyectiles[i].prev_x, proyectiles[i].prev_y, proyectiles[i].w, proyectiles[i].h, color_fondo);

            // 2. Mover o agotar tiempo de vida
            proyectiles[i].prev_x = proyectiles[i].x;
            proyectiles[i].prev_y = proyectiles[i].y;
            proyectiles[i].x += proyectiles[i].vx;

            if (proyectiles[i].tipo == 1 || proyectiles[i].tipo == 2) {
                proyectiles[i].tiempo_vida--;
                if (proyectiles[i].tiempo_vida <= 0) {
                    proyectiles[i].activo = 0;
                    continue; // Se apaga el escudo/ráfaga
                }
            }

            // 3. Destruir si sale de pantalla
            if (proyectiles[i].x > 320 || proyectiles[i].x < -64) {
                proyectiles[i].activo = 0;
                continue;
            }

            // 4. Animación de los frames de fuego (Ej: 0, 1, 2, 3, 0...)
            proyectiles[i].frame_actual++;
            if (proyectiles[i].frame_actual >= proyectiles[i].frames) {
                proyectiles[i].frame_actual = 0;
            }

            // 5. DETECCIÓN DE COLISIÓN (Escudos [tipo 2] no hacen daño al rival)
            if (proyectiles[i].tipo != 2) {
                int rival_id = (i == P_BEN) ? P_ALBEDO : P_BEN;
                JugadorState *rival = &jugadores[rival_id];

                if (CheckCollisionAABB(proyectiles[i].x, proyectiles[i].y, proyectiles[i].w, proyectiles[i].h,
                                       rival->pos_x, rival->pos_y, rival->w, rival->h)) {

                    int dmg = jugadores[i].stats.damage_mult;
                    if (proyectiles[i].tipo == 1) dmg += 8; // ATK_H hace daño extra

                    rival->stats.vida -= dmg;
                    if (rival->stats.vida < 0) rival->stats.vida = 0;

                    jugadores[i].stats.ulti_charge += 10;
                    if (jugadores[i].stats.ulti_charge > 100) jugadores[i].stats.ulti_charge = 100;

                    printf("[SYS] Impacto Habilidad! P%d causa %d de daño.\r\n", i+1, dmg);

                    proyectiles[i].activo = 0;
                    continue;
                }
            }

            // 6. Dibujar habilidad animada
            int dir_flip = (proyectiles[i].vx < 0 || (jugadores[i].mirando_izq && proyectiles[i].vx == 0));
            LCD_Draw_Sliced_RAM_Flip(proyectiles[i].x, proyectiles[i].y, proyectiles[i].w, proyectiles[i].h,
                                     proyectiles[i].buffer, proyectiles[i].frames, proyectiles[i].frame_actual, MAGENTA, dir_flip);
        }
    }
}

void Audio_EnviarComando(uint8_t cmd) {
    if (cmd != musica_actual) { // Solo enviamos si hay un cambio real
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4, GPIO_PIN_RESET); // CS Low (Seleccionar)
        HAL_SPI_Transmit(&hspi2, &cmd, 1, 10);                // Enviar 1 byte
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4, GPIO_PIN_SET);   // CS High (Liberar)
        musica_actual = cmd;
    }
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_FATFS_Init();
  MX_USART2_UART_Init();
  MX_UART5_Init();
  MX_USART3_UART_Init();
  MX_SPI2_Init();
  /* USER CODE BEGIN 2 */

  LCD_Init();
    LCD_Clear(0x0000);

    printf("\r\n--- INICIO SISTEMA BEN 10 ---\r\n");

    fres = f_mount(&fs, "", 1);
    if (fres != FR_OK) {
        printf("[SYS] Error fatal montando SD: %d\r\n", fres);
    } else {
        printf("[SYS] SD Montada OK\r\n");
    }

      HAL_UART_Receive_IT(&huart5, jugadores[P_BEN].rx_buffer, 3);
      HAL_UART_Receive_IT(&huart3, jugadores[P_ALBEDO].rx_buffer, 3);

      printf("[SYS] Entrando al Bucle Principal...\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (1)
	{
		// =============================================================
	    // ESTADO: MENU PRINCIPAL
	    // =============================================================
	    if (estado_actual == ESTADO_MENU) {
	        if (actualizar_pantalla_menu) {
	        	Audio_EnviarComando(CMD_ALIEN_X);
	            char path_menu[15];
	            sprintf(path_menu, "/MENU%d.BIN", menu_opcion);
	            LCD_Draw_Background_SD(path_menu);
	            actualizar_pantalla_menu = 0;
	        }

	        for (int p = 0; p < 2; p++) {
	            if (jugadores[p].nuevo_comando) {
	                jugadores[p].nuevo_comando = 0;
	                int comando = jugadores[p].rx_accion;

	                if (comando == ST_CROUCH) {
	                    menu_opcion = (menu_opcion >= 4) ? 1 : menu_opcion + 1;
	                    actualizar_pantalla_menu = 1;
	                } else if (comando == ST_JUMP) {
	                    menu_opcion = (menu_opcion <= 1) ? 4 : menu_opcion - 1;
	                    actualizar_pantalla_menu = 1;
	                } else if (comando == ST_SPEC) {
	                    if (menu_opcion == 1) { // JUGAR -> IR AL SELECTOR
	                        estado_actual = ESTADO_SELECTOR;
	                        actualizar_pantalla_menu = 1;
	                        LCD_Clear(0x0000);
	                    }
	                }
	            }
	        }
	    }

	    // =============================================================
	    // ESTADO: SELECTOR DE NIVELES (NUEVO)
	    // =============================================================
	    else if (estado_actual == ESTADO_SELECTOR) {
	    	Audio_EnviarComando(CMD_OMNIVERSE); // Música de fondo para el menú
	        if (actualizar_pantalla_menu) {
	            LCD_Clear(0x0000);
	            LCD_Print("ELIJA ESCENARIO", 70, 30, 1, 0xFFFF, 0x0000);

	            uint16_t color1 = (nivel_actual == LVL_BASIC) ? 0x07E0 : 0xFFFF;
	            uint16_t color2 = (nivel_actual == LVL_DIAGONAL) ? 0x07E0 : 0xFFFF;
	            uint16_t color3 = (nivel_actual == LVL_ARENA) ? 0x07E0 : 0xFFFF;

	            LCD_Print("1. BOSQUE", 60, 80, 2, color1, 0x0000);
	            LCD_Print("2. NAVE VILGAX", 60, 120, 2, color2, 0x0000);
	            LCD_Print("3. COLISEO", 60, 160, 2, color3, 0x0000);
	            LCD_Print("A: Confirmar", 100, 210, 1, 0xFFFF, 0x0000);
	            actualizar_pantalla_menu = 0;
	        }

	        for (int p = 0; p < 2; p++) {
	            if (jugadores[p].nuevo_comando) {
	                jugadores[p].nuevo_comando = 0;
	                if (jugadores[p].rx_accion == ST_CROUCH) {
	                    nivel_actual = (nivel_actual + 1) % 3;
	                    actualizar_pantalla_menu = 1;
	                } else if (jugadores[p].rx_accion == ST_JUMP) {
	                    nivel_actual = (nivel_actual - 1 + 3) % 3;
	                    actualizar_pantalla_menu = 1;
	                } else if (jugadores[p].rx_accion == ST_SPEC) {
	                    // CONFIRMAR NIVEL
	                    CargarDiseñoNivel(nivel_actual);
	                    InicializarJugadoresParaCombate();

	                    // FONDO DE COLOR SÓLIDO SEGÚN NIVEL
	                    if (nivel_actual == LVL_BASIC)      LCD_Clear(0x001F);
	                    else if (nivel_actual == LVL_DIAGONAL) LCD_Clear(0x0000);
	                    else if (nivel_actual == LVL_ARENA)    LCD_Clear(0x3A2A);

	                    partida_inicio_tick = HAL_GetTick();
	                    estado_actual = ESTADO_JUEGO;
	                }
	            }
	        }
	    }

	    // =============================================================
	    // ESTADO: JUEGO ACTIVO
	    // =============================================================
	    else if (estado_actual == ESTADO_JUEGO) {

	    	Audio_EnviarComando(CMD_BEN10_CL); // Música de pelea clásica

	        // --- 1. VERIFICAR FIN DE PARTIDA (90 Segundos) ---
	        uint32_t segundos_transcurridos = (HAL_GetTick() - partida_inicio_tick) / 1000;

	        if (jugadores[P_BEN].stats.vida <= 0) {
	            printf("[SISTEMA] Partida finalizada. Gana ALBEDO por K.O.\r\n");
	            MostrarPantallaVictoria(P_ALBEDO);
	            estado_actual = ESTADO_VICTORIA;
	            continue;
	        }
	        if (jugadores[P_ALBEDO].stats.vida <= 0) {
	            printf("[SISTEMA] Partida finalizada. Gana BEN por K.O.\r\n");
	            MostrarPantallaVictoria(P_BEN);
	            estado_actual = ESTADO_VICTORIA;
	            continue;
	        }
	        if (segundos_transcurridos >= 90) { // <--- TIEMPO REDUCIDO A 90s
	            int ganador = (jugadores[P_BEN].stats.vida >= jugadores[P_ALBEDO].stats.vida) ? P_BEN : P_ALBEDO;
	            printf("[SISTEMA] Tiempo agotado. Gana P%d por Vida.\r\n", ganador + 1);
	            MostrarPantallaVictoria(ganador);
	            estado_actual = ESTADO_VICTORIA;
	            continue;
	        }

	        // --- 2. LÓGICA DE JUGADORES ---
	        for (int i = 0; i < 2; i++) {

	            // A. CÁLCULO DE ESTAMINA PARA EL HUD
	            if (jugadores[i].en_castigo) {
	                // Subiendo de 0 a 100 durante los 6s
	                uint32_t t_castigo = HAL_GetTick() - jugadores[i].tiempo_castigo;
	                jugadores[i].stats.stamina = (t_castigo * 100) / 6000;
	                if(jugadores[i].stats.stamina > 100) jugadores[i].stats.stamina = 100;
	            } else if (jugadores[i].alien_id != A_HUMAN) {
	                // Bajando de 100 a 0 durante los 20s
	                uint32_t t_trans = HAL_GetTick() - jugadores[i].stats.inicio_transformacion;
	                jugadores[i].stats.stamina = 100 - ((t_trans * 100) / 20000);
	                if(jugadores[i].stats.stamina < 0) jugadores[i].stats.stamina = 0;
	            } else {
	                // Humano listo
	                jugadores[i].stats.stamina = 100;
	            }

	            // B. Gestión de Tiempo Límite (20s)
	            if (jugadores[i].alien_id != A_HUMAN && !jugadores[i].en_castigo) {
	                if (HAL_GetTick() - jugadores[i].stats.inicio_transformacion > 20000) {
	                    jugadores[i].en_castigo = 1;
	                    jugadores[i].tiempo_castigo = HAL_GetTick();
	                    jugadores[i].alien_forzado_previo = jugadores[i].alien_id;
	                    jugadores[i].prev_alien_id = jugadores[i].alien_id;

	                    jugadores[i].alien_id = A_HUMAN;
	                    jugadores[i].rx_alien = A_HUMAN;
	                    jugadores[i].accion_id = ST_TRANS;

	                    printf("[OMNITRIX] P%d: Tiempo agotado. Iniciando recarga.\r\n", i+1);
	                    PrepararAccion(i);
	                }
	            }

	            // C. Gestión del Castigo (6s)
	            if (jugadores[i].en_castigo) {
	                if (HAL_GetTick() - jugadores[i].tiempo_castigo > 6000) {
	                    jugadores[i].en_castigo = 0;
	                    jugadores[i].alien_forzado_previo = A_HUMAN;
	                    printf("[OMNITRIX] P%d: Recarga completa. Listo para usar.\r\n", i+1);
	                }
	            }

	            // D. Filtro de Comandos y DAÑO CUERPO A CUERPO
	            if (jugadores[i].nuevo_comando) {
	                jugadores[i].nuevo_comando = 0;

	                if (jugadores[i].en_castigo) jugadores[i].rx_alien = A_HUMAN;
	                else if (jugadores[i].rx_alien == jugadores[i].alien_forzado_previo) jugadores[i].rx_alien = A_HUMAN;

	                int es_critica = (jugadores[i].accion_id == ST_TRANS || jugadores[i].accion_id == ST_ATK_S ||
	                                  jugadores[i].accion_id == ST_ATK_H || jugadores[i].accion_id == ST_SPEC  ||
	                                  jugadores[i].accion_id == ST_ULTI);
	                int anim_en_curso = (jugadores[i].frame_actual < jugadores[i].total_frames - 1);

	                if (!es_critica || !anim_en_curso) {
	                                      if (jugadores[i].accion_id != jugadores[i].rx_accion || jugadores[i].alien_id != jugadores[i].rx_alien) {

	                                          // FIX 4: Resetear frame a 0 al cambiar de alien para evitar fantasmas
	                                          if (jugadores[i].alien_id != jugadores[i].rx_alien) {
	                                              jugadores[i].frame_actual = 0;
	                                          }

	                                          jugadores[i].accion_id = jugadores[i].rx_accion;
	                                          jugadores[i].alien_id = jugadores[i].rx_alien;

	                                          if (jugadores[i].accion_id == ST_ATK_S || jugadores[i].accion_id == ST_ATK_H) {
	                                              int rival_id = (i == P_BEN) ? P_ALBEDO : P_BEN;
	                                              JugadorState *rival = &jugadores[rival_id];

	                                              int hit_x = jugadores[i].mirando_izq ? (jugadores[i].pos_x - 20) : (jugadores[i].pos_x + jugadores[i].w);

	                                              if (CheckCollisionAABB(hit_x, jugadores[i].pos_y + 10, 20, 20,
	                                                                     rival->pos_x, rival->pos_y, rival->w, rival->h)) {

	                                                  int dmg = jugadores[i].stats.damage_mult;
	                                                  rival->stats.vida -= dmg;
	                                                  if(rival->stats.vida < 0) rival->stats.vida = 0;

	                                                  printf("[COMBATE] P%d golpea! Daño: %d | Vida Rival: %d\r\n", i+1, dmg, rival->stats.vida);
	                                              }
	                                          }

	                                          if (jugadores[i].accion_id == ST_TRANS && jugadores[i].alien_id != A_HUMAN) {
	                                              jugadores[i].stats.inicio_transformacion = HAL_GetTick();
	                                              printf("[OMNITRIX] P%d se transformó en alien %d\r\n", i+1, jugadores[i].alien_id);
	                                          }
	                                          PrepararAccion(i);
	                                      }
	                                  }
	                              }

	                              DrawSingleAnimation(i);
	                          }

	                          ActualizarProyectiles();

	                          DibujarPlataformas(0x7BEF, 0x03E0);
	                          DibujarHUD(&jugadores[P_BEN], &jugadores[P_ALBEDO], 90 - segundos_transcurridos);
	                      }
	                      else if (estado_actual == ESTADO_VICTORIA) {
	                    	  //Audio_EnviarComando(CMD_ALIEN_X); // Música de pelea clásica
	                          HAL_Delay(3000);

	                          // FIX 2: Limpiar buffers por si acaso durante la victoria
	                          HAL_UART_AbortReceive_IT(&huart5);
	                          HAL_UART_AbortReceive_IT(&huart3);

	                          estado_actual = ESTADO_MENU;
	                          menu_opcion = 1;
	                          actualizar_pantalla_menu = 1;
	                          LCD_Clear(0x0000);

	                          // Reiniciar interrupciones limpias
	                          HAL_UART_Receive_IT(&huart5, jugadores[P_BEN].rx_buffer, 3);
	                          HAL_UART_Receive_IT(&huart3, jugadores[P_ALBEDO].rx_buffer, 3);
	                      }

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

	}
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 180;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Activate the Over-Drive mode
  */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_256;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_128;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

}

/**
  * @brief UART5 Initialization Function
  * @param None
  * @retval None
  */
static void MX_UART5_Init(void)
{

  /* USER CODE BEGIN UART5_Init 0 */

  /* USER CODE END UART5_Init 0 */

  /* USER CODE BEGIN UART5_Init 1 */

  /* USER CODE END UART5_Init 1 */
  huart5.Instance = UART5;
  huart5.Init.BaudRate = 115200;
  huart5.Init.WordLength = UART_WORDLENGTH_8B;
  huart5.Init.StopBits = UART_STOPBITS_1;
  huart5.Init.Parity = UART_PARITY_NONE;
  huart5.Init.Mode = UART_MODE_TX_RX;
  huart5.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart5.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart5) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN UART5_Init 2 */

  /* USER CODE END UART5_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */
  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, LCD_RST_Pin|SPI2_CS_Pin|LCD_D1_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, LCD_RD_Pin|LCD_WR_Pin|LCD_RS_Pin|LCD_D7_Pin
                          |LCD_D0_Pin|LCD_D2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin|LCD_D6_Pin|LCD_D3_Pin|LCD_D5_Pin
                          |LCD_D4_Pin|SD_SS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : LCD_RST_Pin LCD_D1_Pin */
  GPIO_InitStruct.Pin = LCD_RST_Pin|LCD_D1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : LCD_RD_Pin LCD_WR_Pin LCD_RS_Pin LCD_D7_Pin
                           LCD_D0_Pin LCD_D2_Pin */
  GPIO_InitStruct.Pin = LCD_RD_Pin|LCD_WR_Pin|LCD_RS_Pin|LCD_D7_Pin
                          |LCD_D0_Pin|LCD_D2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : SPI2_CS_Pin */
  GPIO_InitStruct.Pin = SPI2_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(SPI2_CS_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LCD_CS_Pin LCD_D6_Pin LCD_D3_Pin LCD_D5_Pin
                           LCD_D4_Pin SD_SS_Pin */
  GPIO_InitStruct.Pin = LCD_CS_Pin|LCD_D6_Pin|LCD_D3_Pin|LCD_D5_Pin
                          |LCD_D4_Pin|SD_SS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
// Callback de Interrupción de UART (Cuando el ESP32 envía los 3 bytes)
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    int pID = (huart->Instance == UART5) ? P_BEN : P_ALBEDO;

    if (jugadores[pID].rx_buffer[0] >= 2) {
        jugadores[pID].mirando_izq = 1;
    } else {
        jugadores[pID].mirando_izq = 0;
    }

    jugadores[pID].rx_alien = jugadores[pID].rx_buffer[1];
    jugadores[pID].rx_accion = jugadores[pID].rx_buffer[2];
    jugadores[pID].nuevo_comando = 1;

    HAL_UART_Receive_IT(huart, jugadores[pID].rx_buffer, 3);
}

// FIX 2: MANEJADOR DE ERRORES UART (OVERRUN ERROR)
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) {
    if (huart->ErrorCode & HAL_UART_ERROR_ORE) {
        // Limpiamos el error para que la Nucleo no se bloquee
        __HAL_UART_CLEAR_OREFLAG(huart);

        // Reiniciamos la escucha según el UART que falló
        if (huart->Instance == UART5) {
            HAL_UART_Receive_IT(&huart5, jugadores[P_BEN].rx_buffer, 3);
        } else if (huart->Instance == USART3) {
            HAL_UART_Receive_IT(&huart3, jugadores[P_ALBEDO].rx_buffer, 3);
        }
    }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1) {
	}
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
