"""Exercise the host panel against a persistent BoarO instrument."""
import argparse
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from boaro_session import Session

PRESETS = ("Variable", "Toro", "Tuba", "Bass")
PATCH = set(range(3, 17))


class SessionTests(unittest.TestCase):
    def test_effective_values_and_held_notes_across_recalls(self):
        session = Session(probe)
        self.addCleanup(session.close)
        self.assertEqual(set(session.controls), set(range(1, 21)))
        session.set(4, 0.875)
        session.on(0)
        for mode in range(1, 4):
            with self.subTest(mode=PRESETS[mode]):
                session.set(17, mode)
                self.assertEqual(session.values[17], mode)
                self.assertEqual(session.note, 0)
                fixed = {i: session.values[i] for i in PATCH}
                for i in PATCH:
                    control = session.controls[i]
                    change = control.minimum if fixed[i] != control.minimum else control.maximum
                    session.set(i, change)
                self.assertEqual({i: session.values[i] for i in PATCH}, fixed)
                session.set(1, mode / 4)
                session.set(2, 1 - mode / 4)
                self.assertEqual((session.values[1], session.values[2]), (mode / 4, 1 - mode / 4))
                session.on(127)
                self.assertEqual(session.note, 127)
                session.off(127)
                self.assertEqual(session.note, 0)
        session.set(17, 0)
        self.assertEqual(session.values[4], 0.875)
        with self.assertRaises(ValueError):
            session.on(128)
        session.off(0)
        self.assertEqual(session.note, -1)


class PanelTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import tkinter as tk
        except ImportError as error:
            if require_display:
                raise
            raise unittest.SkipTest(str(error)) from error
        try:
            cls.root = tk.Tk()
        except tk.TclError as error:
            if require_display:
                raise
            raise unittest.SkipTest(str(error)) from error
        cls.addClassCleanup(cls.root.destroy)

    def setUp(self):
        from boaro_panel import Panel

        self.session = Session(probe)
        self.addCleanup(self.session.close)
        self.panel = Panel(self.root, self.session)
        for child in self.root.winfo_children():
            self.addCleanup(child.destroy)
        self.root.update()

    def recall(self, mode):
        self.panel.preset_buttons[mode].invoke()
        self.root.update()
        self.assertEqual(self.panel.mode_title.cget("text"), PRESETS[mode])
        self.assertEqual(self.session.values[17], mode)

    def move(self, control, value):
        scale = self.panel.scales[control]
        self.assertTrue(scale.winfo_ismapped())
        self.assertNotEqual(str(scale.cget("state")), "disabled")
        scale.set(value)
        self.root.update()
        self.assertAlmostEqual(self.session.values[control], value, places=4)

    def test_performance_views_and_controls(self):
        def visible_text(widget):
            for key in ("text", "label"):
                if key in widget.keys() and widget.winfo_ismapped():
                    yield str(widget.cget(key))
            for child in widget.winfo_children():
                yield from visible_text(child)

        for mode in range(1, 4):
            with self.subTest(preset=PRESETS[mode]):
                self.recall(mode)
                self.assertEqual(self.panel.page, 0)
                self.assertFalse(self.panel.page_buttons)
                self.assertEqual(set(self.panel.scales), {1, 2})
                self.assertEqual(set(self.panel.fixed_labels), PATCH)
                words = " ".join(visible_text(self.root))
                self.assertIn("big filter", words.lower())
                self.assertIn("MASTER", words)
                self.assertTrue(self.panel.pedals.winfo_ismapped())
                for scale in self.panel.scales.values():
                    self.assertLess(scale.winfo_rooty(), self.panel.pedals.winfo_rooty())
                for i, label in self.panel.fixed_labels.items():
                    text = label.cget("text").lower()
                    self.assertIn(self.session.controls[i].name.lower(), text)
                    self.assertIn("fixed", text)
                    self.assertTrue(label.winfo_ismapped())
                    self.assertLess(self.contrast(label), self.contrast(self.panel.mode_title))
                cutoff = f"{self.session.values[4]:.0%}"
                self.assertIn(cutoff, self.panel.fixed_labels[4].cget("text"))
                self.move(1, mode / 4)
                self.move(2, 1 - mode / 4)
                for i in (18, 19, 20):
                    previous = self.session.values[i]
                    self.panel.switches[i].invoke()
                    self.root.update()
                    self.assertEqual(self.session.values[i], 1 - previous)

    def contrast(self, label):
        """Compare the actual rendered label colours, supporting Tk and ttk."""
        from tkinter import ttk

        def luminance(option):
            value = label.cget(option)
            if not value:
                style = label.cget("style") or label.winfo_class()
                value = ttk.Style(self.root).lookup(style, option)
            channels = [c / 65535 for c in label.winfo_rgb(value)]
            linear = [c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
                      for c in channels]
            return sum(a * b for a, b in zip(linear, (0.2126, 0.7152, 0.0722)))

        dark, light = sorted([luminance("foreground"), luminance("background")])
        return (light + 0.05) / (dark + 0.05)

    def test_variable_pages_edit_and_recall(self):
        self.recall(0)
        self.assertEqual(self.panel.page, 1)
        first = set(self.panel.scales)
        self.assertFalse(self.panel.fixed_labels)
        self.move(7, -25)  # oscillator tuning, page 1
        self.panel.page_buttons[2].invoke()
        self.root.update()
        self.assertEqual(self.panel.page, 2)
        self.assertFalse(self.panel.fixed_labels)
        self.assertEqual((first | set(self.panel.scales)) & PATCH, PATCH)
        self.move(4, 0.75)  # stored cutoff, page 2
        self.recall(0)
        self.assertEqual(self.panel.page, 1)
        self.recall(2)
        self.recall(0)
        self.assertEqual(self.panel.page, 1)
        self.assertEqual(self.panel.scales[7].get(), -25)
        self.panel.page_buttons[2].invoke()
        self.root.update()
        self.assertEqual(self.panel.scales[4].get(), 0.75)

    def test_pedal_highlight(self):
        self.recall(1)
        canvas = self.panel.pedals

        def appearance(item):
            return tuple(canvas.itemcget(item, key) for key in ("fill", "outline", "width"))

        def pedal(pitch_class):
            items = canvas.find_withtag(f"pedal-{pitch_class}")
            return next(i for i in items if canvas.type(i) in ("rectangle", "polygon"))

        self.assertFalse(canvas.find_withtag("active"))
        idle = [appearance(pedal(i)) for i in range(12)]

        def check(note):
            self.root.update()
            self.assertEqual(self.session.note, note)
            active = canvas.find_withtag("active")
            if note < 0:
                self.assertFalse(active)
                self.assertEqual(self.panel.note_label.cget("text"), "No key held")
            else:
                index = note % 12
                self.assertEqual(active, (pedal(index),))
                self.assertNotEqual(appearance(active[0]), idle[index])
                self.assertIn(f"MIDI {note}", self.panel.note_label.cget("text"))
            for pitch in range(12):
                items = canvas.find_withtag(f"pedal-{pitch}")
                visible_marks = [i for i in items if canvas.type(i) == "oval" and
                                 canvas.itemcget(i, "state") != "hidden"]
                self.assertEqual(bool(visible_marks), note >= 0 and pitch == note % 12)

        self.panel.note_on(0)
        check(0)
        for note in range(60, 72):
            self.panel.note_on(note)
            check(note)
            self.panel.note_off(note)
            check(0)
        self.panel.note_on(127)
        check(127)
        self.recall(3)
        canvas = self.panel.pedals
        check(127)
        self.panel.note_off(127)
        check(0)
        self.panel.note_off(0)
        check(-1)

    def test_keyboard_and_pointer_input(self):
        self.recall(1)
        self.root.focus_force()
        self.root.update()
        self.root.event_generate("<KeyPress-a>")
        self.root.update()
        self.assertEqual(self.session.note, 36)
        canvas = self.panel.pedals
        left, top, right, bottom = canvas.bbox("pedal-1")
        pos = {"x": (left + right) // 2, "y": (top + bottom) // 2}
        canvas.event_generate("<Motion>", **pos)
        canvas.event_generate("<ButtonPress-1>", **pos)
        self.root.update()
        self.assertEqual(self.session.note, 37)
        canvas.event_generate("<ButtonRelease-1>", x=-5, y=-5)
        self.root.update()
        self.assertEqual(self.session.note, 36)
        self.root.event_generate("<KeyRelease-a>")
        self.root.update()
        self.assertEqual(self.session.note, -1)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe", type=Path)
    parser.add_argument("--require-display", action="store_true")
    args = parser.parse_args()
    probe, require_display = args.probe.resolve(), args.require_display
    unittest.main(argv=[sys.argv[0]], verbosity=2)
