/* Moving the Switch install folder from its old name (Paths_MoveMissing,
 * paths.h): what is missing arrives, what conflicts stays in the old folder.
 * Returns 0 when the old folder is gone or was absent, 1 when only conflicts
 * remain in it, -1 when something failed. */
#define _POSIX_C_SOURCE 200809L
#include "pc/platform/paths.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc/compat/posix.h"
#include "scratch.h"
#include <unistd.h>

static void write_file(const char *path, const char *text)
{
    size_t length = strlen(text);
    FILE *file = fopen(path, "wb");
    assert(file);
    assert(fwrite(text, 1, length, file) == length);
    assert(!fclose(file));
}

static void expect_file(const char *path, const char *text)
{
    char buffer[256];
    size_t length = strlen(text), got;
    FILE *file = fopen(path, "rb");
    assert(file);
    got = fread(buffer, 1, sizeof(buffer), file);
    assert(!ferror(file));
    assert(!fclose(file));
    assert(got == length && !memcmp(buffer, text, length));
}

static void join(char *out, size_t size, const char *root, const char *name)
{
    int written = snprintf(out, size, "%s/%s", root, name);
    assert(written > 0 && (size_t)written < size);
}

static void make_dirs(const char *path) { assert(!Paths_MakeDirs(path)); }

static void test_from_missing(const char *root)
{
    char parent[SCRATCH_MAX], from[SCRATCH_MAX], to[SCRATCH_MAX];
    join(parent, sizeof(parent), root, "missing");
    join(from, sizeof(from), parent, "old");
    join(to, sizeof(to), parent, "new");
    assert(Paths_MoveMissing(from, to) == 0);
    assert(scratch_entry(parent) == SCRATCH_NONE);
    assert(scratch_entry(from) == SCRATCH_NONE);
    assert(scratch_entry(to) == SCRATCH_NONE);
}

static void test_destination_missing(const char *root)
{
    char from[SCRATCH_MAX], to[SCRATCH_MAX], path[SCRATCH_MAX];
    join(from, sizeof(from), root, "fresh/old");
    join(to, sizeof(to), root, "fresh/new");
    join(path, sizeof(path), from, "user/saves");
    make_dirs(path);
    join(path, sizeof(path), from, "user/saves/slot01.sav");
    write_file(path, "save");
    join(path, sizeof(path), from, "game");
    make_dirs(path);
    join(path, sizeof(path), from, "game/README.txt");
    write_file(path, "disc");

    assert(Paths_MoveMissing(from, to) == 0);
    assert(scratch_entry(from) == SCRATCH_NONE);
    assert(scratch_entry(to) == SCRATCH_FOLDER);
    join(path, sizeof(path), to, "user/saves/slot01.sav");
    expect_file(path, "save");
    join(path, sizeof(path), to, "game/README.txt");
    expect_file(path, "disc");
}

static void test_empty_old(const char *root)
{
    char from[SCRATCH_MAX], to[SCRATCH_MAX];
    join(from, sizeof(from), root, "empty/old");
    join(to, sizeof(to), root, "empty/new");
    make_dirs(from);
    make_dirs(to);
    assert(Paths_MoveMissing(from, to) == 0);
    assert(scratch_entry(from) == SCRATCH_NONE);
    assert(scratch_entry(to) == SCRATCH_FOLDER);
}

/* The destination's parent is missing at first, so the whole-folder rename
 * fails and the make-and-merge fallback runs. */
static void test_parent_missing(const char *root)
{
    char from[SCRATCH_MAX], to[SCRATCH_MAX], path[SCRATCH_MAX];
    join(from, sizeof(from), root, "fallback/old");
    join(to, sizeof(to), root, "fallback/later/new");
    join(path, sizeof(path), from, "user");
    make_dirs(path);
    join(path, sizeof(path), from, "user/slot01.sav");
    write_file(path, "save");
    join(path, sizeof(path), from, "top.txt");
    write_file(path, "top");

    assert(Paths_MoveMissing(from, to) == 0);
    assert(scratch_entry(from) == SCRATCH_NONE);
    join(path, sizeof(path), to, "user/slot01.sav");
    expect_file(path, "save");
    join(path, sizeof(path), to, "top.txt");
    expect_file(path, "top");
}

static void test_merge(const char *root)
{
    char from[SCRATCH_MAX], to[SCRATCH_MAX], path[SCRATCH_MAX];
    join(from, sizeof(from), root, "merge/old");
    join(to, sizeof(to), root, "merge/new");
    /* The new release's files, already in the new folder. */
    join(path, sizeof(path), to, "user");
    make_dirs(path);
    join(path, sizeof(path), to, "README.txt");
    write_file(path, "release");
    join(path, sizeof(path), to, "user/settings.txt");
    write_file(path, "newer");
    join(path, sizeof(path), to, "user/new-only.txt");
    write_file(path, "new only");
    /* What only the old install had. */
    join(path, sizeof(path), from, "user");
    make_dirs(path);
    join(path, sizeof(path), from, "user/old-state.txt");
    write_file(path, "old state");
    join(path, sizeof(path), from, "user/saves");
    make_dirs(path);
    join(path, sizeof(path), from, "user/saves/slot01.sav");
    write_file(path, "old save");
    join(path, sizeof(path), from, "game");
    make_dirs(path);
    join(path, sizeof(path), from, "game/README.txt");
    write_file(path, "disc");
    join(path, sizeof(path), from, "mods/custom");
    make_dirs(path);
    join(path, sizeof(path), from, "mods/custom/mod.json");
    write_file(path, "mod");

    assert(Paths_MoveMissing(from, to) == 0);
    assert(scratch_entry(from) == SCRATCH_NONE);
    /* The new folder's own files are untouched. */
    join(path, sizeof(path), to, "README.txt");
    expect_file(path, "release");
    join(path, sizeof(path), to, "user/settings.txt");
    expect_file(path, "newer");
    join(path, sizeof(path), to, "user/new-only.txt");
    expect_file(path, "new only");
    /* Missing entries arrived, nested folders merged. */
    join(path, sizeof(path), to, "user/old-state.txt");
    expect_file(path, "old state");
    join(path, sizeof(path), to, "user/saves/slot01.sav");
    expect_file(path, "old save");
    join(path, sizeof(path), to, "game/README.txt");
    expect_file(path, "disc");
    join(path, sizeof(path), to, "mods/custom/mod.json");
    expect_file(path, "mod");
}

/* More names than one readdir window: moving entries while walking the open
 * folder can skip names on FAT and Windows. */
static void test_many_entries(const char *root)
{
    char from[SCRATCH_MAX], to[SCRATCH_MAX], path[SCRATCH_MAX], name[32], text[32];
    int i;
    join(from, sizeof(from), root, "many/old");
    join(to, sizeof(to), root, "many/new");
    make_dirs(from);
    make_dirs(to);
    for (i = 0; i < 65; i++) {
        int written = snprintf(name, sizeof(name), "file%02d.txt", i);
        assert(written > 0 && (size_t)written < sizeof(name));
        written = snprintf(text, sizeof(text), "entry %d", i);
        assert(written > 0 && (size_t)written < sizeof(text));
        join(path, sizeof(path), from, name);
        write_file(path, text);
    }

    assert(Paths_MoveMissing(from, to) == 0);
    assert(scratch_entry(from) == SCRATCH_NONE);
    for (i = 0; i < 65; i++) {
        snprintf(name, sizeof(name), "file%02d.txt", i);
        snprintf(text, sizeof(text), "entry %d", i);
        join(path, sizeof(path), to, name);
        expect_file(path, text);
    }
}

static void test_conflict(const char *root)
{
    char from[SCRATCH_MAX], to[SCRATCH_MAX], path[SCRATCH_MAX];
    join(from, sizeof(from), root, "conflict/old");
    join(to, sizeof(to), root, "conflict/new");
    join(path, sizeof(path), to, "user");
    make_dirs(path);
    join(path, sizeof(path), to, "user/settings.txt");
    write_file(path, "release settings");
    join(path, sizeof(path), to, "user/saves");
    make_dirs(path);
    join(path, sizeof(path), to, "user/saves/slot01.sav");
    write_file(path, "release save");
    join(path, sizeof(path), from, "user");
    make_dirs(path);
    join(path, sizeof(path), from, "user/settings.txt");
    write_file(path, "old settings");
    join(path, sizeof(path), from, "user/saves");
    make_dirs(path);
    join(path, sizeof(path), from, "user/saves/slot01.sav");
    write_file(path, "old save");
    join(path, sizeof(path), from, "user/old-state.txt");
    write_file(path, "old state");

    assert(Paths_MoveMissing(from, to) == 1);
    assert(scratch_entry(from) == SCRATCH_FOLDER);
    /* Conflicts stay in the old folder; the new files are unchanged. */
    join(path, sizeof(path), to, "user/settings.txt");
    expect_file(path, "release settings");
    join(path, sizeof(path), from, "user/settings.txt");
    expect_file(path, "old settings");
    join(path, sizeof(path), to, "user/saves/slot01.sav");
    expect_file(path, "release save");
    join(path, sizeof(path), from, "user/saves/slot01.sav");
    expect_file(path, "old save");
    /* What did not conflict went over. */
    join(path, sizeof(path), to, "user/old-state.txt");
    expect_file(path, "old state");
    join(path, sizeof(path), from, "user/old-state.txt");
    assert(scratch_entry(path) == SCRATCH_NONE);
}

/* Only a nested conflict: 1, the old folder stays, the new file untouched. */
static void test_nested_conflict(const char *root)
{
    char from[SCRATCH_MAX], to[SCRATCH_MAX], path[SCRATCH_MAX];
    join(from, sizeof(from), root, "nested/old");
    join(to, sizeof(to), root, "nested/new");
    join(path, sizeof(path), to, "user/saves");
    make_dirs(path);
    join(path, sizeof(path), to, "user/saves/slot01.sav");
    write_file(path, "release save");
    join(path, sizeof(path), from, "user/saves");
    make_dirs(path);
    join(path, sizeof(path), from, "user/saves/slot01.sav");
    write_file(path, "old save");

    assert(Paths_MoveMissing(from, to) == 1);
    assert(scratch_entry(from) == SCRATCH_FOLDER);
    join(path, sizeof(path), to, "user/saves/slot01.sav");
    expect_file(path, "release save");
    join(path, sizeof(path), from, "user/saves/slot01.sav");
    expect_file(path, "old save");
}

static void test_type_conflicts(const char *root)
{
    char from[SCRATCH_MAX], to[SCRATCH_MAX], path[SCRATCH_MAX];
    /* A folder where the new install has a file. */
    join(from, sizeof(from), root, "types-a/old");
    join(to, sizeof(to), root, "types-a/new");
    make_dirs(to);
    join(path, sizeof(path), to, "mods");
    write_file(path, "release file");
    join(path, sizeof(path), from, "mods/old-mod");
    make_dirs(path);
    join(path, sizeof(path), from, "mods/old-mod/mod.json");
    write_file(path, "mod");
    join(path, sizeof(path), from, "moved.txt");
    write_file(path, "moved");
    assert(Paths_MoveMissing(from, to) == 1);
    join(path, sizeof(path), to, "mods");
    expect_file(path, "release file");
    join(path, sizeof(path), from, "mods/old-mod/mod.json");
    expect_file(path, "mod");
    join(path, sizeof(path), to, "moved.txt");
    expect_file(path, "moved");

    /* A file where the new install has a folder. */
    join(from, sizeof(from), root, "types-b/old");
    join(to, sizeof(to), root, "types-b/new");
    join(path, sizeof(path), to, "settings.txt");
    make_dirs(path);
    join(path, sizeof(path), to, "settings.txt/inside.txt");
    write_file(path, "release");
    join(path, sizeof(path), from, "user");
    make_dirs(path);
    join(path, sizeof(path), from, "settings.txt");
    write_file(path, "old file");
    assert(Paths_MoveMissing(from, to) == 1);
    join(path, sizeof(path), to, "settings.txt/inside.txt");
    expect_file(path, "release");
    join(path, sizeof(path), from, "settings.txt");
    expect_file(path, "old file");
}

/* Deeper than the recursion cap (32, with the public call at depth 0). */
static void test_depth_cap(const char *root)
{
    char from[SCRATCH_MAX], to[SCRATCH_MAX], path[SCRATCH_MAX], name[16];
    char deep_old[SCRATCH_MAX], deep_new[SCRATCH_MAX];
    int depth;
    join(from, sizeof(from), root, "deep/old");
    join(to, sizeof(to), root, "deep/new");
    make_dirs(from);
    make_dirs(to);
    assert(snprintf(deep_old, sizeof(deep_old), "%s", from) > 0);
    assert(snprintf(deep_new, sizeof(deep_new), "%s", to) > 0);
    for (depth = 0; depth < 34; depth++) {
        int written = snprintf(name, sizeof(name), "/d%d", depth);
        assert(written > 0 && (size_t)written < sizeof(name));
        assert(strlen(deep_old) + strlen(name) < sizeof(deep_old));
        assert(strlen(deep_new) + strlen(name) < sizeof(deep_new));
        strcat(deep_old, name);
        strcat(deep_new, name);
        make_dirs(deep_old);
        make_dirs(deep_new);
    }
    join(path, sizeof(path), deep_old, "same.txt");
    write_file(path, "old deep");
    join(path, sizeof(path), deep_new, "same.txt");
    write_file(path, "new deep");

    assert(Paths_MoveMissing(from, to) == -1);
    join(path, sizeof(path), deep_old, "same.txt");
    expect_file(path, "old deep");
    join(path, sizeof(path), deep_new, "same.txt");
    expect_file(path, "new deep");
}

static void test_invalid(const char *root)
{
    char from[SCRATCH_MAX], to[SCRATCH_MAX], path[SCRATCH_MAX], parent[SCRATCH_MAX];
    /* `from` is a file: refused, nothing changed or made. */
    join(parent, sizeof(parent), root, "invalid-a");
    make_dirs(parent);
    join(from, sizeof(from), parent, "file");
    join(to, sizeof(to), parent, "new");
    write_file(from, "not a folder");
    assert(Paths_MoveMissing(from, to) == -1);
    expect_file(from, "not a folder");
    assert(scratch_entry(to) == SCRATCH_NONE);

    /* `to` is a file: refused, both sides as they were. */
    join(parent, sizeof(parent), root, "invalid-b");
    make_dirs(parent);
    join(from, sizeof(from), parent, "old");
    join(to, sizeof(to), parent, "occupied");
    join(path, sizeof(path), from, "file.txt");
    make_dirs(from);
    write_file(path, "old");
    write_file(to, "occupied");
    assert(Paths_MoveMissing(from, to) == -1);
    join(path, sizeof(path), from, "file.txt");
    expect_file(path, "old");
    expect_file(to, "occupied");
}

#ifndef _WIN32
static void test_links(const char *root)
{
    char from[SCRATCH_MAX], to[SCRATCH_MAX], target[SCRATCH_MAX], path[SCRATCH_MAX];
    char inside[SCRATCH_MAX], link_path[SCRATCH_MAX], resolved[SCRATCH_MAX];
    ssize_t got;
    join(target, sizeof(target), root, "links/target");
    make_dirs(target);
    join(inside, sizeof(inside), target, "inside.txt");
    write_file(inside, "target contents");

    /* A link in the old folder moves whole, as a link; its target's contents
     * are not copied into the new folder. */
    join(from, sizeof(from), root, "links/old");
    join(to, sizeof(to), root, "links/new");
    make_dirs(from);
    make_dirs(to);
    join(path, sizeof(path), from, "linked");
    assert(!symlink(target, path));
    assert(Paths_MoveMissing(from, to) == 0);
    assert(scratch_entry(from) == SCRATCH_NONE);
    join(path, sizeof(path), to, "linked");
    assert(scratch_entry(path) == SCRATCH_LINK);
    got = readlink(path, resolved, sizeof(resolved) - 1);
    assert(got > 0 && (size_t)got < sizeof(resolved));
    resolved[got] = '\0';
    assert(!strcmp(resolved, target));
    join(inside, sizeof(inside), target, "inside.txt");
    expect_file(inside, "target contents");

    /* The same name in the new folder is a conflict: the link stays. */
    join(from, sizeof(from), root, "links-conflict/old");
    join(to, sizeof(to), root, "links-conflict/new");
    make_dirs(from);
    make_dirs(to);
    join(path, sizeof(path), from, "same");
    assert(!symlink(target, path));
    join(inside, sizeof(inside), to, "same");
    write_file(inside, "keep");
    assert(Paths_MoveMissing(from, to) == 1);
    join(path, sizeof(path), from, "same");
    assert(scratch_entry(path) == SCRATCH_LINK);
    join(inside, sizeof(inside), to, "same");
    expect_file(inside, "keep");

    /* A dangling link in the new folder still has the name: not replaced. */
    join(from, sizeof(from), root, "links-dangling/old");
    join(to, sizeof(to), root, "links-dangling/new");
    make_dirs(from);
    make_dirs(to);
    join(path, sizeof(path), from, "dangling");
    write_file(path, "old file");
    join(link_path, sizeof(link_path), to, "dangling");
    assert(!symlink("/nowhere/yugiohfmr-nx-missing", link_path));
    assert(Paths_MoveMissing(from, to) == 1);
    join(path, sizeof(path), from, "dangling");
    expect_file(path, "old file");
    join(link_path, sizeof(link_path), to, "dangling");
    assert(scratch_entry(link_path) == SCRATCH_LINK);

    /* The old folder itself being a link is refused. */
    join(path, sizeof(path), root, "links-self");
    make_dirs(path);
    join(from, sizeof(from), path, "old");
    join(to, sizeof(to), path, "new");
    assert(!symlink(target, from));
    assert(Paths_MoveMissing(from, to) == -1);
    assert(scratch_entry(from) == SCRATCH_LINK);
    assert(scratch_entry(to) == SCRATCH_NONE);
}
#endif

int main(void)
{
    char root[SCRATCH_MAX];
    assert(scratch_dir(root, sizeof(root), "memories-paths-migrate"));
    test_from_missing(root);
    test_destination_missing(root);
    test_empty_old(root);
    test_parent_missing(root);
    test_merge(root);
    test_many_entries(root);
    test_conflict(root);
    test_nested_conflict(root);
    test_type_conflicts(root);
    test_depth_cap(root);
    test_invalid(root);
#ifndef _WIN32
    test_links(root);
#endif
    puts("paths migrate: ok");
    return 0;
}
