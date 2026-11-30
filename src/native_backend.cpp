gb_internal bool native_check_build_mode() {
#if !defined(GB_SYSTEM_OSX) || !defined(GB_CPU_ARM)
	gb_printf_err("-backend:native requires a macOS ARM64 host.\n");
	return false;
#else
	if (build_context.metrics.os != TargetOs_darwin || build_context.metrics.arch != TargetArch_arm64) {
		gb_printf_err("-backend:native requires the darwin_arm64 target.\n");
		return false;
	}
	if (build_context.command_kind == Command_test) {
		gb_printf_err("-backend:native does not support test builds.\n");
		return false;
	}
	switch (build_context.build_mode) {
	case BuildMode_Executable:
	case BuildMode_Object:
	case BuildMode_Assembly:
		return true;
	default:
		gb_printf_err("-backend:native supports only executable, object, and assembly output.\n");
		return false;
	}
#endif
}

#if defined(GB_SYSTEM_OSX) && defined(GB_CPU_ARM)
struct Native_Program {
	gbString assembly;
	Array<Entity *> procedures;
	PtrSet<Entity *> queued;
	Entity *entry;
	isize next_label;
};

struct Native_Procedure {
	Native_Program *program;
	gbString body;
	PtrMap<Entity *, isize> locals;
	Type *result;
	isize slots;
	isize exit_label;
	isize break_label;
	isize continue_label;
};

template <typename... Args>
gb_internal void native_emit(Native_Procedure *p, char const *format, Args... args) {
	p->body = gb_string_append_fmt(p->body, format, args...);
}

gb_internal void native_label(Native_Procedure *p, isize label) {
	native_emit(p, "Loden_%td:\n", label);
}

gb_internal bool native_unsupported(Ast *node, char const *feature) {
	error(node, "The native backend does not support %s", feature);
	return false;
}

gb_internal Type *native_scalar_type(Type *type) {
	if (type == nullptr) {
		return nullptr;
	}
	type = base_type(default_type(type));
	if (type->kind != Type_Basic) {
		return nullptr;
	}
	if (type->Basic.kind == Basic_bool) {
		return type;
	}
	return is_type_integer(type) && !is_type_endian_specific(type) && type_size_of(type) <= 8 ? type : nullptr;
}

gb_internal void native_immediate(Native_Procedure *p, int reg, u64 bits) {
	native_emit(p, "\tmovz x%d, #%u\n", reg, cast(u32)(bits & 0xffff));
	for (u32 shift = 16; shift < 64; shift += 16) {
		u32 half = cast(u32)((bits >> shift) & 0xffff);
		if (half != 0) {
			native_emit(p, "\tmovk x%d, #%u, lsl #%u\n", reg, half, shift);
		}
	}
}

// Each scalar is kept sign- or zero-extended to 64 bits between operations.
gb_internal void native_normalize(Native_Procedure *p, Type *type) {
	isize bits = 8 * type_size_of(type);
	if (type == t_bool) {
		native_emit(p, "\tcmp x0, #0\n\tcset x0, ne\n");
	} else if (bits < 64) {
		native_emit(p, "\t%s x0, x0, #0, #%td\n", is_type_unsigned(type) ? "ubfx" : "sbfx", bits);
	}
}

gb_internal void native_local_address(Native_Procedure *p, isize slot) {
	isize offset = slot * 8;
	if (offset < 4096) {
		native_emit(p, "\tsub x9, x29, #%td\n", offset);
	} else {
		native_immediate(p, 9, cast(u64)offset);
		native_emit(p, "\tsub x9, x29, x9\n");
	}
}

gb_internal void native_store_local(Native_Procedure *p, isize slot) {
	native_local_address(p, slot);
	native_emit(p, "\tstr x0, [x9]\n");
}

gb_internal void native_push(Native_Procedure *p) {
	native_emit(p, "\tstr x0, [sp, #-16]!\n");
}

gb_internal void native_pop(Native_Procedure *p, int reg) {
	native_emit(p, "\tldr x%d, [sp], #16\n", reg);
}

gb_internal bool native_user_entity(Entity *e) {
	return e != nullptr && e->pkg != nullptr && (e->pkg->kind == Package_Init || e->pkg->kind == Package_Normal);
}

gb_internal void native_enqueue(Native_Program *program, Entity *e) {
	if (!ptr_set_update(&program->queued, e)) {
		array_add(&program->procedures, e);
	}
}

gb_internal bool native_expression(Native_Procedure *p, Ast *expr);

gb_internal bool native_call(Native_Procedure *p, Ast *expr) {
	AstCallExpr &call = expr->CallExpr;
	Ast *callee = unparen_expr(call.proc);
	if (callee->tav.mode == Addressing_Type && call.args.count == 1) {
		return native_expression(p, call.args[0]);
	}
	Entity *e = entity_of_node(callee);
	if (e != nullptr && e->kind == Entity_Builtin && e->Builtin.id == BuiltinProc_trap && call.args.count == 0) {
		native_emit(p, "\tbrk #0\n");
		return true;
	}
	bool direct = callee->kind == Ast_Ident;
	if (callee->kind == Ast_SelectorExpr) {
		Entity *qualifier = entity_of_node(callee->SelectorExpr.expr);
		direct = qualifier != nullptr && qualifier->kind == Entity_ImportName;
	}
	if (!direct || call.was_selector || e == nullptr || (e->kind != Entity_Procedure && e->kind != Entity_ProcGroup)) {
		return native_unsupported(expr, "indirect calls");
	}
	if (e->kind == Entity_ProcGroup) {
		e = call.entity_procedure_of;
	}
	if (!native_user_entity(e) || e->kind != Entity_Procedure || e->Procedure.is_foreign ||
	    (e->flags & EntityFlag_Disabled) != 0 || e->Procedure.deferred_procedure.entity != nullptr) {
		return native_unsupported(expr, "this call (expected a direct call to a user procedure)");
	}
	TypeProc &type = base_type(e->type)->Proc;
	if (type.variadic || type.param_count != call.args.count || type.param_count > 8) {
		return native_unsupported(expr, "variadic calls, default arguments, or more than eight arguments");
	}
	for (Ast *arg : call.args) {
		if (arg->kind == Ast_FieldValue) {
			return native_unsupported(arg, "named arguments");
		}
		if (!native_expression(p, arg)) {
			return false;
		}
		native_push(p);
	}
	for (int i = type.param_count - 1; i >= 0; i--) {
		native_pop(p, i);
	}
	native_enqueue(p->program, e);
	native_emit(p, "\tbl Loden_proc_%llu\n", cast(unsigned long long)e->id);
	return true;
}

gb_internal bool native_binary(Native_Procedure *p, Ast *expr) {
	AstBinaryExpr &bin = expr->BinaryExpr;
	if (!native_expression(p, bin.left)) {
		return false;
	}
	if (bin.op.kind == Token_CmpAnd || bin.op.kind == Token_CmpOr) {
		isize done = ++p->program->next_label;
		native_emit(p, "\t%s x0, Loden_%td\n", bin.op.kind == Token_CmpAnd ? "cbz" : "cbnz", done);
		if (!native_expression(p, bin.right)) {
			return false;
		}
		native_label(p, done);
		return true;
	}
	native_push(p);
	if (!native_expression(p, bin.right)) {
		return false;
	}
	native_pop(p, 1);

	bool is_unsigned = is_type_unsigned(type_of_expr(unparen_expr(bin.left)));
	char const *instruction = nullptr;
	char const *condition = nullptr;
	switch (bin.op.kind) {
	case Token_Add:    instruction = "add"; break;
	case Token_Sub:    instruction = "sub"; break;
	case Token_Mul:    instruction = "mul"; break;
	case Token_And:    instruction = "and"; break;
	case Token_Or:     instruction = "orr"; break;
	case Token_Xor:    instruction = "eor"; break;
	case Token_AndNot: instruction = "bic"; break;
	case Token_CmpEq:  condition = "eq"; break;
	case Token_NotEq:  condition = "ne"; break;
	case Token_Lt:     condition = is_unsigned ? "lo" : "lt"; break;
	case Token_LtEq:   condition = is_unsigned ? "ls" : "le"; break;
	case Token_Gt:     condition = is_unsigned ? "hi" : "gt"; break;
	case Token_GtEq:   condition = is_unsigned ? "hs" : "ge"; break;
	default: return native_unsupported(expr, "this binary operator");
	}
	if (instruction != nullptr) {
		native_emit(p, "\t%s x0, x1, x0\n", instruction);
	} else {
		native_emit(p, "\tcmp x1, x0\n\tcset x0, %s\n", condition);
	}
	return true;
}

gb_internal bool native_expression(Native_Procedure *p, Ast *expr) {
	expr = unparen_expr(expr);
	TypeAndValue tv = type_and_value_of_expr(expr);
	if (expr->kind == Ast_CallExpr && tv.mode == Addressing_NoValue) {
		return native_call(p, expr);
	}
	Type *type = native_scalar_type(tv.type);
	if (type == nullptr || tv.mode == Addressing_Type) {
		return native_unsupported(expr, "this value type (expected an integer up to 64 bits or bool)");
	}
	if (tv.value.kind == ExactValue_Integer) {
		u64 bits = is_type_unsigned(type) ? exact_value_to_u64(tv.value) : cast(u64)exact_value_to_i64(tv.value);
		native_immediate(p, 0, bits);
		return true;
	}
	if (tv.value.kind == ExactValue_Bool) {
		native_emit(p, "\tmov x0, #%d\n", cast(int)tv.value.value_bool);
		return true;
	}
	switch (expr->kind) {
	case Ast_Ident: {
		Entity *e = entity_of_node(expr);
		isize *slot = map_get(&p->locals, e);
		if (slot == nullptr) {
			return native_unsupported(expr, "global or implicit variables");
		}
		native_local_address(p, *slot);
		native_emit(p, "\tldr x0, [x9]\n");
		return true;
	}
	case Ast_BinaryExpr:
		if (!native_binary(p, expr)) {
			return false;
		}
		break;
	case Ast_UnaryExpr:
		if (!native_expression(p, expr->UnaryExpr.expr)) {
			return false;
		}
		switch (expr->UnaryExpr.op.kind) {
		case Token_Add: return true;
		case Token_Sub: native_emit(p, "\tneg x0, x0\n"); break;
		case Token_Xor:
			if (type == t_bool) {
				return native_unsupported(expr, "bitwise complement on a bool");
			}
			native_emit(p, "\tmvn x0, x0\n");
			break;
		case Token_Not: native_emit(p, "\teor x0, x0, #1\n"); break;
		default: return native_unsupported(expr, "this unary operator");
		}
		break;
	case Ast_CallExpr:
		if (!native_call(p, expr)) {
			return false;
		}
		break;
	case Ast_TypeCast:
		if (expr->TypeCast.token.kind != Token_cast) {
			return native_unsupported(expr, "transmute");
		}
		if (!native_expression(p, expr->TypeCast.expr)) {
			return false;
		}
		break;
	default:
		return native_unsupported(expr, cast(char const *)ast_strings[expr->kind].text);
	}
	native_normalize(p, type);
	return true;
}

gb_internal bool native_statement(Native_Procedure *p, Ast *node) {
	if (node == nullptr) {
		return true;
	}
	switch (node->kind) {
	case Ast_EmptyStmt:
		return true;
	case Ast_BlockStmt:
		if (node->BlockStmt.label != nullptr) {
			return native_unsupported(node, "labelled blocks");
		}
		for (Ast *stmt : node->BlockStmt.stmts) {
			if (!native_statement(p, stmt)) {
				return false;
			}
		}
		return true;
	case Ast_ValueDecl: {
		AstValueDecl &decl = node->ValueDecl;
		if (!decl.is_mutable) {
			return true;
		}
		if (decl.names.count != 1 || decl.values.count > 1 || decl.attributes.count != 0 || decl.is_using) {
			return native_unsupported(node, "multiple declarations, local attributes, or using declarations");
		}
		Ast *name = decl.names[0];
		Entity *e = entity_of_node(name);
		if (decl.values.count != 0) {
			if (!native_expression(p, decl.values[0])) {
				return false;
			}
		} else {
			native_emit(p, "\tmov x0, #0\n");
		}
		if (is_blank_ident(name)) {
			return true;
		}
		if (e == nullptr || native_scalar_type(e->type) == nullptr) {
			return native_unsupported(node, "this local variable type");
		}
		map_set(&p->locals, e, ++p->slots);
		native_store_local(p, p->slots);
		return true;
	}
	case Ast_AssignStmt: {
		AstAssignStmt &assign = node->AssignStmt;
		if (assign.op.kind != Token_Eq || assign.lhs.count != 1 || assign.rhs.count != 1 ||
		    unparen_expr(assign.lhs[0])->kind != Ast_Ident) {
			return native_unsupported(node, "this assignment (expected a single local variable and '=')");
		}
		if (!native_expression(p, assign.rhs[0])) {
			return false;
		}
		if (is_blank_ident(assign.lhs[0])) {
			return true;
		}
		isize *slot = map_get(&p->locals, entity_of_node(assign.lhs[0]));
		if (slot == nullptr) {
			return native_unsupported(node, "assignments to global or implicit variables");
		}
		native_store_local(p, *slot);
		return true;
	}
	case Ast_ReturnStmt: {
		Slice<Ast *> results = node->ReturnStmt.results;
		if (results.count != (p->result != nullptr ? 1 : 0)) {
			return native_unsupported(node, "this return statement");
		}
		if (results.count != 0 && !native_expression(p, results[0])) {
			return false;
		}
		native_emit(p, "\tb Loden_%td\n", p->exit_label);
		return true;
	}
	case Ast_ExprStmt:
		return native_expression(p, node->ExprStmt.expr);
	case Ast_WhenStmt: {
		AstWhenStmt &when = node->WhenStmt;
		return native_statement(p, when.cond->tav.value().value_bool ? when.body : when.else_stmt);
	}
	case Ast_IfStmt: {
		AstIfStmt &branch = node->IfStmt;
		if (branch.label != nullptr) {
			return native_unsupported(node, "labelled if statements");
		}
		if (!native_statement(p, branch.init) || !native_expression(p, branch.cond)) {
			return false;
		}
		isize otherwise = ++p->program->next_label;
		isize done = branch.else_stmt != nullptr ? ++p->program->next_label : otherwise;
		native_emit(p, "\tcbz x0, Loden_%td\n", otherwise);
		if (!native_statement(p, branch.body)) {
			return false;
		}
		if (branch.else_stmt != nullptr) {
			native_emit(p, "\tb Loden_%td\n", done);
			native_label(p, otherwise);
			if (!native_statement(p, branch.else_stmt)) {
				return false;
			}
		}
		native_label(p, done);
		return true;
	}
	case Ast_ForStmt: {
		AstForStmt &loop = node->ForStmt;
		if (loop.label != nullptr) {
			return native_unsupported(node, "labelled loops");
		}
		if (!native_statement(p, loop.init)) {
			return false;
		}
		isize parent_break = p->break_label;
		isize parent_continue = p->continue_label;
		defer ({ p->break_label = parent_break; p->continue_label = parent_continue; });
		isize top = ++p->program->next_label;
		p->continue_label = ++p->program->next_label;
		p->break_label = ++p->program->next_label;
		native_label(p, top);
		if (loop.cond != nullptr) {
			if (!native_expression(p, loop.cond)) {
				return false;
			}
			native_emit(p, "\tcbz x0, Loden_%td\n", p->break_label);
		}
		if (!native_statement(p, loop.body)) {
			return false;
		}
		native_label(p, p->continue_label);
		if (!native_statement(p, loop.post)) {
			return false;
		}
		native_emit(p, "\tb Loden_%td\n", top);
		native_label(p, p->break_label);
		return true;
	}
	case Ast_BranchStmt: {
		AstBranchStmt &branch = node->BranchStmt;
		isize label = branch.token.kind == Token_break ? p->break_label : p->continue_label;
		if (label == 0 || branch.label != nullptr ||
		    (branch.token.kind != Token_break && branch.token.kind != Token_continue)) {
			return native_unsupported(node, "this branch statement");
		}
		native_emit(p, "\tb Loden_%td\n", label);
		return true;
	}
	default:
		return native_unsupported(node, cast(char const *)ast_strings[node->kind].text);
	}
}

gb_internal bool native_emit_procedure(Native_Program *program, Entity *e) {
	DeclInfo *decl = e->decl_info;
	TypeProc &type = base_type(e->type)->Proc;
	String exported_name = {};
	if (e == program->entry) {
		exported_name = str_lit("main");
	} else if (e->Procedure.is_export) {
		exported_name = e->Procedure.link_name.len != 0 ? e->Procedure.link_name : e->token.string;
		if (type.calling_convention != ProcCC_CDecl || exported_name == "main") {
			error(e->token, "The native backend requires exported procedures to use the C calling convention and a name other than 'main'");
			return false;
		}
	}
	for (isize i = 0; i < exported_name.len; i++) {
		u8 c = exported_name[i];
		if (!(gb_char_is_alphanumeric(c) || c == '_')) {
			error(e->token, "The native backend requires exported names to contain only ASCII letters, digits, and underscores");
			return false;
		}
	}
	if (decl == nullptr || decl->proc_lit == nullptr || decl->proc_lit->ProcLit.body == nullptr ||
	    (e->flags & (EntityFlag_ProcBodyChecked | EntityFlag_Disabled)) != EntityFlag_ProcBodyChecked ||
	    (type.calling_convention != ProcCC_Odin && type.calling_convention != ProcCC_Contextless &&
	     type.calling_convention != ProcCC_CDecl) ||
	    type.is_polymorphic || e->Procedure.generated_from_polymorphic || type.variadic ||
	    type.param_count > 8 || type.result_count > 1 || type.has_named_results ||
	    type.optional_ok || type.return_by_pointer || e->Procedure.link_section.len != 0 ||
	    (e->Procedure.link_name.len != 0 && !e->Procedure.is_export) ||
	    (e->flags & (EntityFlag_CustomLinkage_Internal | EntityFlag_CustomLinkage_Strong |
	                 EntityFlag_CustomLinkage_Weak | EntityFlag_CustomLinkage_LinkOnce)) != 0) {
		error(e->token, "The native backend does not support this procedure declaration");
		return false;
	}

	Native_Procedure p = {};
	p.program = program;
	p.exit_label = ++program->next_label;
	p.body = gb_string_make_reserve(heap_allocator(), 256);
	map_init(&p.locals);
	defer ({ gb_string_free(p.body); map_destroy(&p.locals); });
	if (type.result_count != 0) {
		p.result = native_scalar_type(type.results->Tuple.variables[0]->type);
		if (p.result == nullptr) {
			error(e->token, "The native backend does not support this result type");
			return false;
		}
	}
	for (int i = 0; i < type.param_count; i++) {
		Entity *param = type.params->Tuple.variables[i];
		Type *param_type = native_scalar_type(param->type);
		if (param_type == nullptr || param->kind != Entity_Variable ||
		    (param->flags & (EntityFlag_ByPtr | EntityFlag_Using | EntityFlag_AnyInt)) != 0) {
			error(param->token, "The native backend does not support this parameter");
			return false;
		}
		if (is_blank_ident(param->token)) {
			continue;
		}
		map_set(&p.locals, param, ++p.slots);
		native_emit(&p, "\tmov x0, x%d\n", i);
		if (param_type == t_bool) {
			// The caller may leave bits above the bool's byte unspecified.
			native_emit(&p, "\tand x0, x0, #0xff\n");
		}
		native_normalize(&p, param_type);
		native_store_local(&p, p.slots);
	}
	if (!native_statement(&p, decl->proc_lit->ProcLit.body)) {
		return false;
	}
	if (p.result != nullptr) {
		native_emit(&p, "\tbrk #0\n");
	}
	native_label(&p, p.exit_label);
	if (e == program->entry) {
		native_emit(&p, "\tmov w0, #0\n");
	}
	native_emit(&p, "\tmov sp, x29\n\tldp x29, x30, [sp], #16\n\tret\n");

	gbString assembly = gb_string_appendc(program->assembly, "\n\t.p2align 2\n");
	if (exported_name.len != 0) {
		assembly = gb_string_append_fmt(assembly, "\t.globl _%.*s\n_%.*s:\n", LIT(exported_name), LIT(exported_name));
	}
	assembly = gb_string_append_fmt(assembly, "Loden_proc_%llu:\n", cast(unsigned long long)e->id);
	assembly = gb_string_appendc(assembly, "\tstp x29, x30, [sp, #-16]!\n\tmov x29, sp\n");
	isize frame = (p.slots * 8 + 15) &~ 15;
	// Touch each stack page before moving farther past the guard page.
	for (; frame >= 4096; frame -= 4096) {
		assembly = gb_string_appendc(assembly, "\tsub sp, sp, #4096\n\tstr xzr, [sp]\n");
	}
	if (frame != 0) {
		assembly = gb_string_append_fmt(assembly, "\tsub sp, sp, #%td\n", frame);
	}
	program->assembly = gb_string_append(assembly, p.body);
	return true;
}

gb_internal bool native_write_output(gbString assembly) {
	Path path = build_context.build_paths[BuildPath_Output];
	String output = path_to_string(heap_allocator(), path);
	defer (gb_free(heap_allocator(), output.text));
	gbString dir = gb_string_make_length(heap_allocator(), path.basename.text, path.basename.len);
	dir = gb_string_appendc(dir, "/.oden-native-XXXXXX");
	defer (gb_string_free(dir));
	if (mkdtemp(dir) == nullptr) {
		gb_printf_err("Could not create a native build directory for '%.*s': %s\n", LIT(output), strerror(errno));
		return false;
	}
	gbString source = gb_string_appendc(gb_string_duplicate(heap_allocator(), dir), "/program.s");
	gbString artifact = gb_string_appendc(gb_string_duplicate(heap_allocator(), dir), "/output");
	defer ({
		if (build_context.keep_temp_files && build_context.build_mode != BuildMode_Assembly) {
			gb_printf_err("Native build files kept in '%s'\n", dir);
		} else {
			unlink(source);
			unlink(artifact);
			rmdir(dir);
		}
		gb_string_free(source);
		gb_string_free(artifact);
	});
	FILE *file = fopen(source, "wb");
	if (file == nullptr) {
		gb_printf_err("Could not open native assembly '%s': %s\n", source, strerror(errno));
		return false;
	}
	size_t size = cast(size_t)gb_string_length(assembly);
	bool written = fwrite(assembly, 1, size, file) == size;
	if (fclose(file) != 0 || !written) {
		gb_printf_err("Could not write native assembly '%s'\n", source);
		return false;
	}
	if (build_context.build_mode != BuildMode_Assembly) {
		gbString deployment = gb_string_make(heap_allocator(), "-mmacosx-version-min=");
		deployment = gb_string_append_length(deployment, build_context.minimum_os_version_string.text, build_context.minimum_os_version_string.len);
		defer (gb_string_free(deployment));
		String cpu = get_final_microarchitecture();
		gbString microarch = gb_string_make(heap_allocator(), "-mcpu=");
		microarch = gb_string_append_length(microarch, cpu.text, cpu.len);
		defer (gb_string_free(microarch));
		char const *mode = build_context.build_mode == BuildMode_Object ? "-c" : nullptr;
		char const *argv[] = {"/usr/bin/xcrun", "--sdk", "macosx", "clang", "-arch", "arm64",
		                      microarch, deployment, "-o", artifact,
		                      "-x", "assembler", source, mode, nullptr};
		if (build_context.show_system_calls) {
			for (isize i = 0; argv[i] != nullptr; i++) {
				gb_printf_err("%s%s", i == 0 ? "" : " ", argv[i]);
			}
			gb_printf_err("\n");
		}
		if (run_subprocess("/usr/bin/xcrun", argv, false, false) != 0) {
			gb_printf_err("The macOS assembler or linker failed for -backend:native.\n");
			return false;
		}
	}
	char const *result = build_context.build_mode == BuildMode_Assembly ? source : artifact;
	if (rename(result, cast(char const *)output.text) != 0) {
		gb_printf_err("Could not install native build output '%.*s': %s\n", LIT(output), strerror(errno));
		return false;
	}
	return true;
}

gb_internal bool native_generate_code(Checker *checker) {
	CheckerInfo &info = checker->info;
	Native_Program program = {};
	program.entry = info.entry_point;
	program.assembly = gb_string_make(heap_allocator(), "\t.text\n");
	program.procedures = array_make<Entity *>(heap_allocator());
	ptr_set_init(&program.queued);
	defer ({
		gb_string_free(program.assembly);
		array_free(&program.procedures);
		ptr_set_destroy(&program.queued);
	});
	if (program.entry != nullptr) {
		native_enqueue(&program, program.entry);
	} else if (build_context.build_mode == BuildMode_Executable) {
		gb_printf_err("The native backend requires an entry point for executable output.\n");
		return false;
	}
	for (Entity *e : info.entities) {
		if (!native_user_entity(e)) {
			continue;
		}
		if (e->kind == Entity_Procedure && e->Procedure.is_export) {
			native_enqueue(&program, e);
		}
		if ((e->flags & (EntityFlag_Init | EntityFlag_Fini | EntityFlag_Require)) != 0 ||
		    (e->kind == Entity_Variable && e->Variable.is_global && e->min_dep_count.load() != 0)) {
			error(e->token, "The native backend does not support global variables, required declarations, or initialization and finalization procedures");
			return false;
		}
	}
	for (isize i = 0; i < program.procedures.count; i++) {
		if (!native_emit_procedure(&program, program.procedures[i])) {
			return false;
		}
	}
	return native_write_output(program.assembly);
}
#else
gb_internal bool native_generate_code(Checker *) {
	return false;
}
#endif
