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

// --- MÁQUINA DE ESTADOS ---
typedef enum {
    ESTADO_MENU,
    ESTADO_JUEGO
} GameState;

// --- ESTRUCTURA DE PROYECTILES (Desacoplados) ---
typedef struct {
    uint8_t activo;
    int x, y;
    int prev_x, prev_y;
    int vx; // Velocidad en X (positiva = derecha, negativa = izquierda)
    int w, h;
    uint16_t buffer[600]; // Mini buffer solo para el proyectil (ej. 20x20)
} ProyectilState;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define MAGENTA 0xF81F

// IDs coincidentes con tu ESP32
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
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart5;
UART_HandleTypeDef huart2;
UART_HandleTypeDef huart3;

/* USER CODE BEGIN PV */
FATFS fs;
FIL fil_char;
//FIL fil_fx;
UINT bytesRead;
FRESULT fres;
// --- GESTIÓN DE MEMORIA SRAM ---
// --- (POOL DE ARRAYS) ---
// Usamos este Array Bidimensional para cargar rápido los personajes
uint16_t ram_pool[2][22000];
uint16_t buffer_streaming_gigante[8000]; // Soporta frames de hasta 100x80 px

GameState estado_actual = ESTADO_MENU;
int menu_opcion = 1; // 1: Jugar, 2: Música, 3: Instrucciones, 4: Créditos
uint8_t actualizar_pantalla_menu = 1;
// Total: ~92KB de SRAM utilizada para buffers de video
// Ahora cargamos el archivo COMPLETO a RAM al inicio de cada acción
//uint16_t buffer_P1[14000]; // 28KB (Soporta tiras de hasta 208x66)
//uint16_t buffer_P2[14000];
//uint16_t buffer_FX[22000]; // 44KB (Para super nova u otros FX grandes)


typedef struct {
    int alien_id;
    int accion_id;
    int pos_x, pos_y;
    int prev_x, prev_y;
    int speed_mod;

    // Variables para Espejo y Boomerang
    uint8_t mirando_izq; // 0 = Derecha, 1 = Izquierda (FLIP)
    int anim_dir;        // 1 = Adelante, -1 = Atrás (Boomerang)

    char path_archivo[40];
    int frame_actual;
    int total_frames;
    int w, h;
    uint32_t ultimo_tick;

    uint8_t en_ram; // NUEVO: 1 = Está en RAM, 0 = Leer directo de SD

    uint8_t nuevo_comando;
    uint8_t rx_buffer[3];
} JugadorState;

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
/* USER CODE BEGIN PFP */
void PrepararAccion(int pID);
void ObtenerCarpeta(int pID, int aID, char* path);
void LCD_Draw_Sliced_RAM_Flip(int x, int y, int w_frame, int h, uint16_t *bitmap, int total_cols, int index, uint16_t trans_color, int flip);
void DrawSingleAnimation(int pID);
void DispararProyectil(int pID, char* filename, int vel, int w, int h);
void ActualizarProyectiles(void);
void LCD_Fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void LCD_Draw_Background_SD(const char* path);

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
	// En general switch-case es más rápido que if-else
    switch (pID) {
        case P_BEN:
            switch (aID) {
                case A_HUMAN: strcpy(path, "/BEN/"); break;
                case A_FUEGO: strcpy(path, "/B_F/"); break;
                case A_DIAM:  strcpy(path, "/B_D/"); break;
                case A_4BRAZ: strcpy(path, "/B_C/"); break;
                case A_XLR8:  strcpy(path, "/B_X/"); break;
                default:      strcpy(path, "/");     break; // Opcional: ruta por defecto
            }
            break;

		case P_ALBEDO: // Aquí entra cualquier pID que no sea P_BEN (como Albedo)
            switch (aID) {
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
// ====================================================================
// FUNCIÓN PARA CARGAR FONDOS DEL MENÚ (Sin gastar RAM)
// ====================================================================
void LCD_Draw_Background_SD(const char* path) {
    uint16_t line_buffer[320]; // Solo gastamos 640 bytes de RAM
    UINT br;

    // 1. Intentar abrir dirección del fondo
    if (f_open(&fil_char, path, FA_READ) == FR_OK) {

    	// 2. Mover puntero al objeto
        f_lseek(&fil_char, 5); // Saltamos la cabecera de Python

        // 3. Enviar datos a través de comunicación paralela (A nivel de registros)
        LCD_CS_L();
        SetWindows(0, 0, 319, 239);
        LCD_CMD(0x2C);

        // 4. Enviar datos de la pantalla, pixel a pixel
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

        // Revisar función LCD_DATA -> intentar burst mode

        // 5. Cerrar archivo
        f_close(&fil_char);
    }
}

// ====================================================================
// FUNCIÓN FLIP INTEGRADA (Espejado por lectura inversa)
// ====================================================================

/*
 * IMPORTANTE: Los bitmaps de los sprites están definidos como vectores unidimensionales.
 * 			   Se guarda {fila1, fila2, fila3... filan}
 */

// Dibujar un frame invertido
void LCD_Draw_Sliced_RAM_Flip(int x, int y, int w_frame, int h, uint16_t *bitmap, int total_cols, int index, uint16_t trans_color, int flip) {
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
                LCD_CS_L();
                SetWindows(x + i, y + j, x + i, y + j);
                LCD_CMD(0x2C);
                LCD_RS_H();
                LCD_DATA(color >> 8);
                LCD_DATA(color & 0xFF);
                LCD_CS_H();

                // Insertar aquí lógica para SPI
            }
        }
    }
}

// ====================================================================
// CARGA A RAM POOL Y LÓGICA DE PROYECTILES
// ====================================================================

// Entrada: Índice de jugador
// Cargar frame a buffer
void PrepararAccion(int pID) {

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

// ====================================================================
// MOTOR DE ANIMACIÓN PERSONAJES (Con Boomerang y Flip)
// ====================================================================

// Dibujar una animación
void DrawSingleAnimation(int pID) {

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

// ====================================================================
// MOTOR DE PROYECTILES DESACOPLADOS
// ====================================================================
void DispararProyectil(int pID, char* filename, int vel, int w, int h) {
	// Mario: Tenemos exactamente la misma función
	// la única diferencia es que David usa los Bitmaps guardados en la SD
    if (!proyectiles[pID].activo) {
        proyectiles[pID].activo = 1;
        proyectiles[pID].w = w;
        proyectiles[pID].h = h;
        // Aparece a la altura del pecho del jugador
        proyectiles[pID].y = jugadores[pID].pos_y + 30;
        proyectiles[pID].x = jugadores[pID].pos_x + ((vel > 0) ? jugadores[pID].w : -w);
        proyectiles[pID].vx = vel;

        // Cargar el proyectil en su mini buffer
        if (f_open(&fil_char, filename, FA_READ) == FR_OK) {
            f_lseek(&fil_char, 5); // Saltar header
            f_read(&fil_char, proyectiles[pID].buffer, w * h * 2, &bytesRead);
            for (int p = 0; p < w*h; p++) {
                proyectiles[pID].buffer[p] = (proyectiles[pID].buffer[p] >> 8) | (proyectiles[pID].buffer[p] << 8);
            }
            f_close(&fil_char);
        }
    }
}

// Actualizar posición de proyectil
void ActualizarProyectiles(void) {
    for (int i = 0; i < 2; i++) {
        if (proyectiles[i].activo) {
            LCD_Fill(proyectiles[i].x, proyectiles[i].y, proyectiles[i].w, proyectiles[i].h, 0x001F);
            proyectiles[i].x += proyectiles[i].vx; // Mover

            // Destruir si sale de pantalla
            if (proyectiles[i].x > 320 || proyectiles[i].x < 0) {
                proyectiles[i].activo = 0;
                continue;
            }

            // Dibujar bala
            LCD_Draw_Sliced_RAM_Flip(proyectiles[i].x, proyectiles[i].y, proyectiles[i].w, proyectiles[i].h, proyectiles[i].buffer, 1, 0, MAGENTA, (proyectiles[i].vx < 0));
        }
    }
}

void LCD_Fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
	FillRectFast(x, y, w, h, color);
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
    // Inicialización Ben
     //jugadores[P_BEN].pos_x = 30; jugadores[P_BEN].pos_y = 120;
      //jugadores[P_BEN].alien_id = A_HUMAN; jugadores[P_BEN].accion_id = ST_IDLE;
      //jugadores[P_BEN].speed_mod = 1;
      //PrepararAccion(P_BEN);

      // Inicialización Albedo
      //jugadores[P_ALBEDO].pos_x = 220; jugadores[P_ALBEDO].pos_y = 120;
      //jugadores[P_ALBEDO].alien_id = A_HUMAN; jugadores[P_ALBEDO].accion_id = ST_IDLE;
      //jugadores[P_ALBEDO].speed_mod = 1;
      //PrepararAccion(P_ALBEDO);

      HAL_UART_Receive_IT(&huart5, jugadores[P_BEN].rx_buffer, 3);
      HAL_UART_Receive_IT(&huart3, jugadores[P_ALBEDO].rx_buffer, 3);

      printf("[SYS] Entrando al Bucle Principal...\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (1)
	{
		if (estado_actual == ESTADO_MENU) {
        if (actualizar_pantalla_menu) {
            char path_menu[15];
            sprintf(path_menu, "/MENU%d.BIN", menu_opcion); // Ej: /MENU1.BIN
            LCD_Draw_Background_SD(path_menu);
            actualizar_pantalla_menu = 0;
        }

        // Control del menú (usando el control de Ben P1)
        // Control del menú (usando el control de Ben P1)
                if (jugadores[P_BEN].nuevo_comando) {
                    jugadores[P_BEN].nuevo_comando = 0;
                    int comando = jugadores[P_BEN].rx_buffer[2];

                    // ==========================================
                    // NUEVO: DEBUG POR CONSOLA
                    // ==========================================
                    printf("[STM32] RX Ben -> ID:%d | Alien:%d | Cmd:%d\r\n",
                           jugadores[P_BEN].rx_buffer[0],
                           jugadores[P_BEN].rx_buffer[1],
                           jugadores[P_BEN].rx_buffer[2]);
                    // ==========================================

                    if (comando == ST_CROUCH) { // Flecha ABAJO
                        menu_opcion++;
                        if (menu_opcion > 4) menu_opcion = 1;
                        actualizar_pantalla_menu = 1;
                    }
                    else if (comando == ST_JUMP) { // Flecha ARRIBA
                        menu_opcion--;
                        if (menu_opcion < 1) menu_opcion = 4;
                        actualizar_pantalla_menu = 1;
                    }
                    else if (comando == ST_SPEC) { // Botón X (Seleccionar)
                if (menu_opcion == 1) { // JUGAR
                    estado_actual = ESTADO_JUEGO;
                    LCD_Clear(0x001F); // Fondo Azul Combate

                    // Iniciar personajes
                    jugadores[P_BEN].pos_x = 30; jugadores[P_BEN].pos_y = 120;
                    jugadores[P_BEN].alien_id = A_HUMAN; jugadores[P_BEN].accion_id = ST_IDLE;
                    jugadores[P_BEN].speed_mod = 1; jugadores[P_BEN].mirando_izq = 0; // Ben mira a la derecha
                    PrepararAccion(P_BEN);

                    jugadores[P_ALBEDO].pos_x = 220; jugadores[P_ALBEDO].pos_y = 120;
                    jugadores[P_ALBEDO].alien_id = A_HUMAN; jugadores[P_ALBEDO].accion_id = ST_IDLE;
                    jugadores[P_ALBEDO].speed_mod = 1; jugadores[P_ALBEDO].mirando_izq = 1; // Albedo mira a la izquierda
                    PrepararAccion(P_ALBEDO);
                }
            }
        }
    }
    else if (estado_actual == ESTADO_JUEGO) {

        // Leer Inputs
        if (jugadores[P_BEN].nuevo_comando) {
            jugadores[P_BEN].nuevo_comando = 0;

            // EJEMPLO FLIP: Si el ESP32 mandara una acción de caminar hacia atrás (debes ajustarlo a tu protocolo)
            // if (jugadores[P_BEN].rx_buffer[1] == DERECHA) jugadores[P_BEN].mirando_izq = 0;
            // if (jugadores[P_BEN].rx_buffer[1] == IZQUIERDA) jugadores[P_BEN].mirando_izq = 1;

            PrepararAccion(P_BEN);
        }
        if (jugadores[P_ALBEDO].nuevo_comando) {
            jugadores[P_ALBEDO].nuevo_comando = 0;
            PrepararAccion(P_ALBEDO);
        }

        // Renderizar Personajes (Desde el RAM Pool)
        DrawSingleAnimation(P_BEN);
        DrawSingleAnimation(P_ALBEDO);

        // Renderizar Proyectiles Desacoplados
        ActualizarProyectiles();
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
  HAL_GPIO_WritePin(GPIOC, LCD_RST_Pin|LCD_D1_Pin, GPIO_PIN_RESET);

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
/* USER CODE BEGIN 4 */
// Callback de Interrupción de UART (Cuando el ESP32 envía los 3 bytes)
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == UART5) { // Jugador 1 (Ben)
        jugadores[P_BEN].alien_id = jugadores[P_BEN].rx_buffer[1];
        jugadores[P_BEN].accion_id = jugadores[P_BEN].rx_buffer[2];
        jugadores[P_BEN].nuevo_comando = 1;
        // Volver a escuchar
        HAL_UART_Receive_IT(&huart5, jugadores[P_BEN].rx_buffer, 3);
    }
    if (huart->Instance == USART3) { // Jugador 2 (Albedo)
        jugadores[P_ALBEDO].alien_id = jugadores[P_ALBEDO].rx_buffer[1];
        jugadores[P_ALBEDO].accion_id = jugadores[P_ALBEDO].rx_buffer[2];
        jugadores[P_ALBEDO].nuevo_comando = 1;
        // Volver a escuchar
        HAL_UART_Receive_IT(&huart3, jugadores[P_ALBEDO].rx_buffer, 3);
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
