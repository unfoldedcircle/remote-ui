#!/usr/bin/env python3
# Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""Release helper. See .claude/skills/release/SKILL.md for the release process.

  prs                 list the changes since the last release, and if the changelog links them
  prepare <x.y.z>     move the unreleased changelog entries to a new section for the version
  check <x.y.z>       verify that the changelog is ready for the release
  notes <x.y.z>       print the changelog section of the version

The version of the app is the Git tag, no other file contains it. This script doesn't commit, tag or push.
"""
import argparse
import datetime
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHANGELOG = ROOT / 'CHANGELOG.md'
UNRELEASED = '## Unreleased\n\n_Changes in the next release_\n'


def fail(message):
    print(message, file=sys.stderr)
    sys.exit(1)


def git(*args):
    return subprocess.run(['git', *args], cwd=ROOT, check=True, capture_output=True, text=True).stdout.strip()


def last_tag():
    return git('describe', '--tags', '--abbrev=0', '--match', 'v[0-9]*')


def version_type(text):
    if not re.fullmatch(r'\d+\.\d+\.\d+', text):
        raise argparse.ArgumentTypeError(f'not a valid version (x.y.z): {text}')
    return text


def sections(changelog):
    """All sections as {name: (heading, text)}. The name is "Unreleased" or the version without the v prefix."""
    result = {}
    for section in re.split(r'^(?=## )', changelog, flags=re.M)[1:]:
        heading, _, text = section.partition('\n')
        text = text.replace('_Changes in the next release_', '')
        text = re.sub(r'\n---\s*$', '\n', text).strip()
        name = heading[3:].split(' - ')[0].strip()
        result[name[1:] if re.match(r'v\d', name) else name] = (heading, text)
    return result


def list_changes():
    # From the Git log: GitHub lists a stacked pull request with the branch it was created for, not with main
    tag = last_tag()
    log = git('log', '--first-parent', '--format=%h%x09%s', f'{tag}..HEAD')
    # After "prepare" the entries are in the section of the new version, which is the first one
    released = sections(CHANGELOG.read_text(encoding='utf-8'))
    unreleased = released.pop('Unreleased', ('', ''))[1]
    newest = next(iter(released))
    name, text = (newest, released[newest][1]) if not unreleased and f'v{newest}' != tag else ('Unreleased', unreleased)

    print(f'Changes since {tag}, compared with the changelog section "{name}":\n')
    for line in log.splitlines():
        commit, subject = line.split('\t', 1)
        pr = re.search(r'\(#(\d+)\)$', subject) or re.match(r'Merge pull request #(\d+)', subject)
        state = 'no PR' if not pr else 'ok' if f'remote-ui/pull/{pr.group(1)})' in text else 'MISSING'
        print(f'{state:<8} {commit}  {subject}')

    # An entry can have several lines and nested entries
    entries = [e.strip() for e in re.split(r'^(?=- |#)', text, flags=re.M) if e.startswith('- ')]
    unlinked = [e for e in entries if 'remote-ui/pull/' not in e]
    if unlinked:
        print('\nChangelog entries without a pull request link:\n\n' + '\n'.join(unlinked))


def prepare(version):
    def number(text):
        return tuple(int(part) for part in text.split('.'))

    tag = last_tag()
    if number(version) <= number(tag[1:]):
        fail(f'Version {version} is not newer than the last release {tag}')
    changelog = CHANGELOG.read_text(encoding='utf-8')
    if not sections(changelog).get('Unreleased', ('', ''))[1]:
        fail('The changelog has no unreleased entries')
    if changelog.count(UNRELEASED) != 1:
        fail(f'The changelog doesn\'t contain the expected text:\n{UNRELEASED}')

    # The separator line stays between the unreleased changes and the newest release
    before, after = changelog.split(UNRELEASED)
    entries = re.sub(r'\n---\n+(?=## )', '\n', after.lstrip('\n'), count=1)
    heading = f'## v{version} - {datetime.date.today().isoformat()}'
    CHANGELOG.write_text(f'{before}{UNRELEASED}\n---\n\n{heading}\n{entries}', encoding='utf-8')
    print(f'Prepared release {version}')


def check(version):
    errors = []
    all_sections = sections(CHANGELOG.read_text(encoding='utf-8'))
    heading, text = all_sections.get(version, ('', ''))
    if not text:
        errors.append(f'no entries for version {version}')
    elif not re.fullmatch(rf'## v{re.escape(version)} - \d{{4}}-\d\d-\d\d', heading):
        errors.append(f'the heading must be "## v{version} - <yyyy-mm-dd>": {heading}')
    if all_sections.get('Unreleased', ('', ''))[1]:
        errors.append('there are still unreleased entries')
    if errors:
        fail('\n'.join(f'CHANGELOG.md: {error}' for error in errors))
    print(f'The changelog is ready for release {version}')


def notes(version):
    text = sections(CHANGELOG.read_text(encoding='utf-8')).get(version, ('', ''))[1]
    if not text:
        fail(f'CHANGELOG.md: no entries for version {version}')
    print(text)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest='command', required=True)
    commands.add_parser('prs')
    for name in ('prepare', 'check', 'notes'):
        commands.add_parser(name).add_argument('version', type=version_type)
    args = parser.parse_args()
    if args.command == 'prs':
        list_changes()
    else:
        {'prepare': prepare, 'check': check, 'notes': notes}[args.command](args.version)


if __name__ == '__main__':
    main()
