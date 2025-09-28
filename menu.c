// menu.c

#include <allegro5/allegro.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>
#include <stdio.h>
#include <string.h>
#include "menu.h"
#include "structs.h"

extern Player player;

// Recursos del menú
static ALLEGRO_FONT*            font         = NULL;
static ALLEGRO_BITMAP*          fondo_menu   = NULL;
static ALLEGRO_SAMPLE*          musica_menu  = NULL;
static ALLEGRO_SAMPLE_INSTANCE* musica_inst  = NULL;

// Prototipos internos
static void obtener_nombre(ALLEGRO_DISPLAY* display);
static void mostrar_ranking(ALLEGRO_DISPLAY* display);

void menu_init(ALLEGRO_DISPLAY* display) {
    al_init_font_addon();
    al_init_ttf_addon();
    al_init_image_addon();
    al_install_audio();
    al_init_acodec_addon();
    al_reserve_samples(1);

    font = al_load_font("faceless.ttf", 32, 0);
    if (!font) { fprintf(stderr, "Error cargando faceless.ttf\n"); exit(1); }

    fondo_menu = al_load_bitmap("C:\\Users\\Andres\\Desktop\\C\\Prueba de allegro\\fondo\\fondo.png");
    if (!fondo_menu) { fprintf(stderr, "Error cargando fondo.png\n"); exit(1); }

    musica_menu = al_load_sample("C:\\Users\\Andres\\Desktop\\C\\Prueba de allegro\\musica\\HZS.ogg");
    if (!musica_menu) { fprintf(stderr, "Error cargando HZS.ogg\n"); exit(1); }

    musica_inst = al_create_sample_instance(musica_menu);
    al_attach_sample_instance_to_mixer(musica_inst, al_get_default_mixer());
    al_set_sample_instance_playmode(musica_inst, ALLEGRO_PLAYMODE_LOOP);
    al_play_sample_instance(musica_inst);
}

MenuOption menu_run(ALLEGRO_DISPLAY* display) {
    ALLEGRO_EVENT_QUEUE* queue = al_create_event_queue();
    ALLEGRO_TIMER*        timer = al_create_timer(1.0/60.0);

    al_register_event_source(queue, al_get_display_event_source(display));
    al_register_event_source(queue, al_get_timer_event_source(timer));
    al_register_event_source(queue, al_get_keyboard_event_source());

    const char* opciones[] = { "Jugar", "Ranking", "Salir" };
    int selected = 0;

    al_start_timer(timer);
    while (1) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(queue, &ev);

        if (ev.type == ALLEGRO_EVENT_TIMER) {
            // Dibujo de fondo y opciones
            al_clear_to_color(al_map_rgb(0,0,0));
            al_draw_bitmap(fondo_menu, 0, 0, 0);

            int x = 270, y = 550;
            for (int i = 0; i < 3; i++) {
                ALLEGRO_COLOR c = (i==selected)
                    ? al_map_rgb(255,255,0)
                    : al_map_rgb(255,255,255);
                al_draw_text(font, c, x, y + i*50, ALLEGRO_ALIGN_LEFT, opciones[i]);
            }
            al_flip_display();
        }
        else if (ev.type == ALLEGRO_EVENT_KEY_DOWN) {
            switch (ev.keyboard.keycode) {
                case ALLEGRO_KEY_UP:
                    selected = (selected + 2) % 3;
                    break;
                case ALLEGRO_KEY_DOWN:
                    selected = (selected + 1) % 3;
                    break;
                case ALLEGRO_KEY_ENTER:
                case ALLEGRO_KEY_SPACE:
                    // Detener timer pero no destruir cola aún
                    al_stop_timer(timer);

                    if (selected == 0) {
                        // “Jugar”
                        obtener_nombre(display);

                        // Dar tiempo a Allegro para procesar el KEY_UP pendiente
                        al_rest(0.05);
                        al_flush_event_queue(queue);

                        // Ahora sí destruyo timer y queue limpio
                        al_destroy_timer(timer);
                        al_destroy_event_queue(queue);

                        return MENU_OPTION_PLAY;
                    }
                    else if (selected == 1) {
                        // “Ranking”
                        mostrar_ranking(display);

                        // Reiniciar timer y cola para seguir en el menú
                        queue = al_create_event_queue();
                        timer = al_create_timer(1.0/60.0);
                        al_register_event_source(queue, al_get_display_event_source(display));
                        al_register_event_source(queue, al_get_timer_event_source(timer));
                        al_register_event_source(queue, al_get_keyboard_event_source());
                        al_start_timer(timer);
                        break;
                    }
                    else {
                        // “Salir”
                        al_destroy_timer(timer);
                        al_destroy_event_queue(queue);
                        return MENU_OPTION_EXIT;
                    }

                case ALLEGRO_KEY_ESCAPE:
                    al_stop_timer(timer);
                    al_destroy_timer(timer);
                    al_destroy_event_queue(queue);
                    return MENU_OPTION_EXIT;
            }
        }
        else if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            al_stop_timer(timer);
            al_destroy_timer(timer);
            al_destroy_event_queue(queue);
            return MENU_OPTION_EXIT;
        }
    }
}

void menu_destroy(void) {
    if (musica_inst)    
    { al_stop_sample_instance(musica_inst);
    al_destroy_sample_instance(musica_inst);
    musica_inst = NULL; 
    }
    if (musica_menu)   
     { al_destroy_sample(musica_menu);
        musica_menu = NULL; 
    }
    if (fondo_menu)     
    { al_destroy_bitmap(fondo_menu);
        fondo_menu = NULL; 
    }
    if (font)
    { al_destroy_font(font);
    font= NULL;
    }
}

// --------------------------------------------------------
// Pide el nombre y guarda en player.name
static void obtener_nombre(ALLEGRO_DISPLAY* display) {
    ALLEGRO_EVENT_QUEUE* q = al_create_event_queue();
    al_register_event_source(q, al_get_keyboard_event_source());

    al_flush_event_queue(q);

    ALLEGRO_FONT* prompt_font = al_load_font("arial.ttf", 24, 0);
    if (!prompt_font) { fprintf(stderr, "Error cargando arial.ttf\n"); exit(1); }

    char name[26] = {0};
    int pos = 0;
    bool done = false;

    while (!done) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(q, &ev);

        if (ev.type == ALLEGRO_EVENT_KEY_CHAR) {
            char c = ev.keyboard.unichar;
            if (c >= 32 && c <= 126 && pos < 25) {
                name[pos++] = c;
                name[pos]   = '\0';
            }
        }
        else if (ev.type == ALLEGRO_EVENT_KEY_DOWN) {
            if (ev.keyboard.keycode == ALLEGRO_KEY_BACKSPACE && pos > 0) {
                name[--pos] = '\0';
            }
            else if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER && pos > 0) {
                done = true;
            }
            else if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                done = true;
                name[0] = '\0';
            }
        }

        al_clear_to_color(al_map_rgb(0,0,0));
        al_draw_text(prompt_font, al_map_rgb(255,255,255), 50, 50, 0, "¿Cuál es tu nombre?");
        al_draw_text(prompt_font, al_map_rgb(255,255,0), 50,100, 0, name);
        al_flip_display();
    }

    strncpy(player.name, name, 25);
    player.name[25] = '\0';

    al_destroy_font(prompt_font);
    al_destroy_event_queue(q);
}

// --------------------------------------------------------
// Muestra el top 5 del ranking
static void mostrar_ranking(ALLEGRO_DISPLAY* display) {
    typedef struct { char name[26]; float score; } Entry;
    Entry entries[100];
    int count = 0;

    FILE* f = fopen("ranking.txt","r");
    if (f) {
        char buf[128];
        while (count < 100 && fgets(buf, sizeof(buf), f)) {
            if (sscanf(buf, "%25s %f", entries[count].name, &entries[count].score) == 2) {
                count++;
            }
        }
        fclose(f);
    }

    for (int i = 0; i < count-1; i++) {
        for (int j = i+1; j < count; j++) {
            if (entries[j].score > entries[i].score) {
                Entry tmp = entries[i];
                entries[i] = entries[j];
                entries[j] = tmp;
            }
        }
    }

    int to_show = count < 5 ? count : 5;

    ALLEGRO_FONT* rf = al_load_font("arial.ttf", 28, 0);
    if (!rf) rf = font;

    ALLEGRO_EVENT_QUEUE* q = al_create_event_queue();
    al_register_event_source(q, al_get_keyboard_event_source());

    while (1) {
        al_clear_to_color(al_map_rgb(0,0,0));
        al_draw_text(rf, al_map_rgb(255,255,255), 50, 50, 0, "== RANKING TOP 5 ==");
        int lh = al_get_font_line_height(rf) + 8;
        for (int i = 0; i < to_show; i++) {
            char line[128];
            snprintf(line, sizeof(line), "%d. %-10s %6.2f puntos",
                     i+1, entries[i].name, entries[i].score);
            al_draw_text(rf, al_map_rgb(255,255,255), 50, 120 + i*lh, 0, line);
        }
        al_flip_display();

        ALLEGRO_EVENT ev;
        al_wait_for_event(q, &ev);
        if (ev.type == ALLEGRO_EVENT_KEY_DOWN &&
           (ev.keyboard.keycode == ALLEGRO_KEY_ENTER ||
            ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE)) {
            break;
        }
    }

    al_destroy_event_queue(q);
    if (rf != font) al_destroy_font(rf);
}
