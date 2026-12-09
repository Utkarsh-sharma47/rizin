// SPDX-FileCopyrightText: 2026 Utkarsh Sharma <utkarsh4.sharma005@gmail.com>
// SPDX-License-Identifier: LGPL-3.0-only

#include <rz_bin.h>
#include "minunit.h"

typedef struct {
	RzBinFile bf;
	RzBinObject o;
	RzBinInfo info;
} FakeBin;

static void fake_bin_init(FakeBin *fb) {
	memset(fb, 0, sizeof(*fb));
	fb->bf.o = &fb->o;
	fb->o.info = &fb->info;
	fb->info.rclass = "elf";
	fb->o.sections = rz_pvector_new(NULL);
	fb->o.imports = rz_pvector_new(NULL);
	fb->o.symbols = rz_pvector_new((RzPVectorFree)rz_bin_symbol_free);
	fb->o.libs = rz_pvector_new(free);
}

static void fake_bin_fini(FakeBin *fb) {
	rz_pvector_free(fb->o.sections);
	rz_pvector_free(fb->o.imports);
	rz_pvector_free(fb->o.symbols);
	rz_pvector_free(fb->o.libs);
}

static void fake_bin_add_symbol(FakeBin *fb, const char *name) {
	rz_pvector_push(fb->o.symbols, rz_bin_symbol_new(name, 0, 0));
}

static void fake_bin_add_lib(FakeBin *fb, const char *name) {
	rz_pvector_push(fb->o.libs, rz_str_dup(name));
}

bool test_detect_ada_lib() {
	FakeBin fb;
	fake_bin_init(&fb);
	fake_bin_add_lib(&fb, "libgnat-6.so");
	fake_bin_add_lib(&fb, "libc.so.6");
	mu_assert_eq(rz_bin_language_detect(&fb.bf), RZ_BIN_LANGUAGE_ADA, "libgnat is ada");
	mu_assert_streq(fb.info.lang, "ada", "info lang");
	fake_bin_fini(&fb);
	mu_end;
}

bool test_detect_ada_symbols() {
	FakeBin fb;
	fake_bin_init(&fb);
	fake_bin_add_symbol(&fb, "main");
	fake_bin_add_symbol(&fb, "ada__text_io__put_line__2");
	mu_assert_eq(rz_bin_language_detect(&fb.bf), RZ_BIN_LANGUAGE_ADA, "ada__ symbol is ada");
	mu_assert_streq(fb.info.lang, "ada", "info lang");
	fake_bin_fini(&fb);

	fake_bin_init(&fb);
	fake_bin_add_symbol(&fb, "__gnat_initialize");
	mu_assert_eq(rz_bin_language_detect(&fb.bf), RZ_BIN_LANGUAGE_ADA, "__gnat_ symbol is ada");
	fake_bin_fini(&fb);
	mu_end;
}

bool test_detect_ada_already_set() {
	FakeBin fb;
	fake_bin_init(&fb);
	fb.info.lang = "ada";
	mu_assert_eq(rz_bin_language_detect(&fb.bf), RZ_BIN_LANGUAGE_ADA, "lang already set");
	fake_bin_fini(&fb);
	mu_end;
}

bool test_detect_not_ada() {
	FakeBin fb;
	fake_bin_init(&fb);
	fake_bin_add_lib(&fb, "libc.so.6");
	fake_bin_add_symbol(&fb, "main");
	fake_bin_add_symbol(&fb, "adapter_init");
	fake_bin_add_symbol(&fb, "gnat_count");
	fake_bin_add_symbol(&fb, "__gnu_cxx_helper");
	mu_assert_eq(rz_bin_language_detect(&fb.bf), RZ_BIN_LANGUAGE_C, "plain c binary stays c");
	mu_assert_streq(fb.info.lang, "c", "info lang");
	fake_bin_fini(&fb);
	mu_end;
}

bool test_language_id_string() {
	mu_assert_eq(rz_bin_language_to_id("ada"), RZ_BIN_LANGUAGE_ADA, "ada id");
	mu_assert_streq(rz_bin_language_to_string(RZ_BIN_LANGUAGE_ADA), "ada", "ada string");
	mu_assert_eq(rz_bin_language_to_id("adaptive"), RZ_BIN_LANGUAGE_UNKNOWN, "no partial match");
	mu_end;
}

bool all_tests() {
	mu_run_test(test_detect_ada_lib);
	mu_run_test(test_detect_ada_symbols);
	mu_run_test(test_detect_ada_already_set);
	mu_run_test(test_detect_not_ada);
	mu_run_test(test_language_id_string);
	return tests_passed != tests_run;
}

mu_main(all_tests)
