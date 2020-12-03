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
#include <amxt/amxt_prompt.h>

#include "test_prompt.h"

#define UNUSED __attribute__((unused))

void test_prompt_init_clean(UNUSED void** state) {
    amxt_prompt_t prompt;

    assert_int_not_equal(amxt_prompt_init(NULL), 0);
    assert_int_equal(amxt_prompt_init(&prompt), 0);
    assert_int_equal(amxt_prompt_length(&prompt), 0);

    assert_int_not_equal(amxt_prompt_clean(NULL), 0);
    assert_int_equal(amxt_prompt_clean(&prompt), 0);
}


void test_prompt_set_get(UNUSED void** state) {
    amxt_prompt_t prompt;
    char* txt = NULL;
    assert_int_not_equal(amxt_prompt_set(NULL, "test>"), 0);
    assert_ptr_equal(amxt_prompt_get(NULL), NULL);
    assert_int_equal(amxt_prompt_length(NULL), 0);

    assert_int_equal(amxt_prompt_init(&prompt), 0);

    assert_int_not_equal(amxt_prompt_set(&prompt, NULL), 0);
    assert_int_not_equal(amxt_prompt_set(&prompt, ""), 0);

    assert_int_equal(amxt_prompt_init(&prompt), 0);
    assert_int_equal(amxt_prompt_set(&prompt, "test>"), 0);
    txt = amxt_prompt_get(&prompt);
    assert_string_equal(txt, "test>");
    free(txt);
    assert_int_equal(amxt_prompt_length(&prompt), 5);

    assert_int_equal(amxt_prompt_clean(&prompt), 0);
}

static void test_resolve_prompt(amxc_string_t* txt, UNUSED void* priv) {
    amxc_string_setf(txt, "changed <");
}

void test_prompt_set_resolver_fn(UNUSED void** state) {
    amxt_prompt_t prompt;
    char* txt = NULL;

    assert_int_equal(amxt_prompt_init(&prompt), 0);
    assert_int_equal(amxt_prompt_set_resolver(&prompt, test_resolve_prompt, NULL), 0);

    assert_int_equal(amxt_prompt_set(&prompt, "test>"), 0);
    txt = amxt_prompt_get(&prompt);
    assert_string_equal(txt, "changed <");
    free(txt);

    assert_int_equal(amxt_prompt_clean(&prompt), 0);
}
