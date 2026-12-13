import re
import unittest
from pathlib import Path


class GoldHENSiteTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.html = (Path(__file__).resolve().parents[2] / "index.html").read_text(
            encoding="utf-8"
        )

    def test_all_official_release_tags_are_listed(self):
        expected = [
            "2.4b18", "2.4b17.3", "2.4b17", "2.4b17.2", "2.3",
            "2.2.4", "2.2.3", "2.2.2", "2.2.1", "2.2",
            "2.1.2", "2.1.1", "2.1", "2.0b2", "2.0b", "1.1", "1.0",
        ]
        for version in expected:
            with self.subTest(version=version):
                self.assertRegex(
                    self.html,
                    rf'<option value="{re.escape(version)}" data-url="https://github\.com/GoldHEN/GoldHEN/releases/download/',
                )

    def test_downloads_point_to_official_goldhen_repository(self):
        urls = re.findall(r'data-url="([^"]+)"', self.html)
        self.assertEqual(len(urls), 17)
        self.assertTrue(all(url.startswith(
            "https://github.com/GoldHEN/GoldHEN/releases/download/"
        ) for url in urls))

    def test_fw_14_02_is_not_claimed_as_supported(self):
        self.assertIn("Для PS4 14.02 совместимость не подтверждена", self.html)
        self.assertIn("максимум до FW 11.00", self.html)

    def test_small_vh_development_notice_is_present(self):
        self.assertIn(
            "GoldHEN используется временно. Собственный VH HEN находится в разработке.",
            self.html,
        )

    def test_site_does_not_claim_to_activate_external_hen(self):
        self.assertIn(
            "Сайт VH пока не загружает и не активирует сторонний HEN на консоли.",
            self.html,
        )


if __name__ == "__main__":
    unittest.main()
