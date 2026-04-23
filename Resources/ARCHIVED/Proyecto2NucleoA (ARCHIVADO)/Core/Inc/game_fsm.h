/*
 * game_fsm.c
 *
 *  Created on: 19/04/2026
 *      Author: mario
 */

#ifndef INC_GAME_FSM_C_
#define INC_GAME_FSM_C_

#include "ili9341.h"
#include "game_engine.h"
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#define KEY_UP	     1
#define KEY_DOWN	 2
#define KEY_LEFT     4
#define KEY_RIGHT    8
#define KEY_FIRE	 16

// Definiciones para la animación de fondo
#define MAX_TITLE_PARTICLES 50  // Número de balas animadas simultáneamente
#define PARTICLE_SPEED 4         // Velocidad de caída
#define PARTICLE_COLOR COLOR_YELLOW // Color de las balas


// Definiciones para Fuegos Artificiales
#define MAX_FIREWORK_PARTICLES 30 // Chispas por explosión
#define FIREWORK_GRAVITY 0.2f     // Qué tan rápido caen las chispas
#define FIREWORK_LIFESPAN 20      // Cuántos frames dura la chispa

// Colores para las chispas (puedes añadir más)

#define NUM_FIREWORK_COLORS 5

// Estructura de una chispa
typedef struct {
    float x, y;
    float vx, vy; // Velocidad horizontal y vertical
    uint16_t color;
    uint8_t life;  // Tiempo de vida restante
    uint8_t active;
} FireworkParticle;

// Pool de partículas
extern FireworkParticle fw_pool[MAX_FIREWORK_PARTICLES];

// Estructura simple para una partícula de animación
typedef struct {
    float x, y;
} TitleParticle;


typedef enum {
    STATE_TITLE,
    STATE_MENU,
    STATE_GAME,
    STATE_GAMEOVER
} GameState;

extern GameState current_state;
extern uint8_t menu_option;   // 0 para Nivel 1, 1 para Nivel 2
extern uint8_t needs_render;  // Bandera para evitar parpadeo

// Declaración del pool (extern para usarlo en la FSM)
extern TitleParticle title_particles[MAX_TITLE_PARTICLES];
extern const uint16_t firework_colors[];
extern uint16_t firework_timer;

void GameStateMachine(uint8_t input);
void RenderTitleScreen(void);
void RenderMenuScreen(uint8_t option);
void InitTitleAnimation(void);
void UpdateAndDrawTitleAnimation(void);
void InitFireworks(void);
void CreateExplosion(uint16_t x, uint16_t y);
void UpdateAndDrawTitleFireworks(void);
void UpdateAndDrawFireworks(void);

#endif /* INC_GAME_FSM_C_ */
