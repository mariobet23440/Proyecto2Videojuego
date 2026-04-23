/*
 * game_fsm.c
 *
 *  Created on: 19/04/2026
 *      Author: mario
 */

#include "game_fsm.h"

GameState current_state = STATE_TITLE;
uint8_t menu_option = 0;   // 0 para Nivel 1, 1 para Nivel 2
uint8_t needs_render = 1;  // Bandera para evitar parpadeo

// En game_fsm.c

// Variable para controlar la secuencia de salida
uint8_t exiting_title = 0;
uint16_t exit_timer = 0;
const uint16_t firework_colors[] = {COLOR_RED, COLOR_YELLOW, COLOR_GREEN, COLOR_BLUE, COLOR_WHITE};

uint16_t firework_timer = 0;

void GameStateMachine(uint8_t input) {
    switch(current_state) {

        case STATE_TITLE:
            if (needs_render) {
                LCD_Clear(COLOR_BLACK);
                InitFireworks();       // Limpiar cualquier residuo del pool
                RenderTitleScreen();  // Dibujar los textos estáticos
                needs_render = 0;
                firework_timer = 0;    // Reset del tiempo para la primera explosión
            }

            // --- EL CAMBIO CHILERO ---
            // Reemplazamos la lluvia vertical por explosiones aleatorias
            UpdateAndDrawTitleFireworks();

            // Si presionan fuego, podemos hacer una explosión extra y cambiar de estado
            if (input & KEY_FIRE) {
                CreateExplosion(160, 120); // Explosión de despedida en el centro
                // Pequeño delay opcional o cambio directo
                current_state = STATE_MENU;
                needs_render = 1;
            }
            break;

        case STATE_MENU:
            // ... resto del código
            break;

        // No olvides manejar STATE_GAME y STATE_GAMEOVER para evitar el warning
        default:
            break;
    }
}
// Inicialización del pool de partículas (solo una vez al inicio)
TitleParticle title_particles[MAX_TITLE_PARTICLES];

void InitTitleAnimation(void) {
    for (int i = 0; i < MAX_TITLE_PARTICLES; i++) {
        // Posiciones iniciales aleatorias en el lado derecho de la pantalla
        // Asumiendo ancho de pantalla de 320px
        title_particles[i].x = 220 + (rand() % 90);
        title_particles[i].y = (rand() % 240); // Asumiendo alto de 240px
    }
}

// Función que actualiza y dibuja un frame de la animación
void UpdateAndDrawTitleAnimation(void) {
    for (int i = 0; i < MAX_TITLE_PARTICLES; i++) {
        // 1. Borrar rastro anterior (dibujando color de fondo)
        FillRect(title_particles[i].x, title_particles[i].y, 5, 5, COLOR_BLACK);

        // 2. Actualizar posición (hacerlas caer)
        title_particles[i].y += PARTICLE_SPEED + (rand() % 1);

        // 3. Reiniciar si sale de la pantalla
        if (title_particles[i].y > 240) { // Alto de pantalla
            title_particles[i].y = -5; // Reinicia arriba
            title_particles[i].x = 220 + (rand() % 90); // Nueva X aleatoria a la derecha
        }

        // 4. Dibujar nueva posición
        FillRect(title_particles[i].x, title_particles[i].y, 5, 5, PARTICLE_COLOR);
    }
}

FireworkParticle fw_pool[MAX_FIREWORK_PARTICLES];

// 1. Limpiar el pool al inicio
void InitFireworks(void) {
    for (int i = 0; i < MAX_FIREWORK_PARTICLES; i++) {
        fw_pool[i].active = 0;
    }
}

// 2. Crear una explosión en coordenadas (x, y)
void CreateExplosion(uint16_t x, uint16_t y) {
    uint16_t color = firework_colors[rand() % NUM_FIREWORK_COLORS];

    for (int i = 0; i < MAX_FIREWORK_PARTICLES; i++) {
        fw_pool[i].x = x;
        fw_pool[i].y = y;

        // Asignar velocidad aleatoria en forma de círculo (trigonometría simple)
        // Usamos rand() para el ángulo y la fuerza
        float angle = (rand() % 360) * 3.14159f / 180.0f;
        float speed = (rand() % 5) + 2; // Velocidad entre 2 y 7

        fw_pool[i].vx = cos(angle) * speed;
        fw_pool[i].vy = sin(angle) * speed; // vy negativa sube, positiva baja

        fw_pool[i].color = color;
        fw_pool[i].life = FIREWORK_LIFESPAN;
        fw_pool[i].active = 1;
    }
}


void UpdateAndDrawTitleFireworks(void) {
    // 1. Actualizar y dibujar las partículas que ya existen
    UpdateAndDrawFireworks();

    // 2. Generar una nueva explosión aleatoria cada N frames
    // A 30fps, cada 45 frames es aproximadamente cada 1.5 segundos
    firework_timer++;
    if (firework_timer >= 45) {
        uint16_t rand_x = 40 + (rand() % 240); // Evitamos los bordes pegados
        uint16_t rand_y = 40 + (rand() % 100); // Que exploten en la mitad superior

        CreateExplosion(rand_x, rand_y);
        firework_timer = 0; // Reiniciar contador
    }
}

void RenderTitleScreen(void) {
    // Texto estático: Solo se dibuja una vez al entrar al estado
    LCD_Clear(COLOR_BLACK);

    // Tu efecto de texto con sombra (Rojo sobre Azul) se ve genial
    LCD_Print_Animated("BLOQUES CON", 20, 80, 2, COLOR_RED, COLOR_BLACK);
    LCD_Print_Animated("PISTOLAS", 20, 110, 2, COLOR_RED, COLOR_BLACK);
    LCD_Print_Animated("BLOQUES CON", 19, 81, 2, COLOR_BLUE, COLOR_BLACK);
    LCD_Print_Animated("PISTOLAS", 19, 111, 2, COLOR_BLUE, COLOR_BLACK);

    LCD_Print_Animated("Presione Fuego para iniciar", 20, 200, 1, COLOR_WHITE, COLOR_BLACK);
}

void RenderMenuScreen(uint8_t option) {
    LCD_Clear(COLOR_BLACK);
    LCD_Print("SELECCIONE NIVEL", 30, 40, 2, COLOR_YELLOW, COLOR_BLACK);

    // Opción 1
    uint16_t color1 = (option == 0) ? COLOR_GREEN : COLOR_WHITE;
    LCD_Print("NIVEL 1: LA CIUDAD", 40, 100, 1, color1, COLOR_BLACK);
    if(option == 0) FillRect(20, 100, 10, 10, COLOR_GREEN); // Cursor

    // Opción 2
    uint16_t color2 = (option == 1) ? COLOR_GREEN : COLOR_WHITE;
    LCD_Print("NIVEL 2: EL VOLCAN", 40, 130, 1, color2, COLOR_BLACK);
    if(option == 1) FillRect(20, 130, 10, 10, COLOR_GREEN); // Cursor
}
