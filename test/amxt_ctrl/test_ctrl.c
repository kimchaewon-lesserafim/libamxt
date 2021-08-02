/****************************************************************************
**
** - DISCLAIMER OF WARRANTY -
**
** THIS FILE IS PROVIDED "AS IS" WITHOUT WARRANTY OF ANY KIND, EITHER
** EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED TO, THE IMPLIED
** WARRANTIES OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR
** PURPOSE.
**
** THE ENTIRE RISK AS TO THE QUALITY AND PERFORMANCE OF THE SOURCE
** CODE IS WITH YOU. SHOULD THE SOURCE CODE PROVE DEFECTIVE, YOU
** ASSUME THE COST OF ALL NECESSARY SERVICING, REPAIR OR CORRECTION.
**
** - LIMITATION OF LIABILITY -
**
** IN NO EVENT UNLESS REQUIRED BY APPLICABLE LAW OR AGREED TO IN
** WRITING WILL ANY COPYRIGHT HOLDER, OR ANY OTHER PARTY WHO MODIFIES
** AND/OR DISTRIBUTES THE SOURCE CODE, BE LIABLE TO YOU FOR DAMAGES,
** INCLUDING ANY GENERAL, SPECIAL, INCIDENTAL OR CONSEQUENTIAL DAMAGES
** ARISING OUT OF THE USE OR INABILITY TO USE THE SOURCE CODE
** (INCLUDING BUT NOT LIMITED TO LOSS OF DATA OR DATA BEING RENDERED
** INACCURATE OR LOSSES SUSTAINED BY YOU OR THIRD PARTIES OR A FAILURE
** OF THE SOURCE CODE TO OPERATE WITH ANY OTHER PROGRAM), EVEN IF SUCH
** HOLDER OR OTHER PARTY HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH
** DAMAGES.
**
****************************************************************************/
#include <sys/time.h>
#include <sys/resource.h>

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <inttypes.h>
#include <limits.h>
#include <unistd.h>
#include <fcntl.h>
#include <cmocka.h>

#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxt/amxt_ctrl.h>

#include "test_ctrl.h"

#include <amxc/amxc_macros.h>
static char input_data[64] = "";
static bool fail = false;

ssize_t __wrap_read(int fd, void* buf, size_t count);
ssize_t __wrap_write(int fd, void* buf, size_t count);
int __wrap_isatty(int fd);
int __wrap_ttyname_r(int fd, char* buf, size_t buflen);
int __wrap_open(const char* path, int oflag, int mode);
int __real_open(const char* path, int oflag, int mode);

ssize_t __wrap_read(UNUSED int fd, void* buf, size_t count) {
    if(fail) {
        return -1;
    } else {
        size_t length = strlen(input_data);
        ssize_t bytes = count < length ? count : length;
        memcpy(buf, input_data, bytes);
        return bytes;
    }
}

ssize_t __wrap_write(UNUSED int fd, UNUSED void* buf, size_t count) {
    ssize_t bytes = count;
    return bytes;
}

int __wrap_isatty(UNUSED int fd) {
    return 1;
}

int __wrap_ttyname_r(UNUSED int fd, char* buf, size_t buflen) {
    strncpy(buf, "/tmp/test_tty", buflen);

    return 0;
}

int __wrap_open(const char* path, int oflag, int mode) {
    if(strcmp(path, "/tmp/test_tty") == 0) {
        return 0;
    }
    return __real_open(path, oflag, mode);
}

void test_tty_ctrl_noop(UNUSED void** state) {
    amxt_tty_t* tty = NULL;

    assert_int_equal(amxt_tty_open(&tty, -1), 0);
    assert_false(amxt_ctrl_key_noop(tty, amxt_key_backspace));

    amxt_tty_close(&tty);
}

void test_tty_ctrl_left_right(UNUSED void** state) {
    amxt_tty_t* tty = NULL;

    assert_int_equal(amxt_tty_open(&tty, -1), 0);
    assert_false(amxt_ctrl_key_left_right(tty, amxt_key_left));
    assert_false(amxt_ctrl_key_left_right(tty, amxt_key_right));

    strcpy(input_data, "Hello World");
    assert_int_equal(amxt_tty_read(tty), 11);

    assert_true(amxt_ctrl_key_left_right(tty, amxt_key_left));
    assert_true(amxt_ctrl_key_left_right(tty, amxt_key_right));

    amxt_tty_close(&tty);
}

void test_tty_ctrl_backspace_del(UNUSED void** state) {
    amxt_tty_t* tty = NULL;

    assert_int_equal(amxt_tty_open(&tty, -1), 0);
    assert_false(amxt_ctrl_key_backspace_del(tty, amxt_key_backspace));
    assert_false(amxt_ctrl_key_backspace_del(tty, amxt_key_delete));

    amxt_tty_close(&tty);
}

void test_tty_ctrl_home_end(UNUSED void** state) {
    amxt_tty_t* tty = NULL;

    assert_int_equal(amxt_tty_open(&tty, -1), 0);
    assert_false(amxt_ctrl_key_home_end(tty, amxt_key_home));
    assert_false(amxt_ctrl_key_home_end(tty, amxt_key_end));

    amxt_tty_close(&tty);
}

void test_tty_ctrl_insert(UNUSED void** state) {
    amxt_tty_t* tty = NULL;
    amxt_il_t* il = NULL;

    assert_int_equal(amxt_tty_open(&tty, -1), 0);
    il = amxt_tty_il(tty);
    assert_false(amxt_ctrl_key_insert(tty, amxt_key_insert));
    assert_int_equal(amxt_il_set_mode(il, amxc_string_overwrite), 0);
    assert_false(amxt_ctrl_key_insert(tty, amxt_key_insert));

    amxt_tty_close(&tty);
}

void test_tty_ctrl_new_line(UNUSED void** state) {
    amxt_tty_t* tty = NULL;
    amxt_hist_t* hist = NULL;

    assert_int_equal(amxt_tty_open(&tty, -1), 0);
    hist = amxt_tty_history(tty);
    assert_ptr_not_equal(hist, NULL);

    assert_false(amxt_ctrl_key_new_line(tty, amxt_key_newline));

    strcpy(input_data, "Hello World");
    assert_int_equal(amxt_tty_read(tty), 11);
    assert_false(amxt_ctrl_key_new_line(tty, amxt_key_newline));

    assert_int_equal(amxc_llist_size(amxc_var_constcast(amxc_llist_t, &hist->history)), 1);

    amxt_tty_close(&tty);
}

void test_tty_ctrl_tab(UNUSED void** state) {
    amxt_tty_t* tty = NULL;

    assert_int_equal(amxt_tty_open(&tty, -1), 0);
    assert_false(amxt_ctrl_key_tab(tty, amxt_key_tab));

    amxt_tty_close(&tty);
}

void test_tty_ctrl_up_down(UNUSED void** state) {
    amxt_tty_t* tty = NULL;
    amxt_il_t* il = NULL;

    assert_int_equal(amxt_tty_open(&tty, -1), 0);
    il = amxt_tty_il(tty);

    strcpy(input_data, "Hello World");
    assert_int_equal(amxt_tty_read(tty), 11);
    assert_false(amxt_ctrl_key_new_line(tty, amxt_key_newline));

    assert_false(amxt_ctrl_key_up(tty, amxt_key_up));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "Hello World");

    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "Hello World");
    assert_false(amxt_ctrl_key_down(tty, amxt_key_down));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "");

    assert_false(amxt_ctrl_key_up(tty, amxt_key_up));
    amxt_il_reset(il);
    assert_false(amxt_ctrl_key_down(tty, amxt_key_down));

    strcpy(input_data, "123456");
    assert_int_equal(amxt_tty_read(tty), 6);
    assert_false(amxt_ctrl_key_new_line(tty, amxt_key_newline));

    assert_false(amxt_ctrl_key_up(tty, amxt_key_up));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "123456");
    assert_false(amxt_ctrl_key_up(tty, amxt_key_up));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "Hello World");
    assert_false(amxt_ctrl_key_down(tty, amxt_key_down));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "123456");
    assert_false(amxt_ctrl_key_down(tty, amxt_key_down));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "");

    strcpy(input_data, "acracadabra");
    assert_int_equal(amxt_tty_read(tty), 11);
    assert_false(amxt_ctrl_key_up(tty, amxt_key_up));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "123456");
    assert_false(amxt_ctrl_key_down(tty, amxt_key_down));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "acracadabra");
    assert_false(amxt_ctrl_key_up(tty, amxt_key_up));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "123456");
    assert_false(amxt_ctrl_key_up(tty, amxt_key_up));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "Hello World");
    assert_false(amxt_ctrl_key_up(tty, amxt_key_up));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "Hello World");
    assert_false(amxt_ctrl_key_up(tty, amxt_key_up));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "Hello World");
    assert_false(amxt_ctrl_key_up(tty, amxt_key_up));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "Hello World");
    assert_false(amxt_ctrl_key_up(tty, amxt_key_up));
    assert_string_equal(amxt_il_text(il, amxt_il_no_flags, 0), "Hello World");

    amxt_tty_close(&tty);
}
