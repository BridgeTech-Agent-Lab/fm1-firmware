# BoarO encoder acceleration

BoarO keeps its full internal parameter resolution while accelerating sustained
encoder turns. A deliberate, isolated detent changes a parameter by one value.
Consecutive small nonzero samples in the same direction use multipliers of 1×,
2×, 4×, then 8×. One idle frame or a direction reversal resets the encoder to
fine resolution. Larger multi-detent samples are already fast movement and
remain exact rather than being multiplied again.

This applies to all digital encoder-controlled parameters. Big Volume is an
analog master control and is not part of this path. The parameter ranges remain
unchanged: unipolar controls retain `0..127`, and bipolar controls retain
`-64..63`.

The design follows the established coarse/fine encoder pattern used by hardware
MIDI controllers: slow movement preserves precision, while faster sustained
movement skips values to reach the ends quickly. See the [Arturia BeatStep
manual](https://downloads.arturia.com/products/beatstep/manual/BeatStep_Manual_1_0_1_EN.pdf#page=23),
[Arturia KeyLab Essential manual](https://downloads.arturia.com/products/keylab-essential-49/manual/keylab-essential_Manual_1_0_0_EN.pdf#page=23),
and [JUCE's velocity-based slider documentation](https://docs.juce.com/master/classjuce_1_1Slider.html).

The host test language can issue a whole-turn delta in one sample; those
commands remain unaccelerated so existing diagnostic fixtures retain their
meaning. Hardware behavior should be validated with slow isolated detents,
medium continuous turns, fast continuous turns, and direction reversals.
