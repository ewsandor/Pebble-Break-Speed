---
name: version-bump
description: Update the Pebble Break Speed version consistently and prepare a version-bump PR.
---

# Bump the app version

Use this skill when updating the app's semantic version for a release. Prepare a
PR only; do not create or push a release tag unless explicitly requested.

## Procedure

1. Check the current branch and worktree. Fetch `origin/main`, then create a
   dedicated bump branch from the latest `origin/main`, not from unrelated work.
2. Search tracked files for the current version. Only `package.json` and
   `package-lock.json` hold it; the Clay About section reads it from
   `package.json` at build time.
3. Use `npm version <new-version> --no-git-tag-version` to update package
   metadata without making a commit or tag. Check the diff and restore unrelated
   formatting changes to `package.json`.
4. Confirm no stale application-version literals remain, then build both
   variants and run the host and sanity tests (DESIGN.md §14.1):

   ```sh
   pebble build
   pebble build -- --mode=debug
   make -C test/host && make -C test/host corpus
   python3 test/emulator/run.py
   ```

5. Commit only the version-related changes, push the branch, and create a PR
   with a concise version-bump title and a description listing the updated
   metadata and validation.

The release tag `v<version>` must match `package.json`; CI rejects a mismatch.
Pushing the tag runs the release gate (comprehensive emulator tests), creates the
GitHub release, captures store screenshots and publishes to the Pebble App Store
through OIDC (`vars.APPSTORE_APP_ID`, environment "Pebble Appstore"). If
publication fails, CI opens a manual-publishing issue.
