# MCC's Halo 3 sound banks

Halo 3 in The Master Chief Collection keeps no sound samples in its maps.
A sound tag (`snd!`) and the map's sound gestalt (`ugh!`) still hold
everything about how a sound plays: pitch ranges, permutations, gains,
distances. The samples are in FMOD sound banks beside the maps. This page
says how the engine reads them (`port/linux/game/halo2/h3_sound_banks.c`).

Everything is read in place from the player's own install, read-only.
Nothing from these files is written to disk or shipped with the engine.

## Where the files are

In MCC's `halo3` folder:

- `fmod/pc/sfx.fsb`: every sound but the dialogue;
- `fmod/pc/<language>.fsb` (`english.fsb`, `french.fsb` and so on): the
  dialogue, one bank per language. All the language banks list the same
  streams in the same order. The engine reads `english.fsb`;
- `fmod/pc/<bank>.fsb.info`: a list for each bank;
- `halo3.dll`: the game's own library, which holds the Vorbis setup
  headers the banks leave out (below).

The engine finds the folder from the setting `halo3.mcc_folder`, else from
the folder the MCC maps are read from (its parent), else from MCC's
install in a Steam library.

## The banks

Each bank is an FSB5 file (`fsb5.c` reads the container; its header
comment gives the layout). Every stream in these banks is FMOD's Vorbis
at 48 kHz, nearly all mono or stereo. A few are more: 155 streams are
5.1 (cinematics' foley and lines, some levels' ambience beds) and 270 are
quad, four mono layers (ambience beds and details, some cinematic music,
the magnum's and SMG's tails). Two of a stream's extra data blocks matter
here:

- type 11: its first 32-bit word is the CRC-32 (the zlib one) of the
  Vorbis setup header the stream was encoded with. The header itself is
  not in the bank. The rest of the block is a seek table, not needed for
  decoding a stream whole;
- type 14: a layer count. A layered stream is still one Vorbis stream:
  its packets carry all its layers' channels together (four mono layers
  decode as one four-channel stream: front left, front right, back left,
  back right).

A stream's bytes are its Vorbis audio packets, one after another, each a
16-bit little-endian size and then the packet. A size of 0 (or the end of
the stream's bytes) ends it; what follows is padding. There are no Ogg
pages and no identification or comment header.

## The .info lists

A `.info` file is one 0x118-byte record per stream of its bank, in the
bank's order:

| Offset | Size | What |
| --- | --- | --- |
| 0x00 | 4 | the stream's number |
| 0x04 | 4 | its size as 16-bit PCM, in bytes |
| 0x08 | 16 | two small words and padding (not used here) |
| 0x18 | 256 | the name of the source file it was made from, zero-padded |

The number is the link to the maps. A permutation in the sound gestalt
(0x14 bytes each) holds, at 0x10, the number of its stream. On every MCC
map checked, each permutation's number is in `sfx.fsb.info` or in the
language list, and no number is in both. The source names
(`data\sound\<tag path>\<permutation>.aif`) agree with the tag and
permutation names, but the engine goes by the number alone.

The permutation's sample count at 0x04 is rounded to a multiple of 128. The
bank's own sample count for the stream is the exact one, and it is the one
used.

## Workshop items' own banks

A Halo 3 Workshop item may ship sound banks of its own, for the sounds its
maps add: `halo3/fmod/pc/sfx.<name>.fsb` with `sfx.<name>.fsb.info` in the
item's folder (Hugetowers and Joust do). They are the same
kind of FSB5 Vorbis bank with the same `.info` records, and their streams
name the same two setup headers as MCC's banks. Their stream numbers are
their own: none of Hugetowers' 1,978 is one of MCC's.

While a Workshop level (`<file>@<item id>`) is loaded, the engine opens
every `.fsb` of the item's `halo3/fmod/pc` (or `fmod/pc`) that has its
`.fsb.info` beside it, in name order, up to eight, and looks a stream up
in them before MCC's banks. The setup headers come from MCC's own
`halo3.dll`, never from a DLL the item ships. Another level closes them.
An item with no banks (most of them) plays from MCC's banks alone.

## The setup headers in halo3.dll

A Vorbis stream needs three headers before its audio packets:
identification, comment and setup. FMOD leaves all three out of its banks.
The identification header can be made from the stream's channels and
rate. The comment header can be empty. The setup header, which holds the
codebooks, floors, residues, mappings and modes the encoder used, has to
be the encoder's own.

FMOD's runtime keeps the setup headers it supports in a table in its
library. In MCC's Halo 3 that is linked into `halo3.dll`. The table is an
array of 32-byte entries in the 64-bit image, little-endian:

| Offset | Size | What |
| --- | --- | --- |
| 0x00 | 8 | address of a short run of bytes |
| 0x08 | 4 | the setup header's size |
| 0x0C | 4 | the setup header's CRC-32 |
| 0x10 | 8 | address of a base header |
| 0x18 | 4 | where in the header the run goes (an offset) |
| 0x1C | 4 | the run's length |

The addresses are virtual addresses of the image at its preferred base.
The DLL's section table turns them into file offsets.

The setup header is made like this: take the header's size of bytes from
the base, then copy the run over them at the given offset. Many entries
share a base header. The base is one full, valid setup header, and the
headers that share it differ only in a few bytes after the codebooks and
floors, mostly the residues' ranges. So each entry stores only the bytes
where it differs.

The CRC-32 of the result is the entry's CRC, which is what a stream names.
The engine finds each CRC the banks name by scanning the DLL for
8-byte-aligned entries carrying it, makes the header, and keeps it only if
it starts with `\x05vorbis` and its CRC-32 matches. In the install
checked, the two banks name two setup headers (one for mono streams, one
for stereo). Every entry in the DLL's table (84 of them) makes a header
whose CRC matches.

A different MCC build whose DLL lacks a header the banks name is refused,
never guessed. Its streams are not found, and those sounds keep the
engine's stand-ins.

## Decoding

`h3_sound_banks_decode` gives a stream to stb_vorbis (the engine's one,
in `content_vorbis.c`) as an ordinary Ogg Vorbis stream built in memory:

1. an identification header: Vorbis version 0, the stream's channels and
   rate, no bitrates, blocks of 256 and 2048 samples (FMOD's encoder uses
   those two; the residues' ranges in the setup headers fit them), framing
   bit;
2. a comment header with no vendor string and no comments;
3. the setup header from the DLL;
4. the audio packets in pages. Every page's granule position is -1 ("no
   packet ends here", which the decoder takes as unknown), except the last
   page. That page holds the final packet alone, with the stream's sample
   count as its position, so the decoder cuts the last block there.

The result is 16-bit PCM at the stream's rate and channels, with exactly
the bank's sample count.

Every multichannel stream (quad and 5.1) names the mono setup header,
whose mapping couples no channels and whose residue is type 1, so its
channels decode one by one. They come in Vorbis's order: quad's front
left, front right, back left, back right; 5.1's front left, centre, front
right, back left, back right, LFE. The voices that play Halo 3's sounds
take mono or stereo, so these are mixed to stereo: each back channel at
-3 dB into its side, the centre at -3 dB into both, the LFE left out (the
usual downmix; how MCC's own mixer folds them for stereo isn't measured).

## How it was checked

- All 84 table entries of the DLL make headers with matching CRCs.
- The headers parse as Vorbis I setup headers (codebooks, floors,
  residues, mappings, modes, framing bit set), ending on the header's last
  byte.
- 440 randomly chosen streams of `sfx.fsb` and `english.fsb` were decoded
  twice: once by this engine's code (C, stb_vorbis), and once by a
  separate Python tool that makes its own setup header and Ogg file,
  decoded by FFmpeg's Vorbis decoder. Both give the bank's sample count,
  and the samples agree to within a few least-significant bits.
- 60 randomly chosen quad and 5.1 streams were decoded the same two ways
  and mixed to stereo alike: same sample counts, the samples within 4
  least-significant bits. In FFmpeg's decode the channels show what they
  are: the quad pairs front and back are each correlated, 5.1's centre
  carries the dialogue and its LFE only low frequencies.
- The `.info` second word, the PCM size, equals the bank's sample count
  times 2 times the channels (times the layers, for layered streams) for
  every stream of both banks.
