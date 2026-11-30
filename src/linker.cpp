struct LinkerData {
	BlockingMutex foreign_mutex;
	PtrSet<Entity *> foreign_libraries_set;
	Array<Entity *>  foreign_libraries;

	Array<String> output_object_paths;
	bool     needs_system_library_linked;
};

gb_internal i32 system_exec_command_line_app(char const *name, char const *fmt, ...);
gb_internal bool system_exec_command_line_app_output(char const *command, gbString *output);

gb_global BlockingMutex build_temp_mutex;
gb_global String        build_temp_dir_path;
gb_global Array<String> build_temp_files;

gb_internal void build_temp_cleanup(void) {
	mutex_lock(&build_temp_mutex);
	if (build_context.keep_temp_files) {
		gb_printf_err("Temporary files kept in %.*s\n", LIT(build_temp_dir_path));
		mutex_unlock(&build_temp_mutex);
		return;
	}
	for (String const &file : build_temp_files) {
		gb_file_remove(cast(char const *)file.text);
	}
	rmdir(cast(char const *)build_temp_dir_path.text);
	mutex_unlock(&build_temp_mutex);
}

gb_internal String build_temp_file(String name) {
	MUTEX_GUARD(&build_temp_mutex);
	if (build_temp_dir_path.len == 0) {
		String base = path_trim_trailing_separators(temporary_directory(heap_allocator()));
		if (base.len == 0) {
			gb_printf_err("Failed to find the temporary directory\n");
			exit(1);
		}
		char const *sep = path_is_separator(base[base.len-1]) ? "" : "/";
		String dir = {};
		gbString candidate = gb_string_make(heap_allocator(), "");
		candidate = gb_string_append_length(candidate, base.text, base.len);
		candidate = gb_string_appendc(candidate, sep);
		candidate = gb_string_appendc(candidate, "odin-XXXXXX");
		if (mkdtemp(candidate) != nullptr) {
			dir = copy_string(permanent_allocator(), make_string_c(candidate));
		}
		gb_string_free(candidate);
		if (dir.len == 0) {
			gb_printf_err("Failed to create a temporary directory in %.*s\n", LIT(base));
			exit(1);
		}
		build_temp_dir_path = dir;
		array_init(&build_temp_files, heap_allocator());
		atexit(build_temp_cleanup);
	}
	String path = concatenate3_strings(permanent_allocator(), build_temp_dir_path, str_lit("/"), name);
	array_add(&build_temp_files, path);
	return path;
}

gb_internal void linker_enable_system_library_linking(LinkerData *ld) {
	ld->needs_system_library_linked = true;
}

gb_internal void linker_data_init(LinkerData *ld, CheckerInfo *info, String const &init_fullpath) {
	gbAllocator ha = heap_allocator();
	array_init(&ld->output_object_paths, ha);
	array_init(&ld->foreign_libraries,   ha, 0, 1024);
	ptr_set_init(&ld->foreign_libraries_set, 1024);

	ld->needs_system_library_linked = false;
}

gb_internal i32 linker_stage(LinkerData *gen) {
	i32 result = 0;
	Timings *timings = &global_timings;

	String output_filename = path_to_string(heap_allocator(), build_context.build_paths[BuildPath_Output]);
	debugf("Linking %.*s\n", LIT(output_filename));

	if (build_context.cross_compiling) {
		gb_printf_err("Cross-target linking is unsupported for %.*s_%.*s; use -build-mode:object\n",
			LIT(target_os_names[build_context.metrics.os]), LIT(target_arch_names[build_context.metrics.arch]));
		return 1;
	}

	bool is_osx = build_context.metrics.os == TargetOs_darwin;
	char const *section_name = "ld-link";
	switch (build_context.linker_choice) {
	case Linker_Default:
		break;
	case Linker_lld:
		section_name = "lld-link";
		break;
	case Linker_mold:
		if (is_osx) {
			gb_printf_err("The mold linker is only supported on Linux\n");
			return 1;
		}
		section_name = "mold-link";
		break;
	default:
		GB_PANIC("Invalid linker choice");
	}

	timings_start_section(timings, make_string_c(section_name));

	const char *clang_path = gb_get_env("ODIN_CLANG_PATH", permanent_allocator());
	if (clang_path == nullptr) {
		clang_path = is_osx ? "xcrun --sdk macosx clang" : "clang";
	}

	gbString lib_str = gb_string_make(heap_allocator(), "");
	defer (gb_string_free(lib_str));

	StringSet asm_files = {};
	string_set_init(&asm_files, 64);
	defer (string_set_destroy(&asm_files));

	StringSet min_libs_set = {};
	string_set_init(&min_libs_set, 64);
	defer (string_set_destroy(&min_libs_set));

	String prev_lib = {};

	for (Entity *e : gen->foreign_libraries) {
		GB_ASSERT(e->kind == Entity_LibraryName);
		// NOTE(bill): Add these before the linking values
		String extra_linker_flags = string_trim_whitespace(e->LibraryName.extra_linker_flags);
		if (extra_linker_flags.len != 0) {
			lib_str = gb_string_append_fmt(lib_str, " %.*s", LIT(extra_linker_flags));
		}

		if (build_context.metrics.os == TargetOs_darwin) {
			// Print frameworks first
			for (String lib : e->LibraryName.paths) {
				if (lib.len == 0) {
					continue;
				}
				if (string_ends_with(lib, str_lit(".framework"))) {
					if (string_set_update(&min_libs_set, lib)) {
						continue;
					}

					String lib_name = lib;
					lib_name = remove_extension_from_path(lib_name);
					lib_str = gb_string_appendc(lib_str, " -framework ");
					lib_str = append_quoted(lib_str, lib_name);
					lib_str = gb_string_appendc(lib_str, " ");
				}
			}
		}

		for (String lib : e->LibraryName.paths) {
			if (lib.len == 0) {
				continue;
			}
			if (has_asm_extension(lib)) {
				if (string_set_update(&asm_files, lib)) {
					continue; // already handled
				}
				String asm_file = lib;
				String filename = filename_without_directory(asm_file);
				gbString obj_name = gb_string_make(temporary_allocator(), "");
				obj_name = gb_string_append_length(obj_name, filename.text, filename.len);
				obj_name = gb_string_append_fmt(obj_name, "-%p.o", asm_file.text);
				String obj_file = build_temp_file(make_string(cast(u8 *)obj_name, gb_string_length(obj_name)));

				String quoted_asm = quote_arg(temporary_allocator(), asm_file);
				String quoted_obj = quote_arg(temporary_allocator(), obj_file);
				if (is_osx) {
					char const *language = string_ends_with(asm_file, str_lit(".S")) ? "assembler-with-cpp" : "assembler";
					result = system_exec_command_line_app("clang",
						"%s -c -x %s -target %.*s -mcpu=%.*s %.*s -o %.*s %.*s",
						clang_path, language, LIT(build_context.metrics.target_triplet),
						LIT(get_final_microarchitecture()), LIT(quoted_asm), LIT(quoted_obj),
						LIT(build_context.extra_assembler_flags)
					);
					if (result != 0) {
						return result;
					}
				} else {
					result = system_exec_command_line_app("nasm",
						"nasm %.*s "
						"-f elf64 "
						"-o %.*s "
						"%.*s "
						"",
						LIT(quoted_asm),
						LIT(quoted_obj),
						LIT(build_context.extra_assembler_flags)
					);
					if (result) {
						gb_printf_err("executing `nasm` to assemble foreign import of %.*s failed.\n\tSuggestion: `nasm` does not ship with the compiler and should be installed with your system's package manager.\n", LIT(asm_file));
						return result;
					}
				}
				array_add(&gen->output_object_paths, obj_file);
			} else {
				bool short_circuit = false;
				if (string_ends_with(lib, str_lit(".framework"))) {
					short_circuit = true;
				} else if (string_ends_with(lib, str_lit(".dylib"))) {
					short_circuit = true;
				} else if (string_ends_with(lib, str_lit(".so"))) {
					short_circuit = true;
				} else if (e->LibraryName.ignore_duplicates) {
					short_circuit = true;
				}

				if (string_set_update(&min_libs_set, lib) && (build_context.min_link_libs || short_circuit)) {
					continue;
				}

				if (prev_lib == lib) {
					continue;
				}
				prev_lib = lib;

				// Do not add libc again, this is added later already, and omitted with
				// the `-no-crt` flag, not skipping here would cause duplicate library
				// warnings when linking on darwin and might link libc silently even with `-no-crt`.
				if (lib == str_lit("System.framework") || lib == str_lit("System") || lib == str_lit("c")) {
					continue;
				}

				if (build_context.metrics.os == TargetOs_darwin) {
					if (string_ends_with(lib, str_lit(".framework"))) {
						// framework thingie
						String lib_name = lib;
						lib_name = remove_extension_from_path(lib_name);
						lib_str = gb_string_appendc(lib_str, " -framework ");
						lib_str = append_quoted(lib_str, lib_name);
						lib_str = gb_string_appendc(lib_str, " ");
					} else if (string_ends_with(lib, str_lit(".a")) || string_ends_with(lib, str_lit(".o")) || string_ends_with(lib, str_lit(".dylib"))) {
						// For:
						// object
						// dynamic lib
						// static libs, absolute full path relative to the file in which the lib was imported from
						// `system:libfoo.dylib`, searched for as `-lfoo`
						bool has_dir = string_contains_char(lib, '/') || string_contains_char(lib, '\\');
						String name = remove_extension_from_path(lib);
						if (!has_dir && string_ends_with(lib, str_lit(".dylib")) && string_starts_with(name, str_lit("lib"))) {
							lib_str = gb_string_appendc(lib_str, " -l");
							lib_str = append_quoted(lib_str, substring(name, 3, name.len));
							lib_str = gb_string_appendc(lib_str, " ");
						} else {
							lib_str = gb_string_appendc(lib_str, " ");
							lib_str = append_quoted(lib_str, lib);
							lib_str = gb_string_appendc(lib_str, " ");
						}
					} else {
						// dynamic or static system lib, just link regularly searching system library paths
						lib_str = gb_string_appendc(lib_str, " -l");
						lib_str = append_quoted(lib_str, lib);
						lib_str = gb_string_appendc(lib_str, " ");
					}
				} else {
					// NOTE(vassvik): static libraries (.a files) in linux can be linked to directly using the full path,
					//                since those are statically linked to at link time. shared libraries (.so) has to be
					//                available at runtime wherever the executable is run, so we make require those to be
					//                local to the executable (unless the system collection is used, in which case we search
					//                the system library paths for the library file).
					bool is_static = string_ends_with(lib, str_lit(".a")) || string_ends_with(lib, str_lit(".o"));
					bool is_shared = string_ends_with(lib, str_lit(".so")) || string_contains_string(lib, str_lit(".so."));
					bool has_dir = string_contains_char(lib, '/') || string_contains_char(lib, '\\');
					// NOTE(jeroen): Archives are passed by path. Shared libraries are passed as `-L<dir>
					// -l:<name>`, so `DT_NEEDED` is a bare file name whichever host links them.
					if (is_static && has_dir) {
						lib_str = gb_string_appendc(lib_str, " ");
						lib_str = append_quoted(lib_str, lib);
						lib_str = gb_string_appendc(lib_str, " ");
					} else if (is_shared && has_dir) {
						String dir  = directory_from_path(lib);
						String name = filename_without_directory(lib);
						if (dir.len == 0) {
							dir = str_lit("/");
						}
						lib_str = gb_string_appendc(lib_str, " -L");
						lib_str = append_quoted(lib_str, dir);
						lib_str = gb_string_appendc(lib_str, " -l:");
						lib_str = append_quoted(lib_str, name);
						lib_str = gb_string_appendc(lib_str, " ");
					} else if (is_static || is_shared) {
						lib_str = gb_string_appendc(lib_str, " -l:");
						lib_str = append_quoted(lib_str, lib);
						lib_str = gb_string_appendc(lib_str, " ");
					} else {
						// dynamic or static system lib, just link regularly searching system library paths
						lib_str = gb_string_appendc(lib_str, " -l");
						lib_str = append_quoted(lib_str, lib);
						lib_str = gb_string_appendc(lib_str, " ");
					}
				}
			}
		}
	}

	gbString object_files = gb_string_make(heap_allocator(), "");
	defer (gb_string_free(object_files));


	for (String object_path : gen->output_object_paths) {
		object_files = append_quoted(object_files, object_path);
		object_files = gb_string_appendc(object_files, " ");
	}

	gbString link_settings = gb_string_make_reserve(heap_allocator(), 32);

	if (build_context.no_crt) {
		link_settings = gb_string_append_fmt(link_settings, "-nostdlib ");
	}

	if (build_context.build_mode == BuildMode_StaticLibrary) {
		TIME_SECTION("Static Library Creation");

		gbString ar_command = gb_string_make(heap_allocator(), "");
		defer (gb_string_free(ar_command));

		ar_command = gb_string_appendc(ar_command, "ar rcs ");
		ar_command = append_quoted(ar_command, output_filename);
		ar_command = gb_string_appendc(ar_command, " ");
		ar_command = gb_string_appendc(ar_command, object_files);

		result = system_exec_command_line_app("ar", "%s", ar_command);
		if (result) {
			return result;
		}

		return result;
	}

	// NOTE(dweiler): We use clang as a frontend for the linker as there are
	// other runtime and compiler support libraries that need to be linked in
	// very specific orders such as libgcc_s, ld-linux-so, unwind, etc.
	// These are not always typically inside /lib, /lib64, or /usr versions
	// of that, e.g libgcc.a is in /usr/lib/gcc/{version}, and can vary on
	// the distribution of Linux even. The gcc or clang specs is the only
	// reliable way to query this information to call ld directly.
	if (build_context.build_mode == BuildMode_DynamicLibrary) {
		// NOTE(dweiler): Let the frontend know we're building a shared library
		// so it doesn't generate symbols which cannot be relocated.
		link_settings = gb_string_appendc(link_settings, "-shared ");

		// NOTE(dweiler): _odin_entry_point must be called at initialization
		// time of the shared object, similarly, _odin_exit_point must be called
		// at deinitialization. We can pass both -init and -fini to the linker by
		// using a comma separated list of arguments to -Wl.
		//
		// This previously used ld but ld cannot actually build a shared library
		// correctly this way since all the other dependencies provided implicitly
		// by the compiler frontend are still needed and most of the command
		// line arguments prepared previously are incompatible with ld.
		if (build_context.metrics.os == TargetOs_darwin) {
			link_settings = gb_string_appendc(link_settings, "-Wl,-init,__odin_entry_point ");
			// NOTE(weshardee): __odin_exit_point should also be added, but -fini
			// does not exist on MacOS
		} else {
			link_settings = gb_string_appendc(link_settings, "-Wl,-init,_odin_entry_point ");
			link_settings = gb_string_appendc(link_settings, "-Wl,-fini,_odin_exit_point ");
		}
	}

	if (build_context.build_mode == BuildMode_Executable && !is_osx) {
		link_settings = gb_string_appendc(link_settings,
			build_context.reloc_mode == RelocMode_PIC ? "-pie " : "-no-pie ");
	}

	gbString platform_lib_str = gb_string_make(heap_allocator(), "");
	defer (gb_string_free(platform_lib_str));
	if (build_context.metrics.os == TargetOs_darwin) {
		gbString darwin_sdk_path = gb_string_make(temporary_allocator(), "");
		if (!system_exec_command_line_app_output("xcrun --sdk macosx --show-sdk-path", &darwin_sdk_path)) {
			gb_printf_err("Could not find the macOS SDK through xcrun\n");
			return 1;
		}
		darwin_sdk_path = gb_string_trim_space(darwin_sdk_path);
		if (gb_string_length(darwin_sdk_path) == 0) {
			gb_printf_err("xcrun returned an empty macOS SDK path\n");
			return 1;
		}
		platform_lib_str = gb_string_appendc(platform_lib_str, "--sysroot ");
		platform_lib_str = append_quoted(platform_lib_str, make_string(cast(u8 *)darwin_sdk_path, gb_string_length(darwin_sdk_path)));
		platform_lib_str = gb_string_appendc(platform_lib_str, " ");

		platform_lib_str = gb_string_appendc(platform_lib_str, "-L/usr/local/lib ");

		// Homebrew's default library path, checking if it exists to avoid linking warnings.
		if (gb_file_exists("/opt/homebrew/lib")) {
			platform_lib_str = gb_string_appendc(platform_lib_str, "-L/opt/homebrew/lib ");
		}

		// MacPort's default library path, checking if it exists to avoid linking warnings.
		if (gb_file_exists("/opt/local/lib")) {
			platform_lib_str = gb_string_appendc(platform_lib_str, "-L/opt/local/lib ");
		}

		if (build_context.build_mode != BuildMode_DynamicLibrary) {
			// This points the linker to where the entry point is
			link_settings = gb_string_appendc(link_settings, "-e _main ");
		}
	} else {
		// required for RELRO
		platform_lib_str = gb_string_appendc(platform_lib_str, "-Wl,-z,now -Wl,-z,relro ");
	}

	if (!build_context.no_rpath) {
		// Set the rpath to the $ORIGIN/@loader_path (the path of the executable),
		// so that dynamic libraries are looked for at that path.
		if (build_context.metrics.os == TargetOs_darwin) {
			link_settings = gb_string_appendc(link_settings, "-Wl,-rpath,@loader_path ");
		} else {
			link_settings = gb_string_appendc(link_settings, "-Wl,-rpath,$ORIGIN ");
		}
	}

	if (!build_context.no_crt) {
		lib_str = gb_string_appendc(lib_str, "-lm ");
		if (!is_osx) {
			lib_str = gb_string_appendc(lib_str, "-lc ");
		}
	}

	gbString link_command_line = gb_string_make(heap_allocator(), "");
	defer (gb_string_free(link_command_line));

	link_command_line = gb_string_appendc(link_command_line, clang_path);
	link_command_line = gb_string_appendc(link_command_line, " -Wno-unused-command-line-argument ");

	if (build_context.lto_kind != LTO_None) {
		link_command_line = gb_string_appendc(link_command_line, " -flto=thin");
		link_command_line = gb_string_append_fmt(link_command_line, " -flto-jobs=%d ", build_context.thread_count);

		if (build_context.ODIN_DEBUG) {
			link_command_line = gb_string_appendc(link_command_line, " -g ");
		}

	}

	link_command_line = gb_string_appendc(link_command_line, object_files);
	link_command_line = gb_string_appendc(link_command_line, " -o ");
	link_command_line = append_quoted(link_command_line, output_filename);
	link_command_line = gb_string_appendc(link_command_line, " ");
	link_command_line = gb_string_append_fmt(link_command_line, " %s ", platform_lib_str);
	link_command_line = gb_string_append_fmt(link_command_line, " %s ", lib_str);
	link_command_line = gb_string_append_fmt(link_command_line, " %.*s ", LIT(build_context.link_flags));
	link_command_line = gb_string_append_fmt(link_command_line, " %.*s ", LIT(build_context.extra_linker_flags));
	link_command_line = gb_string_append_fmt(link_command_line, " %s ", link_settings);


	if (build_context.linker_choice == Linker_lld) {
		link_command_line = gb_string_append_fmt(link_command_line, " -fuse-ld=lld");
		result = system_exec_command_line_app("lld-link", "%s", link_command_line);
	} else if (build_context.linker_choice == Linker_mold) {
		link_command_line = gb_string_append_fmt(link_command_line, " -fuse-ld=mold");
		result = system_exec_command_line_app("mold-link", "%s", link_command_line);
	} else {
		result = system_exec_command_line_app("ld-link", "%s", link_command_line);
	}

	if (result) {
		return result;
	}

	if (is_osx && build_context.ODIN_DEBUG) {
		// NOTE: macOS links DWARF symbols dynamically. Dsymutil will map the stubs in the exe
		// to the symbols in the object file
		String quoted_output = quote_arg(temporary_allocator(), output_filename);
		result = system_exec_command_line_app("dsymutil", "dsymutil %.*s", LIT(quoted_output));

		if (result) {
			return result;
		}

		// NOTE(bill): lldb runs the pretty printers of `base/runtime/odin_debugger.py` from the dSYM,
		// once the user sets `target.load-script-from-symbol-file`. lldb looks for the binary's name with
		// `.`, ` ` and `-` replaced by `_`, and `_` put before a Python keyword.
		String script = concatenate_strings(temporary_allocator(), odin_root_dir(), str_lit("base/runtime/odin_debugger.py"));
		if (gb_file_exists(alloc_cstring(temporary_allocator(), script))) {
			String name = copy_string(temporary_allocator(), filename_without_directory(output_filename));
			for (isize i = 0; i < name.len; i++) {
				switch (name.text[i]) {
				case '.':
				case ' ':
				case '-':
					name.text[i] = '_';
					break;
				}
			}
			gb_local_persist char const *keywords[] = {
				"False", "None", "True", "and", "as", "assert", "async", "await", "break", "class", "continue",
				"def", "del", "elif", "else", "except", "finally", "for", "from", "global", "if", "import", "in",
				"is", "lambda", "nonlocal", "not", "or", "pass", "raise", "return", "try", "while", "with", "yield",
			};
			for (char const *keyword : keywords) {
				if (name == make_string_c(keyword)) {
					name = concatenate_strings(temporary_allocator(), str_lit("_"), name);
					break;
				}
			}

			String dir = concatenate_strings(temporary_allocator(), output_filename, str_lit(".dSYM/Contents/Resources/Python"));
			check_if_exists_directory_otherwise_create(dir);

			String dst = concatenate4_strings(temporary_allocator(), dir, str_lit("/"), name, str_lit(".py"));

			if (!gb_file_copy(alloc_cstring(temporary_allocator(), script), alloc_cstring(temporary_allocator(), dst), false)) {
				gb_printf_err("Warning: could not copy the debugger script into the dSYM, %.*s\n", LIT(dst));
			}
		}
	}
	return result;
}
