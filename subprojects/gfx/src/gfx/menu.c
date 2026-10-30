/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "lib/macros.h"
#include "gfx/menu.h"


static void menu_update(void *user)
{
    menu_data_t *data = user;
    menu_t *menu = data->root;

    memset(data->con->mem, 0, data->con->cols * data->con->rows * 2);

    /* Draw title */
    con_setpos(data->con, 0, 0);
    con_setattr(data->con, COLOR_WHITE, COLOR_BLACK);
    con_write(data->con, menu->title, MIN(strlen(menu->title), data->con->cols - data->con->col));
    while (menu != data->menu) {
        menu = menu->items[menu->index].menu;
        con_print(data->con, " \xAF ");
        con_write(data->con, menu->title, MIN(strlen(menu->title), data->con->cols - data->con->col));
    }
    con_setpos(data->con, 0, 1);
    while (data->con->col < data->con->cols) {
        con_putch(data->con, '\xC4');
    }

    for (int i = 0; i < data->con->rows - 2; i++) {
        if (menu->yscroll + i > menu->count - 1) {
            break;
        }
        menu_item_t *item = &menu->items[menu->yscroll + i];

        con_setpos(data->con, 0, 2 + i);
        if (data->item == item) {
            con_setattr(data->con, item->type & MENU_DISABLED ? COLOR_LTGREY : COLOR_BLACK, COLOR_YELLOW);
        } else {
            con_setattr(data->con, item->type & MENU_DISABLED ? COLOR_LTGREY : COLOR_WHITE, COLOR_BLACK);
        }
        con_putch(data->con, ' ');

        switch (item->type & 0xF) {
        case MENU_TEXT:
            con_field(data->con, item->text, data->con->cols - 1);
            break;

        case MENU_SEPARATOR:
            while (data->con->col < data->con->cols - 1) {
                con_putch(data->con, '\xC4');
            }
            break;

        case MENU_SUBMENU:
            con_print(data->con, "\xF0 ");
            con_field(data->con, item->text, data->con->cols - 1);
            break;

        case MENU_BACK:
            con_print(data->con, "\x1B ");
            con_field(data->con, "Back", data->con->cols - 1);
            break;

        case MENU_ACTION:
            con_print(data->con, "\x10 ");
            con_field(data->con, item->text, data->con->cols - 1);
            break;

        case MENU_CHECK:
            switch (item->state) {
            case MENU_UNCHECKED:
                con_print(data->con, "[ ] ");
                break;
            case MENU_CHECKED:
                con_print(data->con, "[X] ");
                break;
            default:
                con_print(data->con, "[\x0F] ");
                break;
            }
            con_field(data->con, item->text, data->con->cols - 1);
            break;

        case MENU_RADIO:
            switch (item->state) {
            case MENU_UNCHECKED:
                con_print(data->con, "( ) ");
                break;
            case MENU_CHECKED:
                con_print(data->con, "(\x07) ");
                break;
            default:
                con_print(data->con, "(\x0F) ");
                break;
            }
            con_field(data->con, item->text, data->con->cols - 1);
            break;
        }
        if (data->con->col < data->con->cols) {
            con_putch(data->con, ' ');
        }
    }
}

static void select_first(menu_data_t *data)
{
    menu_t *menu = data->menu;
    int i = 0;

    data->item = NULL;
    menu->index = -1;
    for (; i < menu->count; i++) {
        if (!(menu->items[i].type & MENU_SKIP)) {
            data->item = &menu->items[i];
            menu->index = i;
            goto done;
        }
    }

done:
    if (i > menu->yscroll + data->con->rows - 3) {
        menu->yscroll = i - data->con->rows + 3;
    }
}

menu_data_t *menu_init(con_t *con, menu_t *root)
{
    static menu_data_t data;

    data.con = con;
    data.root = root;
    data.menu = root;
    select_first(&data);

    con->user = &data;
    con->update_hook = menu_update;
    return &data;
}

void menu_move(menu_data_t *data, int dir)
{
    menu_t *menu = data->menu;
    int i = menu->index + dir;

    if (dir < 0) {
        for (; i >= 0; i--) {
            if (!(menu->items[i].type & MENU_SKIP)) {
                data->item = &menu->items[i];
                menu->index = i;
                goto done;
            }
        }
        i = 0;
    }
    if (dir > 0) {
        for (; i < menu->count; i++) {
            if (!(menu->items[i].type & MENU_SKIP)) {
                data->item = &menu->items[i];
                menu->index = i;
                goto done;
            }
        }
        i = menu->count - 1;
    }

done:
    if (i > menu->yscroll + data->con->rows - 3) {
        menu->yscroll = i - data->con->rows + 3;
    }
    if (i < menu->yscroll) {
        menu->yscroll = i;
    }
}

void menu_select(menu_data_t *data)
{
    menu_t *menu = data->menu;
    menu_item_t *entry = &menu->items[menu->index];

    if (entry->type & MENU_DISABLED) {
        return;
    }

    if (entry->action && !entry->action(data)) {
        return;
    }

    switch (entry->type & 0xF) {
    case MENU_SUBMENU:
        data->menu = entry->menu;
        select_first(data);
        break;

    case MENU_BACK:
        menu_parent(data);
        break;

    case MENU_CHECK:
        if (entry->state != MENU_CHECKED) {
            entry->state = MENU_CHECKED;
        } else {
            entry->state = MENU_UNCHECKED;
        }
        break;

    case MENU_RADIO:
        if (entry->state != MENU_CHECKED) {
            for (int i = 0; i < menu->count; i++) {
                if (menu->items[i].type == MENU_RADIO && menu->items[i].group == entry->group) {
                    menu->items[i].state = MENU_UNCHECKED;
                }
            }
            entry->state = MENU_CHECKED;
        }
        break;

    case MENU_ACTION:
    default:
        break;
    }
}

void menu_parent(menu_data_t *data)
{
    if (data->menu != data->root) {
        menu_t *parent = data->root;
        while (parent->items[parent->index].menu != data->menu) {
            parent = parent->items[parent->index].menu;
        }
        data->menu = parent;
        data->item = &parent->items[parent->index];
    }
}

void menu_home(menu_data_t *data)
{
    if (data->menu != data->root) {
        data->root->index = 0;
        data->root->yscroll = 0;
        data->menu = data->root;
        select_first(data);
    }
}
