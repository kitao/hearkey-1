# HearKey-1

<div class="badges" role="navigation" aria-label="Support">
  <a href="https://github.com/sponsors/kitao"><img src="https://img.shields.io/github/sponsors/kitao?label=Sponsor%20on%20GitHub&amp;logo=github%20sponsors&amp;style=social" alt="GitHub Sponsors" height="20" loading="lazy" decoding="async"></a>
  <a href="https://www.patreon.com/tkitao"><img src="https://img.shields.io/badge/Support%20on%20Patreon-000000?style=social&amp;logo=patreon" alt="Patreon" height="20" loading="lazy" decoding="async"></a>
  <a href="https://ko-fi.com/H2H27VDKD"><img src="https://ko-fi.com/img/githubbutton_sm.svg" alt="Support me on Ko-fi" height="20" loading="lazy" decoding="async"></a>
</div>

HearKey-1 is an ear training app for the M-VAVE FM-1 synthesizer. Start by finding one note on the keyboard and learn to play melodies and chords by ear.

[Website](https://kitao.dev/hearkey-1/) · [How to play](curriculum/guide.md)

## Install on the FM-1

HearKey-1 replaces the firmware on your FM-1. This version has not been tested on hardware. There is no prebuilt installer yet.

1. Back up your projects, sounds and samples separately in the [M-VAVE Workbench](https://open.m-vave.com/fm1-workbench). Keep a copy of your current firmware or its recovery tool.
2. On 64-bit Windows, install [JieLi 2.5.3](https://github.com/m-vave/fm1_open/blob/4c7496daac04a95ff10d1afdcc8f9ead2dbabc41/README.md#build). Download and extract [HearKey-1 with the FM-1 SDK](https://kitao.dev/hearkey-1/source.zip). Open the extracted folder and double-click **Build-Installer.cmd**. The first build downloads the WASI SDK.
3. After a successful build, open **HearKey-1.html** in desktop Chrome or Edge. Connect only the FM-1 with a USB data cable. Select **Device update** → **Connect device** and allow MIDI access.
4. Check the device name and confirm your backup. Choose **Start update** and keep the FM-1 powered and connected until the update and sample check finish. If asked to force flash, stop and check compatibility first.

**Recovery.** The Workbench offers **Recovery & force update** → **Restore original V15**. This restores factory sounds and can erase projects and samples. It does not restore your backups.

## Try it in your browser

[Open the Web version](https://kitao.dev/hearkey-1/app/) and press **PLAY**. You can try all 465 lessons without connecting an FM-1.

[![The FM-1 keyboard and display during Lesson 68](curriculum/panel.png)](https://kitao.dev/hearkey-1/app/)

[Building and testing](curriculum/build.md) · [License](LICENSE.md) · [Third-party notices](THIRD_PARTY.md)
