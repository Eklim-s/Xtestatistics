# Syncing with upstream CrossPoint Reader

The first commit of this fork (`13038e8`) is a snapshot of upstream, not a Git
merge. The fork has no shared history with upstream, so `git merge` refuses or
conflicts in every file. Apply the upstream changes as a patch instead.

The weekly **Upstream Status** workflow shows how many commits are missing.

## 1. Apply upstream firmware changes

Work on a new branch. Read the base from `.github/upstream-base`:

```bash
. .github/upstream-base
git fetch --no-tags "$UPSTREAM_REPO" "$UPSTREAM_BASE" "+refs/heads/$UPSTREAM_BRANCH:refs/remotes/upstream/$UPSTREAM_BRANCH"
git diff --binary "$UPSTREAM_BASE" "upstream/$UPSTREAM_BRANCH" -- . \
  ':(exclude)freeink-sdk' ':(exclude).github' ':(exclude)nix/flake.*' > /tmp/upstream.patch
git apply --3way /tmp/upstream.patch
```

`--3way` leaves normal conflict markers. Expect them only in the upstream files
the fork changes; [README.md](README.md#upstream-files-changed-by-the-fork)
lists them. Resolve them, then run `git add`.

A trial on 2026-12-03 (289 upstream commits) produced 9 conflicting files, all
from that list.

## 2. Update the vendored SDK

Use the SDK commit that the new upstream revision pins:

```bash
SDK_NEW=$(git ls-tree "upstream/$UPSTREAM_BRANCH" freeink-sdk | awk '{print $3}')
git fetch --no-tags "$SDK_REPO" "$SDK_NEW"
git diff --binary "$SDK_BASE" "$SDK_NEW" -- . ':(exclude)libs/assets/Icons/lucide' > /tmp/sdk.patch
git apply --3way --directory=freeink-sdk /tmp/sdk.patch
```

The nested `lucide` icon submodule is plain files here, so the patch skips it.
If the SDK moves that submodule, copy its new files by hand.

## 3. Record the new base and verify

1. Set `UPSTREAM_BASE` and `SDK_BASE` in `.github/upstream-base` to the commits
   you applied.
2. Run the host checks in [test/reading_stats/README.md](../../test/reading_stats/README.md)
   and `pio run -e default`.
3. Test on hardware before release: reading sessions, Statistics screen, clock.
