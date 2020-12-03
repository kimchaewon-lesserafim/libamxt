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

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>

#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxt/amxt_tty.h>
#include <amxt/amxt_cmd.h>

#include "amxt_priv.h"
#include "amxt_assert.h"

static amxc_string_split_status_t
amxt_cmd_build_parts(amxc_llist_t* all, amxc_var_t* cmd_parts) {

    amxc_string_split_status_t retval = AMXC_ERROR_STRING_SPLIT_INVALID_INPUT;

    bool quotes = false;
    bool shebang = false;
    amxc_string_t str_part;

    amxc_var_set_type(cmd_parts, AMXC_VAR_ID_LIST);
    amxc_string_init(&str_part, 0);

    amxc_llist_for_each(it, all) {
        amxc_string_t* part = amxc_string_from_llist_it(it);
        const char* txt_part = amxc_string_get(part, 0);

        if(amxc_string_text_length(part) == 1) {
            switch(txt_part[0]) {
            case '"':
            case '\'':
                quotes = !quotes;
                if(!quotes) {
                    if(!amxc_string_is_empty(&str_part)) {
                        amxc_string_trim(&str_part, NULL);
                        amxc_var_add(cstring_t, cmd_parts, amxc_string_get(&str_part, 0));
                        amxc_string_reset(&str_part);
                    }
                    shebang = false;
                }
                amxc_var_add(cstring_t, cmd_parts, txt_part);
                break;
            case '!':
                if(!quotes) {
                    amxc_string_append(&str_part, txt_part, amxc_string_text_length(part));
                    shebang = true;
                } else {
                    amxc_string_append(&str_part, txt_part, amxc_string_text_length(part));
                }
                break;
            case ' ':
                if(!shebang) {
                    amxc_var_add(cstring_t, cmd_parts, txt_part);
                } else {
                    shebang = false;
                }
                break;
            default:
                if(quotes || shebang) {
                    amxc_string_append(&str_part, txt_part, amxc_string_text_length(part));
                    if(shebang) {
                        amxc_string_trim(&str_part, NULL);
                        amxc_var_add(cstring_t, cmd_parts, amxc_string_get(&str_part, 0));
                        amxc_string_reset(&str_part);
                        shebang = false;
                    }
                } else {
                    amxc_var_add(cstring_t, cmd_parts, txt_part);
                }
                break;
            }
        } else {
            if(quotes || shebang) {
                amxc_string_append(&str_part, txt_part, amxc_string_text_length(part));
                if(shebang) {
                    amxc_string_trim(&str_part, NULL);
                    amxc_var_add(cstring_t, cmd_parts, amxc_string_get(&str_part, 0));
                    amxc_string_reset(&str_part);
                    shebang = false;
                }
            } else {
                amxc_var_add(cstring_t, cmd_parts, txt_part);
            }
        }
    }

    if(amxc_string_text_length(&str_part) > 0) {
        amxc_string_trim(&str_part, NULL);
        amxc_var_add(cstring_t, cmd_parts, amxc_string_get(&str_part, 0));
    }
    amxc_string_clean(&str_part);

    retval = AMXC_STRING_SPLIT_OK;

    return retval;
}

static void amxt_cmd_build_path_file(amxc_var_t* parts,
                                     amxc_string_t* path,
                                     amxc_string_t* file) {
    // clean-up
    for(uint32_t count = amxt_cmd_count_separators(parts, ' ');
        count > 0;
        count--) {
        amxt_cmd_remove_until(parts, " ");
    }

    for(uint32_t count = amxt_cmd_count_separators(parts, '/');
        count > 0;
        count--) {
        amxc_string_join_var_until(path, parts, "", "/", true);
        amxc_string_append(path, "/", 1);
    }

    amxc_string_join_var(file, parts, "");

    if(amxc_string_is_empty(path)) {
        amxc_string_setf(path, "./");
    }
}

amxc_string_split_status_t amxt_cmd_parse_line(char* txt,
                                               size_t length,
                                               amxc_var_t* parts,
                                               const char** reason) {
    amxc_string_t temp;
    amxc_string_split_status_t status = AMXC_STRING_SPLIT_OK;

    amxc_string_init(&temp, 0);
    amxc_string_push_buffer(&temp, txt, length + 1);

    status = amxc_string_split(&temp, parts, amxt_cmd_build_parts, reason);

    amxc_string_take_buffer(&temp);
    amxc_string_clean(&temp);
    return status;
}

char* amxt_cmd_pop_part(amxc_var_t* parts) {
    char* word = NULL;

    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);

    amxc_var_for_each(part, parts) {
        word = amxc_var_take(cstring_t, part);
        if((strlen(word) == 1) && isspace(word[0])) {
            free(word);
            word = NULL;
            amxc_var_delete(&part);
            continue;
        }
        amxc_var_delete(&part);
        break;
    }

exit:
    return word;
}

char* amxt_cmd_pop_parts_until(amxc_var_t* parts, const char separators[]) {
    char* word = NULL;
    amxc_string_t txt;
    size_t sep_count = separators == NULL ? 0 : strlen(separators);

    amxc_string_init(&txt, 0);
    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);

    amxc_var_for_each(part, parts) {
        word = amxc_var_take(cstring_t, part);
        if(strlen(word) == 1) {
            for(size_t i = 0; i < sep_count; i++) {
                if(separators[i] == word[0]) {
                    free(word);
                    amxc_var_delete(&part);
                    goto exit;
                }
            }
        }
        amxc_string_appendf(&txt, "%s", word);
        free(word);
        word = NULL;
        amxc_var_delete(&part);
    }

exit:
    amxc_string_trim(&txt, NULL);
    word = amxc_string_take_buffer(&txt);
    amxc_string_clean(&txt);
    return word;
}


char* amxt_cmd_take_last_part(amxc_var_t* parts) {
    char* txt = NULL;
    uint32_t size = 0;
    amxc_var_t* part = NULL;

    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);
    when_true(amxc_llist_is_empty(&parts->data.vl), exit);

    part = amxc_var_from_llist_it(amxc_llist_get_last(&parts->data.vl));
    txt = amxc_var_take(cstring_t, part);
    size = strlen(txt);
    if((size == 1) && isspace(txt[0])) {
        txt[0] = 0;
    }

    amxc_var_delete(&part);

exit:
    return txt;
}

uint32_t amxt_cmd_last_part_size(amxc_var_t* parts) {
    uint32_t size = 0;
    const char* txt = NULL;
    amxc_var_t* part = NULL;

    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);
    when_true(amxc_llist_is_empty(&parts->data.vl), exit);

    part = amxc_var_from_llist_it(amxc_llist_get_last(&parts->data.vl));
    txt = amxc_var_constcast(cstring_t, part);
    size = strlen(txt);
    if((size == 1) && isspace(txt[0])) {
        size = 0;
    }

exit:
    return size;
}

uint32_t amxt_cmd_count_parts(amxc_var_t* parts) {
    uint32_t size = 0;

    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);
    when_true(amxc_llist_is_empty(&parts->data.vl), exit);

    size = amxc_llist_size(&parts->data.vl);

exit:
    return size;
}

int amxt_cmd_prepend_part(amxc_var_t* parts, const char* word) {
    int retval = 0;
    amxc_var_t* new_word = NULL;

    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);
    when_true(word == NULL || *word == 0, exit);

    amxc_var_new(&new_word);
    amxc_var_set(cstring_t, new_word, word);

    amxc_var_set_index(parts, 0, new_word, AMXC_VAR_FLAG_DEFAULT);

    retval = 0;

exit:
    return retval;
}

int amxt_cmd_append_part(amxc_var_t* parts, const char* word) {
    int retval = 0;

    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);
    when_true(word == NULL || *word == 0, exit);

    amxc_var_add(cstring_t, parts, word);

    retval = 0;

exit:
    return retval;
}

char* amxt_cmd_pop_word(amxc_var_t* parts) {
    amxc_string_t word;
    bool done = false;
    char* txt = NULL;
    int brackets = 0;

    amxc_string_init(&word, 0);
    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);
    amxt_cmd_triml(parts, ' ');

    amxc_var_for_each(part, parts) {
        const char* str_part = amxc_var_constcast(cstring_t, part);
        if(strlen(str_part) == 1) {
            switch(str_part[0]) {
            case '"':
            case '\'':
                amxc_var_delete(&part);
                continue;
                break;
            case '[':
            case '{':
            case '(':
                brackets++;
                break;
            case ']':
            case '}':
            case ')':
                brackets--;
                break;
            case ' ':
                if(brackets == 0) {
                    done = true;
                }
                break;
            }
        }
        if(done) {
            amxc_var_delete(&part);
            break;
        }
        amxc_string_appendf(&word, "%s", str_part);
        amxc_var_delete(&part);
    }

exit:
    txt = amxc_string_take_buffer(&word);
    amxc_string_clean(&word);
    return txt;
}

char* amxt_cmd_take_last_word(amxc_var_t* parts) {
    amxc_string_t word;
    bool done = false;
    char* txt = NULL;
    int brackets = 0;

    amxc_string_init(&word, 0);
    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);

    amxc_var_for_each_reverse(part, parts) {
        const char* str_part = amxc_var_constcast(cstring_t, part);
        if(strlen(str_part) == 1) {
            switch(str_part[0]) {
            case '"':
            case '\'':
                amxc_var_delete(&part);
                continue;
                break;
            case '[':
            case '{':
            case '(':
                brackets--;
                break;
            case ']':
            case '}':
            case ')':
                brackets++;
                break;
            case ' ':
                if(brackets == 0) {
                    done = true;
                }
                break;
            }
        }
        if(done) {
            amxc_var_delete(&part);
            break;
        }
        amxc_string_prependf(&word, "%s", str_part);
        amxc_var_delete(&part);
    }

exit:
    txt = amxc_string_take_buffer(&word);
    amxc_string_clean(&word);
    return txt;
}

uint32_t amxt_cmd_last_word_size(amxc_var_t* parts) {
    uint32_t size = 0;
    amxc_string_t word;
    bool done = false;
    int brackets = 0;

    amxc_string_init(&word, 0);
    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);

    amxc_var_for_each_reverse(part, parts) {
        const char* str_part = amxc_var_constcast(cstring_t, part);
        if(strlen(str_part) == 1) {
            switch(str_part[0]) {
            case '"':
            case '\'':
                continue;
                break;
            case '[':
            case '{':
            case '(':
                brackets--;
                break;
            case ']':
            case '}':
            case ')':
                brackets++;
                break;
            case ' ':
                if(brackets == 0) {
                    done = true;
                }
                break;
            }
        }
        if(done) {
            break;
        }
        amxc_string_appendf(&word, "%s", str_part);
    }

exit:
    size = amxc_string_text_length(&word);
    amxc_string_clean(&word);
    return size;
}

uint32_t amxt_cmd_count_words(amxc_var_t* parts) {
    int brackets = 0;
    uint32_t count = 0;

    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);
    amxt_cmd_triml(parts, ' ');
    when_true(amxc_llist_is_empty(&parts->data.vl), exit);

    count = 1;
    amxc_var_for_each(part, parts) {
        const char* str_part = amxc_var_constcast(cstring_t, part);
        if(strlen(str_part) == 1) {
            switch(str_part[0]) {
            case '[':
            case '{':
            case '(':
                brackets++;
                break;
            case ']':
            case '}':
            case ')':
                brackets--;
                break;
            case ' ':
                if(brackets == 0) {
                    count++;
                }
                break;
            }
        }
    }

exit:
    return count;
}

bool amxt_cmd_is_empty(amxc_var_t* parts) {
    bool empty = true;

    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);

    empty = amxc_llist_is_empty(&parts->data.vl);

exit:
    return empty;
}

void amxt_cmd_remove_until(amxc_var_t* parts, const char* marker) {
    char* word = NULL;

    when_null(parts, exit);
    when_str_empty(marker, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);

    amxc_var_for_each(part, parts) {
        word = amxc_var_take(cstring_t, part);
        amxc_var_delete(&part);
        if(strcmp(word, marker) == 0) {
            free(word);
            word = NULL;
            break;
        }
        free(word);
        word = NULL;
    }

exit:
    return;
}

void amxt_cmd_triml(amxc_var_t* parts, const char sep) {
    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);

    amxc_var_for_each(part, parts) {
        const char* word = amxc_var_constcast(cstring_t, part);
        if((strlen(word) == 1) && (word[0] == sep)) {
            amxc_var_delete(&part);
        }
        break;
    }

exit:
    return;

}
void amxt_cmd_trimr(amxc_var_t* parts, const char sep) {
    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);

    amxc_var_for_each_reverse(part, parts) {
        const char* word = amxc_var_constcast(cstring_t, part);
        if((strlen(word) == 1) && (word[0] == sep)) {
            amxc_var_delete(&part);
        }
        break;
    }

exit:
    return;

}

void amxt_cmd_trim(amxc_var_t* parts, const char sep) {
    amxt_cmd_triml(parts, sep);
    amxt_cmd_trimr(parts, sep);
}

uint32_t amxt_cmd_count_separators(amxc_var_t* parts, const char sep) {
    uint32_t count = 0;

    when_null(parts, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);

    amxc_var_for_each(part, parts) {
        const char* word = amxc_var_constcast(cstring_t, part);
        if((strlen(word) == 1) && (word[0] == sep)) {
            count++;
        }
    }

exit:
    return count;
}

int amxt_cmd_complete_path(AMXT_UNUSED const char* function_name,
                           amxc_var_t* parts,
                           amxc_var_t* words) {
    DIR* dp;
    struct dirent* ep;
    amxc_string_t path;
    amxc_string_t filename;
    amxc_string_t comp_word;

    amxc_string_init(&path, 128);
    amxc_string_init(&filename, 64);
    amxc_string_init(&comp_word, 128);

    when_null(parts, exit);
    when_null(words, exit);
    when_true(amxc_var_type_of(parts) != AMXC_VAR_ID_LIST, exit);
    when_true(amxc_var_type_of(words) != AMXC_VAR_ID_LIST, exit);

    amxt_cmd_build_path_file(parts, &path, &filename);

    dp = opendir(amxc_string_get(&path, 0));
    when_null(dp, exit);

    for(ep = readdir(dp); ep; ep = readdir(dp)) {
        if((strcmp(ep->d_name, ".") == 0) ||
           ( strcmp(ep->d_name, "..") == 0)) {
            continue;
        }
        if(ep->d_type == DT_DIR) {
            amxc_string_setf(&comp_word, "%s%s/", amxc_string_get(&path, 0), ep->d_name);
        } else {
            amxc_string_setf(&comp_word, "%s%s", amxc_string_get(&path, 0), ep->d_name);
        }
        if(amxc_string_text_length(&filename) == 0) {
            amxc_var_add(cstring_t, words, amxc_string_get(&comp_word, 0));
            continue;
        }
        if(strncmp(ep->d_name,
                   amxc_string_get(&filename, 0),
                   amxc_string_text_length(&filename)) == 0) {

            amxc_var_add(cstring_t, words, amxc_string_get(&comp_word, 0));
        }
    }
    closedir(dp);

exit:
    amxc_string_clean(&comp_word);
    amxc_string_clean(&filename);
    amxc_string_clean(&path);
    return 0;
}

void amxt_cmd_print_help(amxt_tty_t* tty,
                         amxt_cmd_help_t* help,
                         const char* cmd) {
    int len = cmd == NULL ? 0 : strlen(cmd);

    for(int i = 0; help[i].cmd != NULL; i++) {
        if((cmd == NULL) || (strncmp(cmd, help[i].cmd, len) == 0)) {
            amxt_tty_writef(tty, "${color.white}%s${color.reset} - %s\n",
                            help[i].cmd, help[i].brief);
            if(cmd != NULL) {
                amxt_tty_writef(tty, "\n");
                amxt_tty_writef(tty, "%s\n", help[i].desc);
            }
        }
    }
}
