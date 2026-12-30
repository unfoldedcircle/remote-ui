---
name: release
description: Prepare a release of the Remote-UI as a pull request, or create the release tag after the pull request is merged.
argument-hint: "<x.y.z> | tag <x.y.z>"
disable-model-invocation: true
---

# Release

Arguments: `$ARGUMENTS`

- `x.y.z`: [prepare the release pull request](#prepare). Stop after creating it, the user reviews and merges it.
- `tag x.y.z`: [create the tag](#tag) of a merged release pull request.
- No version: run `scripts/release.py prs`, propose a version and ask the user. Before 1.0.0: minor version for new
  features or changed behaviour, patch version if there are only fixes and dependency updates.

The version of the app is the Git tag, and `CHANGELOG.md` is the only file which is changed for a release.

The repository is `unfoldedcircle/remote-ui`. Pass `-R unfoldedcircle/remote-ui` to `gh`. The commands use the remote
`origin`: check with `git remote -v` that it is this repository.

`<main checkout>` is the first entry of `git worktree list`. Worktrees are always created from there: the paths are
relative, and the current directory might be another worktree from an earlier step.

Never merge the pull request, and never move or delete an existing release tag.

## Prepare

1. Create a worktree, to not touch local changes of the user. Run all following commands in it:

   ```shell
   cd <main checkout>
   git fetch origin main 'refs/tags/v*:refs/tags/v*'
   git worktree add --no-track -b release/vX.Y.Z .claude/worktrees/release-vX.Y.Z origin/main
   cd .claude/worktrees/release-vX.Y.Z
   ```

   The branch must be named `release/vX.Y.Z`: CI verifies the changelog of these branches.

2. Move the unreleased changelog entries to the new version:

   ```shell
   scripts/release.py prepare X.Y.Z
   ```

3. List the changes since the last release, and the changelog entries without a pull request link:

   ```shell
   scripts/release.py prs
   ```

   Edit the section of the new version in `CHANGELOG.md` according to the [changelog rules](#changelog). Repeat until each
   listed pull request is either linked, or left out on purpose.

4. Verify. Only `CHANGELOG.md` may be changed, and only in the section of the new version:

   ```shell
   scripts/release.py check X.Y.Z
   git diff --stat
   ```

5. Commit with the message `build: release vX.Y.Z` and the AI attribution trailer. The commit message must not contain
   `[skip ci]`, which is in the title of the translation updates: GitHub would not start the release build for the tag.
   Push with `git push -u origin release/vX.Y.Z`, and create the pull request against `main` with the same title.
   The description contains the changelog section (`scripts/release.py notes X.Y.Z`), the pull requests which were left out
   with the reason, and the AI assistance disclosure ([CONTRIBUTING.md](../../../CONTRIBUTING.md)).

6. Give the user the link to the pull request. Mention entries where you are not sure about the text or the pull request,
   and entries which were shortened a lot. Remind the user of the test on both remote models before the tag is created.

### Changelog

The readers are users of the Remote, not developers. The [code guidelines](../../../docs/code_guidelines.md#changelog)
apply as well.

- One short entry per change which a user can notice: the effect, not the implementation. One or two sentences, a new
  feature which needs an explanation can have more. Shorten long entries, but keep requirements (firmware, core or
  integration version), changed defaults, and the names of settings.
- Order of the groups: Added, Changed, Removed, Fixed. No empty line after the headings, lines are wrapped at 120
  characters.
- Each entry ends with the link to its pull request, after the link to the issue if there is one:
  `([#69](https://github.com/unfoldedcircle/remote-ui/issues/69), [#93](https://github.com/unfoldedcircle/remote-ui/pull/93)).`
- Find the pull request of an entry in the changes, don't guess: `git log -S"<text of the entry>" --oneline -- CHANGELOG.md`
  shows the commit which added it, `gh pr view <number>` the description and the closed issues. An entry can be changed
  by a later pull request.
- Several pull requests for the same change are one entry with several links. Fixes of a feature which is not released
  yet belong to the entry of the feature.
- Translation updates are a single entry in Changed: `- Update translations.` A new language gets its own entry.
- Dependency and GitHub Actions updates are a single entry in Changed, without links: `- Update dependencies and GitHub Actions.`
- Leave out tests, refactoring, documentation, OpenSpec and CI changes.
- Thank external contributors: `Contributed by @name, thanks!`
- Don't remove entries without telling the user. Don't change the sections of older releases.

## Tag

The tag starts the release build, and the published release can't be taken back: it might already be used in a firmware.

1. Get the merge commit. Stop if the pull request is not merged:

   ```shell
   cd <main checkout>
   gh pr list -R unfoldedcircle/remote-ui --head release/vX.Y.Z --state all --json number,state,mergeCommit
   git fetch origin main 'refs/tags/v*:refs/tags/v*'
   ```

2. Verify that the build of `main` succeeded. Usually there is no build for the merge commit, because only the changelog
   was changed. Take the last build, and verify that nothing relevant was changed since:

   ```shell
   gh run list -R unfoldedcircle/remote-ui --workflow build.yml --branch main --event push --limit 3 --json headSha,status,conclusion
   git diff --name-only <commit of the build> <merge commit>
   ```

   Wait if a build is still running, stop if the last one failed. Also stop if files of the app are listed (`src/`,
   `resources/`, `remote-ui.pro`), e.g. from a translation update, which is merged with `[skip ci]`: the user has to start
   the build workflow manually first.

3. Create the tag message from the changelog of the merge commit, in a temporary directory outside of the repository:

   ```shell
   git worktree add --detach .claude/worktrees/tag-vX.Y.Z <merge commit>
   cd .claude/worktrees/tag-vX.Y.Z
   (echo "Release vX.Y.Z"; echo; scripts/release.py notes X.Y.Z) > <temporary directory>/tag-message.md
   scripts/git-tag.py X.Y.Z --commit <merge commit> --message-file <temporary directory>/tag-message.md --yes --dry-run
   ```

4. Show the user the commit and the tag message. Ask for confirmation, and if this build was tested on a Remote Two and on
   a Remote 3: this is required before a release
   ([Release verification](../../../openspec/specs/platform-constraints/spec.md#requirement-release-verification)). Then
   repeat the last command without `--dry-run`.

5. Wait for the release build and verify the release. It must contain the archives `UCR2-static` and `Linux-x64-static`,
   and the hash file. The firmware build downloads the `UCR2-static` archive:

   ```shell
   gh run list -R unfoldedcircle/remote-ui --workflow build.yml --branch vX.Y.Z
   gh release view vX.Y.Z -R unfoldedcircle/remote-ui
   ```

6. Go back to `<main checkout>`. Remove the worktrees `release-vX.Y.Z` and `tag-vX.Y.Z` with `git worktree remove`, and
   the local branch `release/vX.Y.Z`. Give the user the link to the release.
