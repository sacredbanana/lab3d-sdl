# Demo file format

This document describes the format written and read by `src/demo.c`. The
current command-line options are:

- `-record <slot> <file>`: format 0, gzip-compressed recording.
- `-recordx <slot> <file>`: format 1, uncompressed recording with frame
  markers for rewind.
- `-play <file>`: play either format.

All integer fields in the file are little-endian. The format byte is not an
application-version number; the file contains no separate game or schema
version.

## Outer compression

The writer stores format 0 inside a gzip stream, using zlib's level-9 write
mode. Format 1 is written as raw bytes. The reader opens the file through
zlib, which can read either a gzip stream or uncompressed data.

Compression and the format byte serve related but distinct purposes:
format 1 controls the extra markers used for rewind, while the gzip wrapper
is detected independently. Files produced by the current writer use the
pairings above. Only an uncompressed format-1 file is rewindable.

## File header

The header starts with eight bytes:

| Offset | Size | Meaning               |
|--------|-----:|-----------------------|
| 0      |    7 | ASCII bytes `KENDEMO` |
| 7      |    1 | Format: `0` or `1`    |

These are followed by two little-endian 16-bit integers:

| Size | Meaning                        |
|-----:|--------------------------------|
|    2 | Number of variable descriptors |
|    2 | State-buffer size in bytes     |

Each descriptor then appears in order:

|     Size | Meaning                               |
|---------:|---------------------------------------|
|        1 | Variable-name length, in bytes        |
|        1 | Element size in bytes: 1, 2, 4, or 8  |
|        2 | Element count                         |
| variable | Name bytes, without a terminating NUL |

Descriptors describe the state variables registered by the game (the current
list is in `src/lab3d.c`). Their data positions are not stored explicitly:
the reader derives each position by aligning the current offset to the
descriptor's element size, then advancing by `element_size * count`. The
buffer size includes any padding and is rounded up to a multiple of four.
Variable values are serialized as little-endian elements.

Format 1 has an additional two-byte zero value after the last descriptor. This
is a marker that prevents rewinding past the first frame.

## Frame records

Frames follow the header until end-of-file. Each record begins with a
four-byte prefix:

| Size | Meaning                                                 |
|-----:|---------------------------------------------------------|
|    2 | `record_size`, little-endian                            |
|    2 | Time difference from the preceding state, little-endian |

`record_size` is the payload size plus two bytes for the time-difference
field. It does not include its own two-byte field or the optional format-1
trailer. The delta payload therefore contains `record_size - 2` bytes.

The payload is followed by a two-byte little-endian copy of `record_size` in
format 1. Format 0 has no trailing size. The duplicate size lets the reader
locate the previous frame when rewinding. The writer caps the time difference
at `0xFFFF`; playback interprets it in game-clock units.

### Delta payload

The payload represents the XOR difference between the current state buffer
and the preceding state buffer. The initial preceding state is all zeroes.
Consequently, a frame depends on the frames before it and cannot be decoded
as an independent snapshot.

The writer applies a byte-oriented zero-run encoding to the delta:

- A nonzero byte is stored literally.
- A zero byte in the encoded stream introduces a zero run. It is followed by
  the run length as an unsigned base-128 varint (least-significant 7-bit
  group first; the high bit indicates another group).

If the encoded payload is not sufficiently smaller than the full delta, the
writer stores the full, unencoded delta instead. A payload whose length equals
the state-buffer size is interpreted as a full delta; a shorter payload is
zero-run encoded. The reader expands the payload to the complete state-buffer
size, then XORs it with the preceding state to reconstruct the current state.

The time difference is returned by the frame reader. End-of-file or an
incomplete record ends playback; there is no separate frame-count field or
end-of-demo record. The current implementation writes state frames only; it
does not write a separate event stream.

## Reading across game revisions

The reader matches stored variables to the current variable table by exact
name and element size. Unknown or differently sized variables are skipped.
If a stored array has more elements than the current variable, playback
copies only the current variable's capacity. The descriptor's full size still
contributes to the stored buffer layout.

Because state is delta-encoded, playback must begin at the first frame to
reconstruct later states. Rewind is available only for uncompressed
format-1 files with trailing frame-size markers.
