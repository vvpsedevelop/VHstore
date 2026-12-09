import pathlib
import re
import unittest
from html.parser import HTMLParser

ROOT = pathlib.Path(__file__).resolve().parents[2]
PAGE = ROOT / "vh-hen" / "diagnostics.html"


class DiagnosticsParser(HTMLParser):
    def __init__(self):
        super().__init__()
        self.ids = []
        self.references = []
        self.remote_scripts = []
        self.embedded_content = []

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if "id" in attrs:
            self.ids.append(attrs["id"])
        if tag == "script" and attrs.get("src"):
            self.remote_scripts.append(attrs["src"])
        if tag in {"iframe", "object", "embed"}:
            self.embedded_content.append(tag)


class DiagnosticsPageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.html = PAGE.read_text(encoding="utf-8")
        cls.parser = DiagnosticsParser()
        cls.parser.feed(cls.html)

    def test_required_controls_exist_once(self):
        required = {
            "detected", "firmware", "check", "reset",
            "result", "checks", "report", "copy"
        }
        self.assertTrue(required.issubset(set(self.parser.ids)))
        self.assertEqual(len(self.parser.ids), len(set(self.parser.ids)),
                         "Duplicate HTML id found")

    def test_no_remote_script_or_embedded_document(self):
        self.assertEqual(self.parser.remote_scripts, [])
        self.assertEqual(self.parser.embedded_content, [])

    def test_page_is_explicitly_read_only(self):
        for phrase in (
            "не запускает эксплойты",
            "не устанавливает",
            "No exploit executed",
            "No kernel or persistent system changes made",
        ):
            self.assertIn(phrase, self.html)

    def test_firmware_gate_is_exact(self):
        self.assertRegex(self.html, r"/\^14\\\.02\$/")
        self.assertIn("navigator.userAgent", self.html)

    def test_no_dynamic_code_execution_primitives(self):
        for forbidden in ("eval(", "new Function(", "document.write("):
            self.assertNotIn(forbidden, self.html)


if __name__ == "__main__":
    unittest.main()
