# darwinkit import

The Objective-C framework bindings in `core:sys/darwin/*` and `vendor:darwin/*` come from
[darwodin](https://github.com/harold-b/darwodin) (Harold Brenes). Generate a macOS-only binding
tree from the macOS SDK using csgen and Xcode, then import it.

```
python vendor/darwin/_gen/import_darwinkit.py <path/to/macos/darwinkit>
```

The checked-in bindings derive from darwodin `08a4e2827` and the macOS 26.2 SDK.

## Placement

| Collection        | Frameworks |
|-------------------|------------|
| `core:sys/darwin` | CoreFoundation, CoreGraphics, CoreText, DiskArbitration, FSEvents, Foundation, IOKit, Security |
| `vendor:darwin`   | everything else |

Packages in `core:sys/darwin` never import `vendor:darwin`; the script fails if a regeneration would
make one do so. darwinkit's `ObjectiveC` package is not imported, `core:sys/darwin/ObjectiveC` is
maintained by hand. `vendor:darwin/CoreVideo` is hand-written as well.

## What the script changes

- Relative imports (`"../Foundation"`) become collection imports.
- darwodin's own `libc` and `mach` packages are replaced by `core:sys/posix` and `core:sys/darwin`
  (`MACH_MAP` and `LIBC_MAP` in the script). A new symbol without a mapping stops the import.
- Overload groups whose members are all class methods get `objc_is_class_method=true`, so that
  `NS.String.stringWithContentsOfURL(...)` resolves.
- Every method whose last parameter is a `^^NS.Error` out-parameter gets an Odin-style wrapper:

  ```odin
  library, err := device->newLibraryWithSource(source, options)
  ```

  The wrapper returns `(res: T, err: ^NS.Error)`, `(ok: bool, err: ^NS.Error)` for `bool` methods,
  or just `err`. Methods returning `instancetype` return a pointer to their own class. The raw method
  is always available with an `_error` suffix (`Device_newLibraryWithSource_options_error`), and
  overload groups refer to the wrapper. When a wrapper would collide with another method of the same
  name or signature (usually a deprecated variant without `error:`), only the raw method is
  provided.
- Enums which are flag sets in the SDK but which csgen emitted as plain enums (`FLAG_ENUMS`) become a
  `bit_set` of the same name over an element enum of bit indices, e.g. `MTL.TextureUsage` is
  `bit_set[MTL.TextureUsageFlag]`. A member equal to 0 or to a combination of bits becomes a
  constant, e.g. `MTL.TextureUsage_Unknown :: MTL.TextureUsage{}`; a combination which sets bits
  no member names becomes a `transmute`, e.g. `MTL.Stages_All`.
- Flag enums with multi-bit fields (`FLAG_ENUM_FIELDS`) expose field values as bit-set constants.
  Read a field with its mask, for example
  `writing & NS.DataWritingOptions_FileProtectionMask == NS.DataWritingOptions_FileProtectionComplete`.
  Replace the field with `writing &~ NS.DataWritingOptions_FileProtectionMask | new_value`.
  Each field bit has an element named `_Bit<n>`. `NS.SaveOptions` and `CF.SocketCallBackType` remain
  enums because their values are mutually exclusive.
- Enum members mangled by csgen's prefix removal are renamed (`ENUM_MEMBER_FIXES`), e.g.
  `AVFoundation.CaptureSystemPressureFactors` has `SystemTemperature` rather than `ystemTemperature`.
- Enum members which keep a C-style `k` prefix lose it, as csgen does for the rest: `kSecPaddingNone`
  becomes `Sec.SecPadding.None` and `kCGLPFADoubleBuffer` becomes `.DoubleBuffer`. Stripping stops
  at the end of the enum's own name (`kEAGLRenderingAPIOpenGLES1` becomes `.OpenGLES1`), and a name
  which would start with a digit gets a leading `_` (`kColorSync8BitInteger` becomes `._8BitInteger`).
- Plain enums which csgen emits as bit_sets (`NOT_FLAG_ENUMS`) become enums again, e.g.
  `Security.SSLSessionOption`, whose members are option indices 0 to 9.
- Known problems in the generated output are patched (`KNOWN_FIXES`, `ALIAS_FIXES`).
- AppKit's `Foundation.Exports.odin`, which csgen generates so that `import NS "vendor:darwin/AppKit"`
  provides all of Foundation, also gets aliases for Foundation's hand-written top-level declarations
  (`NS.AT`, `NS.scoped_autoreleasepool`, …).
- csgen's one file per class or protocol is merged into one file per family or topic, see below.

## File grouping

csgen writes every class and protocol to its own file. `group_files` merges them, much as Apple's
headers do, using only the names and the superclasses:

1. **Families.** A type goes with the type its name extends, ignoring `Mutable` and role suffixes
   (`GROUP_ROLE_SUFFIXES`: Descriptor, Delegate, State, …): `MTLRenderPipelineState`,
   `MTLRenderPipelineDescriptor` and `MTLRenderPipelineReflection` go together, and `NSMutableArray` goes with `NSArray`.
2. **Subclasses named after their superclass**, and descriptor variants: `MTLRenderCommandEncoder` goes
   with `MTLCommandEncoder`, `NSInputStream` with `NSStream`, `MTLTileRenderPipelineDescriptor` with
   `MTLRenderPipeline`. Not for the general bases in `GROUP_GENERIC_BASES`, so `NSScrollView` is not
   put with `NSView`.
3. **Small types** go with their superclass when it is in the same package: `NSDimension` with `NSUnit`.
4. **Topics.** Families and single types sharing their first word go in one file, named after the
   words they all share: `MTLRender.odin`, `NSTable.odin`, `MKLookAround.odin`.
5. **Kinds.** Single types still on their own that share a last word are put together: `NSViews.odin`.
6. **Overrides** (`GROUP_OVERRIDES`) for what the name rules get wrong, e.g. `NSCoding` goes in `NSObject.odin`.

Types grouped in one file all use `#+build darwin`. Package files, `Foundation.Exports.odin` and
hand-written files keep their names.

## Hand-written files

Every generated file starts with:

```
// Generated by vendor/darwin/_gen/import_darwinkit.py from darwinkit. DO NOT EDIT.
```

The script only overwrites or deletes files that start with that line, and refuses to overwrite a
hand-written file of the same name. Odin-specific helpers belong in separate files next to the
generated ones (e.g. `Foundation_extras.odin`) so that they survive a re-import.

A hand-written procedure named `<generated procedure>_slice` is added to the overload group of that
generated procedure by the script, turning a single generated method into a group whose original
method is renamed with a trailing `_`. This is how `Metal_extras.odin` lets
`encoder->setViewports(viewports[:])` sit alongside `encoder->setViewports(&viewport, 1)`. Since the
script looks for these procedures in the destination package, run it again after adding one.

## License

The bindings and this script are distributed under the same license as the rest of Odin (see
`LICENSE` at the root of the repository), with the agreement of darwodin's author, Harold Brenes.
