/*
 * Copyright (c) 2010 SoftAtHome
 *
 * The information and source code contained herein is the exclusive
 * property of SoftAtHome and may not be disclosed, examined, or
 * reproduced in whole or in part without explicit written authorization
 * of the copyright owner.
 *
 */

#include <signal.h>
#include <string.h>

#include <event2/event.h>

#include <amxc/amxc_string.h>
#include <amxc/amxc_variant.h>
#include <amxp/amxp_signal.h>
#include <amxp/amxp_slot.h>
#include <amxt/amxt_tty.h>

#define TTY_UNUSED __attribute__((unused))

static amxt_tty_t* tty = NULL;

static void slot_handle_line(TTY_UNUSED const char* const sig_name,
                             const amxc_var_t* const data) {

    const char* txt = amxc_var_constcast(cstring_t, amxc_var_get_key(data, "text", AMXC_VAR_FLAG_DEFAULT));
    amxt_tty_write(tty, txt, strlen(txt));
}

static void tty_read_cb(TTY_UNUSED evutil_socket_t fd, TTY_UNUSED short flags, TTY_UNUSED void* arg) {
    amxt_tty_read(tty);
}

static void signal_cb(TTY_UNUSED evutil_socket_t fd, TTY_UNUSED short event, void* arg) {
    struct event_base* base = arg;
    event_base_loopbreak(base);
}

int main(void) {
    int ret = 0;
    struct event* signal_int = NULL;
    struct event* tty_input = NULL;

    struct event_base* base = event_base_new();
    if(base == NULL) {
        exit(1);
    }

    if(amxt_tty_open(&tty, fileno(stdin)) != 0) {
        exit(2);
    }

    amxt_tty_set_prompt(tty, "Example tty> ");
    if(amxp_slot_connect(amxt_tty_sigmngr(tty), "tty:newline", slot_handle_line) != 0) {
        amxt_tty_close(&tty);
        printf("\n");
        exit(3);
    }

    signal_int = evsignal_new(base, SIGINT, signal_cb, base);
    event_add(signal_int, NULL);

    tty_input = event_new(base, amxt_tty_fd(tty), EV_READ | EV_PERSIST, tty_read_cb, NULL);
    event_add(tty_input, NULL);

    event_base_dispatch(base);

    event_del(signal_int);
    event_del(tty_input);
    event_base_free(base);

    free(signal_int);
    free(tty_input);

    amxt_tty_close(&tty);

    return ret;
}
