"""Exercise low-space paths with the board gestures, without launching a browser."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import AsyncMock, Mock, patch

import listening


class RecordingSpaceTest(unittest.IsolatedAsyncioTestCase):
    async def test_no_launch_when_the_route_will_not_fit(self):
        # Allow metadata and a small recording, but no complete route.
        with patch.object(listening.shutil, "disk_usage") as disk, \
             patch.object(listening, "async_playwright") as driver:
            disk.return_value.free = 20 * 1024**3 + 1024
            for route in ("--review", "--first", "--attacks", "--finals", "--endings", "1"):
                with self.subTest(route=route), self.assertRaisesRegex(SystemExit, "Recording stopped"):
                    await listening.main([route])
            driver.return_value.__aenter__.return_value.chromium.launch.assert_not_called()

    async def test_space_lost_before_refreshing_a_session(self):
        with TemporaryDirectory() as folder, patch.object(listening.shutil, "disk_usage") as disk, \
             patch.object(listening, "play") as play:
            events = [[1, "start", 0], [1001, "end", 0]]
            disk.return_value.free = 20 * 1024**3 + listening.wav_size(events) - 1
            out = Path(folder)
            wav = out / "1.wav"
            wav.write_bytes(b"previous")
            browser = AsyncMock()
            page = browser.new_context.return_value.new_page.return_value
            page.on = Mock()
            page.locator = Mock()
            page.locator.return_value.filter.return_value.wait_for = AsyncMock()
            with self.assertRaisesRegex(SystemExit, "Recording stopped"):
                await listening.record(browser, [events], out, False)
            play.assert_not_called()
            disk.return_value.free = 20 * 1024**3
            with self.assertRaisesRegex(SystemExit, "Recording stopped"):
                listening.write_wav(wav, bytes(4))
            self.assertEqual(wav.read_bytes(), b"previous")


if __name__ == "__main__":
    unittest.main()
