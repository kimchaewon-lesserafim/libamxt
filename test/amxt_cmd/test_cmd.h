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

#ifndef __TEST_CMD_H__
#define __TEST_CMD_H__

void test_can_parse_cmd_line(void** state);
void test_can_parse_cmd_line_embedded_strings(void** state);
void test_can_get_words(void** state);
void test_can_get_last_word(void** state);
void test_can_get_words_until_separator(void** state);
void test_can_strip_leading_and_trailing_spaces(void** state);
void test_count_separators(void** state);
void test_remove_until(void** state);
void test_remove_last_part(void** state);
void test_can_complete_path(void** state);
void test_can_add_parts(void** state);
void test_can_parse_short_options(void** state);
void test_short_options_with_value_fails_when_combined(void** state);
void test_can_parse_long_options(void** state);
void test_can_pass_valid_options(void** state);
void test_last_options_is_taken(void** state);
void test_get_option_fails_with_invalid_input(void** state);
void test_parse_option_print_errors(void** state);
void test_print_help(void** state);
void test_get_index(void** state);
void test_can_complete_help(void** state);
void test_can_complete_options(void** state);
void test_can_complete_option_value(void** state);
void test_complete_invalid_option(void** state);
void test_print_excess_args(void** state);
void test_can_parse_simple_table(void** state);
void test_can_parse_simple_array(void** state);
void test_can_parse_values_with_embedded_string(void** state);
void test_can_parse_composite_table(void** state);
void test_can_parse_composite_array(void** state);
void test_parsing_fails_when_array_not_allowed(void** state);
void test_parsing_fails_when_table_not_allowed(void** state);
void test_parsing_fails_when_missing_key(void** state);
void test_parsing_when_missing_value(void** state);
void test_parsing_fails_when_no_equal(void** state);
void test_parsing_composite_fails_when_not_allowed(void** state);
void test_parsing_fails_when_key_in_array(void** state);
void test_parsing_fails_when_double_key(void** state);
void test_parsing_fails_when_not_array_or_table(void** state);
void test_can_parse_primitive(void** state);
void test_can_get_values(void** state);
void test_quoted_string_is_a_string(void** state);

#endif // __TEST_CMD_H__