"""Synchronous access to one native BoarO host voice for the interactive panel."""

from dataclasses import dataclass
import subprocess


@dataclass(frozen=True)
class Control:
    name: str
    unit: str
    minimum: float
    maximum: float


class Session:
    def __init__(self, executable):
        listing = subprocess.check_output([executable, "--controls"], text=True)
        self.controls = {}
        for row in listing.splitlines()[2:]:
            control_id, name, unit, low, high, _ = row.split("\t")
            self.controls[int(control_id)] = Control(name, unit, float(low), float(high))
        self._probe = subprocess.Popen(
            [executable, "--panel"], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            text=True,
        )
        try:
            self._read_state()
        except Exception:
            self.close()
            raise

    def _read_state(self):
        response = self._probe.stdout.readline().split()
        if response == ["error"]:
            raise ValueError("BoarO rejected the panel event")
        if len(response) != len(self.controls) + 1:
            raise RuntimeError("Incomplete state from boaro-probe --panel")
        note = int(response[0])
        values = dict(zip(self.controls, map(float, response[1:])))
        self.note, self.values = note, values

    def _send(self, command):
        self._probe.stdin.write(command + "\n")
        self._probe.stdin.flush()
        self._read_state()

    def set(self, control_id, value):
        self._send(f"set {control_id:d} {value:.9g}")

    def on(self, note, velocity=0.8):
        self._send(f"on {note:d} {velocity:.9g}")

    def off(self, note):
        self._send(f"off {note:d}")

    def close(self):
        try:
            self._probe.stdin.close()
        finally:
            self._probe.stdout.close()
            self._probe.wait()
