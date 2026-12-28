# HearKey-1

<div class="badges" role="navigation" aria-label="Support">
  <a href="https://github.com/sponsors/kitao"><img src="https://img.shields.io/github/sponsors/kitao?label=Sponsor%20on%20GitHub&amp;logo=github%20sponsors&amp;style=social" alt="GitHub Sponsors" height="20" loading="lazy" decoding="async"></a>
  <a href="https://www.patreon.com/tkitao"><img src="https://img.shields.io/badge/Support%20on%20Patreon-000000?style=social&amp;logo=patreon" alt="Patreon" height="20" loading="lazy" decoding="async"></a>
  <a href="https://ko-fi.com/H2H27VDKD"><img src="https://ko-fi.com/img/githubbutton_sm.svg" alt="Support me on Ko-fi" height="20" loading="lazy" decoding="async"></a>
</div>

HearKey-1 is an ear training app for the M-VAVE FM-1 synthesizer. Learn to play by ear, from a single note to melodies and chords.

[Website](https://kitao.dev/hearkey-1/) · [How to play](curriculum/guide.md)

## Install on the FM-1

[Download HearKey-1 with the FM-1 SDK](https://kitao.dev/hearkey-1/source.zip) for 64-bit Windows. This version replaces the FM-1 firmware and has not been tested on hardware.

1. Back up projects, sounds and samples separately in the [M-VAVE Workbench](https://open.m-vave.com/fm1-workbench). Keep a way to restore your current firmware.
2. Install [JieLi 2.5.3](https://github.com/m-vave/fm1_open/blob/4c7496daac04a95ff10d1afdcc8f9ead2dbabc41/README.md#build), unzip HearKey-1 and run **Build-Installer.cmd** to create **HearKey-1.html**.
3. Open that file in Chrome or Edge. Connect the FM-1 by USB, select **Device update** → **Connect device** and allow MIDI access.
4. Verify the device and backup, then select **Start update**. Keep power and USB connected through the sample check. Stop if asked to force flash.

**Recovery.** Under **Recovery & force update**, **Restore original V15** resets sounds and may erase projects and samples.

## Try it in your browser

[Open the Web version](https://kitao.dev/hearkey-1/app/) and press **PLAY**. You can try all 465 lessons without connecting an FM-1.

[![The FM-1 keyboard and display during Lesson 68](curriculum/panel.png)](https://kitao.dev/hearkey-1/app/)

[License](LICENSE.md) · [Third-party notices](THIRD_PARTY.md)
