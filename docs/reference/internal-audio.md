# internal.audio

> **In short.** Sound as numbers. An `AudioBuffer` holds a sample rate, a number of channels and
> the samples (`number`s from -1.0 to 1.0). `decodeWav` / `encodeWav` read and write WAV files
> (PCM 8, 16, 24, 32 bits and 32-bit float), `tone` makes sine, square, saw, triangle and noise,
> `mix` plays buffers together, `resample` changes the rate, and a buffer has `gain`, `pan`,
> `fadeIn`, `fadeOut` and `adsr`. Written in Aevium; the same results on every target. To hear
> a buffer, see [internal.playback](internal-playback.md) (native code).

**On this page**: [`AudioBuffer`](#audiobuffer) · [`tone`](#audiotonewave-frequency-seconds-samplerate-amplitude-seed) ·
[`silence`](#audiosilenceseconds-samplerate-channels) · [`mix`](#audiomixbuffers-gains) ·
[`resample`](#audioresamplebuffer-samplerate) · [`decodeWav`](#audiodecodewavdata) ·
[`encodeWav`](#audioencodewavbuffer-format) · [`Mixer` and `Sound`](#audiomixer-and-audiosound) · [limits](#limits)

```aevium
import * as audio from internal.audio
import * as text from internal.text
import { Wave, SampleFormat } from internal.audio

const a = audio.tone(Wave.Sine, 440.0, 0.5, 8000, 0.5)        // A4, half a second, half loud
const b = audio.tone(Wave.Sine, 660.0, 0.5, 8000, 0.5)
const chord = audio.mix([a, b], [0.7, 0.7]).adsr(0.05, 0.1, 0.6, 0.2).pan(-0.3)
print(chord.channels, chord.frames(), chord.duration())

const wav = audio.encodeWav(chord, SampleFormat.Pcm16)       // fs.writeBytes("chord.wav", wav)
const back = audio.decodeWav(wav)
print(wav.length, back.sampleRate, text.format(back.get(400, 0) - chord.get(400, 0), 3))
```

```text
2 4000 0.5
16044 8000 0.000
```

Samples are `number`s (64-bit) rather than `f32`: the arithmetic is the same on every target,
and the memory (8 bytes a sample, 700 KB for 1 second of CD stereo) matters little at the
lengths this module is meant for.

## `AudioBuffer`

`new AudioBuffer(sampleRate, channels, samples)`: `samples` holds `channels` numbers per frame,
one after the other (left, right, left, right, ... for stereo). The methods that change sound
give a new buffer and leave the old one as it was.

| Method | |
| --- | --- |
| `b.frames()`, `b.duration()` | the number of frames, the length in seconds |
| `b.get(frame, channel)`, `b.set(frame, channel, value)` | one sample |
| `b.gain(factor)` | every sample times `factor` (0.5 is about 6 dB quieter) |
| `b.pan(position)` | stereo, from left (`-1.0`) to right (`1.0`), equally loud at every position (0.7071 on both sides in the middle) |
| `b.toMono()` | the average of the channels |
| `b.withChannels(n)` | mono copied to every channel, or many averaged to one |
| `b.fadeIn(seconds)`, `b.fadeOut(seconds)` | a straight rise from silence, a fall to silence |
| `b.adsr(attack, decay, sustain, release)` | an envelope: up to 1 over `attack` seconds, down to the level `sustain` over `decay`, held, down to 0 over the last `release` seconds |
| `b.concat(other)` | `other` after this buffer |

## Making sound

### `audio.tone(wave, frequency, seconds, sampleRate?, amplitude?, seed?)`

`tone(wave: Wave, frequency: number, seconds: number, sampleRate: integer = 44100, amplitude:
number = 1.0, seed: integer = 1): AudioBuffer`: a mono tone. `Wave` is `Sine`, `Square`, `Saw`,
`Triangle` or `Noise`; noise ignores the frequency and is the same for the same `seed` on every
target.

### `audio.silence(seconds, sampleRate?, channels?)`

`silence(seconds: number, sampleRate: integer = 44100, channels: integer = 1): AudioBuffer`.

### `audio.mix(buffers, gains?)`

`mix(buffers: AudioBuffer[], gains: number[] = []): AudioBuffer`: the buffers played together,
each times its gain (1.0 where `gains` is shorter), made to the most channels among them, as long
as the longest. The sum is not limited: keep it within -1 to 1 with the gains. The sample rates
must match (an error otherwise: ``audio.mix: the sample rates differ (8000 and 44100); resample
one first``).

### `audio.resample(buffer, sampleRate)`

`resample(buffer: AudioBuffer, sampleRate: integer): AudioBuffer`: the same sound at another
rate, by straight lines between the samples. It does not filter, so lowering the rate a lot can
add harshness.

## WAV files

### `audio.decodeWav(data)`

`decodeWav(data: u8[]): AudioBuffer`: reads a WAV file's bytes (`fs.readBytes(path)`): PCM
with 8, 16, 24 or 32 bits, float with 32 or 64 bits, also with the "extensible" header. Other
chunks (`LIST`, `fact`, ...) are skipped. An error names what is wrong (`audio.decodeWav: no data
chunk`).

### `audio.encodeWav(buffer, format?)`

`encodeWav(buffer: AudioBuffer, format: SampleFormat = SampleFormat.Pcm16): u8[]`: the bytes of
a WAV file. `SampleFormat` is `Pcm8`, `Pcm16`, `Pcm24`, `Pcm32` or `Float32`. Samples outside -1
to 1 are clipped; PCM rounds to the nearest step, so 1.0 becomes the largest value (32767 in 16
bits) and -1.0 the smallest.

### `audio.Mixer` and `audio.Sound`

`new Mixer(sampleRate = 48000, channels = 2)` plays several sounds at once into one stream of
samples. It is plain Aevium with no sound device, so the mix can be checked sample by sample;
[internal.playback](internal-playback.md#playbackstartbuffer-volume-loop-offset) feeds one to the
speakers.

```text
const m = new Mixer(48000, 2)
const hit = m.play(effect, 0.8)             // a Sound, at once; volume 0.0 to 1.0
const hum = m.play(engine, 0.5, true)       // loop: repeats until stopped
hum.setVolume(0.2)                          // changed while it plays
hit.stop()                                  // ends it
m.setMasterVolume(0.5)                      // on top of every sound's own
const samples = m.render(1024)              // the next 1024 frames, interleaved
```

- `play(buffer, volume = 1.0, loop = false, offset = 0.0): Sound`: starts the buffer (converted to the
  mixer's rate and channels first, `offset` seconds in) and gives its `Sound`.
- `setMasterVolume(level)`, `stopAll()`, `active()` (sounds still playing),
  `render(frames): number[]` (`frames` frames of `channels` samples; the sum is clipped to
  -1.0 to 1.0; silence when nothing plays; a sound that reaches its end is dropped).
- `Sound.setVolume(level)`, `Sound.setLoop(on)`, `Sound.stop()`, `Sound.isPlaying()`, `Sound.seconds()`
  (where the sound is, from the start of the buffer; exact for a sound of a `Mixer` you render).

Volumes are linear and clipped to 0.0 to 1.0. A change (a sound's volume, the master volume,
`stop`) does not jump: the gain in use moves toward the new value by at most `1 / rampFrames`
per frame, where `rampFrames` is the sample rate / 200 (5 ms, 240 frames at 48000 Hz). So a
stopped sound fades out over at most one ramp and then adds nothing. A sound starts at its
volume at once.

### `audio.SOUND_STOP`, `SOUND_VOLUME`, `SOUND_WHERE`, `SOUND_LOOP`, `SOUND_END` and `audio.SoundCommand`

`SOUND_STOP = 0`, `SOUND_VOLUME = 1`, `SOUND_WHERE = 2` (where are you?) and `SOUND_LOOP = 3` are the values of `SoundCommand.kind`: the commands that a
`Sound` handle sends over its channel to the task that mixes it ([internal.playback](internal-playback.md)
runs one such task, because a task cannot share a `Mixer` with its caller). `new SoundCommand(kind, level)`
has the fields `kind` and `level` (the new volume for `SOUND_VOLUME`, 1.0 or 0.0 for `SOUND_LOOP`, unused otherwise).
The task answers on the handle's `news` channel: a frame number for `SOUND_WHERE`, `SOUND_END` (-1) when the sound is over.
You do not need them to play sounds: `Sound.stop()` and `Sound.setVolume(level)` send them.

## Limits
Not yet: other file formats (MP3, Ogg, FLAC), resampling with a filter, effects (echo, filters),
streaming from a file, and recording. Playing: [internal.playback](internal-playback.md).

See also: [internal.playback](internal-playback.md), [internal.fs](internal-fs.md) (`readBytes`,
`writeBytes`).
