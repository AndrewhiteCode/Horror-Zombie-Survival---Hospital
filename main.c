#include "structs.h"
#include "menu.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>
#include <allegro5/allegro_image.h>
#include <stdbool.h>

const int SCREEN_WIDTH = 640; // Para que al momento de dividirlo por 32 nos de exactamente 20
const int SCREEN_HEIGHT = 800; // Para que al momento de dividirlo por 32 nos de exactamente 25

const float PLAYER_RADIUS = 10.0f;
const float ENEMY_SPEED = 1.0f;
const float PROYECTIL_VEL = 5.0f;
const float RANGO_DISPARO = 200.0f;

#define PLAYER_SPEED 2.0f
#define RANGO_DETECCION 200.0f
#define ID_PINCHOS 256
#define ID_ACIDO   257
#define TILE_FLOOR     1     // ID de piso caminable (ya marcado como no‑sólido)
#define TILE_SPAWN_E1 300    // spawn enemigo tipo 1
#define TILE_SPAWN_E2 301    // spawn enemigo tipo 2
#define TILE_SPAWN_I0 400    // spawn ítem munición
#define TILE_SPAWN_I1 401    // spawn ítem llave
#define TILE_SPAWN_I2 402    // spawn ítem botiquin



static ALLEGRO_DISPLAY*  _menu_display;
static ALLEGRO_EVENT_QUEUE* _menu_queue;
static ALLEGRO_TIMER*    _menu_timer;



int nivel_actual = 1;
const int NIVEL_MAXIMO = 3; 

TileType tiles[NUM_TILES];

Player player = {0}; 

int keys[ALLEGRO_KEY_MAX] = {0};

Enemy enemigos[MAX_ENEMIGOS];
ItemRecarga items[MAX_ITEMS];

Proyectil proyectil = {0};
Proyectil enemy_bullets[MAX_ENEMY_BULLETS];
ALLEGRO_FONT* font = NULL;
ALLEGRO_BITMAP* tileset;
ALLEGRO_BITMAP* sprite_municion = NULL;
ALLEGRO_BITMAP* sprite_llave = NULL;
ALLEGRO_BITMAP* sprite_vida = NULL;
ALLEGRO_BITMAP* sprite_pinchos = NULL;
ALLEGRO_BITMAP* sprite_acido   = NULL;
ALLEGRO_BITMAP* instrucciones_bmp = NULL;


// FUNCIONES

void cargar_tiles(TileType tiles[], ALLEGRO_BITMAP** tileset);
void cargar_mapa(int nivel_actual, int mapa[MAP_HEIGHT][MAP_WIDTH], Player* player);
void spawn_entities_from_map(int mapa[MAP_HEIGHT][MAP_WIDTH]);
float distancia(float x1, float y1, float x2, float y2);
void cargar_animacion(Animation *anim, const char *ruta, int frame_inicio, int frame_fin, float velocidad);
int enemigo_mas_cercano(float x, float y);
bool tiene_linea_vision(int mapa[MAP_HEIGHT][MAP_WIDTH],float x1, float y1, float x2, float y2);
void update(ALLEGRO_DISPLAY* display, int mapa[MAP_HEIGHT][MAP_WIDTH]);
void render(int mapa[MAP_HEIGHT][MAP_WIDTH]);
void aplicar_efecto_linterna(float cx, float cy, float angulo);
void oscurecer_rect(int tile_x1, int tile_y1, int tile_x2, int tile_y2, int tile_size);
void mostrar_instrucciones(ALLEGRO_DISPLAY* display, ALLEGRO_EVENT_QUEUE* queue, ALLEGRO_BITMAP* bmp, ALLEGRO_FONT* font);
void mostrar_pantalla_final(ALLEGRO_DISPLAY* display, ALLEGRO_EVENT_QUEUE* queue, ALLEGRO_BITMAP* bmp, ALLEGRO_FONT* font);
void guardar_ranking(void);

TileType* obtener_tile(int id) {
    for (int i = 0; i < NUM_TILES; i++) {
        if (tiles[i].id == id) return &tiles[i];
    }
    return NULL;
}

int main() {
    srand((unsigned)time(NULL));
    // 1) Inicialización de Allegro y addons
    al_init();
    al_install_audio();
    al_init_acodec_addon();
    al_reserve_samples(8); // cantidad de canales para efectos y música
    al_install_keyboard();
    al_init_primitives_addon();
    al_init_font_addon();
    al_init_ttf_addon();
    al_init_image_addon();
    al_set_new_display_flags(ALLEGRO_RESIZABLE);

    // 2) Crear display, cola y timer
    ALLEGRO_DISPLAY* display = al_create_display(SCREEN_WIDTH, SCREEN_HEIGHT);
    ALLEGRO_EVENT_QUEUE* queue = al_create_event_queue();
    ALLEGRO_TIMER* timer = al_create_timer(1.0 / 60.0);
    al_register_event_source(queue, al_get_display_event_source(display));
    al_register_event_source(queue, al_get_keyboard_event_source());
    al_register_event_source(queue, al_get_timer_event_source(timer));

    // 3) Carga de recursos (una sola vez)
    font = al_load_ttf_font("arial.ttf", 25, 0);
    cargar_tiles(tiles, &tileset);
    cargar_animacion(&player.idle, "sprites/idle/%d.png",0, 4, 0.1f);
    cargar_animacion(&player.walk, "sprites/run/%d.png", 0,6, 0.1f);
    cargar_animacion(&player.dead, "sprites/dead/%d.png",0, 4, 0.15f);
    
    // Carga de sprites de items (usar las variables globales)
    sprite_municion = al_load_bitmap("sprites/municion.png");
    sprite_llave = al_load_bitmap("sprites/llave.png");
    sprite_vida = al_load_bitmap("sprites/vida.png");
    sprite_pinchos = al_load_bitmap("sprites/barril.png");
    sprite_acido = al_load_bitmap("sprites/acido.png");

    if (!sprite_municion || !sprite_llave || !sprite_vida || !sprite_pinchos || !sprite_acido) {
        fprintf(stderr, "Error cargando sprites de items/trampas (municion/llave/vida/pinchos/acido)\n");
        return -1;
    }
    
    instrucciones_bmp = al_load_bitmap("sprites/instrucciones.png");
    if (!instrucciones_bmp) {
        fprintf(stderr, "Aviso: no se pudo cargar instrucciones.png (continuando sin pantalla de instrucciones)\n");
        // no return; solo seguimos sin la imagen
    }

    // Inicializar pool de proyectiles del jugador
    for (int b = 0; b < MAX_BULLETS; b++) {
        Player *p = &player;
        (*p).balas[b].activo = false;
    }
    // Inicializar pool de balas de enemigos
    for (int b = 0; b < MAX_ENEMY_BULLETS; b++) {
        enemy_bullets[b].activo = false;
        enemy_bullets[b].x = 0;
        enemy_bullets[b].y = 0;
        enemy_bullets[b].dx = 0;
        enemy_bullets[b].dy = 0;
    }


    // 4) Variables del jugador
    player.max_vida     = 100;
    player.vida         = player.max_vida;
    player.damage_cooldown = 0.0f;
    player.current_anim = 0;
    player.facing_dx    = 1;
    player.facing_dy    = 0;
    player.is_dead      = false;
    player.death_timer  = 0.0f;
    player.game_timer   = 0.0f;
    player.municion = 20;
    player.kills        = 0;
    player.name[0]      = '\0';

    bool game_running = true;
    nivel_actual = 1;

    while (game_running) {
        // --- Menú principal ---
        menu_init(display);
        MenuOption choice = menu_run(display);
        menu_destroy();

        if (choice == MENU_OPTION_EXIT) {
            break;
        }
         if (choice == MENU_OPTION_PLAY) {
            player.vida         = player.max_vida;
            player.damage_cooldown = 0.0f;
            player.current_anim = 0;
            player.facing_dx    = 1;
            player.facing_dy    = 0;
            player.is_dead      = false;
            player.death_timer  = 0.0f;
            player.game_timer   = 0.0f;
            player.kills        = 0;
            nivel_actual = 1;
        }
        mostrar_instrucciones(display, queue, instrucciones_bmp, font);
        // Cargar primer nivel
        int mapa[MAP_HEIGHT][MAP_WIDTH];
        cargar_mapa(nivel_actual, mapa, &player);
        ALLEGRO_SAMPLE *nivel_musica = al_load_sample("musica/HZS2.ogg");
        if (!nivel_musica) {
            printf("Error: no se pudo cargar la música del nivel.\n");
        } else {
            al_play_sample(nivel_musica, 1.0, 0.0, 1.0, ALLEGRO_PLAYMODE_LOOP, NULL);
        }

        spawn_entities_from_map(mapa);
        proyectil.activo = false;

        bool level_running = true;
        bool redraw = true;
        al_start_timer(timer);

        while (level_running) {
            ALLEGRO_EVENT ev;
            al_wait_for_event(queue, &ev);

            switch (ev.type) {
                case ALLEGRO_EVENT_DISPLAY_CLOSE:
                    level_running = false;
                    game_running  = false;
                    break;

                case ALLEGRO_EVENT_TIMER:
                    update(display, mapa);
                    redraw = true;
                    break;

                case ALLEGRO_EVENT_KEY_DOWN:
                    keys[ev.keyboard.keycode] = true;
                    if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                        level_running = false;
                        game_running  = false;
                    } else if (ev.keyboard.keycode == ALLEGRO_KEY_P) {
                        // Pausa
                        menu_init(display);
                        MenuOption sub = menu_run(display);
                        menu_destroy();
                        if (sub == MENU_OPTION_EXIT) {
                            level_running = false;
                            game_running  = false;
                        }
                    }else if (ev.keyboard.keycode == ALLEGRO_KEY_Z && player.municion > 0) {
                        float origen_x = player.x;
                        float origen_y = player.y - PLAYER_HITBOX_HEIGHT + 50;
                        // Encontrar enemigo más cercano 
                        int idx = enemigo_mas_cercano(origen_x, origen_y);
                        if (idx != -1) {
                            float dx = enemigos[idx].x - origen_x;
                            float dy = enemigos[idx].y - origen_y;
                            float d = sqrtf(dx*dx + dy*dy);
                            if (d != 0) {
                                // Buscar bala libre
                                Player *p = &player;
                                for (int b = 0; b < MAX_BULLETS; b++) {
                                    Proyectil *pb = &(*p).balas[b];
                                    if (!(*pb).activo) {
                                        // Inicializar esta bala
                                        (*pb).x      = origen_x;
                                        (*pb).y      = origen_y;
                                        (*pb).dx     = dx / d;
                                        (*pb).dy     = dy / d;
                                        (*pb).activo = true;
                                        player.municion--;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    break;

                case ALLEGRO_EVENT_KEY_UP:
                    keys[ev.keyboard.keycode] = false;
                    break;
            }

            if (redraw && al_is_event_queue_empty(queue)) {
                redraw = false;
                render(mapa);
            }
        }
        // Al terminar el nivel, detener y liberar la música del nivel
        al_stop_samples();
        if (nivel_musica) {
            al_destroy_sample(nivel_musica);
            nivel_musica = NULL;    
            }
            // Mostrar pantalla final al salir del juego
            ALLEGRO_BITMAP* pantalla_final = al_load_bitmap("sprites/gameover.png");
            if (!pantalla_final) {
                fprintf(stderr, "Aviso: no se pudo cargar gameover.png (continuando sin pantalla final)\n");
            } else {
                mostrar_pantalla_final(display, queue, pantalla_final, font);
                al_destroy_bitmap(pantalla_final);
            }

    }
    

    // --- Cleanup ---
    for (int i = 0; i < NUM_TILES; i++) al_destroy_bitmap(tiles[i].bmp);
    for (int i = 0; i < player.idle.num_frames; i++) al_destroy_bitmap(player.idle.frames[i]);
    for (int i = 0; i < player.walk.num_frames; i++) al_destroy_bitmap(player.walk.frames[i]);
    for (int i = 0; i < player.dead.num_frames; i++) al_destroy_bitmap(player.dead.frames[i]);
    if (sprite_municion) al_destroy_bitmap(sprite_municion);
    if (sprite_llave)    al_destroy_bitmap(sprite_llave);
    if (sprite_vida)     al_destroy_bitmap(sprite_vida);
    if (instrucciones_bmp) al_destroy_bitmap(instrucciones_bmp);
    al_destroy_bitmap(tileset);
    al_destroy_font(font);
    al_destroy_timer(timer);
    al_destroy_event_queue(queue);
    al_destroy_display(display);

    return 0;
}




void cargar_mapa(int nivel_actual, int mapa[MAP_HEIGHT][MAP_WIDTH], Player* player) {
    char ruta[256];
    sprintf(ruta, "mapas/nivel%d.txt", nivel_actual);

    FILE* file = fopen(ruta, "r");
    if (!file) {
        printf("No se pudo abrir.\n");
        exit(1);
    }

    int id, x = 0, y = 0;
    while (fscanf(file, "%d", &id) == 1 && y < MAP_HEIGHT) { 
        mapa[y][x] = id;

        if (id == 1) {
            (*player).x = x * TILE_SIZE + TILE_SIZE / 2;
            (*player).y = y * TILE_SIZE + TILE_SIZE / 2;
        }

        x++;
        if (x >= MAP_WIDTH) {
            x = 0;
            y++;
        }
    }

    fclose(file);

}

void cargar_tiles(TileType tiles[], ALLEGRO_BITMAP** tileset) {
    *tileset = al_load_bitmap("tiles/tilesethospital-4.png");
    if (!(*tileset)) {
        printf("No se pudo cargar el tileset.png\n");
        exit(1);
    }

    int id = 0;
    for (int y = 0; y < NUM_TILES_Y; y++) {
        for (int x = 0; x < NUM_TILES_X; x++) {
            tiles[id].id = id;
            tiles[id].bmp = al_create_sub_bitmap(
                *tileset,
                x * TILE_SIZE,
                y * TILE_SIZE,
                TILE_SIZE,  
                TILE_SIZE
            );
            tiles[id].solido = true;
            if (id == 167 || id == 1 || id == 170|| id == 115|| id == 178|| id == 163 || id == 84 || id == 130 || id == 146 || id == 161 || id == 145 || id == 179 || id == 177|| id == 147|| id == 83 ) 
                tiles[id].solido = false;
            id++;
        }
    }
}

float distancia(float x1, float y1, float x2, float y2) {
    return sqrtf((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
}

void cargar_animacion(Animation *anim, const char *ruta, int frame_inicio, int frame_fin, float velocidad) {
    (*anim).num_frames = frame_fin - frame_inicio + 1;
    if ((*anim).num_frames > 9) {
        (*anim).num_frames = 9; // Limitar al tamaño del array
    }

    char buffer[256];
    for (int i = 0; i < (*anim).num_frames; i++) {
        sprintf(buffer, ruta, i + frame_inicio);
        (*anim).frames[i] = al_load_bitmap(buffer);
        if (!(*anim).frames[i]) {
            printf("No se pudo cargar el frame: %s\n", buffer);
        }
    }

    (*anim).frame_speed = velocidad;
    (*anim).current_frame = 0;
    (*anim).frame_time = 0;
}



int enemigo_mas_cercano(float x, float y) {
    int indice = -1;
    float min_dist = RANGO_DISPARO;
    for (int i = 0; i < MAX_ENEMIGOS; i++) {
        if (!enemigos[i].activo) continue;
        float d = distancia(x, y, enemigos[i].x, enemigos[i].y);
        if (d < min_dist) {
            min_dist = d;
            indice = i;
        }
    }
    return indice;
}

bool tiene_linea_vision(int mapa[MAP_HEIGHT][MAP_WIDTH], float x1, float y1, float x2, float y2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float distancia_total = sqrtf(dx * dx + dy * dy);

    int pasos = (int)(distancia_total / (TILE_SIZE / 4));
    if (pasos < 1) pasos = 1;

    float paso_x = dx / pasos;
    float paso_y = dy / pasos;

    float px = x1;
    float py = y1;

    for (int i = 0; i < pasos; i++) {
        int tx = (int)(px / TILE_SIZE);
        int ty = (int)(py / TILE_SIZE);

        if (tx >= 0 && tx < MAP_WIDTH && ty >= 0 && ty < MAP_HEIGHT) {
            TileType* t = obtener_tile(mapa[ty][tx]);
            if (t && t->solido) return false;
        }

        px += paso_x;
        py += paso_y;
    }
    return true;
}

void update(ALLEGRO_DISPLAY* display,int mapa[MAP_HEIGHT][MAP_WIDTH]) {

   const float dt = 1.0f / 60.0f;

   // Actualizar timer de juego SOLO mientras esté vivo
    if (!player.is_dead) {
        player.game_timer += dt;
    }


    // Si la vida llega a 0, manejo de muerte + temporizador
    if (player.vida <= 0) {
        if (!player.is_dead) {
            player.current_anim       = 2;
            player.is_dead            = true;
            player.dead.frame_time    = 0;
            player.dead.current_frame = 0;
            player.death_timer        = 0;
        }

        // Avanza animación dead
        player.dead.frame_time += dt;
        if (player.dead.frame_time >= player.dead.frame_speed) {
            player.dead.frame_time = 0;
            if (player.dead.current_frame + 1 < player.dead.num_frames) {
                player.dead.current_frame++;
            }
        }

        // Cuenta 3 segundos
        player.death_timer += dt;
        if (player.death_timer >= 3.0f) {

            al_stop_samples();

            guardar_ranking();
            // Volver al menú principal
            menu_init(display);
            MenuOption choice = menu_run(display);
            menu_destroy();

            if (choice == MENU_OPTION_EXIT) {
                al_destroy_display(display);
                exit(0);
            } else {
                nivel_actual = 1;
                cargar_mapa(nivel_actual, mapa, &player);
                spawn_entities_from_map(mapa);
                proyectil.activo = false;

                player.vida            = player.max_vida;
                player.damage_cooldown = 0;
                player.current_anim    = 0;
                player.is_dead         = false;
                player.death_timer     = 0;
                player.kills           = 0;
            }
        }
        return;
    }

    player.vx = player.vy = 0;

    if (keys[ALLEGRO_KEY_LEFT])  { player.vx = -PLAYER_SPEED; player.facing_dx = -1; player.facing_dy = 0; }
    if (keys[ALLEGRO_KEY_RIGHT]) { player.vx = +PLAYER_SPEED; player.facing_dx =  1; player.facing_dy = 0; }
    if (keys[ALLEGRO_KEY_UP])    { player.vy = -PLAYER_SPEED; player.facing_dx = 0; player.facing_dy = -1; }
    if (keys[ALLEGRO_KEY_DOWN])  { player.vy = +PLAYER_SPEED; player.facing_dx = 0; player.facing_dy =  1; }

    // 2. Calcula nueva posición
    float new_x = player.x + player.vx;
    float new_y = player.y + player.vy;
    int px = (int)(player.x / TILE_SIZE), py = (int)(player.y / TILE_SIZE);
    int current = mapa[py][px];


    // Ácido: ralentiza **siempre**
    if (current == ID_ACIDO) {
        player.vx *= 0.5f;
        player.vy *= 0.5f;
        if (player.damage_cooldown == 0.0f) {
            player.vida -= 5;
            if (player.vida < 0) player.vida = 0;
            player.damage_cooldown = 2.0f;
            printf("ACIDO Vida = %d\n", player.vida);
        }
    }
    
   // Mover en X
    float test_x = player.x + player.vx;
    int tx = (int)(test_x / TILE_SIZE);
    int ty = (int)(player.y / TILE_SIZE);
    TileType* t_x = obtener_tile(mapa[ty][tx]);
    if (t_x == NULL || !t_x->solido) {
        player.x = test_x;
    }

    // Mover en Y
    float test_y = player.y + player.vy;
    tx = (int)(player.x / TILE_SIZE);
    ty = (int)(test_y / TILE_SIZE);
    TileType* t_y = obtener_tile(mapa[ty][tx]);
    if (t_y == NULL || !t_y->solido) {
        player.y = test_y;
    }

    // Actualizar cooldown de daño
    if (player.damage_cooldown > 0.0f) {
        player.damage_cooldown -= 1.0f / 60.0f;
        if (player.damage_cooldown < 0.0f) player.damage_cooldown = 0.0f;
    }

    // Lógica de trampas y ácido

    if (current == ID_PINCHOS) {
        if (player.damage_cooldown == 0.0f) {
            player.vida -= 10;
            if (player.vida < 0) player.vida = 0;
            player.damage_cooldown = 2.0f;
            printf("Pinchos Vida = %d\n", player.vida);
        }
    }


    // Elige animación idle o walk
    bool moving = keys[ALLEGRO_KEY_UP] || keys[ALLEGRO_KEY_DOWN]
               || keys[ALLEGRO_KEY_LEFT] || keys[ALLEGRO_KEY_RIGHT];
    player.current_anim = moving ? 1 : 0;

    // Avanza la animación correspondiente
    {
        Animation *anim = (player.current_anim == 0)
            ? &player.idle
            : &player.walk;
        anim->frame_time += dt;
        if (anim->frame_time >= anim->frame_speed) {
            anim->frame_time = 0;
            anim->current_frame++;
            if (anim->current_frame >= anim->num_frames) {
                anim->current_frame = 0;
            }
        }
    }

    /* INICIA BLOQUE ENEMIGOS  */
    for (int i = 0; i < MAX_ENEMIGOS; i++) {
        if (!enemigos[i].activo) continue;
        float dist_jugador = distancia(player.x, player.y, enemigos[i].x, enemigos[i].y);
        /* comportamiento para tirador (ahora tipo 2) */
        if (enemigos[i].tipo == 2) {
            // reducir cooldown
            if (enemigos[i].shoot_cooldown > 0.0f) {
                enemigos[i].shoot_cooldown -= dt;
                if (enemigos[i].shoot_cooldown < 0.0f) enemigos[i].shoot_cooldown = 0.0f;
            }

            // comprobar rango y línea de visión
            if (dist_jugador <= enemigos[i].shoot_range) {
                if (tiene_linea_vision(mapa, enemigos[i].x, enemigos[i].y, player.x, player.y)) {
                    // intentar disparar si no en cooldown y tiene ammo
                    if (enemigos[i].shoot_cooldown <= 0.0f && enemigos[i].ammo != 0) {
                        // buscar bala libre
                        for (int b = 0; b < MAX_ENEMY_BULLETS; b++) {
                            if (!enemy_bullets[b].activo) {
                                enemy_bullets[b].activo = true;
                                enemy_bullets[b].x = enemigos[i].x;
                                enemy_bullets[b].y = enemigos[i].y;
                                float dx = player.x - enemigos[i].x;
                                float dy = player.y - enemigos[i].y;
                                float d = sqrtf(dx*dx + dy*dy);
                                if (d == 0.0f) { dx = 1.0f; dy = 0.0f; d = 1.0f; }
                                enemy_bullets[b].dx = dx / d;
                                enemy_bullets[b].dy = dy / d;

                                // set cooldown and consume ammo if limited
                                enemigos[i].shoot_cooldown = enemigos[i].shoot_rate;
                                if (enemigos[i].ammo > 0) enemigos[i].ammo--;

                                // opcional: anim de ataque
                                enemigos[i].current_anim = 2;
                                enemigos[i].atq.frame_time = 0.0f;
                                enemigos[i].atq.current_frame = 0;

                                // debug
                                printf("Shooter #%d fired bullet %d -> player (dist=%.1f)\n", i, b, dist_jugador);

                                break;
                            }
                        }
                    }
                }
            }
            // no ejecutar movimiento/pursue para este tipo
            continue;
        }


        /* cooldown del enemigo */
        if (enemigos[i].damage_cooldown > 0.0f) {
            enemigos[i].damage_cooldown -= dt;
            if (enemigos[i].damage_cooldown < 0.0f) enemigos[i].damage_cooldown = 0.0f;
        }

        /* distancia y detección (hacerlo antes de animar) */
        if (!enemigos[i].persiguiendo && dist_jugador <= RANGO_DETECCION) {
            if (tiene_linea_vision(mapa, enemigos[i].x, enemigos[i].y, player.x, player.y)) {
                enemigos[i].persiguiendo = true;
                /* Cambiar animación a walk inmediatamente */
                enemigos[i].current_anim = 1;
                enemigos[i].walk.frame_time = 0.0f;
                enemigos[i].walk.current_frame = 0;
            }
        }
        /* si no persigue, forzamos idle para evitar estados raros */
        if (!enemigos[i].persiguiendo) {
            enemigos[i].current_anim = 0;
        }

        /* si está en contacto, iniciar ataque ANTES de avanzar animaciones */
        float dxp = player.x - enemigos[i].x;
        float dyp = player.y - enemigos[i].y;
        float distp = sqrtf(dxp*dxp + dyp*dyp);
        if (enemigos[i].activo && distp <= PLAYER_RADIUS * 2.0f) {
            if (!enemigos[i].atacando && enemigos[i].damage_cooldown <= 0.0f) {
                enemigos[i].atacando = true;
                enemigos[i].attack_hit_done = false;
                enemigos[i].current_anim = 2; /* ataque */
                enemigos[i].atq.frame_time = 0.0f;
                enemigos[i].atq.current_frame = 0;
            }
        }

        /*seleccionar anim actual según current_anim y avanzar (usar dt) */
        Animation *e_anim = NULL;
        if (enemigos[i].current_anim == 0) e_anim = &enemigos[i].idle;
        else if (enemigos[i].current_anim == 1) e_anim = &enemigos[i].walk;
        else e_anim = &enemigos[i].atq;

        /* Avanzar animación */
        e_anim->frame_time += dt;
        if (e_anim->frame_time >= e_anim->frame_speed) {
            e_anim->frame_time = 0.0f;
            e_anim->current_frame++;
        }

        /*lógica específica de ataque (aplicar daño en frame trigger y terminar ataque) */
        if (enemigos[i].current_anim == 2) {
            if (e_anim->current_frame == enemigos[i].attack_trigger_frame && !enemigos[i].attack_hit_done) {
                float ddx = player.x - enemigos[i].x;
                float ddy = player.y - enemigos[i].y;
                float ddd = sqrtf(ddx*ddx + ddy*ddy);
                if (ddd <= PLAYER_RADIUS * 2.0f && player.damage_cooldown == 0.0f) {
                    player.vida -= enemigos[i].attack_damage;
                    if (player.vida < 0) player.vida = 0;
                    player.damage_cooldown = 1.0f;
                }
                enemigos[i].attack_hit_done = true;
            }

            if (e_anim->current_frame >= e_anim->num_frames) {
                /* fin del ataque: volver a walk si persigue, o a idle si no */
                enemigos[i].atacando = false;
                enemigos[i].current_anim = enemigos[i].persiguiendo ? 1 : 0;
                /* reset anim counters para la nueva animación */
                if (enemigos[i].current_anim == 1) {
                    enemigos[i].walk.current_frame = 0;
                    enemigos[i].walk.frame_time = 0.0f;
                } else {
                    enemigos[i].idle.current_frame = 0;
                    enemigos[i].idle.frame_time = 0.0f;
                }
                enemigos[i].damage_cooldown = 1.0f; /* cooldown tras ataque */
                enemigos[i].attack_hit_done = false;
            }
        } else {
            /* loopar idle/walk */
            if (e_anim->current_frame >= e_anim->num_frames) {
                e_anim->current_frame = 0;
            }
        }

        /*si no persigue no movemos */
        if (!enemigos[i].persiguiendo) continue;

        /* si está demasiado cerca del jugador saltamos separación y movimiento */
        if (dist_jugador < PLAYER_RADIUS * 2.0f) continue;

        /* separación entre enemigos */
        for (int j = 0; j < MAX_ENEMIGOS; j++) {
            if (j == i || !enemigos[j].activo) continue;
            float dist = distancia(enemigos[i].x, enemigos[i].y, enemigos[j].x, enemigos[j].y);
            if (dist < PLAYER_RADIUS * 2 && dist > 0) {
                float ox = enemigos[i].x - enemigos[j].x;
                float oy = enemigos[i].y - enemigos[j].y;
                ox /= dist; oy /= dist;
                enemigos[i].x += ox * 0.5f;
                enemigos[i].y += oy * 0.5f;
            }
        }

        /*movimiento hacia jugador (si no está atacando) */
        float dx = player.x - enemigos[i].x;
        float dy = player.y - enemigos[i].y;
        float d = sqrtf(dx * dx + dy * dy);
        if (d != 0) {
            dx /= d; dy /= d;
            if (fabsf(dx) > 0.1f) enemigos[i].facing_dx = (dx >= 0.0f) ? 1 : -1;

            if (!enemigos[i].atacando) {
                float new_ex = enemigos[i].x + dx * ENEMY_SPEED;
                float new_ey = enemigos[i].y + dy * ENEMY_SPEED;

                int tx = (int)(new_ex / TILE_SIZE);
                int ty = (int)(new_ey / TILE_SIZE);
                if (tx >= 0 && tx < MAP_WIDTH && ty >= 0 && ty < MAP_HEIGHT) {
                    TileType* t = obtener_tile(mapa[ty][tx]);
                    if (t == NULL || !t->solido) {
                        enemigos[i].x = new_ex;
                        enemigos[i].y = new_ey;
                    }
                }
            }
        }
    }
    /* TERMINA BLOQUE ENEMIGOS*/



    for (int i = 0; i < MAX_ITEMS; i++) {
        if (!items[i].activo) continue;
        float d = distancia(player.x, player.y, items[i].x, items[i].y);
        if (d < PLAYER_RADIUS * 2) {
            if (items[i].tipo == 0) { // Munición
                player.municion += RECARGA_MUNICION;
            }
            else if (items[i].tipo == 1) { // Llave
                player.tiene_llave = true;
            }
            else if (items[i].tipo == 2) { // Vida
                player.vida += Vida_recuperada; // por ejemplo 25
                if (player.vida > player.max_vida) player.vida = player.max_vida;
            }
            items[i].activo = false;

        }
    }


    // Mover todas las balas del jugador
        Player *p = &player;
        for (int b = 0; b < MAX_BULLETS; b++) {
            Proyectil *pb = &(*p).balas[b];
            if ((*pb).activo) {
                // Avanzar posición
                (*pb).x += (*pb).dx * PROYECTIL_VEL;
                (*pb).y += (*pb).dy * PROYECTIL_VEL;
                // Colisión con paredes
                int tx = (int)((*pb).x / TILE_SIZE);
                int ty = (int)((*pb).y / TILE_SIZE);
                TileType *t = obtener_tile(mapa[ty][tx]);
                if (tx < 0 || tx >= MAP_WIDTH || ty < 0 || ty >= MAP_HEIGHT
                    || (t && t->solido)) {
                    (*pb).activo = false;
                }
                // Colisión con enemigos
                for (int i = 0; i < MAX_ENEMIGOS; i++) {
                    if (!enemigos[i].activo) continue;
                    float dist = distancia((*pb).x, (*pb).y,
                                        enemigos[i].x, enemigos[i].y);
                    if (dist < PLAYER_RADIUS * 2) {
                        enemigos[i].activo = false;
                        (*pb).activo       = false;
                        player.kills++;
                        break;
                    }
                }
            }
        }
        // Mover balas de enemigos
        for (int b = 0; b < MAX_ENEMY_BULLETS; b++) {
            if (!enemy_bullets[b].activo) continue;

            enemy_bullets[b].x += enemy_bullets[b].dx * ENEMY_BULLET_SPEED;
            enemy_bullets[b].y += enemy_bullets[b].dy * ENEMY_BULLET_SPEED;

            // colisión con límites/tiles
            int tx = (int)(enemy_bullets[b].x / TILE_SIZE);
            int ty = (int)(enemy_bullets[b].y / TILE_SIZE);
            if (tx < 0 || tx >= MAP_WIDTH || ty < 0 || ty >= MAP_HEIGHT) {
                enemy_bullets[b].activo = false;
                continue;
            }
            TileType *t = obtener_tile(mapa[ty][tx]);
            if (t && t->solido) {
                enemy_bullets[b].activo = false;
                continue;
            }

            // colisión con jugador
            float d = distancia(enemy_bullets[b].x, enemy_bullets[b].y, player.x, player.y);
            if (d < PLAYER_RADIUS * 1.2f) {
                if (player.damage_cooldown == 0.0f) {
                    player.vida -= 10; // ajusta daño si quieres
                    if (player.vida < 0) player.vida = 0;
                    player.damage_cooldown = 1.0f;
                    printf("Jugador golpeado por bala enemiga, vida=%d\n", player.vida);
                }
                enemy_bullets[b].activo = false;
            }
        }


    
    // Verificar puerta ===
    if (keys[ALLEGRO_KEY_E]) {
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) 
            {
                int fx = px + dx;
                int fy = py + dy;

                if (fx >= 0 && fx < MAP_WIDTH && fy >= 0 && fy < MAP_HEIGHT) {
                    if (mapa[fy][fx] == 68 ) {
                        if (player.tiene_llave) {
                            mapa[fy][fx] = 84;
                            printf("Abriste la puerta\n");
                            player.tiene_llave = false;
                            return;
                        }
                        else {
                            printf("Necesitas la llave.\n");
                            return;
                        }
                    }
                }
            
            }
        }
    }
    if (keys[ALLEGRO_KEY_E]) {
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) 
            {
                int fx = px + dx;
                int fy = py + dy;

                if (fx >= 0 && fx < MAP_WIDTH && fy >= 0 && fy < MAP_HEIGHT) {
                    if (mapa[fy][fx] == 98 ) {
                        if (player.tiene_llave) {
                            mapa[fy][fx] = 130;
                            printf("Abriste la puerta\n");
                            player.tiene_llave = false;
                            return;
                        }
                        else {
                            printf("Necesitas la llave.\n");
                            return;
                        }
                    }
                }
            
            }
        }
    }


         //Verificar cambio de nivel ===

            if (mapa[py][px] == 130) {  // tile de salida
                nivel_actual++;
                if (nivel_actual > NIVEL_MAXIMO) {
                    guardar_ranking();
                    printf("Ganaste, No hay mas niveles.\n"); 
                }
                cargar_mapa(nivel_actual, mapa, &player);
                spawn_entities_from_map(mapa);
                proyectil.activo = false;  // Reinicia proyectil
                printf("Pasaste al nivel %d\n", nivel_actual);
            }

}

void render(int mapa[MAP_HEIGHT][MAP_WIDTH]) {
    // Limpiar toda la pantalla con el color de fondo
    al_clear_to_color(al_map_rgb(93, 183, 146));

    // Dibujo de tiles y primitivas de trampas
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            int tile_id = mapa[y][x];
            float px = x * TILE_SIZE;
            float py = y * TILE_SIZE;

            if (tile_id >= 0 && tile_id < NUM_TILES) {
                // Tile normal
                TileType *t = obtener_tile(tile_id);
                if (t) {
                    al_draw_bitmap(t->bmp, px, py, 0);
                }
            }
            else if (tile_id == ID_PINCHOS) {
            // Coordenadas en pixeles de la celda
            float tile_px = x * TILE_SIZE;
            float tile_py = y * TILE_SIZE;

            if (sprite_pinchos) {
                int bw = al_get_bitmap_width(sprite_pinchos);
                int bh = al_get_bitmap_height(sprite_pinchos);
                if (bw > 0 && bh > 0) {
                    // Escalar la imagen para que ocupe exactamente un tile
                    al_draw_scaled_bitmap(sprite_pinchos,
                                        0, 0, bw, bh,
                                        tile_px, tile_py, TILE_SIZE, TILE_SIZE,
                                        0);
                }
            } else {
                // Fallback: dibujo primitiva vieja
                al_draw_filled_rectangle(tile_px, tile_py, tile_px + TILE_SIZE, tile_py + TILE_SIZE,
                                        al_map_rgba(93, 183, 146, 255));
                al_draw_filled_triangle(
                    tile_px,               tile_py + TILE_SIZE,
                    tile_px + TILE_SIZE/2, tile_py,
                    tile_px + TILE_SIZE,   tile_py + TILE_SIZE,
                    al_map_rgb(254, 0, 0)
                );
            }
        }
        else if (tile_id == ID_ACIDO) {
            float tile_px = x * TILE_SIZE;
            float tile_py = y * TILE_SIZE;

            if (sprite_acido) {
                int bw = al_get_bitmap_width(sprite_acido);
                int bh = al_get_bitmap_height(sprite_acido);
                if (bw > 0 && bh > 0) {
                    // Escala para cubrir el tile. Si quieres que sea más pequeño, ajusta TILE_SIZE*0.8 etc.
                    al_draw_scaled_bitmap(sprite_acido,
                                        0, 0, bw, bh,
                                        tile_px, tile_py, TILE_SIZE, TILE_SIZE,
                                        0);
                }
            } else {
                // Fallback: dibujo antiguo semi-transparente
                al_draw_filled_rectangle(tile_px, tile_py, tile_px + TILE_SIZE, tile_py + TILE_SIZE,
                                        al_map_rgba(93, 183, 146, 255));
                al_draw_filled_rectangle(
                    tile_px,
                    tile_py + TILE_SIZE/2,
                    tile_px + TILE_SIZE,
                    tile_py + TILE_SIZE,
                    al_map_rgba(0, 255, 0, 128)
                );
            }
        }

        }
    }
    // Dibuja Items
        for (int i = 0; i < MAX_ITEMS; i++) {
            if (!items[i].activo) continue;

            if (items[i].sprite) {
                al_draw_bitmap(items[i].sprite,
                    items[i].x - al_get_bitmap_width(items[i].sprite) / 2,
                    items[i].y - al_get_bitmap_height(items[i].sprite) / 2, 0);
            }
        }


   // Dibujo de enemigos animados (bottom-aligned)
    for (int i = 0; i < MAX_ENEMIGOS; i++) {
        if (!enemigos[i].activo) continue;

        Animation *a = NULL;
        if (enemigos[i].current_anim == 0) a = &enemigos[i].idle;
        else if (enemigos[i].current_anim == 1) a = &enemigos[i].walk;
        else a = &enemigos[i].atq;

        ALLEGRO_BITMAP *frame = a->frames[a->current_frame];
        if (!frame) continue;

        int fw = al_get_bitmap_width(frame);
        int fh = al_get_bitmap_height(frame);

        /* bottom-align: fijamos la "línea de pies" en enemigos[i].y + sprite_max_h/2
        (porque enemigos.x,y viene del centro del tile: y = tile_y*TS + TS/2) */
        float draw_x = enemigos[i].x - fw / 2.0f;
        float draw_y = enemigos[i].y + (enemigos[i].sprite_max_h / 2.0f) - fh;

        int eflags = (enemigos[i].facing_dx < 0) ? ALLEGRO_FLIP_HORIZONTAL : 0;
        al_draw_bitmap(frame, draw_x, draw_y, eflags);
    }


    // Dibujo de balas del jugador 
    Player *p = &player;
    for (int b = 0; b < MAX_BULLETS; b++) {
        Proyectil *pb = &(*p).balas[b];
        if ((*pb).activo) {
            al_draw_filled_circle((*pb).x, (*pb).y, 5, al_map_rgb(255, 255, 255));
        }
    }

    // Jugador: elige animación según estado
    Animation *pa;
    if (player.is_dead) {
        pa = &player.dead;
    }
    else {
        pa = (player.current_anim == 0)
             ? &player.idle
             : &player.walk;
    }

    ALLEGRO_BITMAP *pf = pa->frames[pa->current_frame];
    int pw = al_get_bitmap_width(pf);
    int flags = (player.vx < 0) ? ALLEGRO_FLIP_HORIZONTAL : 0;
    al_draw_bitmap(
        pf,
        player.x - pw/2,
        player.y - PLAYER_HITBOX_HEIGHT,
        flags
    );

    // HUD: munición
    char mun[32];
    sprintf(mun, "Munición: %d", player.municion);
    al_draw_text(font, al_map_rgb(0, 0, 0), 10, SCREEN_HEIGHT - 30, 0, mun);
    
    // HUD: etiqueta "Vida"
    int bar_x = 200, bar_y = SCREEN_HEIGHT - 20;
    int fh = al_get_font_line_height(font);
    al_draw_text(
        font,
        al_map_rgb(0, 0, 0),
        bar_x,
        bar_y - fh - 4,
        0,
        "Vida"
    );
    //HUD: barra de vida
    int bar_w = 200, bar_h = 20;
    // Fondo gris
    al_draw_filled_rectangle(
        bar_x, bar_y,
        bar_x + bar_w, bar_y + bar_h,
        al_map_rgb(60, 60, 60)
    );

    char time_str[32];
    snprintf(time_str, sizeof(time_str), "Tiempo: %.2f s", player.game_timer);
    al_draw_text(font, al_map_rgb(0,0,0),
    SCREEN_WIDTH - 200, 750,
    0, time_str);


    // Porción verde
    float pct = (float)player.vida / (float)player.max_vida;
    int fill_w = (int)(pct * bar_w);
    al_draw_filled_rectangle(
        bar_x, bar_y,
        bar_x + fill_w, bar_y + bar_h,
        al_map_rgb(0, 255, 0)
    );
    // Borde blanco
    al_draw_rectangle(
        bar_x + 0.5f, bar_y + 0.5f,
        bar_x + bar_w - 0.5f, bar_y + bar_h - 0.5f,
        al_map_rgb(255, 255, 255),
        2
    );
    // Balas enemigas (diferente color)
    for (int b = 0; b < MAX_ENEMY_BULLETS; b++) {
        if (!enemy_bullets[b].activo) continue;
        al_draw_filled_circle(enemy_bullets[b].x, enemy_bullets[b].y, 4, al_map_rgb(255, 100, 0));
    }


    // Efecto linterna
    float lx = player.x;
    float ly = player.y - PLAYER_HITBOX_HEIGHT + 70;
    float ang = atan2(player.facing_dy, player.facing_dx);
    aplicar_efecto_linterna(lx, ly, ang);

    //Presentar en pantalla
    al_flip_display();
}




void aplicar_efecto_linterna(float cx, float cy, float angulo) {
    float fov = ALLEGRO_PI / 2;  // apertura del cono (aprox 72°)
    float radio = 300;
    int segmentos = 40;

    // Crear bitmap máscara con tamaño de pantalla
    ALLEGRO_BITMAP *mascara = al_create_bitmap(SCREEN_WIDTH,SCREEN_HEIGHT-55 );
    al_set_target_bitmap(mascara);

    // Fondo negro semitransparente (alpha ~ 200)
    al_clear_to_color(al_map_rgba(0, 0, 0, 200));

    // Configurar modo de mezcla para hacer "agujeros" transparentes
    al_set_blender(ALLEGRO_DEST_MINUS_SRC, ALLEGRO_ONE, ALLEGRO_ZERO);

    // Dibujar el cono de luz como triángulo "transparente"
    for (int i = 0; i < segmentos; i++) {
        float a1 = angulo - fov / 2 + i * fov / segmentos;
        float a2 = angulo - fov / 2 + (i + 1) * fov / segmentos;

        float x1 = cx + cosf(a1) * radio;
        float y1 = cy + sinf(a1) * radio;
        float x2 = cx + cosf(a2) * radio;
        float y2 = cy + sinf(a2) * radio;

        ALLEGRO_VERTEX v[] = {
            { cx, cy, 0, 0, 0, al_map_rgba(0, 0, 0, 0) },
            { x1, y1, 0, 0, 0, al_map_rgba(0, 0, 0, 255) },
            { x2, y2, 0, 0, 0, al_map_rgba(0, 0, 0, 255) }
        };

        al_draw_prim(v, NULL, NULL, 0, 3, ALLEGRO_PRIM_TRIANGLE_FAN);
    }

    // Volver a dibujar en backbuffer
    al_set_target_backbuffer(al_get_current_display());

    // Restaurar modo de mezcla normal
    al_set_blender(ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_INVERSE_ALPHA);

    // Dibujar la máscara encima (oscurece todo menos el cono)
    al_draw_bitmap(mascara, 0, 0, 0);

    al_destroy_bitmap(mascara);
}
void spawn_entities_from_map(int mapa[MAP_HEIGHT][MAP_WIDTH]) {
    int enemy_count = 0;
    int item_count  = 0;

    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            int id = mapa[y][x];
            float cx = x * TILE_SIZE + TILE_SIZE / 2.0f;
            float cy = y * TILE_SIZE + TILE_SIZE / 2.0f;

            // --- Spawn de enemigos ---
            if ((id == TILE_SPAWN_E1 || id == TILE_SPAWN_E2) && enemy_count < MAX_ENEMIGOS) {
                Enemy *e = &enemigos[enemy_count++];

                (*e).x = cx;
                (*e).y = cy;
                (*e).activo = true;
                (*e).facing_dx = 1;
                (*e).facing_dy = 0;
                (*e).persiguiendo = false;
                (*e).atacando = false;
                (*e).damage_cooldown = 0.0f;
                (*e).attack_hit_done = false;
                (*e).current_anim = 0;
                (*e).sprite_max_w = 0;
                (*e).sprite_max_h = 0;
                (*e).attack_trigger_frame = 1; // valor por defecto
                (*e).attack_damage = 10;       // daño por defecto
                (*e).is_ranged = false;

                if (id == TILE_SPAWN_E1) {
                    /* Enemigo cuerpo a cuerpo (tipo 1) */
                    (*e).tipo = 1;
                    (*e).vida = 1;

                    /* Valores específicos para melee */
                    (*e).attack_damage = 10;         // ajustar si quieres
                    (*e).attack_trigger_frame = 1;   // frame donde aplica el golpe

                    /* Carga anims para melee */
                    cargar_animacion(&(*e).idle,
                        "sprites/zombies/zombie1/idle/%d.png",0,
                        4, 0.15f);
                    cargar_animacion(&(*e).walk,
                        "sprites/zombies/zombie1/walk/%d.png",0,
                        6, 0.10f);
                    cargar_animacion(&(*e).atq,
                        "sprites/zombies/zombie1/atq/%d.png",0,
                        4, 0.10f);

                } else {
                    /* id == TILE_SPAWN_E2 -> TIRADOR (tipo 2) */
                    (*e).tipo = 2;
                    (*e).vida = 2;
                    (*e).is_ranged = true;

                    /* Campos de tiro */
                    (*e).shoot_rate = ENEMY_SHOOT_RATE;
                    (*e).shoot_cooldown = 0.0f;
                    (*e).shoot_range = ENEMY_SHOOT_RANGE;
                    (*e).shoot_damage = 10;
                    (*e).ammo = -1; /* munición infinita por defecto */

                    /* Si se acerca también puede golpear en melee (valor menor) */
                    (*e).attack_damage = 10;
                    (*e).attack_trigger_frame = 1;

                    /* Carga anims para tirador */
                    cargar_animacion(&(*e).idle,
                        "sprites/zombies/shooter/idle/%d.png",
                        0,5, 0.15f);
                    cargar_animacion(&(*e).atq,
                        "sprites/zombies/shooter/atq/%d.png",
                        0,3, 0.12f);

                    (*e).current_anim = 0;
                }

                /* Calcular sprite_max_w/h (asegurarnos con todas las anims cargadas) */
                int max_w = 0, max_h = 0;
                for (int f = 0; f < (*e).idle.num_frames; f++) {
                    ALLEGRO_BITMAP *bf = (*e).idle.frames[f];
                    if (!bf) continue;
                    int w = al_get_bitmap_width(bf);
                    int h = al_get_bitmap_height(bf);
                    if (w > max_w) max_w = w;
                    if (h > max_h) max_h = h;
                }
                for (int f = 0; f < (*e).walk.num_frames; f++) {
                    ALLEGRO_BITMAP *bf = (*e).walk.frames[f];
                    if (!bf) continue;
                    int w = al_get_bitmap_width(bf);
                    int h = al_get_bitmap_height(bf);
                    if (w > max_w) max_w = w;
                    if (h > max_h) max_h = h;
                }
                for (int f = 0; f < (*e).atq.num_frames; f++) {
                    ALLEGRO_BITMAP *bf = (*e).atq.frames[f];
                    if (!bf) continue;
                    int w = al_get_bitmap_width(bf);
                    int h = al_get_bitmap_height(bf);
                    if (w > max_w) max_w = w;
                    if (h > max_h) max_h = h;
                }
                (*e).sprite_max_w = max_w;
                (*e).sprite_max_h = max_h;

                /* Debug spawn */
                printf("Spawn enemy tipo%d at (%.1f,%.1f) sprite_max = %dx%d attack_dmg=%d trigger=%d\n",
                    (*e).tipo, (*e).x, (*e).y, max_w, max_h, (*e).attack_damage, (*e).attack_trigger_frame);

                /* Deja la casilla como piso para que no vuelva a spawnear */
                mapa[y][x] = TILE_FLOOR;
            }

            /* Spawn de ítems */
            else if ((id == TILE_SPAWN_I0 || id == TILE_SPAWN_I1 || id == TILE_SPAWN_I2)
                && item_count < MAX_ITEMS) {

                ItemRecarga *it = &items[item_count++];
                (*it).x = cx;
                (*it).y = cy;
                (*it).activo = true;

                /* Asignar tipo según el id del tile */
                if (id == TILE_SPAWN_I0) (*it).tipo = 0;      /* munición */
                else if (id == TILE_SPAWN_I1) (*it).tipo = 1; /* llave */
                else                       (*it).tipo = 2;   /* vida */

                /* Asignar sprite según el tipo */
                if ((*it).tipo == 0)      (*it).sprite = sprite_municion;
                else if ((*it).tipo == 1) (*it).sprite = sprite_llave;
                else if ((*it).tipo == 2) (*it).sprite = sprite_vida;

                /* Debug: confirmar spawn */
                printf("Spawn item tipo=%d at (%.1f,%.1f) from tile id=%d\n",
                    (*it).tipo, (*it).x, (*it).y, id);

                /* Deja la casilla como piso */
                mapa[y][x] = TILE_FLOOR;
            }

        }
    }

    /* Desactivar cualquier ranura sobrante */
    for (int i = enemy_count; i < MAX_ENEMIGOS; i++) {
        enemigos[i].activo = false;
    }
    for (int i = item_count; i < MAX_ITEMS; i++) {
        items[i].activo = false;
    }
}

// Guarda en ranking.txt el nombre del jugador y su score (kills/tiempo)
void guardar_ranking(void) {
    float score;
    if (player.game_timer > 0.0f) {
        score = player.game_timer*(float)player.kills;
    } else {
        score = (float)player.kills;
    }

    FILE* f = fopen("ranking.txt", "a");
    if (f) {
        fprintf(f, "%-25s %8.2f puntos \n", player.name, score);
        fclose(f);
    } else {
        perror("Error al abrir ranking.txt");
    }
}
// Muestra una pantalla con la imagen de instrucciones hasta que el jugador presione cualquier tecla
void mostrar_instrucciones(ALLEGRO_DISPLAY* display, ALLEGRO_EVENT_QUEUE* queue, ALLEGRO_BITMAP* bmp, ALLEGRO_FONT* font) {
    if (!bmp) return; // nada que mostrar

    // Limpiar eventos pendientes para no "atrapar" teclas previas
    al_flush_event_queue(queue);

    bool waiting = true;
    while (waiting) {
        // Dibujar imagen centrada y adaptada a pantalla
        al_set_target_backbuffer(display);
        al_clear_to_color(al_map_rgb(0,0,0));

        int iw = al_get_bitmap_width(bmp);
        int ih = al_get_bitmap_height(bmp);
        float scale = 1.0f;
        if (iw > 0 && ih > 0) {
            float sx = (float)SCREEN_WIDTH / (float)iw;
            float sy = (float)SCREEN_HEIGHT / (float)ih;
            scale = (sx < sy) ? sx : sy; // escala máxima que cabe
        }
        float draw_w = iw * scale;
        float draw_h = ih * scale;
        float draw_x = (SCREEN_WIDTH - draw_w) * 0.5f;
        float draw_y = (SCREEN_HEIGHT - draw_h) * 0.5f;

        al_draw_scaled_bitmap(bmp, 0, 0, iw, ih, (int)draw_x, (int)draw_y, (int)draw_w, (int)draw_h, 0);

        // Texto que indique cómo continuar
        if (font) {
            const char *msg = "Presiona cualquier tecla o clic para continuar";
            int tw = al_get_text_width(font, msg);
            al_draw_text(font, al_map_rgb(255,255,255), SCREEN_WIDTH/2 - tw/2, draw_y + draw_h + 8, 0, msg);
        }

        al_flip_display();

        ALLEGRO_EVENT ev;
        al_wait_for_event(queue, &ev);

        switch (ev.type) {
            case ALLEGRO_EVENT_DISPLAY_CLOSE:
                // Si cierran la ventana, salimos del programa
                exit(0);
                break;

            case ALLEGRO_EVENT_KEY_DOWN:
                waiting = false;
                break;

            case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN:
                waiting = false;
                break;

            case ALLEGRO_EVENT_TIMER:
                break;

            default:
                break;
        }
    }
    al_flush_event_queue(queue);
}
void mostrar_pantalla_final(ALLEGRO_DISPLAY* display, ALLEGRO_EVENT_QUEUE* queue, ALLEGRO_BITMAP* bmp, ALLEGRO_FONT* font) {
    if (!bmp) return;

    ALLEGRO_EVENT ev;
    bool waiting = true;

    al_clear_to_color(al_map_rgb(0,0,0));
    al_flip_display();

    while (waiting) {
        if (al_get_next_event(queue, &ev)) {
            if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
                waiting = false;
            } else if (ev.type == ALLEGRO_EVENT_KEY_DOWN) {
                if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER ||
                    ev.keyboard.keycode == ALLEGRO_KEY_PAD_ENTER ||
                    ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                    waiting = false;
                }
            }
        }

        // Dibujo: imagen centrada
        int bmp_w = al_get_bitmap_width(bmp);
        int bmp_h = al_get_bitmap_height(bmp);
        int sw = al_get_display_width(display);
        int sh = al_get_display_height(display);
        int x = (sw - bmp_w) / 2;
        int y = (sh - bmp_h) / 2;

        al_clear_to_color(al_map_rgb(0,0,0));
        al_draw_bitmap(bmp, x, y, 0);

        // Mensaje debajo de la imagen (como en instrucciones)
        if (font) {
            al_draw_text(font, al_map_rgb(255,255,255), sw / 2, y + bmp_h + 16,
                         ALLEGRO_ALIGN_CENTER, "Presiona ENTER para salir");
        }

        al_flip_display();
        al_rest(0.01); // evita usar 100% CPU
    }
    al_flush_event_queue(queue);
}



























