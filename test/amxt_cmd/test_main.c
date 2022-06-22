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

#include <stdlib.h>
#include <setjmp.h>
#include <stdarg.h>
#include <cmocka.h>

#include "test_cmd.h"

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_can_parse_cmd_line),
        cmocka_unit_test(test_can_parse_cmd_line_embedded_strings),
        cmocka_unit_test(test_can_get_words),
        cmocka_unit_test(test_can_get_last_word),
        cmocka_unit_test(test_can_get_words_until_separator),
        cmocka_unit_test(test_can_strip_leading_and_trailing_spaces),
        cmocka_unit_test(test_count_separators),
        cmocka_unit_test(test_remove_until),
        cmocka_unit_test(test_remove_last_part),
        cmocka_unit_test(test_can_complete_path),
        cmocka_unit_test(test_can_add_parts),
        cmocka_unit_test(test_can_parse_short_options),
        cmocka_unit_test(test_short_options_with_value_fails_when_combined),
        cmocka_unit_test(test_can_parse_long_options),
        cmocka_unit_test(test_can_pass_valid_options),
        cmocka_unit_test(test_last_options_is_taken),
        cmocka_unit_test(test_get_option_fails_with_invalid_input),
        cmocka_unit_test(test_parse_option_print_errors),
        cmocka_unit_test(test_print_help),
        cmocka_unit_test(test_get_index),
        cmocka_unit_test(test_can_complete_help),
        cmocka_unit_test(test_can_complete_options),
        cmocka_unit_test(test_can_complete_option_value),
        cmocka_unit_test(test_complete_invalid_option),
        cmocka_unit_test(test_print_excess_args),
        cmocka_unit_test(test_can_parse_simple_table),
        cmocka_unit_test(test_can_parse_simple_array),
        cmocka_unit_test(test_can_parse_values_with_embedded_string),
        cmocka_unit_test(test_can_parse_composite_table),
        cmocka_unit_test(test_can_parse_composite_array),
        cmocka_unit_test(test_parsing_fails_when_array_not_allowed),
        cmocka_unit_test(test_parsing_fails_when_table_not_allowed),
        cmocka_unit_test(test_parsing_fails_when_missing_key),
        cmocka_unit_test(test_parsing_fails_when_no_equal),
        cmocka_unit_test(test_parsing_when_missing_value),
        cmocka_unit_test(test_parsing_composite_fails_when_not_allowed),
        cmocka_unit_test(test_parsing_fails_when_key_in_array),
        cmocka_unit_test(test_parsing_fails_when_double_key),
        cmocka_unit_test(test_parsing_fails_when_not_array_or_table),
        cmocka_unit_test(test_can_parse_primitive),
        cmocka_unit_test(test_can_get_values),
        cmocka_unit_test(test_quoted_string_is_a_string),
    };
    return cmocka_run_group_tests_name("amxt-cmd", tests, NULL, NULL);
}
