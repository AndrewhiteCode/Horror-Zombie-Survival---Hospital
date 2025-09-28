// menu.h
#ifndef MENU_H
#define MENU_H

#include <allegro5/allegro.h>

typedef enum {
    MENU_OPTION_PLAY,
    MENU_OPTION_RANKING,
    MENU_OPTION_EXIT
} MenuOption;

void        menu_init(ALLEGRO_DISPLAY* display);
MenuOption  menu_run(ALLEGRO_DISPLAY* display);
void        menu_destroy(void);

#endif
