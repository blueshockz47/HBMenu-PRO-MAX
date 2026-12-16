# Prism audio

The original background cue **Prism Quiet** is a quiet instrumental loop
(16 measures, 92 BPM, 41.739 seconds). It is not a recorded or extracted
track. All melody, voicing, timing, click shapes and tone harmonics are
editable repository source. There are no samples, codecs, middleware or
nonstandard Python modules.

Generate the compact score and wave-table include:

    python3 switch2/audio/generate_prism_score.py

This uses the Switch 2 build's audout service with three page-aligned
4 KiB buffers, fixed 48 kHz stereo output, six bounded synthesis voices,
one short click voice, and no wait or background worker in the menu.
The score generator asserts that the simultaneous note cap is not
exceeded. Clocked integer synthesis and a release at the loop edge
avoid a hard splice. Music and clicks are independently enabled and
scaled; both are off by default. Menu code suspends the stream during
transfer activity. Disabling both, suspending or leaving the menu
closes and resets the device. An unsupported or failed device stays
silent and is not retried until the feature is disabled/suspended.

    bash tests/prism_audio/run.sh /tmp/hbmenu-prism-loop.pcm

The test uses the real mixer and a small audout interface fake. It
compares deterministic score regeneration, zero default/mute output,
closed-on-suspend behavior, bounded buffer release/refill, unsupported
output fallback, click cutoff and queue integrity. The optional PCM
output is signed 16-bit stereo at 48 kHz. At a 35% test volume the host
loop measured −40.77 dBFS RMS with a peak of 1,260/32,768 and no clipping.
On-device audout and latency still require a physical Switch 2 test.
