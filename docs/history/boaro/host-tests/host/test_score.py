"""Exercise the host renderer as a process and decode its original PCM output."""
import io
import struct
import subprocess
import sys
import wave

renderer = sys.argv[1]


def run(*args, score=b"", valid=True):
    result = subprocess.run([renderer, *args], input=score, capture_output=True)
    if valid:
        assert result.returncode == 0, result.stderr
    else:
        assert result.returncode != 0 and result.stdout == b"", (args, result)
        assert b"Sanitizer" not in result.stderr, result.stderr
    return result


def samples(wav, frames):
    with wave.open(io.BytesIO(wav), "rb") as stream:
        assert (stream.getnchannels(), stream.getsampwidth(), stream.getframerate(),
                stream.getnframes()) == (1, 2, 48000, frames)
        return struct.unpack(f"<{frames}h", stream.readframes(frames))


controls = run("--controls").stdout.decode().splitlines()
assert controls[0].endswith("v2")
assert [int(row.split("\t")[0]) for row in controls[2:]] == list(range(1, 21))

demo = run().stdout
assert demo == run().stdout
audio = samples(demo, 96000)
assert not any(audio[:480]) and any(audio[480:9600]) and not any(audio[-4096:])

# Equal-offset commands run in input order, including on a block boundary.
part = b"# held A2\r\n\n0 set 2 0\n0 on 45 .8\n64 set 2 0.5\n4096 off 45"
sound = samples(run("--score", "8192", score=part).stdout, 8192)
assert not any(sound[:64]) and any(sound[64:4096]) and not any(sound[-1024:])
muted = part.replace(b"64 set 2 0.5", b"64 set 2 0.5\n64 set 2 0")
assert not any(samples(run("--score", "8192", score=muted).stdout, 8192))
assert samples(run("--score", "1", score=b"0 off 0\n" * 128).stdout, 1) == (0,)

for frames in ("0", "-1", "2880001", "12junk", "9" * 32):
    run("--score", frames, valid=False)
for bad in (b"0 on 128 1", b"0 on 42 0", b"0 on 20 nan", b"0 set 1 inf",
            b"0 set 1 1.01", b"0 set 999 0", b"0 off 22 0", b"0 on 22",
            b"64 on 20 1\n63 off 20", b"256 off 0", b"1 off -1",
            b"1 set 1 .5 junk", b"0 off 42\x00", b"#" * 256, b"0 off 0\n" * 129):
    run("--score", "256", score=bad, valid=False)
# Also exercise the whole-score cap independently of the per-block limit.
rows = b"".join(f"{i} off 0\n".encode() for i in range(4097))
run("--score", "4097", score=rows[:rows.rfind(b"4096 off")])
run("--score", "4097", score=rows, valid=False)
print("PASS: host CLI schema, WAV, event ordering, input and capacity boundaries")
