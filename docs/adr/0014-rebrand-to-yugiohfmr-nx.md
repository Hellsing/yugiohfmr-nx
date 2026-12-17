# 0014 — The project is yugiohfmr-nx; old install data migrates

- **Status:** Accepted
- **Date:** 2026-12-17
- **Deciders:** project maintainer
- **Related:** `src/pc/platform/paths.c`, `src/pc/platform/paths.h`,
  `src/pc/platform/switch.c`, `tools/switch/package_switch.py`,
  `tools/switch/switch_deps.py`, `tests/host/paths_migrate_test.c`,
  `README.md`, `notes/switch.md`,
  [0008](0008-switch-only-repository.md),
  [0013](0013-upstream-sync-and-versioning.md)

## Context

The project was published as `yfm-redecomp`, and the README titled it
"Yu-Gi-Oh! Forbidden Memories — Switch Enhanced". Neither name fits the
project now: `yfm-redecomp` names the upstream decompilation rather than this
standalone Switch project, and "Switch Enhanced" reads like a build variant.
The names appear in the repository URL, the release artifacts, the console's
installed title (NACP), the SD-card folder, and — on desktop/shared builds —
the user data directory (`APP_NAME` in `src/pc/platform/paths.c`,
`YFM Re-Decomp`, earlier `YFM ReDecomp`).

A rename cannot pass its cost to players. Saves, save states, settings, the
disc, additional mods and `environment.txt` already sit in
`sdmc:/switch/yfm-redecomp/`; a new folder that starts empty would look like
data loss.

## Decision

1. **One current name:** the project, repository
   (`https://github.com/Hellsing/yugiohfmr-nx`), release artifacts
   (`yugiohfmr-nx-<version>-switch.nro` / `.zip` and their `.sha256` files),
   ZIP layout (`switch/yugiohfmr-nx.nro` and `switch/yugiohfmr-nx/` with
   `README.txt`, `LICENSE`, `languages/`, `game/`, `mods/`), SD-card folder
   (`sdmc:/switch/yugiohfmr-nx/`), NACP title and `APP_NAME` (desktop user
   folder `Documents\My Games\yugiohfmr-nx`, `$XDG_DATA_HOME/yugiohfmr-nx`,
   `~/.local/share/yugiohfmr-nx`) are `yugiohfmr-nx`. "Switch Enhanced" is
   removed from current headings and prose. The game title *Yu-Gi-Oh!
   Forbidden Memories* and the upstream attribution stay.
2. **Switch upgrade migration:** on first start a `yugiohfmr-nx` build calls
   `Paths_MoveMissing` (`src/pc/platform/paths.c`) with
   `sdmc:/switch/yfm-redecomp/` as the old folder:
   - if `sdmc:/switch/yugiohfmr-nx/` does not exist, the old folder is renamed
     whole;
   - if both exist, only entries missing from the new folder move (`user/`,
     the disc in `game/`, additional mods, `environment.txt`), and nothing the
     release ZIP already put in `sdmc:/switch/yugiohfmr-nx/` is replaced;
   - conflicting leftovers — files the new release already shipped — stay in
     the old folder, and emptied subfolders and the old folder itself are
     removed once nothing is left in them; player data is never deleted. The
     player deletes `sdmc:/switch/yfm-redecomp/` if anything remains, plus the
     old `sdmc:/switch/yfm-redecomp.nro`, after confirming saves.
3. **Desktop user folder migration:** the previous user folders under the old
   `APP_NAME`s (`YFM Re-Decomp`, and `YFM ReDecomp` before it) are migrated
   into `yugiohfmr-nx` by `Paths_MoveMissing` too, so settings, saves and
   states survive the rename on desktop/shared builds.
4. **Intentionally not renamed:**
   - internal identifiers: `MEMORIES_*` environment variables and macros, the
     `memories-pc:` log prefix, build intermediates `tmp/switch/memories.nro`
     and `memories.elf`;
   - file formats and data: `.yfmreplay`, `.memories.abi`, `rpg-yfm.bin`, mod
     ids;
   - the external HD-pack asset prefix `yfm-redecomp-hd-mod-`;
   - upstream and attribution names (krystalgamer, hitaloose, Unchiga,
     memories-decomp, the original repository);
   - historical records: published release notes under `docs/releases/` and
     ADRs 0001–0013, which keep the names of their time.
5. **Verification:** the move/merge rules are covered on the host by
   `tests/host/paths_migrate_test.c`. The upgrade-over-old-install path on a
   real console (new ZIP over an existing `yfm-redecomp` install, saves
   confirmed, old folder deleted) is still required before a release and is
   recorded as open P2 evidence.

## Consequences

- Players upgrading from `yfm-redecomp` keep saves, settings, disc and mods
  without copying files by hand: missing entries move across and the old
  folder is removed once emptied of everything that moved. Conflicting
  leftovers stay in the old folder until the player deletes them; player data
  is never deleted.
- The repository URL changes; GitHub redirects old links, while current docs,
  issue and release links point at the new slug. Old release notes and ADRs are
  not rewritten.
- Two names coexist: `yugiohfmr-nx` is the product, while `MEMORIES_*`,
  `memories.nro`, `.yfmreplay` and the HD-pack asset prefix remain historical
  identifiers listed above.
- A reader searching for `yfm-redecomp` still finds it in migration notes,
  upstream references and historical release notes, as intended.
- The console migration check is unverified until the P2 check is recorded.

## Alternatives considered

- **Keep `yfm-redecomp` and only drop "Switch Enhanced".** Rejected: the
  artifact and SD folder would still carry the upstream decompilation name
  instead of the Switch project's own.
- **Rename the folder without migrating.** Rejected: existing saves would
  disappear behind an empty `user/` until the player moved files by hand.
- **Delete the old folder after moving.** Rejected: a failed or partial move
  would destroy the only copy of the player's data.
- **Rename `MEMORIES_*`, intermediates and file formats too.** Rejected: it
  breaks scripts, save states, replays and upstream-visible formats for no
  player-visible benefit.
