package test_issue_asm_baseless_errors

// AArch64 has no absolute addressing: a memory operand without a base register reached LLVM as `[, #16]`.

main :: proc() {
}
