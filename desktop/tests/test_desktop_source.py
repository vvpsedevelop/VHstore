import unittest
from pathlib import Path

APP = Path(__file__).resolve().parents[1] / "vhstore_desktop.py"

class DesktopSourceTests(unittest.TestCase):
    def test_source_uses_versioned_discovery_and_api(self):
        source = APP.read_text(encoding="utf-8")
        self.assertIn("VHSTORE_DISCOVER_V1", source)
        self.assertIn("/api/v1/pair", source)
        self.assertIn("/api/v1/queue", source)

    def test_queue_sends_catalog_id_not_user_url(self):
        source = APP.read_text(encoding="utf-8")
        self.assertIn('"catalog_id":item["id"]', source)
        self.assertNotIn('"download_url":', source)

    def test_workflow_bundles_catalog(self):
        workflow = APP.parents[2] / ".github" / "workflows" / "build-desktop.yml"
        self.assertIn("--add-data", workflow.read_text(encoding="utf-8"))

if __name__ == "__main__":
    unittest.main()
