# Tape Edit · Clip Library & Loop Tools

**1.9.7 beta** for the original OP-1 running Hundekraft 3.4 beta 22.

[Download tapeedit.knl](https://github.com/nicolasfpauly/tapeedit/raw/refs/heads/main/tapeedit.knl) · [Checksums](SHA256SUMS) · [Host tests](test.log)

Back up your tape, clips and current plugin. Replace the existing tapeedit plugin in Qennel. Keep only one copy installed. No firmware flash is needed on the target firmware.

![Clip Editor with the speed readout visible, then with Shift held to adjust fades. Simulated display.](simulation.png)

## First loop

1. Stop the tape over a clip and hold Tape to save it. Open Clip Library with Shift + Tape.
2. Turn blue to choose Clips, Library, Sampler or Drum. Turn green to select an entry. Press green to open a folder. Duration appears by default. Press blue to cycle through size, name only and duration.
3. Press Scissors to open the selected audio in Loop Tools. Press Play to audition it. Use the arrow keys to shuttle. Release to coast, or use Shift + arrow to jump four beats.
4. Hold Shift and press green to save a copy. Tape or Scissors exits without saving. The separate Tape + Scissors track editor can write to tape.

## Loop Tools

| Encoder | Turn | Shift + turn | Press |
| --- | --- | --- | --- |
| Blue | Scrub | Set IN | Hold and turn to zoom |
| Green | Slide the selection | Fade in | Shift + press saves a copy |
| White | Speed | Fade out, anticlockwise to lengthen | Toggle varispeed and stretch. Shift + press resets the editor |
| Red | Gain | Set OUT | Toggle metronome |

Slide snaps to transients and the beat grid. Fast turns coast briefly. Keys 1 and 2 mark IN and OUT at the playhead, 3 toggles looping and 5 reverses playback. Stop slows the preview over 250 ms. Press Stop again for an immediate stop.

The rounded waveform keeps a four-pixel step as you zoom. At maximum zoom the editor draws signed samples when the audio is buffered. Turning white shows the speed for 750 ms after the last detent, followed by a 150 ms fade.

## DISK import · experimental

Keep fxpresets active. Copy a short test file to `/library/Drums/` at the root of DISK and eject safely. **Avoid `/synth/library/`** because the native importer treats those files as synth patches. Keep originals on your computer. The DISK inbox is temporary. Open Library to see imported files.

The importer accepts integer PCM WAV and AIFF, mono or stereo, 16, 24 or 32 bit at 8–96 kHz. It converts to 44.1 kHz mono, with a 90-second limit and up to eight folder levels. If the OP-1 reboots on ejection, the plugin may miss the import. This build does not replace the boot-time importer.

## Build and test

Use a fresh Hundekraft 3.4 beta 22 SDK snapshot (25d648e6860961bf67ede6df10535a2f87edac5c) and the Blackfin GCC 13.3 toolchain. From the repository root on macOS with Clang and Python 3, set HK and KENNEL_TOOLCHAIN to absolute paths and run the following.

```sh
shasum -a 256 -c SHA256SUMS
ln -s "$HK" sdk
mkdir -p hk outputs
ln -s "$KENNEL_TOOLCHAIN" hk/tc
ln -s sdk/ext/kennel/synth_sdk S
mkdir -p S/plugins/tapeedit
cp -R src/. S/plugins/tapeedit/
bash test.sh
bash build.sh
python3 verify.py
```

The generated display assets are included. The host suite uses simulated device services and checks rendering, gestures, audio and FAT import. The SDK loaders check relocation at two addresses. Boot timing, real-time DSP load and file transfers still need hardware testing.

## Credits and licence

Based on Tape Edit by pcppcp (op1r) and Hundekraft. Clip Library, UI and artwork by nfpafk. GPL-3.0-or-later with the additional permission in [NOTICE](NOTICE). See [LICENSE](LICENSE).

