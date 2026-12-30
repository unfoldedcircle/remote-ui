#!/usr/bin/env python3
# Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
# SPDX-License-Identifier: GPL-3.0-or-later
"""Tests of scripts/release.py with a copy of the script in a temporary Git repository."""
import datetime
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

PULL = 'https://github.com/unfoldedcircle/remote-ui/pull'
CHANGELOG = f'''# Changelog

---

## Unreleased

_Changes in the next release_

### Added
- A new widget,
  described in two lines ([#2]({PULL}/2)).

### Fixed
- Volume:
  - Nested entry.

---

## v0.9.0 - 2026-01-02
### Added
- First release.
'''


class ReleaseTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.changelog = self.root / 'CHANGELOG.md'
        (self.root / 'scripts').mkdir()
        shutil.copy(Path(__file__).with_name('release.py'), self.root / 'scripts')
        self.changelog.write_text(CHANGELOG, encoding='utf-8')
        self.git('init', '-q')
        self.commit('build: release v0.9.0')
        self.git('tag', 'v0.9.0')
        for subject in ('feat: widget (#2)', 'fix: volume (#22)', 'direct change'):
            self.commit(subject)

    def git(self, *args):
        config = ['-c', 'user.name=t', '-c', 'user.email=t@localhost', '-c', 'commit.gpgsign=false',
                  '-c', 'tag.gpgsign=false']
        subprocess.run(['git', *config, *args], cwd=self.root, check=True)

    def commit(self, subject):
        self.git('commit', '-q', '--allow-empty', '-m', subject)

    def release(self, *args, ok=True):
        result = subprocess.run([sys.executable, 'scripts/release.py', *args], cwd=self.root,
                                capture_output=True, text=True)
        self.assertEqual(result.returncode == 0, ok, result.stdout + result.stderr)
        return result.stdout + result.stderr

    def test_prepare_moves_the_unreleased_entries(self):
        self.release('check', '0.10.0', ok=False)
        self.release('prepare', '0.10.0')
        today = datetime.date.today().isoformat()
        expected = CHANGELOG.replace('\n---\n\n## v0.9.0', '\n## v0.9.0').replace(
            'next release_\n\n', f'next release_\n\n---\n\n## v0.10.0 - {today}\n')
        self.assertEqual(self.changelog.read_text(encoding='utf-8'), expected)
        self.release('check', '0.10.0')
        self.release('check', '0.11.0', ok=False)
        notes = self.release('notes', '0.10.0')
        self.assertTrue(notes.startswith('### Added\n- A new widget,'))
        self.assertTrue(notes.endswith('  - Nested entry.\n'))
        self.assertEqual(self.release('notes', '0.9.0'), '### Added\n- First release.\n')

    def test_prepare_rejects_a_wrong_version_and_an_empty_changelog(self):
        for version in ('0.9.0', '0.8.9', 'v0.10.0', '0.10'):
            self.release('prepare', version, ok=False)
        self.assertEqual(self.changelog.read_text(encoding='utf-8'), CHANGELOG)
        self.release('prepare', '0.10.0')
        self.assertIn('no unreleased entries', self.release('prepare', '0.11.0', ok=False))

    def test_check_finds_late_entries_and_a_wrong_heading(self):
        self.release('prepare', '0.10.0')
        text = self.changelog.read_text(encoding='utf-8')
        self.changelog.write_text(text.replace('next release_\n', 'next release_\n\n### Fixed\n- Late.\n'),
                                  encoding='utf-8')
        self.assertIn('still unreleased', self.release('check', '0.10.0', ok=False))
        self.changelog.write_text(text.replace('## v0.10.0 - 20', '## v0.10.0 - '), encoding='utf-8')
        self.assertIn('heading must be', self.release('check', '0.10.0', ok=False))

    def test_prs_lists_missing_changes_before_and_after_prepare(self):
        for section in ('Unreleased', '0.10.0'):
            output = self.release('prs')
            self.assertIn(f'section "{section}"', output)
            self.assertRegex(output, r'ok +\w+  feat: widget \(#2\)')
            self.assertRegex(output, r'MISSING +\w+  fix: volume \(#22\)')
            self.assertRegex(output, r'no PR +\w+  direct change')
            self.assertTrue(output.endswith('link:\n\n- Volume:\n  - Nested entry.\n'), output)
            if section == 'Unreleased':
                self.release('prepare', '0.10.0')


if __name__ == '__main__':
    unittest.main()
