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
#include <amxt/amxt_cmd.h>

#include "test_cmd.h"

#define UNUSED __attribute__((unused))

void test_can_parse_cmd_line(UNUSED void** state) {
    char* cmd = strdup("!addonn module cmd arg1 \"arg2a,ARG2b\" {param = 'text'}");
    amxc_var_t parts;
    uint32_t count = 0;
    char* txt = NULL;

    amxc_var_init(&parts);
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 21);
    assert_int_equal(amxt_cmd_count_parts(&parts), 21);
    assert_false(amxt_cmd_is_empty(&parts));

    txt = amxt_cmd_pop_part(&parts);
    while(txt != NULL) {
        count++;
        free(txt);
        txt = amxt_cmd_pop_part(&parts);
    }
    free(txt);
    assert_int_equal(count, 14);
    assert_true(amxt_cmd_is_empty(&parts));
    free(cmd);

    cmd = strdup("!1 'text!text'");
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 5);
    assert_int_equal(amxt_cmd_count_parts(&parts), 5);
    free(cmd);

    txt = amxt_cmd_pop_part(&parts);
    count = 0;
    while(txt != NULL) {
        count++;
        free(txt);
        txt = amxt_cmd_pop_part(&parts);
    }
    free(txt);
    assert_int_equal(count, 4);

    cmd = strdup("'!'hallo");
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 4);
    assert_int_equal(amxt_cmd_count_parts(&parts), 4);
    amxc_var_clean(&parts);
    free(cmd);

    cmd = strdup("hallo!");
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 2);
    amxc_var_clean(&parts);
    free(cmd);

    cmd = strdup("'hallo world'");
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 3);
    amxc_var_clean(&parts);
    free(cmd);

    cmd = strdup("! test");
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 2);
    amxc_var_clean(&parts);
    free(cmd);

    assert_null(amxt_cmd_pop_part(NULL));
    assert_int_equal(amxt_cmd_count_parts(NULL), 0);
    amxc_var_clean(&parts);
    amxc_var_set_type(&parts, AMXC_VAR_ID_LIST);
    assert_null(amxt_cmd_pop_part(&parts));
    assert_int_equal(amxt_cmd_count_parts(&parts), 0);
    amxc_var_clean(&parts);
    assert_null(amxt_cmd_pop_part(&parts));
    assert_int_equal(amxt_cmd_count_parts(&parts), 0);
}

void test_can_get_words(UNUSED void** state) {
    char* cmd = strdup("!addonn module cmd arg1 \"arg2a,ARG2b\" {param = 'text'}");
    amxc_var_t parts;
    uint32_t count = 0;
    char* txt = NULL;

    amxc_var_init(&parts);
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 21);
    assert_false(amxt_cmd_is_empty(&parts));

    count = amxt_cmd_count_words(&parts);
    assert_int_equal(count, 6);
    assert_false(amxt_cmd_is_empty(&parts));

    txt = amxt_cmd_pop_word(&parts);
    count = 0;
    while(txt != NULL) {
        count++;
        free(txt);
        txt = amxt_cmd_pop_word(&parts);
    }
    free(txt);
    assert_true(amxt_cmd_is_empty(&parts));
    assert_int_equal(count, 6);

    assert_null(amxt_cmd_pop_word(NULL));
    assert_int_equal(amxt_cmd_count_words(NULL), 0);
    amxc_var_clean(&parts);
    assert_null(amxt_cmd_pop_word(&parts));
    assert_int_equal(amxt_cmd_count_words(&parts), 0);
    amxc_var_set_type(&parts, AMXC_VAR_ID_LIST);
    assert_int_equal(amxt_cmd_count_words(&parts), 0);
    amxc_var_clean(&parts);

    free(cmd);
}

void test_can_get_last_word(UNUSED void** state) {
    char* cmd = strdup("!addonn module cmd arg1 \"arg2a,ARG2b\" {param = 'text'}");
    amxc_var_t parts;
    char* txt = NULL;

    amxc_var_init(&parts);
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 21);
    assert_false(amxt_cmd_is_empty(&parts));
    assert_int_equal(amxt_cmd_count_words(&parts), 6);

    assert_int_equal(amxt_cmd_last_word_size(&parts), 14);
    txt = amxt_cmd_take_last_word(&parts);
    assert_string_equal(txt, "{param = text}");
    free(txt);
    assert_int_equal(amxt_cmd_count_words(&parts), 5);

    assert_null(amxt_cmd_take_last_word(NULL));
    assert_int_equal(amxt_cmd_last_word_size(NULL), 0);
    amxc_var_clean(&parts);
    assert_null(amxt_cmd_take_last_word(&parts));
    assert_int_equal(amxt_cmd_last_word_size(&parts), 0);
    amxc_var_set_type(&parts, AMXC_VAR_ID_LIST);
    assert_int_equal(amxt_cmd_take_last_word(&parts), 0);
    assert_int_equal(amxt_cmd_last_word_size(&parts), 0);
    amxc_var_clean(&parts);

    free(cmd);
}

void test_can_get_words_until_separator(UNUSED void** state) {
    char* cmd = strdup("!addonn module cmd arg1 {param = 'text'}");
    amxc_var_t parts;
    char* txt = NULL;

    amxc_var_init(&parts);
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 17);
    assert_false(amxt_cmd_is_empty(&parts));

    txt = amxt_cmd_pop_parts_until(&parts, "{");
    assert_string_equal(txt, "!addonn module cmd arg1");
    free(txt);

    amxc_var_clean(&parts);
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 17);
    assert_false(amxt_cmd_is_empty(&parts));

    txt = amxt_cmd_pop_parts_until(&parts, NULL);
    assert_string_equal(txt, "!addonn module cmd arg1 {param = 'text'}");
    free(txt);

    assert_null(amxt_cmd_pop_parts_until(NULL, "{"));
    amxc_var_clean(&parts);
    assert_null(amxt_cmd_pop_parts_until(&parts, "{"));
    amxc_var_set_type(&parts, AMXC_VAR_ID_LIST);
    assert_null(amxt_cmd_pop_parts_until(&parts, "{"));
    amxc_var_clean(&parts);

    free(cmd);
}

void test_can_strip_leading_and_trailing_spaces(UNUSED void** state) {
    char* cmd = strdup("  a  b  ");
    amxc_var_t parts;

    amxc_var_init(&parts);
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 4);
    assert_false(amxt_cmd_is_empty(&parts));

    amxt_cmd_trim(&parts, ' ');
    assert_int_equal(amxc_llist_size(&parts.data.vl), 3);
    assert_false(amxt_cmd_is_empty(&parts));

    amxt_cmd_trim(NULL, ' ');
    assert_true(amxt_cmd_is_empty(NULL));
    amxc_var_clean(&parts);
    amxt_cmd_trim(&parts, ' ');
    assert_true(amxt_cmd_is_empty(&parts));
    free(cmd);
}

void test_count_separators(UNUSED void** state) {
    char* cmd = strdup("a,b,[c,d],e,'f,g', [ a , b ]");
    amxc_var_t parts;

    amxc_var_init(&parts);
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 26);
    assert_int_equal(amxt_cmd_count_separators(&parts, ','), 7);
    assert_int_equal(amxt_cmd_count_words(&parts), 2);

    amxc_var_clean(&parts);
    free(cmd);

    cmd = strdup("a b [c d] e 'f g' [ a  b ]");
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 23);
    assert_int_equal(amxt_cmd_count_separators(&parts, ' '), 9);
    assert_int_equal(amxt_cmd_count_words(&parts), 6);

    assert_int_equal(amxt_cmd_count_separators(NULL, ' '), 0);
    amxc_var_clean(&parts);
    assert_int_equal(amxt_cmd_count_separators(&parts, ' '), 0);
    free(cmd);
}

void test_remove_until(UNUSED void** state) {
    char* cmd = strdup("a command { arg1, arg2 }");
    amxc_var_t parts;
    char* txt = NULL;

    amxc_var_init(&parts);
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 12);
    assert_int_equal(amxt_cmd_count_words(&parts), 3);

    amxt_cmd_remove_until(&parts, "{");
    assert_int_equal(amxt_cmd_count_words(&parts), 3);
    txt = amxt_cmd_pop_word(&parts);
    assert_string_equal(txt, "arg1,");
    free(txt);
    txt = amxt_cmd_pop_word(&parts);
    assert_string_equal(txt, "arg2");
    free(txt);

    amxt_cmd_remove_until(NULL, "{");
    amxt_cmd_remove_until(&parts, NULL);
    amxc_var_clean(&parts);
    amxt_cmd_remove_until(&parts, "{");
    free(cmd);
}

void test_remove_last_part(UNUSED void** state) {
    char* cmd = strdup("a command { arg1, arg2 }");
    amxc_var_t parts;
    char* txt = NULL;

    amxc_var_init(&parts);
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 12);
    assert_int_equal(amxt_cmd_count_words(&parts), 3);

    assert_int_equal(amxt_cmd_last_part_size(&parts), 1);
    txt = amxt_cmd_take_last_part(&parts);
    assert_int_equal(amxt_cmd_count_words(&parts), 3);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 11);
    assert_string_equal(txt, "}");
    free(txt);

    assert_int_equal(amxt_cmd_last_part_size(&parts), 0);
    txt = amxt_cmd_take_last_part(&parts);
    assert_int_equal(amxt_cmd_count_words(&parts), 3);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 10);
    assert_string_equal(txt, "");
    free(txt);

    assert_int_equal(amxt_cmd_last_part_size(&parts), 4);
    txt = amxt_cmd_take_last_part(&parts);
    assert_int_equal(amxt_cmd_count_words(&parts), 3);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 9);
    assert_string_equal(txt, "arg2");
    free(txt);

    assert_int_equal(amxt_cmd_last_part_size(&parts), 0);
    txt = amxt_cmd_take_last_part(&parts);
    assert_int_equal(amxt_cmd_count_words(&parts), 3);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 8);
    assert_string_equal(txt, "");
    free(txt);

    assert_int_equal(amxt_cmd_last_part_size(&parts), 1);
    txt = amxt_cmd_take_last_part(&parts);
    assert_int_equal(amxt_cmd_count_words(&parts), 3);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 7);
    assert_string_equal(txt, ",");
    free(txt);

    assert_int_equal(amxt_cmd_last_part_size(&parts), 4);
    txt = amxt_cmd_take_last_part(&parts);
    assert_int_equal(amxt_cmd_count_words(&parts), 3);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 6);
    assert_string_equal(txt, "arg1");
    free(txt);

    assert_null(amxt_cmd_take_last_part(NULL));
    assert_int_equal(amxt_cmd_last_part_size(NULL), 0);
    amxc_var_clean(&parts);
    assert_null(amxt_cmd_take_last_part(&parts));
    assert_int_equal(amxt_cmd_last_part_size(&parts), 0);

    free(cmd);
}

void test_can_complete_path(UNUSED void** state) {
    char* cmd = strdup("");
    amxc_var_t parts;
    amxc_var_t words;

    amxc_var_init(&parts);
    amxc_var_init(&words);
    amxc_var_set_type(&words, AMXC_VAR_ID_LIST);

    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    amxt_cmd_complete_path("", &parts, &words);
    assert_int_equal(amxc_var_type_of(&words), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&words.data.vl), 6);
    amxc_var_clean(&parts);
    amxc_var_clean(&words);
    amxc_var_set_type(&words, AMXC_VAR_ID_LIST);
    free(cmd);

    cmd = strdup("./testd");
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    amxt_cmd_complete_path("", &parts, &words);
    assert_int_equal(amxc_var_type_of(&words), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&words.data.vl), 1);
    amxc_var_clean(&parts);
    amxc_var_clean(&words);
    amxc_var_set_type(&words, AMXC_VAR_ID_LIST);
    free(cmd);

    cmd = strdup("./testdata/");
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    amxt_cmd_complete_path("", &parts, &words);
    assert_int_equal(amxc_var_type_of(&words), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&words.data.vl), 2);
    amxc_var_clean(&parts);
    amxc_var_clean(&words);
    amxc_var_set_type(&words, AMXC_VAR_ID_LIST);
    free(cmd);

    cmd = strdup("hello test ./testdata/");
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    amxt_cmd_complete_path("", &parts, &words);
    assert_int_equal(amxc_var_type_of(&words), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&words.data.vl), 2);
    amxc_var_clean(&parts);
    amxc_var_clean(&words);
    amxc_var_set_type(&words, AMXC_VAR_ID_LIST);
    free(cmd);

    amxt_cmd_complete_path("", NULL, &words);
    amxc_var_set_type(&parts, AMXC_VAR_ID_LIST);
    amxt_cmd_complete_path("", &parts, NULL);
    amxt_cmd_complete_path("", &parts, &words);
    amxc_var_clean(&words);
    amxt_cmd_complete_path("", &parts, &words);
    amxc_var_clean(&parts);
    amxt_cmd_complete_path("", &parts, &words);
}

void test_can_add_parts(UNUSED void** state) {
    char* cmd = strdup(" module ");
    amxc_var_t parts;

    amxc_var_init(&parts);
    assert_int_equal(amxt_cmd_parse_line(cmd, strlen(cmd), &parts, NULL), 0);
    assert_int_equal(amxc_var_type_of(&parts), AMXC_VAR_ID_LIST);
    assert_int_equal(amxc_llist_size(&parts.data.vl), 2);
    assert_int_equal(amxt_cmd_count_parts(&parts), 2);
    assert_false(amxt_cmd_is_empty(&parts));

    assert_int_equal(amxt_cmd_append_part(&parts, "load"), 0);
    assert_int_equal(amxt_cmd_prepend_part(&parts, "!addon"), 0);
    assert_int_equal(amxt_cmd_count_parts(&parts), 4);

    free(cmd);
    amxc_var_clean(&parts);
}