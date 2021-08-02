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
#include <amxt/amxt_variant.h>

#include "test_variant.h"

#include <amxc/amxc_macros.h>
static int istty = 0;

int __wrap_isatty(int fd);
int __wrap_ttyname_r(int fd, char* buf, size_t buflen);
int __wrap_open(const char* path, int oflag, int mode);
int __real_open(const char* path, int oflag, int mode);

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

int __wrap_isatty(UNUSED int fd) {
    return istty;
}

void test_variant_init_copy_clean(UNUSED void** state) {
    amxt_tty_t* tty = NULL;
    amxc_var_t var_tty;
    amxc_var_t copy_tty;
    const amxt_tty_t* tty2 = NULL;

    amxc_var_init(&var_tty);
    amxc_var_init(&copy_tty);

    istty = 1;
    assert_int_equal(amxt_tty_open(&tty, fileno(stdin)), 0);
    assert_ptr_not_equal(tty, NULL);

    assert_ptr_equal(amxc_var_set(amxt_tty_t, &var_tty, tty), 0);
    assert_ptr_equal(amxc_var_copy(&copy_tty, &var_tty), 0);

    tty2 = amxc_var_constcast(amxt_tty_t, &copy_tty);
    assert_ptr_equal(tty2, tty);

    amxc_var_clean(&var_tty);
    amxc_var_clean(&copy_tty);
    amxt_tty_close(&tty);
}

void test_variant_convert_to_null(UNUSED void** state) {
    amxt_tty_t* tty = NULL;
    amxc_var_t src_var;
    amxc_var_t dst_var;

    amxc_var_init(&src_var);
    amxc_var_init(&dst_var);

    istty = 1;
    assert_int_equal(amxt_tty_open(&tty, fileno(stdin)), 0);
    assert_ptr_not_equal(tty, NULL);

    assert_ptr_equal(amxc_var_set(amxt_tty_t, &src_var, tty), 0);
    assert_int_equal(amxc_var_convert(&dst_var, &src_var, AMXC_VAR_ID_NULL), 0);

    amxc_var_clean(&src_var);
    amxc_var_clean(&dst_var);
    amxt_tty_close(&tty);
}

void test_variant_convert_to_fd(UNUSED void** state) {
    amxt_tty_t* tty = NULL;
    amxc_var_t src_var;
    amxc_var_t dst_var;

    amxc_var_init(&src_var);
    amxc_var_init(&dst_var);

    istty = 1;
    assert_int_equal(amxt_tty_open(&tty, fileno(stdin)), 0);
    assert_ptr_not_equal(tty, NULL);

    assert_ptr_equal(amxc_var_set(amxt_tty_t, &src_var, tty), 0);
    assert_int_equal(amxc_var_convert(&dst_var, &src_var, AMXC_VAR_ID_FD), 0);
    assert_int_equal(amxc_var_type_of(&dst_var), AMXC_VAR_ID_FD);

    assert_int_not_equal(amxc_var_convert(&dst_var, &src_var, AMXC_VAR_ID_CUSTOM_BASE), 0);

    assert_int_equal(amxc_var_convert(&dst_var, &src_var, AMXC_VAR_ID_ANY), 0);
    assert_int_equal(amxc_var_type_of(&dst_var), AMXC_VAR_ID_FD);

    amxc_var_clean(&src_var);
    amxc_var_clean(&dst_var);
    amxt_tty_close(&tty);
}

void test_variant_take(UNUSED void** state) {
    amxt_tty_t* tty = NULL;
    const amxt_tty_t* tty2 = NULL;
    amxc_var_t var;

    amxc_var_init(&var);

    istty = 1;
    assert_int_equal(amxt_tty_open(&tty, fileno(stdin)), 0);
    assert_ptr_not_equal(tty, NULL);

    assert_ptr_equal(amxc_var_set(amxt_tty_t, &var, tty), 0);

    tty2 = amxc_var_get_const_amxt_tty_t(&var);
    assert_ptr_equal(tty2, tty);
    tty2 = amxc_var_get_const_amxt_tty_t(NULL);
    assert_ptr_equal(tty2, NULL);

    amxc_var_set(cstring_t, &var, "Hello world");
    tty2 = amxc_var_get_const_amxt_tty_t(&var);
    assert_ptr_equal(tty2, NULL);

    assert_ptr_equal(amxc_var_set(amxt_tty_t, &var, tty), 0);
    tty2 = amxc_var_take_amxt_tty_t(&var);
    assert_ptr_equal(tty2, tty);
    assert_int_equal(amxc_var_type_of(&var), AMXC_VAR_ID_NULL);
    tty2 = amxc_var_take_amxt_tty_t(NULL);
    assert_ptr_equal(tty2, NULL);

    amxc_var_set(cstring_t, &var, "Hello world");
    tty2 = amxc_var_take_amxt_tty_t(&var);
    assert_ptr_equal(tty2, NULL);

    amxc_var_clean(&var);
    amxt_tty_close(&tty);
}

void test_variant_add(UNUSED void** state) {
    amxt_tty_t* tty = NULL;
    amxc_var_t var;

    amxc_var_init(&var);

    istty = 1;
    assert_int_equal(amxt_tty_open(&tty, fileno(stdin)), 0);
    assert_ptr_not_equal(tty, NULL);

    amxc_var_set_type(&var, AMXC_VAR_ID_LIST);
    assert_ptr_not_equal(amxc_var_add_new_amxt_tty_t(&var, tty), NULL);

    amxc_var_set_type(&var, AMXC_VAR_ID_CSTRING);
    assert_ptr_equal(amxc_var_add_new_amxt_tty_t(&var, tty), NULL);

    amxc_var_set_type(&var, AMXC_VAR_ID_HTABLE);
    assert_ptr_not_equal(amxc_var_add_new_key_amxt_tty_t(&var, "key", tty), NULL);

    amxc_var_set_type(&var, AMXC_VAR_ID_CSTRING);
    assert_ptr_equal(amxc_var_add_new_key_amxt_tty_t(&var, "key", tty), NULL);

    assert_ptr_equal(amxc_var_add_new_amxt_tty_t(NULL, tty), NULL);
    assert_ptr_equal(amxc_var_add_new_key_amxt_tty_t(NULL, "key", tty), NULL);

    amxc_var_clean(&var);
    amxt_tty_close(&tty);
}
