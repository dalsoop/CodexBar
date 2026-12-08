This file is written in English only.

# dalsoop/CodexBar fork (`gujo`)

This is a long-lived, self-managed fork of [steipete/CodexBar](https://github.com/steipete/CodexBar). It is built and shipped as `net.ranode.codexbar` with its own Sparkle feed, separately from the official app (`com.steipete.codexbar`). Upstream closed the pull request for the fork's feature (steipete/CodexBar#4630, 2026-10-19), so the fork keeps it on its own and does not wait for upstream acceptance.

## Canonical repository

This fork is developed in the maintainers' canonical repository. `dalsoop/CodexBar` on GitHub is a mirror of it: its branches and tags arrive from the canonical repository, and nobody merges or pushes on GitHub. Issues and pull requests are welcome on GitHub; the maintainers apply an accepted pull request in the canonical repository and it then appears on GitHub through the mirror. Where this file says a pull request is merged or a tag is pushed, that step now happens in the canonical repository.

## Upstream is read-only

- Never write to steipete/CodexBar in any way: no pull requests (do not reopen or edit #4630), no issues, no comments, no reactions, no pushes, and no "Sync fork" or "Contribute" buttons that open pull requests.
- Only read from upstream: `git fetch`, releases and tags.
- Pushes go only to this fork (`dalsoop/CodexBar`) and to the owner's private GitLab repositories. The local `upstream` remote has its push URL disabled.

## Branches

- `gujo` is the only long-lived branch and the release branch. It holds upstream's release history plus the fork's own commits: the opencodex hub account feature (`feat(…)`, `fix(…)`, `test(…)`, `docs(…)`) and the redistribution settings (`build:` commits that let a redistributor set the bundle ID, feed, Sparkle key and build number).
- `gujo` changes only through reviewed pull requests on this fork, merged with merge commits (`gh pr merge --merge`), never squashed, rebased or force-pushed.
- A new upstream release comes in through its own pull request that merges the release tag (for example `v0.84.0`) into a branch from `gujo`. Conflicts are resolved in that merge commit: the fork's hub features win, and upstream's side is taken for every other conflict. The pull request lists each conflict resolution and any upstream change left out.
- The former pull request branch `feat/opencodex-hub-accounts` is archived as the tag `archive/opencodex-hub-accounts-pr4630` and deleted. Do not recreate it.

## Fork-only features

- Per-account quota meters and responsive rows in the merged provider switcher
  (`docs/provider-switcher-accounts.md`).

- Configurable public Codex reset news in Settings → Providers → Codex and the Codex menu
  (`docs/reset-announcements.md`).
- opencodex hub accounts for Claude, Codex and Grok (`docs/configuration.md`, "opencodex hub snapshot").
- The app state mirror `~/.swift-app-state/codexbar.json` and `codexbar app-state [--json]` (`docs/app-state.md`), so scripts and agents can see what the menu shows.

## Markdown first line

Every Markdown file the fork creates or edits starts with `This file is written in English only.` (after YAML front
matter), including files that come from upstream. An upstream merge that conflicts on that one line keeps it.

## Release

Mac releases and their assets are built, signed, notarised, published and installed by the fork-sync tool in the private `upstream-mono` repository (`tools/codexbar-fork-sync/`), so this branch carries no fleet configuration. After an upstream-release pull request or another fork change is merged, `sync.sh release <full SHA of origin/gujo>` ships that reviewed head: it gates it on m5m2 (build, the fork's focused tests, `make check` and the locale check), then signs, notarises and publishes on m5m1 and installs on the Macs that pass a preflight. On a red gate it stops and leaves the published release as it is.

Linux assets come from this fork's `.github/workflows/release-linux-gujo.yml`, not from the tool. Pushing the tag `gujo-linux-v<version>-<build>` for the same `<version>-<build>` as the Mac prerelease `gujo-v<version>-<build>` builds the glibc CLI and the Qt desktop archives for x86_64 and aarch64 from the commit the Mac tag points at and adds them, with their `.sha256` files, to that prerelease. Put the Linux tag on a commit that contains the workflow (the current `gujo` head); without the Mac prerelease and tag the run fails and uploads nothing. The same run also builds the Windows desktop zip (`CodexBarDesktop-v<version>-windows-x86_64.zip`, see `Integrations/Windows/README.md`) and adds it with its `.sha256`. It never replaces an asset: one with the same SHA-256 is skipped, a different one fails the run. After a partial upload, re-run only the failed `upload` job: rebuilt archives are not byte-reproducible, so re-running the whole workflow fails on the assets already uploaded. Every release that a consumer pins for Linux needs its Linux tag pushed:

```sh
git tag gujo-linux-v0.84.0-17701 origin/gujo && git push origin gujo-linux-v0.84.0-17701
```

The tool's weekly `sync.sh run` (Sundays 05:17 KST on m5m1) never rebases or pushes `gujo`. When upstream's newest release tag is not in `gujo`, it merges that tag into a new branch `chore/merge-upstream-<tag>` from `gujo` and opens a pull request into `gujo` from it; it pushes only that branch, without force. If the merge conflicts, it pushes nothing and reports the conflicted files: create that branch by hand, resolve the conflicts in its merge commit as described above, push it and open the pull request. (A pushed branch without a pull request is picked up by the next run only while no other merge pull request is open, no earlier pull request for that tag exists, and the branch still contains both the tag and the current `gujo` head; otherwise the run stops and asks for a hand check.) While such a pull request is open, the weekly run only reports it. Once the pull request is merged and the tag is in `gujo`, the next `run` (or `release`) gates and publishes the head; a `run` that finds the head already published only brings installs and the `upstream-mono` subtree up to it. GitHub branch protection on `gujo` blocks force-pushes and deletion, and the repository allows merge commits only.

The build number is upstream's `BUILD_NUMBER` × 100 + the fork's revision for that upstream build (upstream 171 → 17101, 17102, …), so a fork build always sorts above the upstream build it follows.
