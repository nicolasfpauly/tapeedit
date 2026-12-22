# Tape Edit · Clip Library

Save clips from the original OP-1 tape, audition them and edit a working copy before dropping them onto a track.

**0.7.0 beta** · Hundekraft 3.4 beta 22 · Original OP-1 only

[Download tapeedit.knl](https://github.com/nicolasfpauly/tapeedit/raw/refs/heads/main/tapeedit.knl)

Back up your tape and clips. Replace the existing tapeedit plugin in Qennel. The plugin manifest identifies this build as 1.7.0. No firmware flash is needed on the target firmware.

![Editor simulation before and after adjusting the selection](simulation.png)

The preview uses synthetic peaks and substitute fonts. Turning either range encoder fits the selection to the view. At maximum manual zoom, the display follows the active endpoint. The miniature shows the selection within the whole clip.

## Browser
- Tape long press on stopped tape saves the clip under the playhead; Shift + Tape opens library.
- Blue turn source; Green turn selection. Blue push cycles **none, duration, size** (decimal KB/MB). White push resets selection. Green push rename; Shift + green duplicates.
- Red short press exits; red held ~2 seconds deletes the currently highlighted saved clip. Native save-clock popup with DELETING and early-release cancellation. Shift + red retains the explicit confirmation alternative. Rename has no footer.
- Lift copies; Drop pastes on current track at playhead. Scissors opens the selected library file, even when tape is empty or the playhead is in a gap.
- Proportional scrollbar for more than six clips, adapted from HK sbrowse. Source column moved 16 pixels left. Figma ear rasterized with antialiasing at 320, 376 and 400 panel widths; native browser text with dedicated bitmap size and unit fields.
- Only CLIPS is functional; other sources remain placeholders.

## Editor
Blue push cycles Edit → Level → Fade → Repeat → Edit. The Shift key reveals the page's action labels; hold Shift while pressing T1–T4 to use the corresponding tool. Blue/green turn the range start/end (Shift fine, except Shift+blue controls fade length on Fade); white zooms (Shift moves selection); red scrubs, or sets gain/repeat count on parameter pages. Play/Stop and red push control audition; left/right snap to detected peaks. Scissors exits a library edit and returns to the browser.

| Page | Shift+T1 | Shift+T2 | Shift+T3 | Shift+T4 |
|---|---|---|---|---|
| Edit | Trim | Cut | Zero | Reverse |
| Level | Apply gain | Normalize | Invert toggle | DC removal |
| Fade | Apply fade | Shape | Curve | Reset length |
| Repeat | Apply repeat | Reset count | — | Save copy |

For library clips: Scissors creates a private working copy in /yaffs2/user/cliplib/edit-work.raw. Editing never uses the four physical tape tracks; S2 or Repeat's Shift+T4 saves the selected range (or full clip) as a new clip using the existing naming workflow. The original is preserved. Exiting discards unsaved working changes. Undo on tape and editor lift/drop/preset are not applied in this scratch context. Cut gaps are rendered as silence in the saved file. Repeat overwrites the following area within the clip, as in the original editor; it does not extend the clip. Tape editor retains original Tape+Scissors entry.

Native font timecodes, positive peak contour from positive maxima per 256 samples with circular endpoints, Shift labels at y=121 and parameter at y=94. This is an adapted HK waveform UI, not the proprietary stock sample-editor renderer itself. Native font alignment, hardware refresh and OLED appearance still require checking. The popup uses HK's exported save-clock functions; timer assumes the same 400MHz cycle scale as the existing tape editor.

## Build and test

Use the Hundekraft 3.4 beta 22 source snapshot and Blackfin toolchain. Set HK to the root of a fresh snapshot. Run from this repository.

```sh
gcc -Itests/host -I"$HK/ext/kennel/synth_sdk/plugins/tapeedit" -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections src/direct_browser_test.c -o test-browser
./test-browser
mkdir -p "$HK/ext/kennel/synth_sdk/plugins/tapeedit"
cp -R src/. "$HK/ext/kennel/synth_sdk/plugins/tapeedit/"
(cd "$HK/ext/kennel" && python3 tools/kennel/pack.py synth_sdk/plugins/tapeedit -o tapeedit.knl --toolchain "$KENNEL_TOOLCHAIN")
sha256sum -c SHA256SUMS
```

Host tests use mocked device services. Hardware verification of this beta is pending.

## Credits and licence

Based on Tape Edit by pcppcp (op1r) and Hundekraft. Clip Library, UI and artwork by nfpafk. GPL-3.0-or-later with the additional permission in [NOTICE](NOTICE). See [LICENSE](LICENSE).
