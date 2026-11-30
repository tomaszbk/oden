{ pkgs ? import <nixpkgs> {} }:
pkgs.mkShell {
  name = "oden";
  nativeBuildInputs = [
    pkgs.git
    pkgs.llvmPackages_22.clang
    pkgs.llvmPackages_22.llvm
  ];
  LLVM_CONFIG = "${pkgs.llvmPackages_22.llvm.dev}/bin/llvm-config";
}
