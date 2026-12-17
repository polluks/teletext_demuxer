# teletext_demuxer (MorphOS/Reggae)

A demuxer/decoder pair for the Teletext frame format (CEPT-3 / videotex /
teletext frame; "commonly known as videotex, teletext, viewdata or prestel
frames"). Companion of `octamed_demuxer` and the AVIF pair; shares the same
plugin architecture and conventions.

## Project goal

Add Teletext frame support to MorphOS/Reggae as two classic two-port plugins:

- `teletext_demuxer/teletext.demuxer` - parses Teletext frame data, exposes
  the frame info via attributes, and outputs the frame data on output port 1.
- `teletext_decoder/teletext.decoder` - consumes the frame data and renders
  each frame to the Reggae common video format `MMFC_VIDEO_ARGB32`.

## Authoritative references

- `../example/deep_demuxer/class.cpp` - the OFFICIAL Reggae demuxer example
  (iffdeep.demuxer). The plugin skeleton (RTags/ROMTag/JumpTable, library
  lifecycle, init_class, New/GetPort/Get/Pull/Setup, dispatcher) and the
  recognition blob (`ClassAttributes`/`Recognize`/`MMA_RecognizeCode`)
  must be checked against this file.
- `../example/deep_decoder/class.cpp` - the OFFICIAL Reggae decoder example
  (iffdeep.decoder). Output port format `MMFC_VIDEO_ARGB32`.
- `../octamed_demuxer/` - the OctaMED demuxer port; the architecture
  template (library init, two-port object, GetHeader, Pull, Get
  attributes, recognizer blob).
- `vtx_dt` readme (aminet `util/dtype/vtx_dt`): "It only supports full
  frames (960 byte file of 40x24 characters) and carousels of full frames."

## Teletext frame format (as implemented)

- A data stream is a sequence of frames. A frame is exactly 960 bytes:
  24 rows of 40 cell codes.
- Cell codes: `0x20..0x7E` printable ASCII (0x20 = space), `0x7F`
  transparent, `0x00..0x1F` control codes (the reference datatype ignores
  conceal, flash and steady).
- A valid stream is a positive multiple of 960 bytes. Carousels are
  sequences of frames back to back; frames are self-delimiting.

## Layout

- `teletext_demuxer/`
  - `teletext.demuxer.c` - the whole plugin in one C file, mirroring
    `../example/deep_demuxer/class.cpp` section by section: Reggae class
    setup, two-port object (port 0 = input `MMF_STREAM`, port 1 = output
    `MMF_STREAM`), Teletext frame parser (`parse_teletext_frames`), frame
    serving on Pull port 1.
  - `teletext.demuxer.h` - public header: frame constants, `struct
    TeletextInfo`, `struct ObjData`, parser API, Reggae lib entry points,
    extern `VTag`/`InputFormats`/`OutputFormats`.
  - `class_version.h` - `CLASSNAME`, `VERSION`, `REVISION`, `DATE`;
    `VERSTAG`/`VSTRING` are used by the `$VER:` dos identification.
  - `recognize.c` - modern Reggae recognition blob: `ClassAttributes()`
    and `Recognize()` (stream length must be a positive multiple of the
    frame size).
  - `Makefile` - cross build with `ppc-morphos-gcc`, links
    `-labox -lm -lmath`, produces `teletext.demuxer` plus the
    `teletext.demuxer.db` (guru-friendly). The `recognize` blob is built
    `-noixemul -nostdlib` and embedded as the `.dtcode` section.
- `teletext_decoder/`
  - `teletext.decoder.c` - decoder plugin, same skeleton; input port 0 =
    `MMF_STREAM` (frame data from the demuxer), output port 1 =
    `MMFC_VIDEO_ARGB32`.
  - `class_version.h`, `data.c` - decoder version and `ClassAttributes()`
    blob only (decoders carry no `Recognize`).
  - `Makefile` - like the demuxer Makefile but produces `teletext.decoder`
    and embeds `data` as the `.dtcode` section.

The demuxer's public header is shared through
`../teletext_demuxer/teletext.demuxer.h`.

## Design decisions

- **Two plugins, not one**: the demuxer demultiplexes (frame data), the
  decoder renders frames to a Reggae common video format.
- **Demuxer attributes**: `MMA_DataFormat` ("Teletext frame"), `MMA_MediaType`
  (MMT_PICTURE), `MMA_ExtraData` (pointer to `struct TeletextInfo`).
- **Decoder pixel mapping**: each frame cell (960 cells per frame) becomes
  one ARGB32 pixel: `A=255`, `R=G=B=cell value` (no glyph font is
  embedded). The image is 40x24 pixels.

## Reggae skeleton conventions (memorized)

- `ClassBase` = `{LibNode, LibClass/MyClass, Seglist, BaseLock, InitFlag,
  Attributes}`; `LibInit` via `NewCreateLibraryTags` with
  `LIBTAG_FUNCTIONINIT` JumpTable (5 base funcs + `GetClass`),
  `LIBTAG_MACHINE`, `LIBTAG_PUBLIC TRUE`; `ROMTag` Resident + `RTags`
  (`QUERYINFOATTR_*`, `MMA_MediaType`, `MMA_SupportedFormats`).
- `init_class` = `MakeClass(CLASSNAME, "multimedia.class", NULL,
  sizeof(struct ObjData), 0)`, dispatcher through the `EmulLibEntry`
  gate (`TRAP_LIB`), `AddClass`.
- Dispatcher handles `OM_NEW`, `OM_DISPOSE`, `OM_GET`, `MMM_Pull`,
  `MMM_Setup`, `MMM_GetPort`; default → `DoSuperMethodA`.
- Two-port `New`: port 0 `MDP_TYPE_INPUT` / `MMF_STREAM`, port 1
  `MDP_TYPE_OUTPUT` / plugin output format; `InputFormats[]`/
  `OutputFormats[]` are ULONG arrays terminated by 0.
- `Setup` on port 0 runs `GetHeader` (pulls the first 8 bytes, seeks
  back to 0, reads the stream length, validates a positive multiple of
  the frame size, allocates and pulls the whole stream); Pull on
  port 0 is `DoSuperMethodA` (stream passthrough), Pull on port 1
  serves the frame data (demuxer) or the decoded ARGB32 pixels
  (decoder).
- `.dtcode` blob: demuxer `recognize.c` exports `Recognize()` +
  `ClassAttributes()`; decoder `data.c` exports only `ClassAttributes()`
  with `MMA_ClassType MMCLASS_DEMUXER|MMCLASS_DECODER`.

## Coding conventions

- Plain C only; self-contained; big-endian read helpers only
  (`read_be16`/`read_be32` if needed); 0-terminated, NUL-padded names;
  defensive bounds checks against the file size on every field access.
- Keep every Reggae ABI literal value as-is; do NOT rename/replace them.
- No debug logging to stdout/stderr; use `MLOG`/`MLOGV` levels only.

## Build

Requires the MorphOS Reggae SDK headers (`proto/multimedia.h`,
`classes/multimedia/multimedia.h`) and a `ppc-morphos-gcc` cross
toolchain.

    make            # teletext.demuxer (+ .db)
    make install    # copy into MorphOS Classes + flushlib

Host verification without the SDK uses stub headers plus a small harness
that feeds a 960-byte frame file through `parse_teletext_frames` and
checks the frame count.

## Work state

- [x] Teletext frame format facts (frame = 960 bytes, 24x40 cells).
- [x] Demuxer skeleton (library/class init, two ports, GetHeader,
      parser, Pull, Get attributes) modeled on the octamed/avif plugins.
- [x] Decoder skeleton (input frames, output MMFC_VIDEO_ARGB32).
- [x] `recognize.c` (demuxer) and `data.c` (decoder) rewritten to the
      official `Recognize`/`ClassAttributes` API.
- [x] Makefiles (cross `ppc-morphos-gcc` build).
- [ ] Host compile+runtime check (needs stub SDK headers).
- [ ] Verify on real MorphOS hardware (needs ppc-morphos-gcc + Reggae SDK).
