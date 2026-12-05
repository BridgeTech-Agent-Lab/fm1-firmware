"""Graphical host panel for one BoarO instrument."""
from functools import partial
import sys
import tkinter as tk

from boaro_session import Session

MODES = ("Variable", "Toro", "Tuba", "Bass")
FILTER, MASTER, MODE = 1, 2, 17
PAGES = {
    1: ("Pitch & loudness", (5, 6, 7, 8, 9, 10, 11, 12, 13)),
    2: ("Filter & contour", (4, 3, 14, 15, 16)),
}
PATCH_IDS = range(3, 17)
SWITCH_IDS = (18, 19, 20)
NOTE_NAMES = ("C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B")
PLAY_KEYS = dict(zip("awsedftgyhuj", range(36, 48)))

BG, CARD, TRACK = "#1b2021", "#2c3233", "#171b1c"
TEXT, MUTED, ACCENT = "#faf1df", "#acb4ae", "#ffb575"
NATURAL, SHARP = "#d7d0bf", "#434a48"
FONT = "DejaVu Sans"


def label(parent, text, size=10, color=TEXT, bold=False):
    return tk.Label(parent, text=text, fg=color, bg=parent["bg"], anchor="w",
                    font=(FONT, size, "bold" if bold else "normal"), padx=0, pady=0)


def button(parent, text, command):
    return tk.Button(parent, text=text, command=command, bg=CARD, fg=TEXT,
                     activebackground=ACCENT, activeforeground=BG, relief="flat",
                     padx=11, pady=4, bd=0, highlightthickness=2,
                     highlightbackground=parent["bg"], highlightcolor=TEXT)


def value_text(control, value):
    if control.unit in ("normalized", "linear gain", "B fraction"):
        return f"{value * 100:.0f}%"
    return f"{value:g} {control.unit}"


class Panel:
    def __init__(self, root, session):
        self.root, self.session = root, session
        root.title("BoarO")
        root.configure(bg=BG)
        root.minsize(710, 540)
        outer = tk.Frame(root, bg=BG, padx=20, pady=14)
        outer.pack(fill="both", expand=True)

        header = tk.Frame(outer, bg=BG)
        header.pack(fill="x")
        label(header, "BoarO", 16, ACCENT, True).pack(side="left")
        presets = tk.Frame(header, bg=BG)
        presets.pack(side="right")
        self.preset_buttons = {}
        for mode, name in enumerate(MODES):
            item = button(presets, name, partial(self.recall, mode))
            item.pack(side="left", padx=2)
            self.preset_buttons[mode] = item

        self.title_row = tk.Frame(outer, bg=BG)
        self.title_row.pack(fill="x", pady=(10, 6))
        self.mode_title = label(self.title_row, "", 24, bold=True)
        self.mode_title.pack(side="left")
        self.navigation = tk.Frame(self.title_row, bg=BG)
        self.navigation.pack(side="right")
        self.body = tk.Frame(outer, bg=BG)
        self.body.pack(fill="both", expand=True)

        self.players = {}
        self.pending_releases = {}
        root.bind("<KeyPress>", self._key_press)
        root.bind("<KeyRelease>", self._key_release)
        root.bind("<ButtonRelease-1>", lambda event: self._release("pointer"))
        root.bind("<FocusOut>", lambda event: root.after_idle(self._check_focus))
        self._draw(1 if self.session.values[MODE] == 0 else 0)

    def recall(self, mode):
        self.session.set(MODE, mode)
        self._draw(1 if self.session.values[MODE] == 0 else 0)

    def show_page(self, page):
        if self.session.values[MODE] == 0 and page in PAGES:
            restore_focus = self.root.focus_get() in self.page_buttons.values()
            self._draw(page)
            if restore_focus:
                self.page_buttons[page].focus_set()

    def _draw(self, page):
        for parent in (self.body, self.navigation):
            for child in parent.winfo_children():
                child.destroy()
        self.page = page
        self.scales, self.fixed_labels, self.switches, self.page_buttons = {}, {}, {}, {}
        self.variables = {}
        mode = int(self.session.values[MODE])
        self.mode_title.configure(text=MODES[mode])
        for index, item in self.preset_buttons.items():
            item.configure(bg=ACCENT if mode == index else CARD, fg=BG if mode == index else TEXT)
        if page:
            for number, (name, _) in PAGES.items():
                item = button(self.navigation, f"{number}/2  {name}", partial(self.show_page, number))
                item.configure(bg=TEXT if number == page else CARD, fg=BG if number == page else TEXT)
                item.pack(side="left", padx=2)
                self.page_buttons[number] = item
        else:
            label(self.navigation, "Performance", color=MUTED).pack()

        primary = tk.Frame(self.body, bg=BG)
        primary.pack(fill="x")
        primary.columnconfigure(0, weight=3)
        primary.columnconfigure(1, weight=2)
        self._slider(primary, FILTER, 0, 0, "Big Filter")
        self._slider(primary, MASTER, 0, 1, "MASTER")
        performance = tk.Frame(self.body, bg=BG)
        performance.pack(fill="x", pady=8)
        self._pedalboard(performance)
        switches = tk.Frame(performance, bg=BG)
        switches.pack(side="right")
        for index in SWITCH_IDS:
            state = tk.IntVar(value=int(self.session.values[index]))
            name = self.session.controls[index].name
            item = tk.Checkbutton(switches, text=name, variable=state,
                                  command=partial(self._set_switch, index), bg=BG, fg=TEXT,
                                  activebackground=BG, activeforeground=ACCENT, selectcolor=CARD,
                                  highlightbackground=BG, highlightcolor=TEXT, bd=0)
            item.pack(side="left")
            self.switches[index], self.variables[index] = item, state

        content = tk.Frame(self.body, bg=CARD if page == 0 else BG, padx=6, pady=4)
        content.pack(fill="both", expand=True)
        content.columnconfigure((0, 1), weight=1, uniform="column")
        if page:
            for pos, index in enumerate(PAGES[page][1]):
                self._slider(content, index, pos // 2, pos % 2)
        else:
            label(content, "Preset locked", 11, bold=True).grid(
                row=0, columnspan=2, sticky="w", padx=8, pady=(4, 7))
            content.rowconfigure(tuple(range(1, 8)), weight=1)
            for pos, index in enumerate(PATCH_IDS):
                meta = self.session.controls[index]
                value = value_text(meta, self.session.values[index])
                item = label(content, f"{meta.name}   {value}   · fixed", 10, MUTED)
                item.grid(row=1 + pos // 2, column=pos % 2, sticky="w", padx=8, pady=3)
                self.fixed_labels[index] = item

    def _slider(self, parent, index, row, col, title=None):
        meta = self.session.controls[index]
        card = tk.Frame(parent, bg=CARD, padx=10, pady=5)
        card.grid(row=row, column=col, sticky="nsew", padx=2, pady=2)
        heading = tk.Frame(card, bg=CARD)
        heading.pack(fill="x")
        size = 18 if index == FILTER else 14 if index == MASTER else 10
        label(heading, title or meta.name, size, ACCENT if index == FILTER else TEXT,
              bold=True).pack(side="left")
        readout = label(heading, value_text(meta, self.session.values[index]), color=TEXT)
        readout.pack(side="right", padx=(8, 0))
        state = tk.DoubleVar(value=self.session.values[index])
        step = 1 if index == 5 or meta.unit == "ms" else 0.01
        scale = tk.Scale(card, from_=meta.minimum, to=meta.maximum, resolution=step,
                         orient="horizontal", variable=state, showvalue=False,
                         width=16 if index == FILTER else 10, sliderlength=22, sliderrelief="flat",
                         bg=ACCENT if index == FILTER else MUTED, troughcolor=TRACK,
                         activebackground=TEXT, bd=0, highlightthickness=2,
                         highlightbackground=CARD, highlightcolor=TEXT, takefocus=True)
        scale.pack(fill="x", pady=(2, 0))

        def moved(*_):
            self.session.set(index, self.variables[index].get())
            readout.configure(text=value_text(meta, self.session.values[index]))

        state.trace_add("write", moved)
        self.variables[index], self.scales[index] = state, scale

    def _set_switch(self, index):
        self.session.set(index, self.variables[index].get())

    def _pedalboard(self, parent):
        self.pedals = tk.Canvas(parent, width=154, height=47, bg=TRACK,
                                bd=0, highlightthickness=0)
        self.pedals.pack(side="left", padx=(2, 8))
        readout = tk.Frame(parent, bg=BG)
        readout.pack(side="left")
        self.note_label = label(readout, "", 10, bold=True)
        self.note_label.pack(anchor="w")
        label(readout, "Click pedals or play A–J", 9, MUTED).pack(anchor="w")
        self.pedal_shapes = {}
        self.markers = {}
        for pitch, lane in enumerate((0, .5, 1, 1.5, 2, 3, 3.5, 4, 4.5, 5, 5.5, 6)):
            sharp = not float(lane).is_integer()
            center = 11 + 22 * lane
            half, bottom = (6, 27) if sharp else (9, 44)
            points = (center-half, 2, center+half, 2, center+half, bottom-3,
                      center+half-2, bottom, center-half+2, bottom, center-half, bottom-3)
            tag = f"pedal-{pitch}"
            shape = self.pedals.create_polygon(points, fill=SHARP if sharp else NATURAL,
                                               outline=TRACK, width=1, tags=(tag,))
            marker = self.pedals.create_oval(center-2, bottom-8, center+2, bottom-4,
                                             fill=BG, outline=BG, state="hidden", tags=(tag,))
            self.pedal_shapes[pitch] = (shape, sharp)
            self.markers[pitch] = marker
            self.pedals.tag_bind(tag, "<ButtonPress-1>", partial(self._click_pedal, pitch))
        for shape, sharp in self.pedal_shapes.values():
            if sharp:
                self.pedals.tag_raise(shape)
        self._highlight()

    def _highlight(self):
        note = self.session.note
        for pitch, (shape, sharp) in self.pedal_shapes.items():
            lit = note >= 0 and pitch == note % 12
            self.pedals.itemconfigure(shape, fill=ACCENT if lit else SHARP if sharp else NATURAL)
            if lit:
                self.pedals.addtag_withtag("active", shape)
                self.pedals.tag_raise(self.markers[pitch])
            else:
                self.pedals.dtag(shape, "active")
            self.pedals.itemconfigure(self.markers[pitch], state="normal" if lit else "hidden")
        name = "No key held" if note < 0 else f"{NOTE_NAMES[note % 12]}{note // 12 - 1}  ·  MIDI {note}"
        self.note_label.configure(text=name)

    def note_on(self, note):
        self.session.on(note)
        self._highlight()

    def note_off(self, note):
        self.session.off(note)
        self._highlight()

    def _press(self, source, note):
        if source not in self.players:
            self.players[source] = note
            self.note_on(note)

    def _release(self, source):
        note = self.players.pop(source, None)
        if note is not None and note not in self.players.values():
            self.note_off(note)

    def _click_pedal(self, pitch, event):
        self.pedals.focus_set()
        self._press("pointer", 36 + pitch)

    def _key_press(self, event):
        key = event.keysym.lower()
        if key in PLAY_KEYS:
            if key in self.pending_releases:
                self.root.after_cancel(self.pending_releases.pop(key))
            self._press(key, PLAY_KEYS[key])

    def _key_release(self, event):
        key = event.keysym.lower()
        if key in self.players and key not in self.pending_releases:
            # X11 autorepeat pairs a release with another press in the event queue.
            def released():
                self.pending_releases.pop(key)
                self._release(key)
            self.pending_releases[key] = self.root.after_idle(released)

    def _check_focus(self):
        if self.root.focus_displayof() is None:
            for source in tuple(self.players):
                self._release(source)


def main():
    if len(sys.argv) != 2:
        sys.exit("Usage: boaro_panel.py PATH/TO/boaro-probe")
    root = tk.Tk()
    session = Session(sys.argv[1])
    try:
        Panel(root, session)
        root.mainloop()
    finally:
        session.close()


if __name__ == "__main__":
    main()
