# Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
"""The showcase pages take their facts from the repository."""

from pathlib import Path
import unittest

from scripts.sync_website_facts import (
    fill,
    language_facts,
    spoken_list,
    world_facts,
)

ROOT = Path(__file__).resolve().parents[1]


class WebsiteFactsTests(unittest.TestCase):
    def test_marked_text_is_replaced_and_unknown_keys_are_kept(self):
        page = (
            '<p><strong data-repo="clubs">400</strong> clubs, '
            "<span data-repo=release>0.9</span>, "
            '<span data-repo="missing">kept</span></p>'
        )
        filled, count = fill(page, {"clubs": "440", "release": "1.0.0"})
        self.assertEqual(count, 2)
        self.assertIn('<strong data-repo="clubs">440</strong>', filled)
        self.assertIn("<span data-repo=release>1.0.0</span>", filled)
        self.assertIn('<span data-repo="missing">kept</span>', filled)

    def test_release_url_sets_the_link_and_keeps_its_text(self):
        page = '<a class="button" href="https://example.org/old" data-repo="release-url">Download</a>'
        filled, _ = fill(page, {"release-url": "https://example.org/v2"})
        self.assertEqual(
            filled,
            '<a class="button" href="https://example.org/v2" data-repo="release-url">Download</a>',
        )

    def test_download_keys_set_the_link(self):
        page = '<a href="https://example.org/releases" data-repo="download-windows">Windows</a>'
        filled, count = fill(page, {"download-windows": "https://example.org/w.zip"})
        self.assertEqual(count, 1)
        self.assertEqual(
            filled,
            '<a href="https://example.org/w.zip" data-repo="download-windows">Windows</a>',
        )

    def test_values_are_escaped(self):
        filled, _ = fill('<b data-repo="languages">x</b>', {"languages": "<i>"})
        self.assertEqual(filled, '<b data-repo="languages">&lt;i&gt;</b>')

    def test_spoken_lists(self):
        self.assertEqual(spoken_list(["English"]), "English")
        self.assertEqual(spoken_list(["English", "Italian"]), "English and Italian")
        self.assertEqual(spoken_list(["A", "B", "C"]), "A, B and C")

    def test_repository_facts_are_readable(self):
        world = world_facts(ROOT)
        for key in ("countries", "leagues", "clubs"):
            self.assertGreater(int(world[key]), 0)
        languages = language_facts(ROOT)
        self.assertTrue(languages["languages"].startswith("English"))


if __name__ == "__main__":
    unittest.main()
