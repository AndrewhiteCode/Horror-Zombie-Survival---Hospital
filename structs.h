#ifndef STRUCTS_H
#define STRUCTS_H

#include <allegro5/allegro.h>
#include <stdbool.h>

// CONSTANTES DEL JUEGO
#define TILE_SIZE 32
#define NUM_TILES_X 16
#define NUM_TILES_Y 16
#define NUM_TILES (NUM_TILES_X * NUM_TILES_Y)

#define MAP_WIDTH  (640 / TILE_SIZE)
#define MAP_HEIGHT (800 / TILE_SIZE)

#define MAX_ENEMIGOS 40
#define MAX_ITEMS 40
#define RECARGA_MUNICION 3
#define Vida_recuperada 20
#define PLAYER_HITBOX_HEIGHT 100
#define PLAYER_HITBOX_WIDTH 20
#define MAX_BULLETS 3

#define TILE_SPAWN_E3 302        // nuevo spawn: enemigo tirador
#define MAX_ENEMY_BULLETS 64
#define ENEMY_BULLET_SPEED 4.0f
#define ENEMY_SHOOT_RANGE 250.0f
#define ENEMY_SHOOT_RATE 1.25f

// ESTRUCTURAS

typedef struct {
    int id;
    ALLEGRO_BITMAP* bmp;
    bool solido;
} TileType;

typedef struct {
    ALLEGRO_BITMAP* frames[9];
    int num_frames;
    int current_frame;
    float frame_time;
    float frame_speed;
} Animation;

typedef struct {
    float x, y;
    float dx, dy;
    bool activo;
} Proyectil;

typedef struct {
    float x, y;
    float vx, vy;

    int facing_dx;
    int facing_dy;

    char name[26];
    float game_timer;
    int kills;

    int municion;

    bool tiene_llave;
    bool is_dead;
    float death_timer;

    Animation idle;
    Animation walk;
    Animation dead;

    int current_anim;
    int vida;
    int max_vida;
    float damage_cooldown;

    Proyectil balas[MAX_BULLETS];

} Player;

typedef struct {
    float x, y;            //Posicion
    bool activo;           //Si el enemigo esta activo True/False
    bool persiguiendo;     //Si persigue al player True/False
    int facing_dx;         //Mirando derecha
    int facing_dy;         //Mirando izquierda
    Animation idle;        //Animacion del idle
    Animation walk;        //Animacion de walk
    Animation atq;         //Animacion de atq
    int current_anim;      //Animacion actual
    int sprite_max_w;      //Ancho maximo del sprite
    int sprite_max_h;      //Altura maxima del sprite
    bool atacando;         //Si esta atacando True/False
    int  attack_damage;     // daño que inflige
    int  attack_trigger_frame; // índice de frame donde se aplica el daño
    bool attack_hit_done;   // para no aplicar daño varias veces en la misma animación
    int tipo;               //Tpo de enemigo tipo = 1 Zombie normal , tipo = 2 
    int vida;               //Vida del enemigo
    float damage_cooldown;  //Tiempo entre ataques
    // Campos para enemigos que disparan a distancia
    float shoot_cooldown;   // tiempo restante hasta el próximo disparo (segundos)
    float shoot_rate;       // segundos entre disparos (tiempo de recarga)
    float shoot_range;      // rango máximo de disparo en píxeles
    int   shoot_damage;     // daño que causa cada proyectil
    int   ammo;             // si >=0 limita disparos; -1 = munición infinita
    bool  is_ranged;        // true si este enemigo usa disparo a distancia
    // pool global de proyectiles de enemigos
    Proyectil enemy_bullets[MAX_ENEMY_BULLETS];
} Enemy;

typedef struct {
    float x, y;
    bool activo;
    int tipo;
    ALLEGRO_BITMAP* sprite;

} ItemRecarga;

typedef struct {
    float x, y;
    bool activo;
    int tipo;
} Item;

typedef struct {
    int x_tile, y_tile;
    int ancho_tiles, alto_tiles;
} Habitacion;

#endif 
