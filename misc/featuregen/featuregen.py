import re
import subprocess
import sys

targets = (
    ("amd64", "x86_64-pc-linux-gnu"),
    ("arm64", "arm64-apple-macosx"),
)

llc, featuregen = sys.argv[1:]
tables = []
for arch, triple in targets:
    help_text = subprocess.check_output(
        [llc, "-mtriple=" + triple, "-mcpu=help", "-o", "/dev/null"],
        input="",
        stderr=subprocess.STDOUT,
        text=True,
    )
    cpu_help, feature_help = help_text.split("Available features for this target:", 1)
    cpu_names = re.findall(r"^  (\S+)\s+- ", cpu_help, re.MULTILINE)
    features = re.findall(r"^  (\S+)\s+- ", feature_help, re.MULTILINE)
    entries = []
    for cpu in cpu_names:
        apple_m = re.fullmatch(r"apple-m(\d+)", cpu)
        if arch == "arm64" and (apple_m is None or int(apple_m[1]) < 3):
            continue
        defaults = subprocess.check_output([featuregen, triple, cpu], text=True).splitlines()
        if arch == "amd64" and "64bit" not in defaults:
            continue
        entries.append((cpu, defaults))
    if arch == "amd64":
        features = [feature for feature in features if feature not in ("16bit-mode", "32bit-mode")]
    if not entries or not features:
        raise RuntimeError(f"Missing LLVM CPU or feature data for {triple}")
    tables.append((arch, entries, features))

print("// Generated with the featuregen script in `misc/featuregen`.")
print('gb_global String target_microarch_list[TargetArch_COUNT] = {\n\tstr_lit(""),')
for _, entries, _ in tables:
    names = ",".join(cpu for cpu, _ in entries)
    print(f'\tstr_lit("{names}"),')
print("};\n")

print('gb_global String target_features_list[TargetArch_COUNT] = {\n\tstr_lit(""),')
for _, _, features in tables:
    print(f'\tstr_lit("{",".join(features)}"),')
print("};\n")

print("gb_global int target_microarch_counts[TargetArch_COUNT] = {\n\t0,")
for _, entries, _ in tables:
    print(f"\t{len(entries)},")
print("};\n")

print("gb_global MicroarchFeatureList microarch_features_list[] = {")
for arch, entries, _ in tables:
    print(f"\t// TargetArch_{arch}:")
    for cpu, defaults in entries:
        print(f'\t{{ str_lit("{cpu}"), str_lit("{",".join(defaults)}") }},')
print("};")
