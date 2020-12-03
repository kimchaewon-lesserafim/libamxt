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
#include <amxt/amxt_history.h>

#include "test_history.h"

#define UNUSED __attribute__((unused))

#define LARGE_TEXT "12345678901234567890123456789012345678901234567890" \
    "12345678901234567890123456789012345678901234567890" \
    "12345678901234567890123456789012345678901234567890" \
    "12345678901234567890123456789012345678901234567890" \
    "12345678901234567890123456789012345678901234567890" \
    "12345678901234567890123456789012345678901234567890" \
    "12345678901234567890123456789012345678901234567890" \
    "12345678901234567890123456789012345678901234567890" \
    "12345678901234567890123456789012345678901234567890" \
    "12345678901234567890123456789012345678901234567890" \
    "12345678901234567890123456789012345678901234567890"

void test_history_init_clean(UNUSED void** state) {
    amxt_hist_t history;

    assert_int_not_equal(amxt_hist_init(NULL), 0);
    assert_int_equal(amxt_hist_init(&history), 0);
    assert_int_equal(history.current_pos, 0);
    assert_ptr_equal(amxc_var_get_index(&history.history, 0, AMXC_VAR_FLAG_DEFAULT), NULL);

    amxt_hist_clean(NULL);
    amxt_hist_clean(&history);
}

void test_history_add(UNUSED void** state) {
    amxt_hist_t history;
    amxc_var_t* var_txt = NULL;
    assert_int_not_equal(amxt_hist_add(NULL, "First item"), 0);
    assert_int_equal(amxt_hist_init(&history), 0);

    assert_int_equal(history.current_pos, 0);
    assert_ptr_equal(amxc_var_get_index(&history.history, 0, AMXC_VAR_FLAG_DEFAULT), NULL);
    assert_int_equal(amxt_hist_add(&history, "First item"), 0);
    assert_ptr_not_equal(amxc_var_get_index(&history.history, 0, AMXC_VAR_FLAG_DEFAULT), NULL);
    assert_int_equal(amxt_hist_add(&history, "Second item"), 0);
    assert_ptr_not_equal(amxc_var_get_index(&history.history, 1, AMXC_VAR_FLAG_DEFAULT), NULL);
    assert_int_equal(amxc_llist_size(&history.history.data.vl), 2);
    assert_int_equal(history.current_pos, 0);
    assert_int_not_equal(amxt_hist_add(&history, NULL), 0);

    var_txt = amxc_var_get_index(&history.history, 0, AMXC_VAR_FLAG_DEFAULT);
    assert_ptr_not_equal(var_txt, NULL);
    assert_string_equal(amxc_var_constcast(cstring_t, var_txt), "Second item");

    var_txt = amxc_var_get_index(&history.history, 1, AMXC_VAR_FLAG_DEFAULT);
    assert_ptr_not_equal(var_txt, NULL);
    assert_string_equal(amxc_var_constcast(cstring_t, var_txt), "First item");

    amxt_hist_clean(NULL);
    amxt_hist_clean(&history);
}

void test_history_set_pos(UNUSED void** state) {
    amxt_hist_t history;

    assert_int_equal(amxt_hist_init(&history), 0);

    assert_int_equal(history.current_pos, 0);
    assert_int_not_equal(amxt_hist_set_pos(&history, 0), 0);
    assert_int_not_equal(amxt_hist_set_pos(NULL, 0), 0);
    assert_int_equal(amxt_hist_get_pos(NULL), 0);
    assert_ptr_equal(amxt_hist_get_current(NULL), NULL);

    assert_int_equal(amxt_hist_add(&history, "First item"), 0);
    assert_int_equal(amxt_hist_add(&history, "Second item"), 0);
    assert_int_equal(amxt_hist_add(&history, "Third item"), 0);
    assert_int_equal(amxc_llist_size(&history.history.data.vl), 3);
    assert_int_equal(history.current_pos, 0);

    assert_int_not_equal(amxt_hist_set_pos(&history, 10), 0);

    assert_string_equal(amxt_hist_get_current(&history), "Third item");
    assert_int_equal(amxc_llist_size(&history.history.data.vl), 3);

    assert_int_equal(amxt_hist_set_pos(&history, 1), 0);
    assert_int_equal(amxt_hist_get_pos(&history), 1);
    assert_string_equal(amxt_hist_get_current(&history), "Second item");
    assert_int_equal(amxc_llist_size(&history.history.data.vl), 3);

    assert_int_equal(amxt_hist_set_pos(&history, 2), 0);
    assert_int_equal(amxt_hist_get_pos(&history), 2);
    assert_string_equal(amxt_hist_get_current(&history), "First item");
    assert_int_equal(amxc_llist_size(&history.history.data.vl), 3);

    amxt_hist_clean(&history);
}

void test_history_get_next(UNUSED void** state) {
    amxt_hist_t history;

    assert_int_equal(amxt_hist_init(&history), 0);
    assert_ptr_equal(amxt_hist_get_next(NULL), NULL);

    assert_int_equal(history.current_pos, 0);

    assert_int_equal(amxt_hist_add(&history, "First item"), 0);
    assert_int_equal(amxt_hist_add(&history, "Second item"), 0);
    assert_int_equal(amxt_hist_add(&history, "Third item"), 0);
    assert_int_equal(amxc_llist_size(&history.history.data.vl), 3);
    assert_int_equal(history.current_pos, 0);

    assert_string_equal(amxt_hist_get_current(&history), "Third item");
    assert_int_equal(amxt_hist_get_pos(&history), 0);
    assert_string_equal(amxt_hist_get_next(&history), "Second item");
    assert_int_equal(amxt_hist_get_pos(&history), 1);
    assert_string_equal(amxt_hist_get_next(&history), "First item");
    assert_int_equal(amxt_hist_get_pos(&history), 2);
    assert_int_equal(history.current_pos, 2);
    assert_ptr_equal(amxt_hist_get_next(&history), NULL);
    assert_int_equal(history.current_pos, 2);

    amxt_hist_clean(&history);
}

void test_history_get_prev(UNUSED void** state) {
    amxt_hist_t history;

    assert_int_equal(amxt_hist_init(&history), 0);
    assert_ptr_equal(amxt_hist_get_prev(NULL), NULL);

    assert_int_equal(history.current_pos, 0);

    assert_int_equal(amxt_hist_add(&history, "First item"), 0);
    assert_int_equal(amxt_hist_add(&history, "Second item"), 0);
    assert_int_equal(amxt_hist_add(&history, "Third item"), 0);
    assert_int_equal(amxc_llist_size(&history.history.data.vl), 3);
    assert_int_equal(amxt_hist_set_pos(&history, 2), 0);
    assert_int_equal(history.current_pos, 2);

    assert_string_equal(amxt_hist_get_current(&history), "First item");
    assert_string_equal(amxt_hist_get_prev(&history), "Second item");
    assert_string_equal(amxt_hist_get_prev(&history), "Third item");
    assert_int_equal(history.current_pos, 0);
    assert_ptr_equal(amxt_hist_get_prev(&history), NULL);
    assert_int_equal(history.current_pos, 0);

    amxt_hist_clean(&history);
}

void test_history_update(UNUSED void** state) {
    amxt_hist_t history;

    assert_int_equal(amxt_hist_init(&history), 0);
    assert_int_not_equal(amxt_hist_update(NULL, "text"), 0);

    assert_int_equal(amxt_hist_add(&history, "First item"), 0);
    assert_int_equal(amxt_hist_add(&history, "Second item"), 0);
    assert_int_equal(amxt_hist_add(&history, "Third item"), 0);

    assert_int_equal(amxt_hist_set_pos(&history, 2), 0);
    assert_string_equal(amxt_hist_get_current(&history), "First item");
    assert_int_equal(amxt_hist_update(&history, "2nd item"), 0);
    assert_string_equal(amxt_hist_get_current(&history), "2nd item");
    assert_int_not_equal(amxt_hist_update(&history, NULL), 0);

    amxt_hist_clean(&history);
}

void test_history_save_load(UNUSED void** state) {
    amxt_hist_t history;

    assert_int_equal(amxt_hist_init(&history), 0);
    assert_int_equal(amxt_hist_add(&history, "First item"), 0);
    assert_int_equal(amxt_hist_add(&history, "Second item"), 0);
    assert_int_equal(amxt_hist_add(&history, "Third item"), 0);
    assert_int_equal(amxc_llist_size(&history.history.data.vl), 3);

    assert_int_equal(amxt_hist_save(&history, "/tmp/amxt_hist.txt"), 0);
    assert_int_equal(amxc_llist_size(&history.history.data.vl), 3);
    assert_int_equal(amxt_hist_set_pos(&history, 2), 0);

    assert_int_equal(amxt_hist_load(&history, "/tmp/amxt_hist.txt"), 0);
    assert_int_equal(history.current_pos, 0);
    assert_int_equal(amxc_llist_size(&history.history.data.vl), 3);
    assert_string_equal(amxt_hist_get_current(&history), "Third item");
    assert_string_equal(amxt_hist_get_next(&history), "Second item");
    assert_string_equal(amxt_hist_get_next(&history), "First item");
    assert_ptr_equal(amxt_hist_get_next(&history), NULL);

    amxt_hist_clean(&history);
}

void test_history_save_fail(UNUSED void** state) {
    amxt_hist_t history;

    assert_int_not_equal(amxt_hist_save(NULL, NULL), 0);

    assert_int_equal(amxt_hist_init(&history), 0);
    assert_int_not_equal(amxt_hist_save(&history, NULL), 0);
    assert_int_not_equal(amxt_hist_save(&history, ""), 0);

    assert_int_equal(amxt_hist_add(&history, "First item"), 0);
    assert_int_equal(amxt_hist_add(&history, "Second item"), 0);
    assert_int_equal(amxt_hist_add(&history, "Third item"), 0);
    assert_int_equal(amxc_llist_size(&history.history.data.vl), 3);

    assert_int_not_equal(amxt_hist_save(&history, "/non/existing/dir/amxt_hist.txt"), 0);

    amxt_hist_clean(&history);
    assert_int_equal(amxt_hist_add(&history, LARGE_TEXT), 0);
    assert_int_equal(amxt_hist_save(&history, "/tmp/amxt_hist.txt"), 0);
    assert_int_equal(amxt_hist_load(&history, "/tmp/amxt_hist.txt"), 0);
    assert_int_equal(amxc_llist_size(&history.history.data.vl), 0);

    amxt_hist_clean(&history);
}

void test_history_load_fail(UNUSED void** state) {
    amxt_hist_t history;

    assert_int_not_equal(amxt_hist_load(NULL, NULL), 0);

    assert_int_equal(amxt_hist_init(&history), 0);
    assert_int_not_equal(amxt_hist_load(&history, NULL), 0);
    assert_int_not_equal(amxt_hist_load(&history, ""), 0);

    assert_int_not_equal(amxt_hist_load(&history, "/non/existing/dir/amxt_hist.txt"), 0);

    amxt_hist_clean(&history);
}