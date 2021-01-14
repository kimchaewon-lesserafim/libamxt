/****************************************************************************
**
** Copyright (c) 2020 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/

#include <sys/resource.h>

#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <fcntl.h>
#include <unistd.h>
#include <ctype.h>

#include <amxc/amxc.h>
#include <amxp/amxp.h>

#include <amxt/amxt_tty.h>
#include <amxt/amxt_ctrl.h>
#include <amxt/amxt_variant.h>

#include "amxt_assert.h"
#include "amxt_priv.h"

// array of callback functions for the ctrl keys
static amxt_ctrl_key_handler_t ctrl_handlers[] = {
    amxt_ctrl_key_backspace_del,   // amxt_key_backspace
    amxt_ctrl_key_backspace_del,   // amxt_key_delete
    amxt_ctrl_key_left_right,      // amxt_key_left
    amxt_ctrl_key_left_right,      // amxt_key_right
    amxt_ctrl_key_home_end,        // amxt_key_home
    amxt_ctrl_key_home_end,        // amxt_key_end
    amxt_ctrl_key_up,              // amxt_key_up
    amxt_ctrl_key_down,            // amxt_key_down
    amxt_ctrl_key_insert,          // amxt_key_insert
    amxt_ctrl_key_noop,            // amxt_key_page_up
    amxt_ctrl_key_noop,            // amxt_key_page_down
    amxt_ctrl_key_tab,             // amxt_key_tab
    amxt_ctrl_key_new_line,        // amxt_key_newline
    amxt_ctrl_key_noop             // amxt_key_eof
};

// handle a normal key stroke
static void amxt_handle_key_stroke(amxt_tty_t* const tty, const char* buf) {
    amxt_il_t* il = &tty->il_buffer;
    amxt_il_insert_block(il, buf, 1);

    amxt_tty_write_raw(tty,
                       amxt_il_text(il, amxt_il_text_after_cursor, -1),
                       amxt_il_text_length(il, amxt_il_text_after_cursor, -1));
    amxt_tty_cursor_move(tty,
                         -amxt_il_text_length(il, amxt_il_text_after_cursor, 0),
                         0);
}

// handle a ctrl key stroke
static void amxt_handle_ctrl_key_stroke(amxt_tty_t* const tty,
                                        const amxt_ctrl_key_sequence_t* const ctrl_seq) {
    amxt_ctrl_key_t key = ctrl_seq->key;

    if(ctrl_handlers[key](tty, key)) {
        amxt_tty_write_raw(tty,
                           ctrl_seq->seq,
                           ctrl_seq->seqlen);
    }

}

static int amxt_tty_init_signals(amxt_tty_t* const tty) {
    int retval = -1;

    when_failed(amxp_sigmngr_new(&tty->sigmngr), exit);
    when_failed(amxp_sigmngr_add_signal(tty->sigmngr, "tty:newline"), exit);
    when_failed(amxp_sigmngr_add_signal(tty->sigmngr, "tty:output"), exit);
    when_failed(amxp_sigmngr_add_signal(tty->sigmngr, "tty:close"), exit);
    when_failed(amxp_sigmngr_add_signal(tty->sigmngr, "tty:complete"), exit);
    when_failed(amxp_sigmngr_add_signal(tty->sigmngr, "tty:cmd-done"), exit);
    when_failed(amxp_sigmngr_add_signal(tty->sigmngr, "tty:log"), exit);

    retval = 0;

exit:
    return retval;
}

static int amxt_tty_init_config(amxt_tty_t* const tty) {
    int retval = -1;
    amxc_ts_t now;
    amxc_var_t* color = NULL;
    char time[64];

    when_failed(amxc_var_init(&tty->config), exit);
    when_failed(amxc_var_set_type(&tty->config, AMXC_VAR_ID_HTABLE), exit);

    color = amxc_var_add_key(amxc_htable_t, &tty->config, "color", NULL);
    amxc_var_add_key(cstring_t, color, "green", AMXT_TTY_BRIGHT_GREEN);
    amxc_var_add_key(cstring_t, color, "yellow", AMXT_TTY_BRIGHT_YELLOW);
    amxc_var_add_key(cstring_t, color, "blue", AMXT_TTY_BRIGHT_BLUE);
    amxc_var_add_key(cstring_t, color, "white", AMXT_TTY_BRIGHT_WHITE);
    amxc_var_add_key(cstring_t, color, "red", AMXT_TTY_BRIGHT_RED);
    amxc_var_add_key(cstring_t, color, "reset", AMXT_TTY_RESET);

    amxc_ts_now(&now);
    amxc_ts_format_precision(&now, time, 64, 0);
    amxc_var_add_key(cstring_t, &tty->config, "time", time);

    retval = 0;
exit:
    return retval;
}

void amxt_tty_resolve(amxc_string_t* txt, void* priv) {
    amxt_tty_t* tty = (amxt_tty_t*) priv;
    amxc_ts_t now;
    char time[64];
    amxc_var_t* var_time = NULL;

    amxc_ts_now(&now);
    amxc_ts_format_precision(&now, time, 64, 0);
    var_time = amxc_var_get_key(&tty->config, "time", AMXC_VAR_FLAG_DEFAULT);
    amxc_var_set(cstring_t, var_time, time);

    amxc_string_resolve(txt, &tty->config);
}

int amxt_tty_open(amxt_tty_t** tty, int fd) {
    int retval = -1;
    struct rlimit nofile = { 0, 0 };

    when_null(tty, exit);
    when_failed(getrlimit(RLIMIT_NOFILE, &nofile), exit);
    when_true((rlim_t) fd > nofile.rlim_max, exit);
    when_failed(fcntl(fd, F_GETFD), exit);

    when_false(isatty(fd), exit);

    *tty = (amxt_tty_t*) calloc(1, sizeof(amxt_tty_t));
    when_null(*tty, exit);

    when_failed(amxt_il_init(&(*tty)->il_buffer, 64), exit);
    when_failed(amxt_hist_init(&(*tty)->history), exit);
    when_failed(amxt_prompt_init(&(*tty)->prompt), exit);
    when_failed(amxt_prompt_set_resolver(&(*tty)->prompt,
                                         amxt_tty_resolve,
                                         *tty), exit);
    when_failed(amxt_tty_init_signals(*tty), exit);
    when_failed(amxt_tty_init_config(*tty), exit);

    tcgetattr(fd, &(*tty)->termios);
    memcpy(&(*tty)->orig_termios, &(*tty)->termios, sizeof(struct termios));
    (*tty)->termios.c_lflag &= ~ICANON;
    (*tty)->termios.c_lflag &= ~(ECHO | ECHOE | ECHOK | ECHONL);
    tcsetattr(fd, TCSANOW, &(*tty)->termios);
    (*tty)->tty_fd = fd;

    retval = 0;

exit:
    if((tty != NULL) && (retval != 0)) {
        amxt_tty_close(tty);
    }
    return retval;
}

int amxt_tty_close(amxt_tty_t** tty) {
    int retval = -1;

    when_null(tty, exit);
    when_null(*tty, exit);

    amxt_tty_writef(*tty, AMXT_TTY_RESET);

    tcsetattr((*tty)->tty_fd, TCSANOW, &(*tty)->orig_termios);

    amxc_var_clean(&(*tty)->config);
    amxt_il_clean(&(*tty)->il_buffer);
    amxt_hist_clean(&(*tty)->history);
    amxp_sigmngr_delete(&(*tty)->sigmngr);
    amxt_prompt_clean(&(*tty)->prompt);

    free(*tty);
    *tty = NULL;
    retval = 0;

exit:
    return retval;
}

int amxt_tty_fd(const amxt_tty_t* const tty) {
    return tty == NULL ? -1 : tty->tty_fd;
}

int amxt_tty_silent(amxt_tty_t* tty, bool silent) {
    int retval = -1;
    when_null(tty, exit);

    tty->silent = silent;

    retval = 0;

exit:
    return retval;
}

amxt_il_t* amxt_tty_il(amxt_tty_t* const tty) {
    return tty == NULL ? NULL : &tty->il_buffer;
}

amxp_signal_mngr_t* amxt_tty_sigmngr(amxt_tty_t* const tty) {
    return tty == NULL ? NULL : tty->sigmngr;
}

amxt_hist_t* amxt_tty_history(amxt_tty_t* const tty) {
    return tty == NULL ? NULL : &tty->history;
}

amxt_prompt_t* amxt_tty_get_prompt(amxt_tty_t* const tty) {
    return tty == NULL ? NULL : &tty->prompt;
}

int amxt_tty_set_prompt(amxt_tty_t* const tty, const char* prompt) {
    int retval = -1;
    when_null(tty, exit);

    when_failed(amxt_prompt_set(&tty->prompt, prompt), exit);

    amxt_tty_line_clear(tty, amxt_clear_line_all);
    amxt_tty_set_cursor_column(tty, 0);

    retval = 0;

exit:
    return retval;
}

int amxt_tty_show_prompt(const amxt_tty_t* const tty) {
    int retval = -1;
    when_null(tty, exit);

    amxt_tty_line_clear(tty, amxt_clear_line_all);
    amxt_tty_set_cursor_column(tty, 0);

    if(amxt_prompt_length(&tty->prompt) > 0) {
        char* prompt = amxt_prompt_get(&tty->prompt);
        amxt_tty_write_raw(tty,
                           prompt,
                           strlen(prompt));
        free(prompt);
    }

    retval = 0;

exit:
    return retval;
}

int amxt_tty_hide_prompt(const amxt_tty_t* const tty) {
    int retval = -1;
    char* prompt = NULL;
    char* new_line = NULL;

    when_null(tty, exit);

    if(amxt_prompt_length(&tty->prompt) == 0) {
        goto exit;
    }

    amxt_tty_line_clear(tty, amxt_clear_line_all);
    prompt = amxt_prompt_get(&tty->prompt);
    new_line = strchr(prompt, '\n');
    while(new_line != NULL) {
        amxt_tty_cursor_move(tty, 0, -1);
        amxt_tty_line_clear(tty, amxt_clear_line_all);
        new_line = strchr(new_line + 1, '\n');
    }
    amxt_tty_set_cursor_column(tty, 0);
    free(prompt);

    retval = 0;

exit:
    return retval;
}

ssize_t amxt_tty_read(amxt_tty_t* const tty) {
    ssize_t n = 0;
    char buf[32];

    when_null(tty, exit);
    memset(&buf, 0, 32);

    // read into buffer
    n = read(tty->tty_fd, buf, sizeof(buf) - 1);
    when_true(n <= 0, exit);
    buf[n] = 0;

    // loop over input buffer and handle key strokes
    for(int buf_pos = 0; buf_pos < n; buf_pos++) {
        amxt_ctrl_key_sequence_t* ctrl_seq = amxt_is_ctrl_sequence(buf + buf_pos);

        if(ctrl_seq) {
            buf_pos += ctrl_seq->seqlen;
            amxt_handle_ctrl_key_stroke(tty, ctrl_seq);
        } else {
            amxt_handle_key_stroke(tty, buf + buf_pos);
        }
    }

exit:
    return n;
}

void amxt_tty_trigger_cmd(amxt_tty_t* const tty,
                          amxc_string_t* cmd,
                          bool add_history) {
    amxt_il_t* il = NULL;
    const char* text = NULL;
    amxc_var_t data;

    amxc_var_init(&data);
    amxc_var_set_type(&data, AMXC_VAR_ID_HTABLE);

    when_null(tty, exit);
    when_null(cmd, exit);

    il = amxt_tty_il(tty);
    text = amxc_string_get(cmd, 0);

    if((amxc_string_text_length(cmd) > 0) && add_history) {
        amxt_hist_t* history = amxt_tty_history(tty);
        if(amxt_hist_get_pos(history) != 0) {
            amxt_hist_update(history, text);
        } else {
            if(amxt_hist_get_current(history) == NULL) {
                amxt_hist_add(amxt_tty_history(tty), text);
            } else if(strcmp(text, amxt_hist_get_current(history)) != 0) {
                amxt_hist_add(amxt_tty_history(tty), text);
            }
        }
    }

    amxt_hist_set_pos(amxt_tty_history(tty), 0);

    amxc_string_trim(cmd, NULL);
    amxt_tty_resolve(cmd, (void*) tty);
    text = amxc_string_get(cmd, 0);

    amxc_var_add_key(amxt_tty_t, &data, "tty", tty);
    amxc_var_add_key(cstring_t, &data, "text", text);

    amxt_il_reset(il);
    amxt_tty_writef(tty, "${color.reset}");
    amxt_tty_write(tty, "\n", 1);
    amxp_sigmngr_trigger_signal(amxt_tty_sigmngr(tty), "tty:newline", &data);
    amxt_tty_writef(tty, "${color.reset}");

exit:
    amxc_var_clean(&data);
    return;
}

ssize_t amxt_tty_write_raw(const amxt_tty_t* const tty,
                           const char* buf,
                           const size_t n) {
    ssize_t ssize = 0;

    when_null(tty, exit);
    when_null(buf, exit);
    when_true(n == 0, exit);

    if(!tty->silent) {
        ssize = write(tty->tty_fd, buf, n);
    }

exit:
    return ssize;
}

ssize_t amxt_tty_write(const amxt_tty_t* const tty, const char* buf, const size_t n) {
    ssize_t ssize = 0;
    amxc_string_t text;

    amxc_string_init(&text, n + 1);

    when_null(tty, exit);
    when_null(buf, exit);
    when_true(n == 0, exit);

    amxc_string_append(&text, buf, n);
    amxt_tty_resolve(&text, (void*) tty);
    ssize = amxt_tty_write_raw(tty,
                               amxc_string_get(&text, 0),
                               amxc_string_text_length(&text));

    if(ssize != 0) {
        amxc_var_t data;
        amxc_var_init(&data);
        amxc_var_push(amxc_string_t, &data, &text);
        amxp_sigmngr_trigger_signal(tty->sigmngr, "tty:output", &data);
        amxc_var_clean(&data);
    }

exit:
    amxc_string_clean(&text);
    return ssize;
}

ssize_t amxt_tty_vwritef(const amxt_tty_t* tty,
                         const char* fmt,
                         va_list args) {
    ssize_t retval = -1;
    ssize_t size_needed = 0;
    ssize_t bytes_written = 0;
    char* buffer = NULL;
    va_list copy;

    when_null(tty, exit);
    when_null(fmt, exit);

    va_copy(copy, args);
    size_needed = vsnprintf(NULL, 0, fmt, args);

    buffer = (char*) malloc(size_needed + 1);
    size_needed = vsnprintf(buffer, size_needed + 1, fmt, copy);

    bytes_written = amxt_tty_write(tty, buffer, size_needed);
    free(buffer);

    when_true(bytes_written != size_needed, exit);

    retval = bytes_written;

exit:
    return retval;
}

ssize_t amxt_tty_writef(const amxt_tty_t* tty, const char* fmt, ...) {
    ssize_t retval = -1;
    va_list args;

    when_null(tty, exit);
    when_null(fmt, exit);

    va_start(args, fmt);
    retval = amxt_tty_vwritef(tty, fmt, args);
    va_end(args);

exit:
    return retval;
}

ssize_t amxt_tty_errorf(amxt_tty_t* tty, const char* fmt, ...) {
    ssize_t retval = -1;
    va_list args;

    when_null(tty, exit);
    when_null(fmt, exit);

    amxt_tty_writef(tty, "${color.red}ERROR: ${color.reset}");

    va_start(args, fmt);
    retval = amxt_tty_vwritef(tty, fmt, args);
    va_end(args);

exit:
    return retval;
}

ssize_t amxt_tty_messagef(const amxt_tty_t* tty, const char* fmt, ...) {
    ssize_t retval = -1;
    va_list args;

    when_null(tty, exit);
    when_null(fmt, exit);

    amxt_tty_writef(tty, "${color.green}");
    va_start(args, fmt);
    retval = amxt_tty_vwritef(tty, fmt, args);
    va_end(args);
    amxt_tty_writef(tty, "${color.reset}");

exit:
    return retval;
}

int amxt_tty_cursor_move(const amxt_tty_t* const tty,
                         const int hdelta,
                         const int vdelta) {
    int retval = -1;

    when_null(tty, exit);

    if(hdelta > 0) {
        amxt_tty_writef(tty, AMXT_TTY_MOVE_RIGHT, hdelta);
    } else if(hdelta < 0) {
        amxt_tty_writef(tty, AMXT_TTY_MOVE_LEFT, -hdelta);
    }

    if(vdelta > 0) {
        amxt_tty_writef(tty, AMXT_TTY_MOVE_DOWN, vdelta);
    } else if(vdelta < 0) {
        amxt_tty_writef(tty, AMXT_TTY_MOVE_UP, -vdelta);
    }

    retval = 0;

exit:
    return retval;
}

int amxt_tty_set_cursor_column(const amxt_tty_t* const tty,
                               const int col) {
    int retval = -1;

    when_null(tty, exit);
    amxt_tty_writef(tty, AMXT_TTY_SET_COLUMN, col);

    retval = 0;

exit:
    return retval;
}

int amxt_tty_line_clear(const amxt_tty_t* const tty,
                        const amxt_tty_clear_line_t code) {
    int retval = -1;

    when_null(tty, exit);
    amxt_tty_writef(tty, AMXT_TTY_LINE_CLEAR, code);

    retval = 0;

exit:
    return retval;
}

void amxt_tty_set_ctrl_key_cb(amxt_ctrl_key_t key, amxt_ctrl_key_handler_t cb) {
    when_null(cb, exit);
    when_true(key > amxt_key_eof, exit);

    ctrl_handlers[key] = cb;

exit:
    return;
}

bool amxt_is_valid_name(const char* name) {
    bool retval = false;
    when_str_empty(name, exit);

    for(int i = 0; name[i] != 0; i++) {
        if(isalnum(name[i]) == 0) {
            if((name[i] != '_') && (name[i] != '-')) {
                goto exit;
            }
        }
    }

    retval = true;

exit:
    return retval;
}