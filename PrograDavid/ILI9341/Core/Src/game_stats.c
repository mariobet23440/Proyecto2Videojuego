/*
 * game_stats.c
 *
 *  Created on: 21 abr 2026
 *      Author: Admin
 */


#include "game_stats.h"
#include "ili9341.h"
#include <stdio.h>

Plataforma niveles[3];
GameState estado_actual = ESTADO_MENU;
LevelID nivel_actual = LVL_BASIC;

// -------------------------------------------------------------------
// 1. SELECTOR DE NIVELES (Configuración de Plataformas)
// -------------------------------------------------------------------
void CargarDiseñoNivel(LevelID id) {
    switch(id) {
        case LVL_BASIC:
            niveles[0] = (Plataforma){40, 140, 70};
            niveles[1] = (Plataforma){210, 140, 70};
            niveles[2] = (Plataforma){-10, -10, 0};
            break;
        case LVL_DIAGONAL:
            niveles[0] = (Plataforma){30, 160, 60};
            niveles[1] = (Plataforma){130, 110, 60};
            niveles[2] = (Plataforma){230, 160, 60};
            break;
        case LVL_ARENA:
            niveles[0] = (Plataforma){80, 100, 160};
            niveles[1] = (Plataforma){-10, -10, 0};
            niveles[2] = (Plataforma){-10, -10, 0};
            break;
    }
}

// -------------------------------------------------------------------
// 2. SISTEMA DE DAÑO (Ben 10 - Fuego 12, 4Braz 18, etc.)
// -------------------------------------------------------------------
void ConfigurarDañoAlien(int *damage_mult, int alien_id) {
    switch(alien_id) {
        case A_4BRAZ: *damage_mult = 18; break;
        case A_FUEGO: *damage_mult = 12; break;
        case A_DIAM:  *damage_mult = 10; break;
        case A_XLR8:  *damage_mult = 6;  break;
        default:      *damage_mult = 3;  break;
    }
}

// -------------------------------------------------------------------
// 3. COLISIONES AABB (La función que faltaba y causaba error)
// -------------------------------------------------------------------
int CheckCollisionAABB(int x1, int y1, int w1, int h1, int x2, int y2, int w2, int h2) {
    if (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2) {
        return 1;
    }
    return 0;
}

// -------------------------------------------------------------------
// 4. FÍSICAS DE PLATAFORMAS ( FIX 1: Traspaso desde abajo )
// -------------------------------------------------------------------
void AplicarColisionesPlataformas(JugadorState *j) {
    // Solo aplicar colisión si el personaje está CAYENDO
    if (j->vy >= 0) {
        for(int p = 0; p < 3; p++) {
            if (niveles[p].w <= 0) continue;

            // Verificar si el personaje está alineado horizontalmente con la plataforma
            if (j->pos_x + j->w > niveles[p].x && j->pos_x < niveles[p].x + niveles[p].w) {

                int pies_actuales = j->pos_y + j->h;
                int pies_anteriores = j->prev_y + j->h;

                // LÓGICA CRÍTICA: Solo chocamos si en el frame anterior
                // nuestros pies estaban por ENCIMA del borde de la plataforma.
                if (pies_anteriores <= niveles[p].y + 5 && pies_actuales >= niveles[p].y) {
                    j->pos_y = niveles[p].y - j->h;
                    j->vy = 0;
                    j->jump_index = 0; // Resetear salto
                    j->en_suelo = 1;
                    return; // Terminamos de revisar colisiones
                }
            }
        }
        // Si no chocó con ninguna plataforma mientras caía
        j->en_suelo = 0;
    }
}

// -------------------------------------------------------------------
// 5. HUD (Barras de Vida, Estamina y Reloj)
// -------------------------------------------------------------------
void DibujarHUD(JugadorState *p1, JugadorState *p2, uint32_t t_restante) {
    char str[10];

    // --- BARRAS JUGADOR 1 (BEN) ---
    // Fondo de barras
    LCD_Fill(10, 10, 100, 8, 0x0000); // Fondo Vida
    LCD_Fill(10, 20, 100, 4, 0x0000); // Fondo Estamina (Omnitrix)

    // Rellenos P1
    if(p1->stats.vida > 0) LCD_Fill(10, 10, p1->stats.vida, 8, 0x07E0); // Vida Verde
    if(p1->stats.stamina > 0) LCD_Fill(10, 20, p1->stats.stamina, 4, 0x07FF); // Estamina Cyan


    // --- BARRAS JUGADOR 2 (ALBEDO) ---
    // Fondo de barras (Se dibujan de derecha a izquierda)
    LCD_Fill(210, 10, 100, 8, 0x0000); // Fondo Vida
    LCD_Fill(210, 20, 100, 4, 0x0000); // Fondo Estamina

    // Rellenos P2
    if(p2->stats.vida > 0) LCD_Fill(210 + (100 - p2->stats.vida), 10, p2->stats.vida, 8, 0xF800); // Vida Roja
    if(p2->stats.stamina > 0) LCD_Fill(210 + (100 - p2->stats.stamina), 20, p2->stats.stamina, 4, 0x07FF); // Estamina Cyan

    // --- RELOJ CENTRAL ---
    sprintf(str, "%02lu", t_restante);
    LCD_Print(str, 145, 8, 2, 0xFFFF, 0x0000);
}


// -------------------------------------------------------------------
// 6. PANTALLA DE VICTORIA
// -------------------------------------------------------------------
void MostrarPantallaVictoria(int ganador) {
    LCD_Clear(0x0000);
    if (ganador == P_BEN) {
        LCD_Print("VICTORIA: BEN 10", 50, 100, 2, 0x07E0, 0x0000);
    } else {
        LCD_Print("VICTORIA: ALBEDO", 50, 100, 2, 0xF800, 0x0000);
    }
    LCD_Print("Presione START", 100, 160, 1, 0xFFFF, 0x0000);
}

// -------------------------------------------------------------------
// 7. DIBUJAR PLATAFORMAS EN PANTALLA
// -------------------------------------------------------------------
void DibujarPlataformas(uint16_t color_plataforma, uint16_t color_suelo) {
    // Dibujar plataformas flotantes
    for(int i = 0; i < 3; i++) {
        if(niveles[i].w > 0) {
            LCD_Fill(niveles[i].x, niveles[i].y, niveles[i].w, 8, color_plataforma);
        }
    }
    // Dibujar el suelo base
    LCD_Fill(0, 192, 320, 48, color_suelo);
}

