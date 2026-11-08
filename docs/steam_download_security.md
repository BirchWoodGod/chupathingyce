# Steam download on the Vita: security rules

Status: rules for phase 1 (Nov 8 2026, branch feat/vita-steam-download-2). Written before any login code.
Every rule below is a MUST. A change that breaks one is a security bug, not a style question.
Design and feasibility: docs/steam_download_design.md (Nov 3). The code: port/steamdl/. Its tests: port/vita/tests/run_steam_download_test.sh.

The feature: the game downloads the player's **own** Halo CE and Halo 2 files from Steam (MCC app 976730,
depots 976733, 976734, 976735, 976736) straight to the Vita, after the player signs in by QR code with the
Steam phone app. No server of ours is in between, nothing is cached or shared for anyone else.

## 1. What we protect (assets)

| Asset | Why it matters | Where it may live |
|---|---|---|
| The player's Steam account | Months of access if a refresh token leaks | Nowhere of ours |
| The QR auth session (client_id, request_id, challenge URL) | Whoever polls it first gets the tokens once approved | RAM, for the QR screen only |
| Refresh token (JWT) and access token | Full account sign-in until revoked or expired | **RAM only**, one struct, wiped after use |
| Depot keys (32-byte AES), manifest request codes, PICS access tokens | Let anyone with the CDN address read the depot | **RAM only**, wiped after use |
| The memory card | A hostile server must not write outside our folders or fill it | Only the planned files, at their planned sizes |
| The Vita process | Parsers read hostile bytes from the network | Every parser bounded and fuzzed |

## 2. Who attacks (threat model)

1. **A hostile network / man in the middle** (public Wi-Fi, a rogue access point, DNS spoofing). Wants the
   tokens, or to feed us a fake QR or fake files.
2. **A hostile or broken Steam-side server** (a CM or CDN impostor that got past TLS, a compromised cache,
   a protocol change). Sends oversized, truncated, contradictory or malicious messages, manifests and chunks.
3. **A phishing party** who shows the player a QR of their own, so the player approves a session that is
   not on their Vita.
4. **Someone with the memory card later** (a shared or sold Vita, a backup copied off the card). Must find
   no secret there.
5. **Our own mistakes**: logging a token, a crash dump with tokens in it, a resume file with a key in it.

Not in scope: an attacker with code execution on the Vita already (they own the process), and Valve itself.

## 3. The rules

### 3.1 Sign-in

- **QR sign-in only.** There is no password field, no Steam Guard code field, anywhere. The Vita never sees a
  password. (Authentication.BeginAuthSessionViaQR + PollAuthSessionStatus.)
- The QR is made on the Vita from the challenge URL Steam returned over TLS. The screen says: approve only if
  you just started this on your Vita. The device name Steam shows the player is "Project Ark (PS Vita)".
- The game says before sign-in, plainly: this is unofficial, Valve may stop it working at any time. (Phase 2: the
  screen.)
- The QR session is dropped (client_id and request_id wiped) as soon as it ends: approved, refused, expired,
  cancelled, or the screen left.

### 3.2 Tokens, keys and codes

- The refresh token, access token, depot keys, PICS access tokens and manifest request codes live **only in
  RAM**, inside `struct steam_secrets` (port/steamdl/steam_session.h). Transient copies are wiped as soon as
  they are done with: the message being built and its masked WebSocket frame (after the send), the reply
  copied out of a received message (after it is read), the request code's URL (after the request), and the
  WebSocket's receive buffers and the secrets struct at the session's end. (Mbed TLS wipes its own record
  buffers when the connection is freed.)
- They are **never written** to ux0:, ur0: or any file, **never logged** (the log gets "token: N bytes" at most),
  never put in a URL we log, never put on screen, never in an error string.
- The manifest request code does go in the CDN URL (that is the protocol); the URL is never logged with it.
- **After the download, on cancel, on any failure and on every exit path** (including the PS button exit and
  a power warning):
  1. Authentication.RevokeToken(token = our refresh token, revoke_action = permanent);
  2. ClientLogOff;
  3. close the WebSocket;
  4. `mbedtls_platform_zeroize` every secret, then free.
  `steam_session_end()` does all four and is safe to call twice and from every error path. Nothing is kept,
  so the next session needs a new QR.
- If the process dies before the revoke (power loss, crash), the token dies with the RAM. The game writes a
  **no-secret marker** at sign-in (`steam-session.txt`: the date and the device name, nothing else) and removes
  it after a successful revoke. If the marker is there at the next start, the game tells the player to remove
  "Project Ark (PS Vita)" in the Steam app under Authorized devices.
- A crash dump on the Vita (psp2core) would hold RAM. Secrets are held for as short a time as possible and
  wiped right after use; the crash-dump-first workflow must never ask a tester to share a dump taken during a
  Steam sign-in (phase 2: the game's crash text says so for this screen).

### 3.3 Transport

- **TLS always**, 1.2 or 1.3, with the certificate chain checked against the roots built into the game
  (port/linux/src/update_roots.h: ISRG Root X1/X2, which the CM, CDN and API chains end at) and the host name
  checked. No system store, no "accept anyway", no fallback to plain HTTP.
- Nothing is sent before the handshake and its checks complete.
- The WebSocket runs inside that TLS session (wss://). A plain ws:// or http:// URL is refused unless the host
  is a loopback address (127.0.0.0/8, ::1), which only the PC tests' fake server uses.
- CM and CDN host names come from Steam's directory over TLS and must be plain DNS names (letters, digits,
  '-', '.'), at most 253 characters; anything else is skipped.
- Every network wait has a deadline. A stalled server cannot hold the screen forever.

### 3.4 Everything a server sends is bounded

Every count, length and offset from the network is checked against the bytes actually there and against a fixed
cap **before** it is used. The caps (port/steamdl/steam_limits.h):

| Input | Cap |
|---|---|
| WebSocket frame payload | 4 MB; control frames 125 bytes; a fragmented message 4 MB total |
| One CM message (after Multi unwrapping) | 4 MB; a Multi's unzipped size 8 MB; Multi nesting depth 1 |
| Protobuf | lengths checked against the buffer; varints at most 10 bytes; nested messages read one level at a time by the caller, depth at most 8 |
| KeyValues text (PICS appinfo) | 1 MB, depth 32, a key or value 4096 bytes |
| Manifest | zipped 64 MB, unzipped 64 MB; 100,000 files; 1,000,000 chunks in all; 65,536 chunks in one file; a file name 1,024 bytes |
| One chunk | compressed 16 MB, decompressed (cb_original) 16 MB; the decompressed length must equal cb_original exactly |
| A file | its manifest size, and at most 2 GB - 1 (the Vita's signed 32-bit stdio offsets); chunks must lie inside the file, not overlap, and cover it exactly |
| Card space | checked before starting: the planned bytes plus 5% |

The LZMA and zstd decoders are given the exact output size and never write past it. Every parser has a
libFuzzer + AddressSanitizer + UBSan target, run for at least 10 minutes with no finding before it ships
(section 5).

### 3.5 Files and paths

- **A depot file name never becomes a path.** The plan (port/steamdl/steam_plan.c) is our own table of exact
  depot paths (from the Setup installer's mcc_plan and h2_plan) and our own destination paths. A manifest name
  is only **compared** with the table, case-insensitively, after `\` becomes `/`. A hostile name can only fail
  to match.
- Names that are not plain are rejected before the comparison anyway: no `..` part, no leading `/` or `\`, no
  drive letter or `:`, no control characters, no empty parts.
- The only names not in the table are Halo 2's font files, which font_table.txt lists; those must be plain
  file names (no `/`, `\`, `:`, `..`), go only into halo2/h2_fonts, and must also be in the manifest.
- Only files inside the target folders are written (ux0:data/project-ark/mcc/... for Halo CE,
  ux0:data/project-ark[-insider]/halo2/maps and halo2/h2_fonts for Halo 2), as `<name>.part` first, renamed
  over the real name only after the whole file checks out (3.6).
- No symlinks are followed or made (the manifest's linktarget is ignored; symlink entries are skipped).

### 3.6 Data integrity

- Each chunk is decrypted (AES-256: the first 16 bytes ECB give the IV, the rest CBC with PKCS#7 padding,
  padding checked), decompressed by its magic (VZa LZMA, VSZa zstd, PK zip/deflate), and then checked:
  length == cb_original, Adler-32 (seed 0) == the manifest's crc, **and** SHA-1 == the chunk id. The
  container's own CRC-32 is checked too. Only then is it written at its offset. A chunk that fails is thrown
  away and fetched again (at most 3 times), never written.
- When a file is complete, its SHA-1 is checked against the manifest's sha_content, then the header check
  Setup uses (MCC map: "daeh" + version 13; bitmaps.map: 01 00 00 00; FSB5; lst version 1; Halo 2 map
  header), then it is renamed into place.
- The manifest itself comes over TLS from the CDN with a request code from the authenticated CM session;
  its names are decrypted with the depot key Steam gave this account. (Valve's RSA signature on the manifest
  is not checked: we do not have Valve's key. TLS + the depot key carry the trust; the chunk SHA-1s carry it
  from the manifest to the bytes.) The manifest's metadata must name the depot and gid asked for, and its
  crc_clear (CRC-32 of the payload's length then the payload) must match.

### 3.7 Resume journal

- The journal (`<file>.part.journal`) holds the depot id, the manifest gid, the file size and the SHA-1s of
  the chunks already written and checked. **No token, key, request code, account name or steamid.**
- It is a hint only: on resume, every chunk it names is read back from the .part file and its SHA-1 checked
  again before it counts as done. A damaged or edited journal can only cost a re-download.

### 3.8 Account and Steam rules

- Only depots in our table, only for app 976730, only on the public branch, only what the account owns
  (Steam refuses a depot key otherwise). No ownership is faked or bypassed.
- One sign-in, one download, sign out. No background sessions, no saved logins, no "remember me".
- Nothing goes through a server of ours, nothing is uploaded, nothing is shared with other players.

## 4. What phase 1 does and does not do

Phase 1 (this branch) writes and tests the pieces on the PC harness **without any Steam sign-in**: the
protobuf reader and writer, the manifest parser (checked against the owner's local depotcache manifests,
read-only), the chunk pipeline, the WebSocket client, CM framing, KeyValues, and the QR / logon / PICS / depot
key / request code / CDN / revoke / log-off steps against a **local fake server** only. No real Steam login,
no Steam CDN download. The first real sign-in needs the owner's say, with his own account.

## 5. Checks before it ships

- Fuzz targets (port/vita/tests/steam_*_fuzz.c): protobuf, manifest (raw and zipped), KeyValues, WebSocket
  frames, CM messages (with Multi), chunk processing (headers, LZMA, zstd, zip). Each runs >= 10 minutes under
  libFuzzer + ASan + UBSan with no finding.
- The fake-server test checks: the session ends with RevokeToken then ClientLogOff on success **and** on every
  injected failure; no token bytes appear in the log, in any file written, or in the journal; plain ws:// to a
  non-loopback host is refused; a hostile manifest name never leaves the target folder.
- On the Vita (phase 2): a consented sign-in with the owner's account to confirm RevokeToken removes the device
  from Authorized devices.
