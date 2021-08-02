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
#include <amxt/amxt_tty.h>

#include "test_config.h"

#include <amxc/amxc_macros.h>
static char input_data[64] = "";
static bool fail = false;
static int istty = 0;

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
    return istty;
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

void test_can_claim_or_get_config_option(UNUSED void** state) {
    amxt_tty_t* tty = NULL;
    amxc_var_t* option = NULL;

    istty = 1;
    assert_int_equal(amxt_tty_open(&tty, fileno(stdin)), 0);

    option = amxt_tty_get_config(tty, "option");
    assert_null(option);
    option = amxt_tty_claim_config(tty, "option");
    assert_non_null(option);
    option = amxt_tty_get_config(tty, "option");
    assert_non_null(option);
    assert_ptr_equal(amxt_tty_claim_config(tty, "option"), option);

    assert_null(amxt_tty_claim_config(NULL, "option"));
    assert_null(amxt_tty_claim_config(tty, ""));
    assert_null(amxt_tty_claim_config(tty, NULL));
    assert_null(amxt_tty_claim_config(tty, "P&C"));

    assert_null(amxt_tty_get_config(NULL, "option"));
    assert_null(amxt_tty_get_config(tty, ""));
    assert_null(amxt_tty_get_config(tty, NULL));
    assert_null(amxt_tty_get_config(tty, "P&C"));

    amxt_tty_close(&tty);
}

void test_can_set_config_option(UNUSED void** state) {
    amxt_tty_t* tty = NULL;
    amxc_var_t value;

    amxc_var_init(&value);
    istty = 1;
    assert_int_equal(amxt_tty_open(&tty, fileno(stdin)), 0);

    assert_null(amxt_tty_get_config(tty, "option"));
    assert_int_equal(amxt_tty_set_config(tty, "option", &value), 0);
    assert_non_null(amxt_tty_get_config(tty, "option"));

    assert_int_not_equal(amxt_tty_set_config(NULL, "option", &value), 0);
    assert_int_not_equal(amxt_tty_set_config(tty, "", &value), 0);
    assert_int_not_equal(amxt_tty_set_config(tty, "P&C", &value), 0);
    assert_int_not_equal(amxt_tty_set_config(tty, NULL, &value), 0);
    assert_int_not_equal(amxt_tty_set_config(tty, "option", NULL), 0);

    amxt_tty_close(&tty);
}
