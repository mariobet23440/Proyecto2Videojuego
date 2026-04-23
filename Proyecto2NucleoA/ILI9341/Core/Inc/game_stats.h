/*
 * game_stats.h
 *
 *  Created on: 21 abr 2026
 *      Author: Admin
 */

#ifndef GAME_STATS_H
#define GAME_STATS_H

#include <stdint.h>
#include "ili9341.h"

// IDs de Jugadores
#define P_BEN    0
#define P_ALBEDO 1

// Definiciones de Aliens
#define A_HUMAN  0
#define A_FUEGO  1
#define A_DIAM   2
#define A_4BRAZ  3
#define A_XLR8   4

// Estados de Juego
typedef enum {
    ESTADO_MENU,
    ESTADO_SELECTOR, // Nuevo: Selector de nivel
    ESTADO_JUEGO,
    ESTADO_VICTORIA
} GameState;

typedef enum {
    LVL_BASIC = 0,
    LVL_DIAGONAL,
    LVL_ARENA
} LevelID;

typedef struct {
    int x;
    int y;
    int w;
} Plataforma;

typedef struct {
    int vida;
    int ulti_charge;    // 0 a 100
    int damage_mult;
    uint32_t inicio_transformacion;
    int stamina;
} CombatStats;

// Movemos JugadorState aquí para que game_stats.c pueda usarlo
typedef struct {
    int alien_id;
    int accion_id;
    int vy;

    // Búferes del Control (Para que el ESP32 no interrumpa animaciones críticas)
    int rx_alien;
    int rx_accion;

    // --- NUEVAS VARIABLES DE CONTROL MAESTRO Y CASTIGO ---
    int prev_alien_id;         // Saber en qué alien estábamos para la destransformación
    uint8_t en_castigo;        // 1 si está en los 6 segundos de recarga
    uint32_t tiempo_castigo;   // Reloj para el castigo
    int alien_forzado_previo;  // Evita que el ESP32 vuelva a transformarlo automáticamente

    int pos_x, pos_y;
    int prev_x, prev_y;
    int speed_mod;

    // Físicas y Gravedad
    int jump_index;
    int en_suelo;
    int suelo_y;

    // Variables para Espejo y Boomerang
    uint8_t mirando_izq; // 0 = Derecha, 1 = Izquierda (FLIP)
    int anim_dir;        // 1 = Adelante, -1 = Atrás (Boomerang)

    char path_archivo[40];
    int frame_actual;
    int total_frames;
    int w, h;
    uint32_t ultimo_tick;

    uint8_t en_ram; // NUEVO: 1 = Está en RAM, 0 = Leer directo de SD

    uint32_t inicio_transformacion; // Cooldown 20s

    uint8_t nuevo_comando;
    uint8_t rx_buffer[3];
    CombatStats stats; // <--- ¡AÑADE ESTO AL FINAL!
} JugadorState;

// Variables Globales Externas
extern Plataforma niveles[3];
extern GameState estado_actual;
extern LevelID nivel_actual;

// --- Prototipos de Funciones Públicas ---
void CargarDiseñoNivel(LevelID id);
void ConfigurarDañoAlien(int *damage_mult, int alien_id);
void AplicarColisionesPlataformas(JugadorState *j);
void DibujarHUD(JugadorState *p1, JugadorState *p2, uint32_t t_restante);
void MostrarPantallaVictoria(int ganador);
int CheckCollisionAABB(int x1, int y1, int w1, int h1, int x2, int y2, int w2, int h2);
void DibujarPlataformas(uint16_t color_plataforma, uint16_t color_suelo);

#endif
