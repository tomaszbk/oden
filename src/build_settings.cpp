#include "build_cpuid.cpp"

#define DEFAULT_MAX_ERROR_COLLECTOR_COUNT (36)
#define DEFAULT_DID_YOU_MEAN_LIMIT (10)

enum TargetOsKind : u16 {
	TargetOs_Invalid,
	TargetOs_darwin,
	TargetOs_linux,
	TargetOs_COUNT,
};

gb_global String target_os_names[TargetOs_COUNT] = {
	str_lit(""),
	str_lit("darwin"),
	str_lit("linux"),
};

enum TargetArchKind : u16 {
	TargetArch_Invalid,
	TargetArch_amd64,
	TargetArch_arm64,
	TargetArch_COUNT,
};

gb_global String target_arch_names[TargetArch_COUNT] = {
	str_lit(""),
	str_lit("amd64"),
	str_lit("arm64"),
};

enum TargetEndianKind : u8 {
	TargetEndian_Little,
	TargetEndian_Big,

	TargetEndian_COUNT,
};

gb_global String target_endian_names[TargetEndian_COUNT] = {
	str_lit("little"),
	str_lit("big"),
};

struct MicroarchFeatureList {
	String microarch;
	String features;
};

#include <llvm/Config/llvm-config.h>
#if LLVM_VERSION_MAJOR != 22
	#error "Oden requires LLVM 22"
#endif
#include "build_settings_microarch.cpp"

gb_global TargetEndianKind target_endians[TargetArch_COUNT] = {
	TargetEndian_Little,
	TargetEndian_Little,
	TargetEndian_Little,
};

#ifndef ODIN_VERSION_RAW
#define ODIN_VERSION_RAW "dev-unknown-unknown"
#endif

gb_global String const ODIN_VERSION = str_lit(ODIN_VERSION_RAW);

struct TargetMetrics {
	TargetOsKind   os;
	TargetArchKind arch;
	isize          ptr_size;
	isize          int_size;
	isize          max_align;
	isize          max_simd_align;
	String         target_triplet;
};

enum QueryDataSetKind {
	QueryDataSet_Invalid,
	QueryDataSet_GlobalDefinitions,
	QueryDataSet_GoToDefinitions,
};

struct QueryDataSetSettings {
	QueryDataSetKind kind;
	bool ok;
	bool compact;
};

enum BuildModeKind {
	BuildMode_Executable,
	BuildMode_DynamicLibrary,
	BuildMode_StaticLibrary,
	BuildMode_Object,
	BuildMode_Assembly,
	BuildMode_LLVM_IR,

	BuildMode_COUNT,
};

enum CommandKind : u64 {
	Command_run             = 1<<0,
	Command_build           = 1<<1,
	Command_check           = 1<<2,
	Command_doc             = 1<<3,
	Command_version         = 1<<4,
	Command_test            = 1<<5,

	Command_strip_semicolon = 1<<6,
	Command_bug_report      = 1<<7,





	Command__does_check = Command_run|Command_build|Command_check|Command_doc|Command_test|Command_strip_semicolon,
	Command__does_build = Command_run|Command_build|Command_test,
	Command_all = ~(CommandKind)0,
};

gb_global char const *odin_command_strings[32] = {
	"run",
	"build",
	"check",
	"doc",
	"version",
	"test",
	"strip-semicolon",
	"",
};



enum CmdDocFlag : u32 {
	CmdDocFlag_Short         = 1<<0,
	CmdDocFlag_InSourceOrder = 1<<1,
	CmdDocFlag_AllPackages   = 1<<2,
	CmdDocFlag_DocFormat     = 1<<3,
};

enum TimingsExportFormat : i32 {
	TimingsExportUnspecified = 0,
	TimingsExportJson        = 1,
	TimingsExportCSV         = 2,
};

enum DependenciesExportFormat : i32 {
	DependenciesExportUnspecified = 0,
	DependenciesExportMake        = 1,
	DependenciesExportJson        = 2,
};

enum ErrorPosStyle {
	ErrorPosStyle_Default, // path(line:column) msg
	ErrorPosStyle_Unix,    // path:line:column: msg

	ErrorPosStyle_COUNT
};

enum RelocMode : u8 {
	RelocMode_Default,
	RelocMode_Static,
	RelocMode_PIC,
	RelocMode_DynamicNoPIC,
};

enum StackProtector : u8 {
	StackProtector_None,
	StackProtector_Ssp,
	StackProtector_SspReq,
	StackProtector_SspStrong,
};

enum BuildPath : u8 {
	BuildPath_Main_Package,     // Input  Path to the package directory (or file) we're building.

	BuildPath_Output,           // Output path for executables and libraries. Can be overridden with `-out:`.
	BuildPath_Symbols,          // Output path for the macOS .dSYM bundle.

	BuildPathCOUNT,
};

enum VetFlags : u64 {
	VetFlag_NONE            = 0,
	VetFlag_Shadowing       = 1u<<0,
	VetFlag_UsingStmt       = 1u<<1,
	VetFlag_UsingParam      = 1u<<2,
	VetFlag_Style           = 1u<<3,
	VetFlag_Semicolon       = 1u<<4,
	VetFlag_UnusedVariables = 1u<<5,
	VetFlag_UnusedImports   = 1u<<6,
	VetFlag_Deprecated      = 1u<<7,
	VetFlag_Cast            = 1u<<8,
	VetFlag_Tabs            = 1u<<9,
	VetFlag_UnusedProcedures = 1u<<10,
	VetFlag_ExplicitAllocators = 1u<<11,
	VetFlag_WhenShadowing   = 1u<<12,
	VetFlag_NilDeref        = 1u<<13,
	VetFlag_Uninitialized   = 1u<<14,
	VetFlag_AtomicAccess    = 1u<<15,

	VetFlag_Unused = VetFlag_UnusedVariables|VetFlag_UnusedImports,

	VetFlag_All = VetFlag_Unused|VetFlag_Shadowing|VetFlag_UsingStmt|VetFlag_Deprecated|VetFlag_Cast|VetFlag_WhenShadowing,

	VetFlag_Using = VetFlag_UsingStmt|VetFlag_UsingParam,
};

enum AnalysisFlags : u64 {
	AnalysisFlag_NONE   = 0,
	AnalysisFlag_Escape = 1u<<0,
	AnalysisFlag_Atomic = 1u<<1,

	AnalysisFlag_All = AnalysisFlag_Escape|AnalysisFlag_Atomic,
};

u64 get_analysis_flag_from_name(String const &name) {
	if (name == "escape") {
		return AnalysisFlag_Escape;
	} else if (name == "atomic") {
		return AnalysisFlag_Atomic;
	}
	return AnalysisFlag_NONE;
}

u64 get_vet_flag_from_name(String const &name) {
	if (name == "unused") {
		return VetFlag_Unused;
	} else if (name == "unused-variables") {
		return VetFlag_UnusedVariables;
	} else if (name == "unused-imports") {
		return VetFlag_UnusedImports;
	} else if (name == "shadowing") {
		return VetFlag_Shadowing;
	} else if (name == "using-stmt") {
		return VetFlag_UsingStmt;
	} else if (name == "using-param") {
		return VetFlag_UsingParam;
	} else if (name == "style") {
		return VetFlag_Style;
	} else if (name == "semicolon") {
		return VetFlag_Semicolon;
	} else if (name == "deprecated") {
		return VetFlag_Deprecated;
	} else if (name == "cast") {
		return VetFlag_Cast;
	} else if (name == "tabs") {
		return VetFlag_Tabs;
	} else if (name == "unused-procedures") {
		return VetFlag_UnusedProcedures;
	} else if (name == "explicit-allocators") {
		return VetFlag_ExplicitAllocators;
	} else if (name == "when-shadowing") {
		return VetFlag_WhenShadowing;
	} else if (name == "nil-deref") {
		return VetFlag_NilDeref;
	} else if (name == "uninitialized") {
		return VetFlag_Uninitialized;
	} else if (name == "atomic-access") {
		return VetFlag_AtomicAccess;
	}
	return VetFlag_NONE;
}

enum OptInFeatureFlags : u64 {
	OptInFeatureFlag_NONE            = 0,
	OptInFeatureFlag_DynamicLiterals = 1u<<0,

	OptInFeatureFlag_GlobalContext = 1u<<1,

	OptInFeatureFlag_IntegerDivisionByZero_Trap    = 1u<<2,
	OptInFeatureFlag_IntegerDivisionByZero_Zero    = 1u<<3,
	OptInFeatureFlag_IntegerDivisionByZero_Self    = 1u<<4,
	OptInFeatureFlag_IntegerDivisionByZero_AllBits = 1u<<5,

	OptInFeatureFlag_IntegerDivisionByZero_ALL = OptInFeatureFlag_IntegerDivisionByZero_Trap|
	                                             OptInFeatureFlag_IntegerDivisionByZero_Zero|
	                                             OptInFeatureFlag_IntegerDivisionByZero_Self|
	                                             OptInFeatureFlag_IntegerDivisionByZero_AllBits,

	OptInFeatureFlag_ForceTypeAssert = 1u<<6,
};

u64 get_feature_flag_from_name(String const &name) {
	if (name == "dynamic-literals") {
		return OptInFeatureFlag_DynamicLiterals;
	}
	if (name == "integer-division-by-zero:trap") {
		return OptInFeatureFlag_IntegerDivisionByZero_Trap;
	}
	if (name == "integer-division-by-zero:zero") {
		return OptInFeatureFlag_IntegerDivisionByZero_Zero;
	}
	if (name == "integer-division-by-zero:self") {
		return OptInFeatureFlag_IntegerDivisionByZero_Self;
	}
	if (name == "integer-division-by-zero:all-bits") {
		return OptInFeatureFlag_IntegerDivisionByZero_AllBits;
	}
	if (name == "force-type-assert") {
		return OptInFeatureFlag_ForceTypeAssert;
	}


	if (name == "global-context") {
		return OptInFeatureFlag_GlobalContext;
	}
	return OptInFeatureFlag_NONE;
}


enum SanitizerFlags : u32 {
	SanitizerFlag_NONE = 0,
	SanitizerFlag_Address = 1u<<0,
	SanitizerFlag_Memory  = 1u<<1,
	SanitizerFlag_Thread  = 1u<<2,
};

struct PathPrefixMap {
	String from;
	String to;
};

struct BuildCacheData {
	u64 crc;
	String cache_dir;

	// manifests
	String files_path;
	String args_path;
	String env_path;
	String outputs_path;

	bool copy_already_done;
};


enum LTOKind : i32 {
	LTO_None,
	LTO_Thin,
	LTO_Thin_Files,
};

enum LinkerChoice : i32 {
	Linker_Invalid = -1,
	Linker_Default = 0,
	Linker_lld,
	Linker_mold,

	Linker_COUNT,
};

String linker_choices[Linker_COUNT] = {
	str_lit("default"),
	str_lit("lld"),
	str_lit("mold"),
};

enum SourceCodeLocationInfo : u8 {
	SourceCodeLocationInfo_Normal = 0,
	SourceCodeLocationInfo_Obfuscated = 1,
	SourceCodeLocationInfo_Filename = 2,
	SourceCodeLocationInfo_None = 3,
};

enum IntegerDivisionByZeroKind : u8 {
	IntegerDivisionByZero_Trap,
	IntegerDivisionByZero_Zero,
	IntegerDivisionByZero_Self,
	IntegerDivisionByZero_AllBits,
};

// values of BuildContext.optimization_level;
// matches Odin_Optimization_Mode in checker.cpp
enum OptimizationLevel : i32 {
	OptimizationLevel_None       = -1,
	OptimizationLevel_Minimal    =  0,
	OptimizationLevel_Size       =  1,
	OptimizationLevel_Speed      =  2,
	OptimizationLevel_Aggressive =  3,
};

enum SemanticsFormat : u8 {
	SemanticsFormat_Invalid,
	SemanticsFormat_Json,
	SemanticsFormat_Cbor,
};

// This stores the information for the specify architecture of this build
struct BuildContext {
	// Constants
	String ODIN_OS;                           // Target operating system
	String ODIN_ARCH;                         // Target architecture
	String ODIN_VENDOR;                       // Compiler vendor
	String ODIN_VERSION;                      // Compiler version
	String ODIN_ROOT;                         // Odin ROOT
	String ODIN_BUILD_PROJECT_NAME;           // Odin main/initial package's directory name
	bool   ODIN_DEBUG;                        // Odin in debug mode
	bool   ODIN_DISABLE_ASSERT;               // Whether the default 'assert' et al is disabled in code or not
	bool   ODIN_DEFAULT_TO_NIL_ALLOCATOR;     // Whether the default allocator is a "nil" allocator or not (i.e. it does nothing)
	bool   ODIN_DEFAULT_TO_PANIC_ALLOCATOR;   // Whether the default allocator is a "panic" allocator or not (i.e. panics on any call to it)
	bool   ODIN_FOREIGN_ERROR_PROCEDURES;
	bool   ODIN_VALGRIND_SUPPORT;

	ErrorPosStyle ODIN_ERROR_POS_STYLE;

	TargetEndianKind endian_kind;

	// In bytes
	i64    ptr_size;       // Size of a pointer, must be >= 4
	i64    int_size;       // Size of a int/uint, must be >= 4
	i64    max_align;      // max alignment, must be >= 1 (and typically >= ptr_size)
	i64    max_simd_align; // max alignment, must be >= 1 (and typically >= ptr_size)

	CommandKind command_kind;
	String command;

	TargetMetrics metrics;

	bool show_help;

	Array<Path> build_paths;   // Contains paths for inputs, outputs and intermediate files.
	                           // BuildPath enum contains the indices of paths we know *before* the work starts.

	String out_filepath;

	u64 vet_flags;
	u32 sanitizer_flags;
	StringSet vet_packages;
	StringSet strict_style_packages;

	String link_flags;
	String extra_linker_flags;
	String extra_assembler_flags;
	String microarch;
	String native_microarch;
	BuildModeKind build_mode;
	bool   native_backend;
	bool   keep_executable;
	bool   generate_docs;
	bool   custom_optimization_level;
	i32    optimization_level;
	bool   show_timings;
	TimingsExportFormat export_timings_format;
	String export_timings_file;
	DependenciesExportFormat export_dependencies_format;
	String export_dependencies_file;
	bool   show_unused;
	bool   show_unused_with_location;
	bool   show_more_timings;
	bool   show_defineables;
	String export_defineables_file;
	String overlay_file;
	bool   workspace;

	SemanticsFormat export_semantics_format;
	String          export_semantics_file;
	Array<String>   export_semantics_for; // specific files

	bool   ignore_unused_defineables;
	bool   show_system_calls;
	bool   keep_temp_files;
	bool   ignore_unknown_attributes;
	bool   no_bounds_check;
	bool   no_type_assert;
	bool   lifetime_markers; // Opt-in to llvm.lifetime.* markers on scoped locals.
	bool   dynamic_literals;  // Opt-in to `#+feature dynamic-literals` project-wide.
	bool   no_output_files;
	bool   no_crt;
	bool   no_rpath;
	bool   no_entry_point;
	u64    no_analysis_flags; // AnalysisFlags, by -no-<name>-analysis
	bool   no_thread_local;
	bool   cross_compiling;
	bool   keep_object_files;
	bool   disallow_do;
	bool   show_import_graph;

	IntegerDivisionByZeroKind integer_division_by_zero_behaviour;

	LinkerChoice linker_choice;

	StringSet custom_attributes;

	bool   strict_style;

	bool   ignore_warnings;
	bool   warnings_as_errors;
	bool   hide_error_line;
	bool   terse_errors;
	bool   json_errors;
	bool   has_ansi_terminal_colours;

	bool   fast_isel;
	bool   ignore_lazy;
	bool   ignore_llvm_build;
	bool   ignore_panic;


	bool   build_diagnostics;

	bool   use_single_module;
	bool   use_separate_modules;
	LTOKind lto_kind;
	bool   module_per_file;
	bool   cached;
	BuildCacheData build_cache_data;

	bool internal_no_inline;
	bool internal_by_value;
	bool internal_weak_monomorphization;
	bool internal_ignore_llvm_verification;
	bool internal_llvm_no_sroa;
	bool internal_global_entity_graph;
	u64  internal_shuffle_global_entities; // seed, 0 = no shuffle
	bool internal_check_global_edges;

	bool   enable_rvo;

	bool   no_threaded_checker;

	bool   show_debug_messages;

	int    did_you_mean_limit;

	bool   copy_file_contents;

	bool   no_rtti;

	bool   dynamic_map_calls;

	SourceCodeLocationInfo source_code_location_info;
	Array<PathPrefixMap>   path_prefix_maps;

	bool   min_link_libs;

	String export_linked_libs_path;

	bool   print_linker_flags;

	RelocMode      reloc_mode;
	StackProtector stack_protector;

	bool   disable_red_zone;
	bool   disable_unwind;
	bool   no_plt;

	isize max_error_count;

	bool bedrock;
	bool disable_non_constant_globals;
	bool disable_init_fini;


	u32 cmd_doc_flags;
	Array<String> extra_packages;
	Array<String> sandbox_roots;

	bool      test_all_packages;

	gbAffinity affinity;
	isize      thread_count;

	PtrMap<char const *, String> defined_values;

	StringSet target_features_set;
	String target_features_string;
	bool strict_target_features;

	String minimum_os_version_string;
	bool   minimum_os_version_string_given;
	int    minimum_os_version;

};

gb_global BuildContext build_context = {0};

gb_internal bool IS_ODIN_DEBUG(void) {
	return build_context.ODIN_DEBUG;
}


gb_internal bool global_warnings_as_errors(void) {
	return build_context.warnings_as_errors;
}
gb_internal bool global_ignore_warnings(void) {
	return build_context.ignore_warnings;
}

gb_internal isize MAX_ERROR_COLLECTOR_COUNT(void) {
	if (build_context.max_error_count <= 0) {
		return DEFAULT_MAX_ERROR_COLLECTOR_COUNT;
	}
	return build_context.max_error_count;
}

// NOTE: AMD64 targets had their alignment on 128 bit ints bumped from 8 to 16 (undocumented of course).
#if LLVM_VERSION_MAJOR >= 18
	#define AMD64_MAX_ALIGNMENT 16
#else
	#define AMD64_MAX_ALIGNMENT 8
#endif

gb_global TargetMetrics target_linux_amd64 = {
	TargetOs_linux,
	TargetArch_amd64,
	8, 8, AMD64_MAX_ALIGNMENT, 512,
	str_lit("x86_64-pc-linux-gnu"),
};

gb_global TargetMetrics target_darwin_arm64 = {
	TargetOs_darwin,
	TargetArch_arm64,
	8, 8, 16, 16,
	str_lit("arm64-apple-macosx"),
};

struct NamedTargetMetrics {
	String name;
	TargetMetrics *metrics;
};

gb_global NamedTargetMetrics named_targets[] = {
	{ str_lit("darwin_arm64"), &target_darwin_arm64 },
	{ str_lit("linux_amd64"), &target_linux_amd64 },
};

gb_global NamedTargetMetrics *selected_target_metrics;

gb_internal TargetOsKind get_target_os_from_string(String str) {
	for (isize i = 1; i < TargetOs_COUNT; i++) {
		if (str_eq_ignore_case(str, target_os_names[i])) {
			return cast(TargetOsKind)i;
		}
	}
	return TargetOs_Invalid;
}

gb_internal TargetArchKind get_target_arch_from_string(String str) {
	for (isize i = 1; i < TargetArch_COUNT; i++) {
		if (str_eq_ignore_case(str, target_arch_names[i])) {
			return cast(TargetArchKind)i;
		}
	}
	return TargetArch_Invalid;
}

gb_internal bool is_excluded_target_filename(String name) {
	String original_name = name;
	name = remove_extension_from_path(name);

	if (string_starts_with(name, str_lit("."))) {
		// Ignore .*.odin files
		return true;
	}

	String str1 = {};
	String str2 = {};
	isize n = 0;

	str1 = name;
	n = str1.len;
	for (isize i = str1.len-1; i >= 0 && str1[i] != '_'; i--) {
		n -= 1;
	}
	str1 = substring(str1, n, str1.len);

	str2 = substring(name, 0, gb_max(n-1, 0));
	n = str2.len;
	for (isize i = str2.len-1; i >= 0 && str2[i] != '_'; i--) {
		n -= 1;
	}
	str2 = substring(str2, n, str2.len);

	if (str1 == name) {
		return false;
	}

	TargetOsKind   os1   = get_target_os_from_string(str1);
	TargetArchKind arch1 = get_target_arch_from_string(str1);
	TargetOsKind   os2   = get_target_os_from_string(str2);
	TargetArchKind arch2 = get_target_arch_from_string(str2);

	if (os1 != TargetOs_Invalid && arch2 != TargetArch_Invalid) {
		return os1 != build_context.metrics.os || arch2 != build_context.metrics.arch;
	} else if (arch1 != TargetArch_Invalid && os2 != TargetOs_Invalid) {
		return arch1 != build_context.metrics.arch || os2 != build_context.metrics.os;
	} else if (os1 != TargetOs_Invalid) {
		return os1 != build_context.metrics.os;
	} else if (arch1 != TargetArch_Invalid) {
		return arch1 != build_context.metrics.arch;
	}

	return false;
}


struct LibraryCollections {
	String name;
	String path;
};

gb_global Array<LibraryCollections> library_collections = {0};

gb_internal void add_library_collection(String name, String path) {
	LibraryCollections lc = {name, path};
	array_add(&library_collections, lc);
}

gb_internal bool find_library_collection_path(String name, String *path) {
	for (auto const &lc : library_collections) {
		if (lc.name == name) {
			if (path) *path = lc.path;
			return true;
		}
	}
	return false;
}

gb_internal bool is_arch_x86(void) {
	return build_context.metrics.arch == TargetArch_amd64;
}

// TODO(bill): OS dependent versions for the BuildContext
// join_path
// is_dir
// is_file
// is_abs_path
// has_subdir

gb_global String const SEPARATOR_STRING = str_lit("/");

gb_internal String internal_odin_root_dir(void);

gb_internal String odin_root_dir(void) {
	if (global_module_path_set) {
		return global_module_path;
	}

	gbAllocator a = permanent_allocator();
	char const *found = gb_get_env("ODIN_ROOT", a);
	if (found) {
		String path = path_spelled(a, make_string_c(found));
			path = normalize_path(a, path, SEPARATOR_STRING);

		global_module_path = path;
		global_module_path_set = true;
		return global_module_path;
	}
	return internal_odin_root_dir();
}


#if   defined(GB_SYSTEM_OSX)

#include <mach-o/dyld.h>

gb_internal String path_to_fullpath(gbAllocator a, String s, bool *ok_);

gb_internal String internal_odin_root_dir(void) {
	String path = global_module_path;
	isize len, i;
	u8 *text;

	if (global_module_path_set) {
		return global_module_path;
	}

	auto path_buf = array_make<char>(heap_allocator(), 300);
	defer (array_free(&path_buf));

	len = 0;
	for (;;) {
		u32 sz = path_buf.count;
		int res = _NSGetExecutablePath(&path_buf[0], &sz);
		if(res == 0) {
			len = sz;
			break;
		} else {
			array_resize(&path_buf, sz + 1);
		}
	}

	mutex_lock(&string_buffer_mutex);
	defer (mutex_unlock(&string_buffer_mutex));

	text = permanent_alloc_array<u8>(len + 1);
	gb_memmove(text, &path_buf[0], len);

	path = path_to_fullpath(heap_allocator(), make_string(text, len), nullptr);

	for (i = path.len-1; i >= 0; i--) {
		u8 c = path[i];
		if (c == '/' || c == '\\') {
			break;
		}
		path.len--;
	}

	global_module_path = path;
	global_module_path_set = true;

	return path;
}
#else

// NOTE: Linux / Unix is unfinished and not tested very well.
#include <sys/stat.h>

gb_internal String path_to_fullpath(gbAllocator a, String s, bool *ok_);

gb_internal String internal_odin_root_dir(void) {
	String path = global_module_path;
	isize len, i;
	u8 *text;

	if (global_module_path_set) {
		return global_module_path;
	}

	auto path_buf = array_make<char>(heap_allocator(), 300);
	defer (array_free(&path_buf));

	len = 0;
	for (;;) {
		// This is not a 100% reliable system, but for the purposes
		// of this compiler, it should be _good enough_.
		// That said, there's no solid 100% method on Linux to get the program's
		// path without checking this link. Sorry.
#if   defined(GB_SYSTEM_LINUX)
		len = readlink("/proc/self/exe", &path_buf[0], path_buf.count);
#endif
		if(len == 0 || len == -1) {
			return make_string(nullptr, 0);
		}
		if (len < path_buf.count) {
			break;
		}
		array_resize(&path_buf, 2*path_buf.count + 300);
	}

	mutex_lock(&string_buffer_mutex);
	defer (mutex_unlock(&string_buffer_mutex));

	text = permanent_alloc_array<u8>(len + 1);

	gb_memmove(text, &path_buf[0], len);

	path = path_to_fullpath(heap_allocator(), make_string(text, len), nullptr);
	for (i = path.len-1; i >= 0; i--) {
		u8 c = path[i];
		if (c == '/' || c == '\\') {
			break;
		}
		path.len--;
	}

	global_module_path = path;
	global_module_path_set = true;

	return path;
}
#endif

#if   defined(GB_SYSTEM_OSX) || defined(GB_SYSTEM_UNIX)

struct PathToFullpathResult {
	String result;
	bool   ok;
};

gb_internal String path_to_fullpath(gbAllocator a, String s, bool *ok_) {
	static gb_thread_local StringMap<PathToFullpathResult> cache;

	PathToFullpathResult *cached = string_map_get(&cache, s);
	if (cached != nullptr) {
		if (ok_) *ok_ = cached->ok;
		return copy_string(a, cached->result);
	}

	char *p;
	p = realpath(cast(char *)s.text, 0);
	defer (free(p));
	if(p == nullptr) {
		if (ok_) *ok_ = false;

		// Path doesn't exist or is malformed, Windows's `GetFullPathNameW` does not check for
		// existence of the file where `realpath` does, which causes different behaviour between platforms.
		// Two things could be done here:
		// 1. clean the path and resolve it manually, just like the Windows function does,
		//    probably requires porting `filepath.clean` from Odin and doing some more processing.
		// 2. just return a copy of the original path.
		//
		// I have opted for 2 because it is much simpler + we already return `ok = false` + further
		// checks and processes will use the path and cause errors (which we want).
		String result = copy_string(a, s);

		PathToFullpathResult cached_result = {};
		cached_result.result = copy_string(permanent_allocator(), result);
		cached_result.ok     = false;
		string_map_set(&cache, copy_string(permanent_allocator(), s), cached_result);

		return result;
	}
	if (ok_) *ok_ = true;
	String result = copy_string(a, make_string_c(p));

	PathToFullpathResult cached_result = {};
	cached_result.result = copy_string(permanent_allocator(), result);
	cached_result.ok     = true;
	string_map_set(&cache, copy_string(permanent_allocator(), s), cached_result);

	return result;
}
#else
#error Implement system
#endif


gb_internal String path_spelled_existing(gbAllocator a, String path, bool *ok_) {
	String res = path_spelled(a, path);
	if (ok_) {
		FileId id = {};
		*ok_ = res.len > 0 && path_file_id(res, &id);
	}
	return res;
}

gb_internal String get_fullpath_relative(gbAllocator a, String base_dir, String path, bool *ok_) {
	u8 *str = gb_alloc_array(heap_allocator(), u8, base_dir.len+1+path.len+1);
	defer (gb_free(heap_allocator(), str));

	isize i = 0;
	gb_memmove(str+i, base_dir.text, base_dir.len); i += base_dir.len;
	gb_memmove(str+i, "/", 1);                      i += 1;
	gb_memmove(str+i, path.text,     path.len);     i += path.len;
	str[i] = 0;

	// IMPORTANT NOTE(bill): Remove trailing path separators
	// this is required to make sure there is a conventional
	// notation for the path
	for (/**/; i > 0; i--) {
		u8 c = str[i-1];
		if (c != '/' && c != '\\') {
			break;
		}
	}

	String res = make_string(str, i);
	return path_spelled_existing(a, res, ok_);
}


gb_internal String get_fullpath_base_collection(gbAllocator a, String path, bool *ok_) {
	String module_dir = odin_root_dir();

	String base = str_lit("base/");

	isize str_len = module_dir.len + base.len + path.len;
	u8 *str = gb_alloc_array(heap_allocator(), u8, str_len+1);
	defer (gb_free(heap_allocator(), str));

	isize i = 0;
	gb_memmove(str+i, module_dir.text, module_dir.len); i += module_dir.len;
	gb_memmove(str+i, base.text, base.len);             i += base.len;
	gb_memmove(str+i, path.text, path.len);             i += path.len;
	str[i] = 0;

	String res = make_string(str, i);
	return path_spelled_existing(a, res, ok_);
}

gb_internal String get_fullpath_core_collection(gbAllocator a, String path, bool *ok_) {
	String module_dir = odin_root_dir();

	String core = str_lit("core/");

	isize str_len = module_dir.len + core.len + path.len;
	u8 *str = gb_alloc_array(heap_allocator(), u8, str_len+1);
	defer (gb_free(heap_allocator(), str));

	isize i = 0;
	gb_memmove(str+i, module_dir.text, module_dir.len); i += module_dir.len;
	gb_memmove(str+i, core.text, core.len);             i += core.len;
	gb_memmove(str+i, path.text, path.len);             i += path.len;
	str[i] = 0;

	String res = make_string(str, i);
	return path_spelled_existing(a, res, ok_);
}

gb_internal bool show_error_line(void) {
	return !build_context.hide_error_line && !build_context.json_errors;
}

gb_internal bool terse_errors(void) {
	return build_context.terse_errors;
}
gb_internal bool json_errors(void) {
	return build_context.json_errors;
}
gb_internal bool has_ansi_terminal_colours(void) {
	return build_context.has_ansi_terminal_colours && !json_errors();
}

gb_internal bool has_asm_extension(String const &path) {
	String ext = path_extension(path);
	if (ext == ".asm") {
		return true;
	} else if (ext == ".s") {
		return true;
	} else if (ext == ".S") {
		return true;
	}
	return false;
}

gb_internal String path_prefix_map_apply(String path) {
	for (isize i = build_context.path_prefix_maps.count-1; i >= 0; i--) {
		PathPrefixMap const &m = build_context.path_prefix_maps[i];
		if (path.len < m.from.len) {
			continue;
		}
		bool match = true;
		for (isize j = 0; j < m.from.len; j++) {
			u8 a = path[j];
			u8 b = m.from[j];
			if (a != b) {
				match = false;
				break;
			}
		}
		if (!match) {
			continue;
		}
		String rest = substring(path, m.from.len, path.len);
		bool from_ends_in_separator = path_is_separator(m.from[m.from.len-1]);
		if (rest.len > 0 && !path_is_separator(rest[0]) && !from_ends_in_separator) {
			continue;
		}
		bool to_ends_in_separator = m.to.len > 0 && (m.to[m.to.len-1] == '/' || m.to[m.to.len-1] == '\\');
		if (rest.len > 0 && path_is_separator(rest[0]) && (m.to.len == 0 || to_ends_in_separator)) {
			rest = substring(rest, 1, rest.len);
		}
		return concatenate_strings(permanent_allocator(), m.to, rest);
	}
	return path;
}

// temporary
gb_internal char *token_pos_to_string(TokenPos const &pos) {
	gbString s = gb_string_make_reserve(temporary_allocator(), 128);
	String file = get_file_path_string(pos.file_id);
	switch (build_context.ODIN_ERROR_POS_STYLE) {
	default: /*fallthrough*/
	case ErrorPosStyle_Default:
		s = gb_string_append_fmt(s, "%.*s(%d:%d)", LIT(file), pos.line, pos.column);
		break;
	case ErrorPosStyle_Unix:
		s = gb_string_append_fmt(s, "%.*s:%d:%d:", LIT(file), pos.line, pos.column);
		break;
	}
	return s;
}

gb_internal bool parse_macos_version(String version, int *components) {
	constexpr int limits[3] = {65535, 99, 99};
	int component = 0;
	bool have_digit = false;
	for (isize i = 0; i < version.len; i++) {
		u8 c = version[i];
		if (c >= '0' && c <= '9') {
			have_digit = true;
			components[component] = 10*components[component] + c-'0';
			if (components[component] > limits[component]) {
				return false;
			}
		} else if (c == '.' && component < 2 && have_digit) {
			component++;
			have_digit = false;
		} else {
			return false;
		}
	}
	return have_digit;
}

gb_internal void init_build_context_error_pos_style() {
	build_context.ODIN_ERROR_POS_STYLE = ErrorPosStyle_Default;

	char const *found = gb_get_env("ODIN_ERROR_POS_STYLE", permanent_allocator());
	if (found) {
		ErrorPosStyle kind = ErrorPosStyle_Default;
		String style = make_string_c(found);
		style = string_trim_whitespace(style);
		if (style == "" || style == "default" || style == "odin") {
			kind = ErrorPosStyle_Default;
		} else if (style == "unix" || style == "gcc" || style == "clang" || style == "llvm") {
			kind = ErrorPosStyle_Unix;
		} else {
			gb_printf_err("Invalid ODIN_ERROR_POS_STYLE: got %.*s\n", LIT(style));
			gb_printf_err("Valid formats:\n");
			gb_printf_err("\t\"default\" or \"odin\"\n");
			gb_printf_err("\t\tpath(line:column) message\n");
			gb_printf_err("\t\"unix\"\n");
			gb_printf_err("\t\tpath:line:column: message\n");
			gb_exit(1);
		}

		build_context.ODIN_ERROR_POS_STYLE = kind;
	}
}

gb_internal void init_build_context(TargetMetrics *cross_target) {
	BuildContext *bc = &build_context;

	gb_affinity_init(&bc->affinity);
	if (bc->thread_count == 0) {
		bc->thread_count = gb_max(bc->affinity.thread_count, 1);
	}

	bc->ODIN_VENDOR  = str_lit("oden");
	bc->ODIN_VERSION = ODIN_VERSION;
	bc->ODIN_ROOT    = odin_root_dir();

	if (bc->max_error_count <= 0) {
		bc->max_error_count = DEFAULT_MAX_ERROR_COLLECTOR_COUNT;
	}

	bc->copy_file_contents = true;

#if defined(GB_SYSTEM_OSX) && defined(GB_CPU_ARM) && defined(GB_ARCH_64_BIT)
	TargetMetrics *metrics = &target_darwin_arm64;
#elif defined(GB_SYSTEM_LINUX) && defined(GB_CPU_X86) && defined(GB_ARCH_64_BIT)
	TargetMetrics *metrics = &target_linux_amd64;
#else
	#error "Oden requires a macOS ARM64 or Linux AMD64 host"
#endif

	if (cross_target != nullptr && metrics != cross_target) {
		bc->cross_compiling = true;
		metrics = cross_target;
	}

	GB_ASSERT(metrics->os != TargetOs_Invalid);
	GB_ASSERT(metrics->arch != TargetArch_Invalid);
	GB_ASSERT(metrics->ptr_size > 1);
	GB_ASSERT(metrics->int_size  > 1);
	GB_ASSERT(metrics->max_align > 1);
	GB_ASSERT(metrics->max_simd_align > 1);

	GB_ASSERT(metrics->int_size >= metrics->ptr_size);
	if (metrics->int_size > metrics->ptr_size) {
		GB_ASSERT(metrics->int_size == 2*metrics->ptr_size);
	}

	bc->metrics = *metrics;

	bc->ODIN_OS           = target_os_names[metrics->os];
	bc->ODIN_ARCH         = target_arch_names[metrics->arch];
	bc->endian_kind       = target_endians[metrics->arch];
	bc->ptr_size          = metrics->ptr_size;
	bc->int_size          = metrics->int_size;
	bc->max_align         = metrics->max_align;
	bc->max_simd_align    = metrics->max_simd_align;
	bc->link_flags        = str_lit(" ");

	if (bc->no_rtti && !bc->bedrock) {
		gb_printf_err("-no-rtti requires -bedrock\n");
		gb_exit(1);
	}

	if (metrics->os == TargetOs_linux) {
		if (bc->reloc_mode == RelocMode_Default) {
			bc->reloc_mode = RelocMode_PIC;
		}
		bc->no_plt = LLVM_VERSION_MAJOR >= 19;

		if (bc->minimum_os_version_string_given) {
			gb_printf_err("-minimum-os-version is only supported for macOS\n");
			gb_exit(1);
		}
	} else {
		int version[3] = {14, 4, 0};
		if (bc->minimum_os_version_string_given) {
			gb_zero_item(&version);
			if (!parse_macos_version(bc->minimum_os_version_string, version)) {
				gb_printf_err("Invalid macOS deployment version: %.*s\n", LIT(bc->minimum_os_version_string));
				gb_exit(1);
			}
		}
		bc->minimum_os_version = version[0]*10000 + version[1]*100 + version[2];
		if (bc->minimum_os_version < 140400) {
			gb_printf_err("macOS deployment requires version 14.4 or newer\n");
			gb_exit(1);
		}
		gbString normalized = gb_string_make_reserve(permanent_allocator(), 12);
		normalized = gb_string_append_fmt(normalized, "%d.%d.%d", version[0], version[1], version[2]);
		bc->minimum_os_version_string = make_string_c(normalized);
		bc->metrics.target_triplet = concatenate_strings(permanent_allocator(), metrics->target_triplet, bc->minimum_os_version_string);
		bc->link_flags = concatenate3_strings(permanent_allocator(),
			str_lit("-target "), bc->metrics.target_triplet, str_lit(" "));
	}

	if (!bc->custom_optimization_level) {
		// NOTE(bill): when building with `-debug` but not specifying an optimization level
		// default to `-o:none` to improve the debug symbol generation by default
		if (bc->ODIN_DEBUG) {
			bc->optimization_level = -1; // -o:none
		} else {
			bc->optimization_level = 0; // -o:minimal
		}
	}

	bc->optimization_level = gb_clamp(bc->optimization_level, -1, 3);

	if (bc->optimization_level <= 0) {
		bc->use_separate_modules = true;
	}

	if (build_context.use_single_module) {
		bc->use_separate_modules = false;
	}

	if (bc->lto_kind == LTO_Thin || bc->lto_kind == LTO_Thin_Files) {
#if LLVM_VERSION_MAJOR < 17
		gb_printf_err("-lto:thin requires LLVM 17 or later\n");
		gb_exit(1);
#endif
		if (bc->build_mode == BuildMode_Assembly || bc->build_mode == BuildMode_LLVM_IR) {
			gb_printf_err("-lto:thin is incompatible with -build-mode:asm and -build-mode:llvm-ir\n");
			gb_exit(1);
		}
		if (bc->use_single_module) {
			gb_printf_err("Warning: -lto:thin overrides -use-single-module; separate modules will be used\n");
		}
		bc->use_separate_modules = true;
		if (bc->lto_kind == LTO_Thin_Files) {
			bc->module_per_file = true;
		}
	}

	bc->ODIN_VALGRIND_SUPPORT = bc->metrics.os == TargetOs_linux;
}

gb_internal bool check_single_target_feature_is_valid(String const &feature_list, String const &feature) {
	String_Iterator it = {feature_list, 0};
	String str = {};
	while (string_split_iterator_next(&it, ',', &str)) {
		if (str == feature) {
			return true;
		}
	}

	return false;
}

gb_internal String find_target_feature_ignore_case(String const &feature_list, String const &feature) {
	String_Iterator it = {feature_list, 0};
	String str = {};
	while (string_split_iterator_next(&it, ',', &str)) {
		if (str_eq_ignore_case(str, feature)) {
			return str;
		}
	}

	return {};
}

gb_internal bool check_target_feature_is_valid(String const &feature, TargetArchKind arch, String *invalid) {
	String feature_list = target_features_list[arch];
	String_Iterator it = {feature, 0};
	String str = {};
	while (string_split_iterator_next(&it, ',', &str)) {
		String feature_str = str;
		if (string_starts_with(feature_str, '+') || string_starts_with(feature_str, '-')) {
			feature_str = substring(feature_str, 1, feature_str.len);
			if (feature_str == "") {
				return false;
			}
		}
		if (!check_single_target_feature_is_valid(feature_list, feature_str)) {
			if (invalid) *invalid = str;
			return false;
		}
	}

	return true;
}

gb_internal bool check_target_feature_is_valid_globally(String const &feature, String *invalid) {
	String_Iterator it = {feature, 0};
	String str = {};
	while (string_split_iterator_next(&it, ',', &str)) {
		bool valid = false;
		for (int arch = TargetArch_Invalid; arch < TargetArch_COUNT; arch += 1) {
			if (check_target_feature_is_valid(str, cast(TargetArchKind)arch, invalid)) {
				valid = true;
				break;
			}
		}

		if (!valid) {
			if (invalid) *invalid = str;
			return false;
		}
	}

	return true;
}

gb_internal bool check_target_feature_is_valid_for_target_arch(String const &feature, String *invalid) {
	return check_target_feature_is_valid(feature, build_context.metrics.arch, invalid);
}

gb_internal bool check_target_feature_is_enabled(String const &feature, String *not_enabled) {
	String_Iterator it = {feature, 0};
	String str = {};
	while (string_split_iterator_next(&it, ',', &str)) {
		String feature_str = str;
		bool want_enabled = true;
		if (string_starts_with(feature_str, '+') || string_starts_with(feature_str, '-')) {
			want_enabled = feature_str[0] == '+';
			feature_str = substring(feature_str, 1, feature_str.len);
		}
		if (feature_str == "") {
			// a bare sign names no feature, which cannot be enabled
			if (not_enabled) *not_enabled = str;
			return false;
		}

		String plus_str  = concatenate_strings(temporary_allocator(), make_string_c("+"), feature_str);
		String minus_str = concatenate_strings(temporary_allocator(), make_string_c("-"), feature_str);

		bool has_raw   = string_set_exists(&build_context.target_features_set, feature_str);
		bool has_plus  = string_set_exists(&build_context.target_features_set, plus_str);
		bool has_minus = string_set_exists(&build_context.target_features_set, minus_str);

		// NOTE(jakubtomsu): this way "feature" and "+feature" is ALWAYS equivalent,
		// and also allows the minus sign to do a final override.
		bool is_enabled = (has_plus || has_raw) && !has_minus;

		if (want_enabled != is_enabled) {
			if (not_enabled) *not_enabled = str;
			return false;
		}
	}

	return true;
}

gb_internal bool check_target_feature_is_superset_of(String const &superset, String const &of, String *missing) {
	String_Iterator it = {of, 0};
	String str = {};
	while (string_split_iterator_next(&it, ',', &str)) {
		if (!check_single_target_feature_is_valid(superset, str)) {
			if (missing) *missing = str;
			return false;
		}
	}
	return true;
}

gb_internal String infer_object_extension_from_build_context() {
	return str_lit("o");
}

// NOTE(Jeroen): Set/create the output and other paths and report an error as appropriate.
// We've previously called `parse_build_flags`, so `out_filepath` should be set.
gb_internal bool init_build_paths(String init_filename) {
	gbAllocator   ha = heap_allocator();
	BuildContext *bc = &build_context;

	// NOTE(Jeroen): We're pre-allocating BuildPathCOUNT slots so that certain paths are always at the same enumerated index.
	array_init(&bc->build_paths, permanent_allocator(), BuildPathCOUNT);

	string_set_init(&bc->target_features_set, 1024);

	// Turn given init path into a `Path`, which includes normalizing it into a full path.
	bc->build_paths[BuildPath_Main_Package] = path_from_string(ha, init_filename);

	Path   main_pkg           = bc->build_paths[BuildPath_Main_Package];
	bool   main_pkg_is_dir    = path_is_directory(main_pkg);
	bool   main_pkg_is_root   = main_pkg_is_dir && path_is_root(main_pkg.basename);
	String build_project_name = last_path_element(main_pkg.basename);
	if (main_pkg_is_dir && !main_pkg_is_root) {
		String spelled = path_last_element_spelled(init_filename);
		if (spelled.len > 0 && spelled != "." && spelled != "..") {
			build_project_name = spelled;
		}
	}

	if (main_pkg_is_root || build_project_name.len == 0) {
		// Happens when building a package at root.
		build_project_name = str_lit("/");
	}

	bc->ODIN_BUILD_PROJECT_NAME = build_project_name;

	bool produces_output_file = false;
	if (bc->command_kind == Command_doc && bc->cmd_doc_flags & CmdDocFlag_DocFormat) {
		produces_output_file = true;
	} else if (bc->command_kind & Command__does_build) {
		produces_output_file = true;
	}

	if (!produces_output_file) {
		// Command doesn't produce output files. We're done.
		return true;
	}

	String output_extension;
	if (bc->command_kind == Command_doc && bc->cmd_doc_flags & CmdDocFlag_DocFormat) {
		output_extension = str_lit("odin-doc");
	} else {
		switch (bc->build_mode) {
		case BuildMode_Executable:
			output_extension = {};
			break;
		case BuildMode_DynamicLibrary:
			output_extension = bc->metrics.os == TargetOs_darwin ? str_lit("dylib") : str_lit("so");
			break;
		case BuildMode_StaticLibrary:
			output_extension = str_lit("a");
			break;
		case BuildMode_Object:
			output_extension = infer_object_extension_from_build_context();
			break;
		case BuildMode_Assembly:
			output_extension = str_lit("S");
			break;
		case BuildMode_LLVM_IR:
			output_extension = str_lit("ll");
			break;
		default:
			GB_PANIC("Unhandled build mode.");
		}
	}

	Path output_path = {};

	if (bc->out_filepath.len > 0) {
		String out           = bc->out_filepath;
		bool   names_dir     = out.text[out.len-1] == '/';
		String out_trimmed   = path_trim_trailing_separators(out);
		bool   out_is_dir    = path_is_directory(out_trimmed);
		bool   may_be_dir    = build_context.build_mode == BuildMode_Object || build_context.build_mode == BuildMode_Assembly;

		if (build_context.build_mode == BuildMode_LLVM_IR) {
			if (!out_is_dir) {
				gb_printf_err("Output path %.*s should be an existing directory for LLVM-IR output.\n", LIT(out));
				return false;
			}
			output_path.basename = copy_string(ha, out_trimmed);
		} else if (may_be_dir && out_is_dir) {
			output_path.basename = copy_string(ha, out_trimmed);
		} else {
			if (out_is_dir) {
				gb_printf_err("Output path %.*s is a directory.\n", LIT(out));
				return false;
			}
			if (names_dir) {
				gb_printf_err("Output path %.*s names a directory that does not exist; give a file name.\n", LIT(out));
				return false;
			}

			String name = path_last_element_spelled(out_trimmed);
			String dir  = substring(out_trimmed, 0, out_trimmed.len - name.len);
			dir = path_trim_trailing_separators(dir);
			if (!path_is_directory(dir)) {
				gb_printf_err("Output directory %.*s does not exist.\n", LIT(dir));
				return false;
			}
			if (dir.len > 0 && dir.text[dir.len-1] == '/') {
				dir.len -= 1;
			}

			char const *reason = nullptr;
			if (!path_is_valid_file_name(name, &reason)) {
				gb_printf_err("Output name '%.*s' is not a valid file name: %s.\n", LIT(name), reason);
				return false;
			}

			String ext = {};
			for (isize i = name.len-1; i > 0; i--) {
				if (name.text[i] == '.') {
					ext  = substring(name, i+1, name.len);
					name = substring(name, 0, i);
					break;
				}
			}

			output_path.basename = copy_string(ha, dir);
			output_path.name     = copy_string(ha, name);
			output_path.ext      = copy_string(ha, ext);
		}
	} else {
		String output_name = {};

		if (main_pkg_is_dir) {
			if (main_pkg_is_root) {
				gb_printf_err("The package directory %.*s/ is the filesystem root, which has no name to give the output. Use `-out:<name>` to set it.\n", LIT(main_pkg.basename));
				return false;
			}
			output_name = build_project_name;
		} else {
			output_name = path_last_element_spelled(init_filename);
			if (string_ends_with(output_name, str_lit(".odin"))) {
				output_name.len -= 5;
			}
		}

		char const *reason = nullptr;
		if (!path_is_valid_file_name(output_name, &reason)) {
			gb_printf_err("The output would be named '%.*s', which is not a valid file name: %s. Use `-out:<name>` to set it.\n", LIT(output_name), reason);
			return false;
		}

		String cwd = path_working_directory(ha);
		if (cwd.len == 0) {
			gb_printf_err("Cannot read the current directory, where the output goes. Use `-out:<path>` to set it.\n");
			return false;
		}
		debugf("Output will be named after %.*s and placed in the current directory %.*s.\n", LIT(output_name), LIT(cwd));

		output_path.basename = cwd;
		output_path.name     = copy_string(ha, output_name);
		output_path.ext      = copy_string(ha, output_extension);

		if (output_path.ext.len == 0) {
			String bare = path_to_string(ha, output_path);
			if (path_is_directory(bare)) {
				output_path.ext = copy_string(ha, STR_LIT("bin"));
			}
			gb_free(ha, bare.text);
		}
	}

	bc->build_paths[BuildPath_Output] = output_path;

	if (bc->ODIN_DEBUG && bc->metrics.os == TargetOs_darwin) {
		Path symbol_path;
		symbol_path.basename = copy_string(ha, output_path.basename);
		symbol_path.name     = copy_string(ha, output_path.name);
		symbol_path.ext      = copy_string(ha, str_lit("dSYM"));
		bc->build_paths[BuildPath_Symbols] = symbol_path;
	}

	Path *out = &bc->build_paths[BuildPath_Output];
	if (out->name.len > 0 && out->ext.len == 0) {
		out->ext = copy_string(ha, output_extension);
	}

	if (out->name.len > 0) {
		String output_file = path_to_string(ha, *out);
		defer (gb_free(ha, output_file.text));

		if (path_is_directory(output_file)) {
			gb_printf_err("Output path %.*s is a directory.\n", LIT(output_file));
			return false;
		}

		FileId out_id = {};
		FileId in_id  = {};
		if (!main_pkg_is_dir && path_file_id(output_file, &out_id)) {
			String input_file = path_to_string(ha, main_pkg);
			defer (gb_free(ha, input_file.text));
			if (path_file_id(input_file, &in_id) && file_id_equal(out_id, in_id)) {
				gb_printf_err("Output path %.*s would overwrite the input %.*s.\n", LIT(output_file), LIT(input_file));
				return false;
			}
		}
	}

	// gbFile      output_file_test;
	// const char* output_file_name = (const char*)output_file.text;
	// gbFileError output_test_err = gb_file_open_mode(&output_file_test, gbFileMode_Append | gbFileMode_Rw, output_file_name);

	// if (output_test_err == 0) {
	// 	gb_file_close(&output_file_test);
	// 	gb_file_remove(output_file_name);
	// } else {
	// 	String output_file = path_to_string(ha, bc->build_paths[BuildPath_Output]);
	// 	defer (gb_free(ha, output_file.text));
	// 	gb_printf_err("No write permissions for output path: %.*s\n", LIT(output_file));
	// 	return false;
	// }

	if ((bc->sanitizer_flags & SanitizerFlag_Memory) && bc->metrics.os != TargetOs_linux) {
		gb_printf_err("-sanitize:memory is only supported on Linux\n");
		return false;
	}

	bool no_crt_checks_failed = false;
	if (bc->no_crt && !bc->ODIN_DEFAULT_TO_NIL_ALLOCATOR && !bc->ODIN_DEFAULT_TO_PANIC_ALLOCATOR) {
		gb_printf_err("-no-crt requires either -default-to-nil-allocator or -default-to-panic-allocator\n");
		no_crt_checks_failed = true;
	}

	if (bc->no_crt && !bc->no_thread_local) {
		gb_printf_err("-no-crt requires -no-thread-local\n");
		no_crt_checks_failed = true;
	}

	if (no_crt_checks_failed) {
		return false;
	}

	return true;
}
