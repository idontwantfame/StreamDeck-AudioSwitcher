import importlib.util
import unittest
from pathlib import Path
from unittest.mock import Mock

spec = importlib.util.spec_from_file_location(
    "plugin", Path(__file__).resolve().parents[1] / "opendeck/sdaudioswitch-linux.py")
plugin = importlib.util.module_from_spec(spec)
spec.loader.exec_module(plugin)


class OpenDeckTests(unittest.TestCase):
    def setUp(self):
        self.app = plugin.Plugin(0, "test", "registerPlugin")
        self.app.ws = Mock()
        self.audio = self.app.audio = Mock()
        self.audio.get_default.return_value = "a"
        self.audio.list_devices.side_effect = lambda d: (
            {"a": {}, "b": {}} if d == "output" else {"mic": {}})
        self.settings = {"cycle": [{"device": {"id": "a"}}, {"device": {"id": "gone"}},
                                  {"device": {"id": "b"}, "input": {"id": "mic"}}]}
        self.app.instances["test"] = {"action": plugin.CYCLE_ACTION, "settings": self.settings}

    def test_cycle_skips_missing_and_pairs_mic(self):
        self.app.on_key("test")
        self.assertEqual([c.args for c in self.audio.set_default.call_args_list],
                         [("output", "b"), ("input", "mic")])

    def test_missing_mic_does_not_redirect_output(self):
        self.settings["cycle"][2]["input"]["id"] = "lost"
        self.app.on_key("test")
        self.audio.set_default.assert_not_called()
        self.assertEqual(self.app.ws.send_json.call_args.args[0]["event"], "showAlert")

    def test_ambiguous_match(self):
        devices = {k: {"displayName": "USB"} for k in ("a", "b")}
        self.assertIsNone(self.app._resolve("old", devices, "Fuzzy", "USB"))

    def test_port_wrap(self):
        audio = plugin.Audio()
        audio._run = Mock(return_value="")
        self.assertTrue(audio.cycle_port("output", {
            "id": "a", "ports": ["speakers", "phones"], "activePort": "phones"}))
        audio._run.assert_called_once_with(["set-sink-port", "a", "speakers"])

    def test_only_move_streams_from_previous_default(self):
        audio = plugin.Audio()
        audio._run = Mock(side_effect=["a", "", "b", "1\ta\n2\tb\n", "7\t1\n8\t3\n", ""])
        self.assertTrue(audio.set_default("output", "b"))
        audio._run.assert_called_with(["move-sink-input", "7", "b"])


if __name__ == "__main__":
    unittest.main()
