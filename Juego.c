#include "consola.h"
#include <stdio.h>
#include <stdlib.h>

void consola_limpiar_simple(void){
//Se ejecutan 40 saltos de linea para ocultar el frame previo
for (int i = 0; i < 5; i++){
putchar('\n');
}
system("cls");
}

#ifndef CONSOLA_H
#define CONSOLA_H

//Definimos las funciones para limpieza de pantalla

void consola_limpiar_simple();

#endif

#include "entrada.h"
#include <conio.h>

char entrada_leer_tecla(void)
{
int tecla = _getch();

if (tecla == 0 || tecla == 224)
{
    (void)_getch();
    return '\0';
}

return (char)tecla;
}

#ifndef ENTRADA_H
#define ENTRADA_H

//Funcion para leer comando de 1 caracter desde teclado

char entrada_leer_tecla(void);

#endif // ENTRADA_H

#include "juego.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

// ---------------------------------------------------------------------------
// Mapa base fijo
// ---------------------------------------------------------------------------
static const char *MAPA_FIJO[ALTO] = {
"###################",
"# ### # ### ## ###",
"# #",
"# # # # # # #",
"# # ##### # # #",
"# # ### #",
"# ### # ### # #",
"# #",
"# ##### ##### #",
"###################"};

// ---------------------------------------------------------------------------
// Consultas basicas
// ---------------------------------------------------------------------------
int juego_es_pared(const Juego *j, int x, int y)
{
if (x < 0 || x >= ANCHO || y < 0 || y >= ALTO)
return 1;
return (j->mapa[y][x] == '#');
}

int juego_posicion_ocupada(const Juego *j, int x, int y)
{
if (x == j->jugador_x && y == j->jugador_y)
return 1;
if (j->trofeo_activo && x == j->meta_x && y == j->meta_y)
return 1;
for (int i = 0; i < MAX_ENEMIGOS; i++)
{
if (j->enemigos[i].activo && x == j->enemigos[i].x && y == j->enemigos[i].y)
return 1;
}
return 0;
}

// ---------------------------------------------------------------------------
// Trofeos
// ---------------------------------------------------------------------------
void juego_agregar_trofeo(Juego *j, int x, int y)
{
if (juego_es_pared(j, x, y) || (x == j->jugador_x && y == j->jugador_y))
{
j->trofeo_activo = 0;
strcpy(j->mensaje, "No se pudo colocar el trofeo, posicion invalida.");
return;
}
j->meta_x = x;
j->meta_y = y;
j->trofeo_activo = 1;
strcpy(j->mensaje, "Trofeo colocado en el mapa.");
}

void juego_agregar_trofeo_aleatorio(Juego *j)
{
int x, y;
int intentos = 0;
const int max_intentos = 100;

do
{
    x = rand() % (ANCHO - 2) + 1;
    y = rand() % (ALTO - 2) + 1;
    intentos++;
} while (intentos < max_intentos &&
         (juego_es_pared(j, x, y) || juego_posicion_ocupada(j, x, y)));

if (intentos >= max_intentos)
{
    j->trofeo_activo = 0;
    strcpy(j->mensaje, "No se pudo colocar el trofeo.");
    return;
}

j->meta_x = x;
j->meta_y = y;
j->trofeo_activo = 1;
}

// ---------------------------------------------------------------------------
// Enemigos
// ---------------------------------------------------------------------------
int juego_agregar_enemigo_aleatorio(Juego *j)
{
// Buscar slot libre
int slot = -1;
for (int i = 0; i < MAX_ENEMIGOS; i++)
{
if (!j->enemigos[i].activo)
{
slot = i;
break;
}
}
if (slot == -1)
return 0; // Ya hay MAX_ENEMIGOS activos

int x, y;
int intentos = 0;
const int max_intentos = 200;

do
{
    x = rand() % (ANCHO - 2) + 1;
    y = rand() % (ALTO - 2) + 1;
    intentos++;
} while (intentos < max_intentos &&
         (juego_es_pared(j, x, y) || juego_posicion_ocupada(j, x, y)));

if (intentos >= max_intentos)
{
    strcpy(j->mensaje, "No se pudo colocar al enemigo.");
    return 0;
}

j->enemigos[slot].x = x;
j->enemigos[slot].y = y;
j->enemigos[slot].activo = 1;
j->num_enemigos++;
return 1;
}

// Gestiona colision de UN enemigo contra el jugador.
// Devuelve 1 si hubo colision, 0 si no.
static int resolver_colision_enemigo(Juego *j, int idx)
{
Enemigo *e = &j->enemigos[idx];
if (!e->activo)
return 0;
if (e->x != j->jugador_x || e->y != j->jugador_y)
return 0;

// Hay colision
j->vidas--;

// Descontar un trofeo capturado (minimo 0)
if (j->trofeos_capturados > 0)
    j->trofeos_capturados--;

// Ajustar el contador parcial hacia la proxima vida
if (j->trofeos_proximo_vida > 0)
    j->trofeos_proximo_vida--;

if (j->vidas <= 0)
{
    j->vidas = 0;
    j->estado = ESTADO_DERROTA;
    j->partida_activa = 0;
    strcpy(j->mensaje, "Sin vidas. Fin del juego.");
}
else
{
    // Regresar jugador a posicion inicial
    j->jugador_x = j->jugador_inicio_x;
    j->jugador_y = j->jugador_inicio_y;
    snprintf(j->mensaje, sizeof(j->mensaje),
             "Te atraparon! Vidas restantes: %d | Trofeos: %d",
             j->vidas, j->trofeos_capturados);
}
return 1;
}

void juego_mover_enemigos(Juego *j)
{
if (j->estado != ESTADO_JUGANDO)
return;

int dirs[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};

for (int i = 0; i < MAX_ENEMIGOS; i++)
{
    if (!j->enemigos[i].activo)
        continue;

    int movido = 0;
    int intentos = 0;
    while (!movido && intentos < 10)
    {
        int d = rand() % 4;
        int nx = j->enemigos[i].x + dirs[d][0];
        int ny = j->enemigos[i].y + dirs[d][1];

        if (juego_es_pared(j, nx, ny)) { intentos++; continue; }
        if (j->trofeo_activo && nx == j->meta_x && ny == j->meta_y) { intentos++; continue; }

        // No solaparse con otro enemigo
        int choca = 0;
        for (int k = 0; k < MAX_ENEMIGOS; k++)
        {
            if (k != i && j->enemigos[k].activo &&
                j->enemigos[k].x == nx && j->enemigos[k].y == ny)
            { choca = 1; break; }
        }
        if (choca) { intentos++; continue; }

        j->enemigos[i].x = nx;
        j->enemigos[i].y = ny;
        movido = 1;
    }

    // Revisar colision con el jugador tras mover
    if (resolver_colision_enemigo(j, i))
    {
        if (j->estado == ESTADO_DERROTA)
            return;
    }
}
}

// Tick automatico: se llama cada ciclo del bucle principal
void juego_tick(Juego *j)
{
if (j->estado != ESTADO_JUGANDO)
return;

j->tick++;
if (j->tick >= TICKS_MOVIMIENTO_ENEMIGO)
{
    j->tick = 0;
    juego_mover_enemigos(j);
}
}

// ---------------------------------------------------------------------------
// Movimiento del jugador
// ---------------------------------------------------------------------------
void juego_intentar_mover(Juego *j, int dx, int dy)
{
int nx = j->jugador_x + dx;
int ny = j->jugador_y + dy;

if (juego_es_pared(j, nx, ny))
{
    j->choques++;
    strcpy(j->mensaje, "Has chocado contra una pared.");
    return;
}

j->jugador_x = nx;
j->jugador_y = ny;
j->pasos++;

// Revisar colision con cualquier enemigo
for (int i = 0; i < MAX_ENEMIGOS; i++)
{
    if (resolver_colision_enemigo(j, i))
    {
        if (j->estado == ESTADO_DERROTA)
            return;
        return; // Fue colision con vida restante, jugador regresado
    }
}

// Revisar si capturo el trofeo
if (j->trofeo_activo && j->jugador_x == j->meta_x && j->jugador_y == j->meta_y)
{
    j->trofeos_capturados++;
    j->trofeos_proximo_vida++;

    if (j->trofeos_proximo_vida >= TROFEOS_POR_VIDA)
    {
        j->trofeos_proximo_vida = 0;
        j->vidas++;
        snprintf(j->mensaje, sizeof(j->mensaje),
                 "Trofeo capturado. +1 vida! Vidas: %d | Total: %d/%d",
                 j->vidas, j->trofeos_capturados, TROFEOS_PARA_GANAR);
    }
    else
    {
        snprintf(j->mensaje, sizeof(j->mensaje),
                 "Trofeo! %d/%d. Bonus vida en %d trofeo(s) mas.",
                 j->trofeos_capturados, TROFEOS_PARA_GANAR,
                 TROFEOS_POR_VIDA - j->trofeos_proximo_vida);
    }

    if (j->trofeos_capturados >= TROFEOS_PARA_GANAR)
    {
        j->trofeo_activo = 0;
        j->estado = ESTADO_VICTORIA;
        j->partida_activa = 0;
        strcpy(j->mensaje, "GANASTE! Capturaste 20 trofeos.");
    }
    else
    {
        juego_agregar_trofeo_aleatorio(j);
    }
}
else
{
    strcpy(j->mensaje, "Movimiento realizado.");
}

// Mover enemigos al moverse el jugador
if (j->estado == ESTADO_JUGANDO)
    juego_mover_enemigos(j);
}

// ---------------------------------------------------------------------------
// Inicializacion y reinicio
// ---------------------------------------------------------------------------
void juego_reiniciar_partida(Juego *j)
{
for (int y = 0; y < ALTO; y++)
{
strncpy(j->mapa[y], MAPA_FIJO[y], ANCHO);
j->mapa[y][ANCHO] = '\0';
}

j->jugador_x = 1;
j->jugador_y = 1;

if (juego_es_pared(j, j->jugador_x, j->jugador_y))
{
    for (int y = 1; y < ALTO - 1; y++)
        for (int x = 1; x < ANCHO - 1; x++)
            if (!juego_es_pared(j, x, y))
            {
                j->jugador_x = x;
                j->jugador_y = y;
                goto posicion_encontrada;
            }
}
posicion_encontrada:

j->jugador_inicio_x     = j->jugador_x;
j->jugador_inicio_y     = j->jugador_y;
j->pasos                = 0;
j->choques              = 0;
j->vidas                = VIDAS_INICIALES;
j->partida_activa       = 1;
j->ultima_tecla         = '-';
j->trofeos_capturados   = 0;
j->trofeos_proximo_vida = 0;
j->tick                 = 0;
j->num_enemigos         = 0;

for (int i = 0; i < MAX_ENEMIGOS; i++)
    j->enemigos[i].activo = 0;

strcpy(j->mensaje, "Partida iniciada. Captura 20 trofeos para ganar.");

juego_agregar_trofeo_aleatorio(j);
juego_agregar_enemigo_aleatorio(j);
juego_agregar_enemigo_aleatorio(j);
}

void juego_inicializar(Juego *j)
{
srand((unsigned int)time(NULL));
juego_reiniciar_partida(j);
j->estado = ESTADO_MENU;
j->partida_activa = 0;
strcpy(j->mensaje, "Bienvenido al laberinto.");
}

#ifndef JUEGO_H
#define JUEGO_H

// Dimensiones fijas del mapa
#define ALTO 10
#define ANCHO 20

// Reglas de juego
#define TROFEOS_PARA_GANAR 20
#define VIDAS_INICIALES 3
#define TROFEOS_POR_VIDA 5 // Cada 5 trofeos acumulados se otorga una vida extra
#define MAX_ENEMIGOS 4 // Cantidad máxima de enemigos simultáneos

// Intervalo de movimiento automático del enemigo (en "ticks" del bucle principal)
#define TICKS_MOVIMIENTO_ENEMIGO 8

// Enumeración de estados del programa
typedef enum {
ESTADO_MENU,
ESTADO_JUGANDO,
ESTADO_PAUSA,
ESTADO_CONFIRMAR_MENU,
ESTADO_INSTRUCCIONES,
ESTADO_SALIR,
ESTADO_VICTORIA,
ESTADO_DERROTA
} EstadoJuego;

// Estructura para un enemigo individual
typedef struct {
int x;
int y;
int activo;
} Enemigo;

// Estructura principal del juego
typedef struct {
char mapa[ALTO][ANCHO + 1]; // +1 para el carácter nulo
int jugador_x;
int jugador_y;
int jugador_inicio_x; // Posición inicial para reaparecer tras colisión
int jugador_inicio_y;
int pasos;
int choques;
int vidas;
int partida_activa;
char ultima_tecla;
char mensaje[128];
int meta_x;
int meta_y;
int trofeo_activo;
int trofeos_capturados;
int trofeos_proximo_vida; // Contador parcial para la siguiente vida extra
Enemigo enemigos[MAX_ENEMIGOS];
int num_enemigos; // Cuántos enemigos hay actualmente activos
int tick; // Contador de ciclos para movimiento automático
EstadoJuego estado;
} Juego;

// Inicialización
void juego_inicializar(Juego *j);
void juego_reiniciar_partida(Juego *j);

// Movimiento del jugador
void juego_intentar_mover(Juego *j, int dx, int dy);

// Consultas de mapa
int juego_es_pared(const Juego *j, int x, int y);
int juego_posicion_ocupada(const Juego *j, int x, int y);

// Trofeos
void juego_agregar_trofeo(Juego *j, int x, int y);
void juego_agregar_trofeo_aleatorio(Juego *j);

// Enemigos
int juego_agregar_enemigo_aleatorio(Juego *j);
void juego_mover_enemigos(Juego *j); // Mueve TODOS los enemigos
void juego_tick(Juego *j); // Llamar cada ciclo; mueve enemigos automáticamente

#endif // JUEGO_H

#include "juego.h"
#include "render.h"
#include "entrada.h"
#include "consola.h"
#include <string.h>
#include <conio.h> // _kbhit, _getch
#include <windows.h> // Sleep

// ---------------------------------------------------------------------------
// Registro de tecla (solo imprimibles)
// ---------------------------------------------------------------------------
static void registrar_tecla(Juego *j, char tecla)
{
if (tecla >= 32 && tecla <= 126)
j->ultima_tecla = tecla;
else
j->ultima_tecla = '?';
}

// ---------------------------------------------------------------------------
// Convierte tecla WASD en vector de desplazamiento
// ---------------------------------------------------------------------------
static int tecla_a_vector(char tecla, int *dx, int *dy)
{
*dx = 0; *dy = 0;
if (tecla == 'w' || tecla == 'W') { *dy = -1; return 1; }
else if (tecla == 's' || tecla == 'S') { *dy = 1; return 1; }
else if (tecla == 'a' || tecla == 'A') { *dx = -1; return 1; }
else if (tecla == 'd' || tecla == 'D') { *dx = 1; return 1; }
return 0;
}

// ---------------------------------------------------------------------------
// Manejadores de cada estado
// ---------------------------------------------------------------------------
static void manejar_menu(Juego *j, char tecla)
{
registrar_tecla(j, tecla);
if (tecla == '1')
{
juego_reiniciar_partida(j);
j->estado = ESTADO_JUGANDO;
}
else if (tecla == '2')
{
j->estado = ESTADO_INSTRUCCIONES;
strcpy(j->mensaje, "Consulta los controles antes de jugar.");
}
else if (tecla == '3')
{
strcpy(j->mensaje, "Saliendo del juego.");
j->estado = ESTADO_SALIR;
}
else
strcpy(j->mensaje, "Comando no valido.");
}

static void manejar_pausa(Juego *j, char tecla)
{
registrar_tecla(j, tecla);
if (tecla == 'p' || tecla == 'P')
{
strcpy(j->mensaje, "Partida reanudada.");
j->estado = ESTADO_JUGANDO;
}
else if (tecla == 'm' || tecla == 'M')
{
strcpy(j->mensaje, "Confirma si deseas volver al menu principal.");
j->estado = ESTADO_CONFIRMAR_MENU;
}
else
strcpy(j->mensaje, "Comando no valido.");
}

static void manejar_confirmar_menu(Juego *j, char tecla)
{
registrar_tecla(j, tecla);
if (tecla == 's' || tecla == 'S')
{
j->partida_activa = 0;
strcpy(j->mensaje, "Regresaste al menu principal.");
j->estado = ESTADO_MENU;
}
else if (tecla == 'n' || tecla == 'N')
{
strcpy(j->mensaje, "Se conservo el avance actual.");
j->estado = ESTADO_PAUSA;
}
else
strcpy(j->mensaje, "Comando no valido.");
}

static void manejar_instrucciones(Juego *j, char tecla)
{
registrar_tecla(j, tecla);
if (tecla == 'b' || tecla == 'B')
{
strcpy(j->mensaje, "Volviste al menu principal.");
j->estado = ESTADO_MENU;
}
else
strcpy(j->mensaje, "Comando no valido. Presiona B para volver.");
}

static void manejar_jugando(Juego *j, char tecla)
{
registrar_tecla(j, tecla);

if (tecla == 'p' || tecla == 'P')
{
    strcpy(j->mensaje, "Partida pausada.");
    j->estado = ESTADO_PAUSA;
    return;
}
if (tecla == 'q' || tecla == 'Q')
{
    strcpy(j->mensaje, "Saliendo del juego.");
    j->estado = ESTADO_SALIR;
    return;
}

int dx, dy;
if (tecla_a_vector(tecla, &dx, &dy))
    juego_intentar_mover(j, dx, dy);
else
    strcpy(j->mensaje, "Usa WASD para moverte, P pausar, Q salir.");
}

static void manejar_victoria(Juego *j, char tecla)
{
registrar_tecla(j, tecla);
if (tecla == 'r' || tecla == 'R')
{
juego_reiniciar_partida(j);
j->estado = ESTADO_JUGANDO;
}
else if (tecla == 'm' || tecla == 'M')
{
j->partida_activa = 0;
j->estado = ESTADO_MENU;
strcpy(j->mensaje, "Regresaste al menu principal.");
}
else if (tecla == 'q' || tecla == 'Q')
{
j->estado = ESTADO_SALIR;
}
else
strcpy(j->mensaje, "Presiona R reiniciar, M menu o Q salir.");
}

static void manejar_derrota(Juego *j, char tecla)
{
registrar_tecla(j, tecla);
if (tecla == 'r' || tecla == 'R')
{
juego_reiniciar_partida(j);
j->estado = ESTADO_JUGANDO;
}
else if (tecla == 'm' || tecla == 'M')
{
j->partida_activa = 0;
j->estado = ESTADO_MENU;
strcpy(j->mensaje, "Regresaste al menu principal.");
}
else if (tecla == 'q' || tecla == 'Q')
{
j->estado = ESTADO_SALIR;
}
else
strcpy(j->mensaje, "Presiona R reiniciar, M menu o Q salir.");
}

// ---------------------------------------------------------------------------
// Main: bucle con movimiento automatico de enemigos
// Logica:
// - Cada INTERVALO_MS milisegundos se llama juego_tick().
// - Si el jugador presiona una tecla ANTES de ese intervalo, se procesa
// inmediatamente y se reinicia el contador del tick.
// ---------------------------------------------------------------------------
#define INTERVALO_MS 300 // ms entre ticks automaticos de enemigos

int main(void)
{
Juego juego;
juego_inicializar(&juego);

DWORD ultimo_tick = GetTickCount();

while (juego.estado != ESTADO_SALIR)
{
    // --- Render del frame actual ---
    switch (juego.estado)
    {
    case ESTADO_MENU:           render_menu(&juego);           break;
    case ESTADO_JUGANDO:        render_juego(&juego);          break;
    case ESTADO_PAUSA:          render_pausa(&juego);          break;
    case ESTADO_CONFIRMAR_MENU: render_confirmar_menu(&juego); break;
    case ESTADO_INSTRUCCIONES:  render_instrucciones(&juego);  break;
    case ESTADO_VICTORIA:       render_victoria(&juego);       break;
    case ESTADO_DERROTA:        render_derrota(&juego);        break;
    default: break;
    }

    // --- Esperar entrada con timeout para movimiento automatico ---
    if (juego.estado == ESTADO_JUGANDO)
    {
        // Bucle de espera no bloqueante
        char tecla = 0;
        int tecla_recibida = 0;

        while (!tecla_recibida)
        {
            DWORD ahora = GetTickCount();
            DWORD transcurrido = ahora - ultimo_tick;

            if (transcurrido >= INTERVALO_MS)
            {
                // Tiempo agotado: mover enemigos automaticamente
                ultimo_tick = ahora;
                juego_mover_enemigos(&juego);

                // Si el movimiento automatico termino la partida, salir del bucle interno
                if (juego.estado != ESTADO_JUGANDO)
                {
                    tecla_recibida = 1;
                    break;
                }

                // Redibujar tras el movimiento automatico
                render_juego(&juego);
            }

            if (_kbhit())
            {
                int raw = _getch();
                if (raw == 0 || raw == 224)
                {
                    _getch(); // Descartar segunda parte de teclas especiales
                    tecla = '\0';
                }
                else
                {
                    tecla = (char)raw;
                }
                ultimo_tick = GetTickCount(); // Reiniciar contador tras tecla
                tecla_recibida = 1;
            }
            else
            {
                Sleep(20); // Ceder CPU brevemente
            }
        }

        if (tecla != 0 && juego.estado == ESTADO_JUGANDO)
            manejar_jugando(&juego, tecla);
    }
    else
    {
        // Fuera del juego: lectura bloqueante normal
        char tecla = entrada_leer_tecla();
        switch (juego.estado)
        {
        case ESTADO_MENU:           manejar_menu(&juego, tecla);           break;
        case ESTADO_PAUSA:          manejar_pausa(&juego, tecla);          break;
        case ESTADO_CONFIRMAR_MENU: manejar_confirmar_menu(&juego, tecla); break;
        case ESTADO_INSTRUCCIONES:  manejar_instrucciones(&juego, tecla);  break;
        case ESTADO_VICTORIA:       manejar_victoria(&juego, tecla);       break;
        case ESTADO_DERROTA:        manejar_derrota(&juego, tecla);        break;
        default: break;
        }
    }
}

return 0;
}

#include "render.h"
#include "consola.h"
#include <stdio.h>
#define nombre_juego "Laberinto del CUH"

void render_menu(const Juego *j)
{
consola_limpiar_simple();
printf("=== %s ===\n", nombre_juego);
printf("=== MENU PRINCIPAL ===\n");
printf("1. Jugar\n");
printf("2. Ver instrucciones\n");
printf("3. Salir\n");
printf("\nEstado: %s\n", j->mensaje);
printf("Seleccione una opcion: ");
}

void render_pausa(const Juego *j)
{
consola_limpiar_simple();
printf("=== JUEGO PAUSADO ===\n");
printf("P. Continuar\n");
printf("M. Volver al menu principal\n");
printf("\nEstado: %s\n", j->mensaje);
printf("Seleccione una opcion: ");
}

void render_confirmar_menu(const Juego *j)
{
consola_limpiar_simple();
printf("=== CONFIRMAR SALIDA AL MENU ===\n");
printf("Se perdera el avance actual de la partida.\n");
printf("S. Confirmar y volver al menu\n");
printf("N. Cancelar y seguir en pausa\n");
printf("\nEstado: %s\n", j->mensaje);
printf("Seleccione una opcion: ");
}

void render_instrucciones(const Juego *j)
{
consola_limpiar_simple();
printf("=== INSTRUCCIONES ===\n");
printf("Objetivo : captura 20 trofeos ($) en el laberinto para ganar.\n");
printf("Jugador : @ Enemigos: X (hasta %d simultaneos)\n", MAX_ENEMIGOS);
printf("Movimiento: W arriba, A izquierda, S abajo, D derecha.\n");
printf("P: pausar partida. Q: salir del juego.\n");
printf("\nReglas especiales:\n");
printf(" - Tienes %d vidas. Al chocar con un enemigo pierdes 1 vida y 1 trofeo.\n", VIDAS_INICIALES);
printf(" - Si pierdes todas las vidas, es derrota.\n");
printf(" - Al ser atrapado regresas a la posicion inicial.\n");
printf(" - Cada %d trofeos capturados ganas 1 vida extra.\n", TROFEOS_POR_VIDA);
printf(" - Los enemigos se mueven solos aunque no te muevas.\n");
printf("\nPresiona B para volver al menu principal.\n");
printf("\nEstado: %s\n", j->mensaje);
}

void render_juego(const Juego *j)
{
consola_limpiar_simple();

// --- HUD ---
printf("Pasos: %d | Tecla: %c | Choques: %d\n",
       j->pasos, j->ultima_tecla, j->choques);
printf("Vidas: %d | Trofeos: %d/%d | Proximo bonus vida en: %d trofeo(s)\n",
       j->vidas,
       j->trofeos_capturados,
       TROFEOS_PARA_GANAR,
       TROFEOS_POR_VIDA - j->trofeos_proximo_vida);
printf("Estado: %s\n\n", j->mensaje);

// --- Mapa ---
for (int y = 0; y < ALTO; y++)
{
    for (int x = 0; x < ANCHO; x++)
    {
        // Jugador
        if (x == j->jugador_x && y == j->jugador_y)
        {
            putchar('@');
            continue;
        }

        // Cualquier enemigo activo
        int es_enemigo = 0;
        for (int i = 0; i < MAX_ENEMIGOS; i++)
        {
            if (j->enemigos[i].activo &&
                j->enemigos[i].x == x && j->enemigos[i].y == y)
            {
                putchar('X');
                es_enemigo = 1;
                break;
            }
        }
        if (es_enemigo) continue;

        // Trofeo
        if (j->trofeo_activo && x == j->meta_x && y == j->meta_y)
        {
            putchar('$');
            continue;
        }

        // Mapa base
        putchar(j->mapa[y][x]);
    }
    putchar('\n');
}

puts("\nControles: W/A/S/D mover, P pausa, Q salir");
}

void render_victoria(const Juego *j)
{
consola_limpiar_simple();
printf("=== VICTORIA! ===\n");
printf("Capturaste %d trofeos en %d pasos con %d choques. Vidas restantes: %d\n",
j->trofeos_capturados, j->pasos, j->choques, j->vidas);
printf("R. Reiniciar M. Menu principal Q. Salir\n");
printf("\nEstado: %s\n", j->mensaje);
}

void render_derrota(const Juego *j)
{
consola_limpiar_simple();
printf("=== DERROTA ===\n");
printf("Te quedaste sin vidas tras %d pasos y %d choques. Trofeos alcanzados: %d/%d\n",
j->pasos, j->choques, j->trofeos_capturados, TROFEOS_PARA_GANAR);
printf("R. Reiniciar M. Menu principal Q. Salir\n");
printf("\nEstado: %s\n", j->mensaje);
}

#ifndef RENDER_H
#define RENDER_H

#include "juego.h"

//render_juego()
//Dibujar frames, limpiar consola, imprimir HUD e imprimir mapa
//Ahora ya no solo existe una pantalla de juego, sino un menu y una pantalla de pausa
void render_menu(const Juego *j);
void render_pausa(const Juego *j);
void render_confirmar_menu(const Juego *j);
void render_instrucciones(const Juego *j);
void render_juego(const Juego *j);
void render_victoria(const Juego *j);
void juego_agregar_trofeo_aleatorio(Juego *j);
void render_derrota(const Juego *j);

#endif // RENDER_H