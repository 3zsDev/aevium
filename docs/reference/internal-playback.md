# internal.playback

> **In short.** Plays sound on the computer's default sound output: an
> [internal.audio](internal-audio.md) buffer (`play`), or sound made piece by piece while it
> plays (`stream`). **Native only**: on **Windows** through winmm's `waveOut` functions (which
> come with Windows), on **Linux** through ALSA (`libasound.so.2`, which every desktop has; with
> PipeWire or PulseAudio, ALSA's "default" device goes to them). On the interpreter, JS and wasm a
> program that imports it is refused (E0913). The x86 target's own backends play too (no C compiler):
> Windows and Linux, 32- and 64-bit, `playAsync` included. macOS is next.

**On this page**: [`play`](#playbackplaybuffer) · [`playAsync`](#playbackplayasyncbuffer) ·
[`stream`](#playbackstreamsamplerate-channels-fill) · [`start`](#playbackstartbuffer-volume-loop-offset) · [`setMasterVolume`](#playbacksetmastervolumelevel) · [`PlaybackError`](#playbackerror) ·
[Linux](#linux)

```text
import * as audio from internal.audio
import * as playback from internal.playback
import { Wave } from internal.audio

const beep = audio.tone(Wave.Sine, 880.0, 0.3, 44100, 0.3).fadeOut(0.05)
playback.play(beep)                     // returns when the beep has been heard
```

(Run it with `av run beep.av -t native`. Not run by the documentation tests: they may have no
sound device.)

### `playback.play(buffer)`

`play(buffer: AudioBuffer)`: plays the buffer, sent as 16-bit PCM at its own sample rate, and
returns when it has been played. An empty buffer plays nothing. The buffer is turned into PCM a
piece at a time (as `stream` does), so a long buffer needs no second copy of itself.

### `playback.playAsync(buffer)`

`playAsync(buffer: AudioBuffer): Task<void>`: starts playing in a task of its own and gives the
task at once; `wait()` on it waits for the end and throws what `play` would have thrown.

### `playback.stream(sampleRate, channels, fill)`

`stream(sampleRate: integer, channels: integer, fill: (integer) => number[])`: plays sound that
`fill` makes while it plays, and returns when it has been played. Each call `fill(frames)` gives
the next samples: at most `frames` frames of `channels` samples each, interleaved as in an
`AudioBuffer` (left, right, left, ...), from -1.0 to 1.0. An empty array ends the sound. `fill`
is asked for about 50 ms at a time, each time the system has room for more, so a long piece of
music, a synthesizer or a file decoded in parts never has to be in memory whole.

```text
import * as playback from internal.playback

// two seconds of a 440 Hz tone, made 50 ms at a time
let done = 0
const total = 2 * 44100
playback.stream(44100, 1, (frames: integer) => {
    const out: number[] = []
    for (const i of 0..min(frames, total - done)) {
        out.push(0.2 * Math.sin(2.0 * Math.PI * 440.0 * number(done + i) / 44100.0))
    }
    done += out.length
    return out
})
```

A stream plays in the task that calls `stream`; to play one in the background, make `fill`
inside a task of its own: `spawn { playback.stream(44100, 1, make_music()) }` (a function cannot
be sent to another task). On Windows three `waveOut` buffers take turns (one plays while the
next is made); on Linux `snd_pcm_writei` waits until ALSA has room. A sample rate the device
does not have is converted by the system (Windows' mapper, ALSA's resampler).

### `playback.start(buffer, volume?, loop?, offset?)`

`start(buffer: AudioBuffer, volume: number = 1.0, loop: boolean = false, offset: number = 0.0): Sound`: starts the
buffer mixed with every other sound started this way and returns at once with a
[`Sound`](internal-audio.md#audiomixer-and-audiosound): `stop()` ends it (a looping one too),
`setVolume(level)` changes its volume while it plays, `setLoop(on)` turns the repeating on or off, `isPlaying()`,
`seconds()` (where it is: the task answers the question asked by the previous call, so it is
about one piece old and ahead of what the device has played by its own buffer). `offset` seconds
into the buffer is where it begins. Volumes are linear, 0.0 to
1.0, and changes are ramped over about 5 ms (no click). The sounds are mixed at 48000 Hz stereo
by a task that opens the device when the first sound starts and closes it when none is left; the
program must keep running while they play (the task ends with the program). If the device cannot
be opened the task ends and the next `start` throws the `PlaybackError`.
The mixer lives in that task alone (tasks share only channels): `start`, `setMasterVolume` and the
`Sound`'s `stop()` / `setVolume()` send it messages that it takes before each piece of about 50 ms,
so they work from any task, and `isPlaying()` learns from the task when the sound is over.

```text
const music = playback.start(song, 0.6, true)
const shot = playback.start(bang)
playback.setMasterVolume(0.5)
shot.stop()
music.setVolume(0.2)
```

### `playback.setMasterVolume(level)`

`setMasterVolume(level: number)`: the volume of everything started with `start`, 0.0 to 1.0, on
top of each sound's own. (`play`, `playAsync` and `stream` are not mixed and not affected.)

## `PlaybackError`

What `play` and `stream` throw when they cannot play: no sound device (`playback: there is no
sound output device`, on Linux with ALSA's reason: `(ALSA could not open "default": No such
file or directory)`), the device busy, a format the device refuses, a stream with no channels
or a sample rate of 0, or a system that is not supported yet (`playback: playing sound on macos
is not supported yet ...`).

## Linux

The program loads `libasound.so.2` when it first plays (it is not needed to build or to start
the program; without it `play` throws a `PlaybackError` that says so) and opens ALSA's
`default` device. The environment variable `AEVIUM_ALSA_DEVICE` names another one
(`hw:1,0`, `plughw:0`, or `null`, which takes the samples and plays nothing: for tests on
machines without a sound card). alsa-lib's own messages on the error output are left out; the
`PlaybackError` carries the reason.

## Limits

Not yet: choosing a device from the program, and a pause (the engine's `Audio` pauses by stopping the
sound and starting it again at `offset`). The program's own code waits in the task that plays: C calls that block hold only their
own task.

See also: [internal.audio](internal-audio.md),
[Low level: C libraries](low-level.md#c-libraries-extern-library-function).
