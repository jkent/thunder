/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "didj/buttons.h"
#include "driver/fb.h"
#include "driver/power.h"
#include "driver/timer.h"
#include "kernel.h"
#include "lib/btn.h"
#include "lib/con.h"
#include "lib/display.h"
#include "lib/menu.h"


static menu_t menu_root;
static menu_t menu_widgets;
static menu_t menu_submenu;

static bool action_poweroff(menu_data_t *data)
{
    (void) data;

    power_off();
    return true;
}

static menu_t menu_root = {
    .title = "Thunder",
    .count = 2,
    .items = {
        {
            .type = MENU_SUBMENU,
            .text = "Widgets",
            .menu = &menu_widgets,
        }, {
            .type = MENU_ACTION,
            .text = "Power off",
            .action = action_poweroff,
        },
    },
};

static menu_t menu_widgets = {
    .title = "Widgets",
    .count = 17,
    .items = {
        {
            .type = MENU_BACK,
        }, {
            .type = MENU_TEXT,
            .text = "Text",
        }, {
            .type = MENU_SEPARATOR | MENU_SKIP,
        }, {
            .type = MENU_ACTION,
            .text = "Action",
            .action = NULL,
        }, {
            .type = MENU_SUBMENU,
            .text = "Submenu",
            .menu = &menu_submenu,
        }, {
            .type = MENU_SEPARATOR | MENU_SKIP,
        }, {
            .type = MENU_CHECK,
            .text = "Check, default unchecked",
            .state = MENU_UNCHECKED,
        }, {
            .type = MENU_CHECK,
            .text = "Check, default checked",
            .state = MENU_CHECKED,
        }, {
            .type = MENU_CHECK,
            .text = "Check, default mixed",
            .state = MENU_MIXED,
        }, {
            .type = MENU_SEPARATOR | MENU_SKIP,
        }, {
            .type = MENU_RADIO,
            .text = "Radio group 0, default unchecked",
            .group = 0,
            .state = MENU_UNCHECKED,
        }, {
            .type = MENU_RADIO,
            .text = "Radio group 0, default checked",
            .group = 0,
            .state = MENU_CHECKED,
        }, {
            .type = MENU_RADIO,
            .text = "Radio group 0, default mixed",
            .group = 0,
            .state = MENU_MIXED,
        }, {
            .type = MENU_SEPARATOR | MENU_SKIP,
        }, {
            .type = MENU_RADIO,
            .text = "Radio group 1, default unchecked",
            .group = 1,
            .state = MENU_UNCHECKED,
        }, {
            .type = MENU_RADIO,
            .text = "Radio group 1, default checked",
            .group = 1,
            .state = MENU_CHECKED,
        }, {
            .type = MENU_RADIO,
            .text = "Radio group 1, default indeterminate",
            .group = 1,
            .state = MENU_MIXED,
        },
    },
};

static menu_t menu_submenu = {
    .title = "Submenu",
    .count = 4,
    .items = {
        {
            .type = MENU_BACK,
        },
        {
            .type = MENU_TEXT | MENU_DISABLED,
            .text = "Text",
        }, {
            .type = MENU_SEPARATOR | MENU_SKIP,
        }, {
            .type = MENU_ACTION,
            .text = "Action",
        },
    },
};

static void menu_task_fn(void *arg)
{
    (void) arg;

    const display_t *display = display_init();
    framebuffer_t *fb = framebuffer_init(display);
    con_t *con = con_init(fb);
    menu_data_t *menu_data = menu_init(con, &menu_root);

    button_data_t up_btn = {0};
    button_data_t down_btn = {0};
    button_data_t a_btn = {0};
    button_data_t b_btn = {0};
    button_data_t home_btn = {0};

    while (1) {
        ktask_sleep(MS_TO_KTICK(10));
        uint32_t buttons = btn_debounce(buttons_read());
        uint32_t now = timer_get_us();

        power_poll(now);
        if (btn_repeat(&up_btn, now, buttons & BIT(BTN_U & 0x1F))) {
            menu_move(menu_data, -1);
        }
        if (btn_repeat(&down_btn, now, buttons & BIT(BTN_D & 0x1F))) {
            menu_move(menu_data, 1);
        }
        if (btn_oneshot(&a_btn, now, buttons & BIT(BTN_A & 0x1F))) {
            menu_select(menu_data);
        }
        if (btn_oneshot(&b_btn, now, buttons & BIT(BTN_B & 0x1F))) {
            menu_parent(menu_data);
        }
        if (btn_oneshot(&home_btn, now, buttons & BIT(BTN_HOME & 0x1F))) {
            menu_home(menu_data);
        }
    }
}

void register_menu_task(void)
{
    static ktask_t task;
    const ktask_info_t task_info = {
        .fn = menu_task_fn,
        .name = "menu",
        .stack_size = 0x400,
    };
    ktask_register(&task, &task_info);
}
