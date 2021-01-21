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
#include <amxt/amxt_il.h>

#include "test_il.h"

#define UNUSED __attribute__((unused))

void test_il_new_delete(UNUSED void** state) {
    amxt_il_t* il = NULL;

    assert_int_not_equal(amxt_il_new(NULL, 0), 0);
    assert_int_equal(amxt_il_new(&il, 0), 0);
    assert_int_equal(il->cursor_pos, 0);
    assert_int_equal(il->mode, amxc_string_insert);

    assert_ptr_not_equal(il, NULL);
    amxt_il_delete(NULL);
    amxt_il_delete(&il);
    assert_ptr_equal(il, NULL);
}

void test_il_init_clean_reset(UNUSED void** state) {
    amxt_il_t il;

    assert_int_not_equal(amxt_il_init(NULL, 0), 0);
    assert_int_equal(amxt_il_init(&il, 0), 0);
    assert_int_equal(il.cursor_pos, 0);
    assert_int_equal(il.mode, amxc_string_insert);

    amxt_il_clean(NULL);
    amxt_il_reset(NULL);
    amxt_il_reset(&il);
    amxt_il_clean(&il);
}

void test_il_insert_block(UNUSED void** state) {
    amxt_il_t il;

    assert_int_equal(amxt_il_init(&il, 0), 0);

    assert_int_not_equal(amxt_il_insert_block(NULL, "", 0), 0);
    assert_int_not_equal(amxt_il_insert_block(&il, NULL, 0), 0);

    assert_int_equal(amxt_il_insert_block(&il, "", 0), 0);
    assert_int_equal(il.cursor_pos, 0);
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 0), 0);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 0), "");

    assert_int_equal(amxt_il_insert_block(&il, "1234567890", 10), 0);
    assert_int_equal(il.cursor_pos, 10);
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 0), 10);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 0), "1234567890");

    assert_int_equal(amxt_il_move_cursor(&il, -2), 8);
    assert_int_equal(amxt_il_insert_block(&il, "ab", 2), 0);
    assert_int_equal(il.cursor_pos, 10);
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 0), 12);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 0), "12345678ab90");

    amxt_il_reset(&il);
    assert_int_equal(il.cursor_pos, 0);
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 0), 0);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 0), "");

    assert_int_equal(amxt_il_insert_block(&il, "1234567890", 10), 0);
    assert_int_equal(amxt_il_move_cursor(&il, -2), 8);
    assert_int_equal(amxt_il_set_mode(&il, amxc_string_overwrite), 0);
    assert_int_equal(amxt_il_insert_block(&il, "abc", 3), 0);
    assert_int_equal(il.cursor_pos, 11);
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 0), 11);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 0), "12345678abc");

    amxt_il_clean(&il);
}

void test_il_remove_char(UNUSED void** state) {
    amxt_il_t il;

    assert_int_equal(amxt_il_init(&il, 0), 0);

    assert_int_not_equal(amxt_il_remove_char(NULL, amxt_il_keep_cursor_pos), 0);

    assert_int_equal(amxt_il_insert_block(&il, "1234567890", 10), 0);
    assert_int_equal(il.cursor_pos, 10);
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 0), 10);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 0), "1234567890");

    assert_int_equal(amxt_il_move_cursor(&il, -2), 8);
    assert_int_equal(amxt_il_remove_char(&il, amxt_il_keep_cursor_pos), 0);
    assert_int_equal(il.cursor_pos, 8);
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 0), 9);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 0), "123456780");

    assert_int_equal(amxt_il_remove_char(&il, amxt_il_no_flags), 0);
    assert_int_equal(il.cursor_pos, 7);
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 0), 8);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 0), "12345670");

    assert_int_equal(amxt_il_move_cursor(&il, 10), 8);
    assert_int_equal(amxt_il_remove_char(&il, amxt_il_keep_cursor_pos), 0);
    assert_int_equal(il.cursor_pos, 8);
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 0), 8);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 0), "12345670");

    assert_int_equal(amxt_il_move_cursor(&il, -10), 0);
    assert_int_equal(amxt_il_remove_char(&il, amxt_il_no_flags), 0);
    assert_int_equal(il.cursor_pos, 0);
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 0), 8);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 0), "12345670");

    amxt_il_clean(&il);
}

void test_il_cursor_pos(UNUSED void** state) {
    amxt_il_t il;

    assert_int_equal(amxt_il_init(&il, 0), 0);

    assert_int_equal(amxt_il_set_cursor_pos(NULL, 100), 0);
    assert_int_equal(amxt_il_move_cursor(NULL, 100), 0);
    assert_int_equal(amxt_il_move_cursor(NULL, -100), 0);

    assert_int_equal(amxt_il_insert_block(&il, "1234567890", 10), 0);
    assert_int_equal(il.cursor_pos, 10);
    assert_int_equal(amxt_il_set_cursor_pos(&il, 0), 0);
    assert_int_equal(il.cursor_pos, 0);

    assert_int_equal(amxt_il_set_cursor_pos(&il, 50), 10);
    assert_int_equal(il.cursor_pos, 10);

    assert_int_equal(amxt_il_set_cursor_pos(&il, 5), 5);
    assert_int_equal(il.cursor_pos, 5);

    amxt_il_clean(&il);
}

void test_il_text(UNUSED void** state) {
    amxt_il_t il;

    assert_int_equal(amxt_il_init(&il, 0), 0);

    assert_ptr_equal(amxt_il_text(NULL, amxt_il_no_flags, 0), NULL);
    assert_ptr_equal(amxt_il_text(NULL, amxt_il_text_after_cursor, 0), NULL);
    assert_ptr_equal(amxt_il_text(NULL, amxt_il_no_flags, 100), NULL);
    assert_ptr_equal(amxt_il_text(NULL, amxt_il_text_after_cursor, 100), NULL);

    assert_int_equal(amxt_il_text_length(NULL, amxt_il_no_flags, 0), 0);
    assert_int_equal(amxt_il_text_length(NULL, amxt_il_text_after_cursor, 0), 0);
    assert_int_equal(amxt_il_text_length(NULL, amxt_il_no_flags, 100), 0);
    assert_int_equal(amxt_il_text_length(NULL, amxt_il_text_after_cursor, 100), 0);

    assert_int_equal(amxt_il_insert_block(&il, "1234567890", 10), 0);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 0), "1234567890");
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 0), 10);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 5), "67890");
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 5), 5);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 50), "");
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 50), 0);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, -10), "1234567890");
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, -10), 10);

    assert_int_equal(amxt_il_set_cursor_pos(&il, 5), 5);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 0), "1234567890");
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 0), 10);
    assert_string_equal(amxt_il_text(&il, amxt_il_text_after_cursor, 0), "67890");
    assert_int_equal(amxt_il_text_length(&il, amxt_il_text_after_cursor, 0), 5);
    assert_string_equal(amxt_il_text(&il, amxt_il_no_flags, 2), "34567890");
    assert_int_equal(amxt_il_text_length(&il, amxt_il_no_flags, 2), 8);
    assert_string_equal(amxt_il_text(&il, amxt_il_text_after_cursor, 2), "890");
    assert_int_equal(amxt_il_text_length(&il, amxt_il_text_after_cursor, 2), 3);

    amxt_il_clean(&il);
}

void test_il_mode(UNUSED void** state) {
    amxt_il_t il;

    assert_int_equal(amxt_il_mode(NULL), 0);
    assert_int_not_equal(amxt_il_set_mode(NULL, amxc_string_overwrite), 0);

    assert_int_equal(amxt_il_init(&il, 0), 0);

    assert_int_equal(amxt_il_mode(&il), amxc_string_insert);
    assert_int_equal(amxt_il_set_mode(&il, amxc_string_overwrite), 0);
    assert_int_equal(amxt_il_mode(&il), amxc_string_overwrite);

    amxt_il_clean(&il);
}
