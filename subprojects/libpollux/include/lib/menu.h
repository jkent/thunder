/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

#include "lib/con.h"


typedef enum menu_item_type menu_item_type_t;
typedef struct menu_data menu_data_t;
typedef struct menu menu_t;
typedef struct menu_item menu_item_t;
typedef bool (*menu_action_t)(menu_data_t *menu);

enum menu_item_type {
    MENU_TEXT,
    MENU_SEPARATOR,
    MENU_SUBMENU,
    MENU_BACK,
    MENU_ACTION,
    MENU_CHECK,
    MENU_RADIO,
};

#define MENU_DISABLED   0x10
#define MENU_SKIP       0x20

enum menu_check_state {
    MENU_UNCHECKED,
    MENU_CHECKED,
    MENU_MIXED,
};

struct menu_item {
    menu_item_type_t type;
    char *text;
    menu_action_t action;
    union {
        menu_t *menu;
        struct {
            uint16_t group;
            uint16_t state;
        };
    };
};

struct menu {
    const char *title;
    int count;
    int index;
    int yscroll;
    menu_item_t items[];
};

struct menu_data {
    con_t *con;
    menu_t *root;
    menu_t *menu;
    void *user;
    menu_item_t *item;
};

menu_data_t *menu_init(con_t *con, menu_t *root);
void menu_move(menu_data_t *data, int dir);
void menu_select(menu_data_t *data);
void menu_parent(menu_data_t *data);
void menu_home(menu_data_t *data);
