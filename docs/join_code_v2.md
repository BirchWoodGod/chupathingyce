# Join code record v2 (Argon2id): design for the next network version

Status: design only. Not shipped. 1.2.0 keeps the record of 1.1.x (legacy
wire 18, record versions 2 and 3) and publishes it only on request
(below). This change waits for the next network version bump, because
1.1.x builds cannot read it.

## Why

The 1.2.0 security review (HIGH finding) showed this:

- A code is 8 characters of a 32-letter alphabet: 40 bits.
- The record's topic and seal key are one unsalted SHA-256 of the code
  (`code_token`, `port/linux/src/p2p_signal.c`).
- The record is retained on public brokers. It holds the host's key hash
  and the invite's 128-bit bearer token.
- Anyone can collect the retained `code` topics and test all 2^40 codes
  offline in minutes on a GPU. Every live record is a target at once.
- A hit gives the token, and the token joins the game.

1.2.0 shrinks the exposure without changing the wire (owner's option a):

- A hosted game publishes no record until the host chooses SHOW CODE: the
  settings panel's Join code row, or `sv_code 1` on a dedicated server
  (`p2p_show_code`).
- A private game, or one with a password, never publishes one.
- The record is taken off the brokers when the host hides the code, when
  the game goes private or gets a password, and when hosting ends.

Every shown code can still be searched offline. v2 raises the cost of each
guess.

## The v2 record

Derivation, for the 8 code characters C (upper case, no dash):

    salt  = SHA-256("halo code v2 salt")[0..32)   (a fixed, public salt)
    seed  = Argon2id(pass = "halo code v2 " || C, salt,
                     blocks = 4096 (4 MiB), passes = 4, lanes = 1,
                     output 32 bytes)
    topic = make_topic(0, seed[0..16), "code2", NULL)   (legacy wire's topics)
    key   = derive(seed[0..16), "seal")

- The cost is `p2p_password_key`'s (`PASSWORD_KEY_BLOCKS`,
  `PASSWORD_KEY_PASSES`): about 0.5 s on a Vita and about 58 ms on a
  Raspberry Pi 4. The host pays it once per run. A joiner pays it once
  per typed code, on a thread of its own (like `key_thread` in
  `p2p_lobby.c`), never on the game's frame.
- The salt cannot be per-host: the joiner knows only the code. A fixed
  salt still makes each guess cost a full Argon2id. A precomputed table of
  all 2^40 seeds would take about 2^40 × 4 MiB of memory-hard work, which
  is out of reach where the current SHA-256 search takes minutes.
- The message is the v1 record's body (`_message_code`, the host key hash,
  the token, and for version 3 the wire byte). It gets a new version byte,
  4, so that a v1 reader ignores it.

## Rollout

1. Network version N+1 (the next bump): hosts publish only the v2 record,
   on the `code2` topic. Joiners look up `code2` first. While they still
   share a wire with 1.1.x, they also look up the v1 `code` topic, so that
   they can join a 1.1.x/1.2.x host that shows a code.
2. Hosts stop publishing v1 records. This breaks code-join toward 1.1.x and
   1.2.x joiners. Those players join by the server browser, invites and
   friends, which do not change. The version table says so.
3. Once no supported build hosts v1 records, joiners drop the v1 lookup.

## What does not change

- The rules from 1.2.0: a code only on request, never for a private game
  or one with a password, and taken off at the end.
- The 40-bit code itself, typed with the D-pad. Longer codes (option c)
  could come with v2 at the same time: 10 characters is 50 bits.
- A record still holds a bearer token. A code is a convenience, never a
  lock. A password game stays reachable only through the browser's sealed
  token (`p2p_password_key`) and through invites.

## Tests to add with it

- `net_fuzz_signal`: a v2 record at version 4 parses only when its size is
  exact. A v1 reader ignores it.
- `net_fuzz_p2p`: a v2 host publishes no v1 record.
- netns `code`: v2 host with v2 joiner. `otherbuild`: a 1.2.0 joiner of a v2
  host fails cleanly with "no game has that code".
- A timing check: the Vita's derivation stays off the game thread.
