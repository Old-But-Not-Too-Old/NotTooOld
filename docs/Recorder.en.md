# RECORDER — User Guide

**Module: Recorder** · 10 HP · VCV Rack 2 · also available for the 4ms MetaModule ([appendix](#appendix-4ms-metamodule)) · stereo

<p align="center"><img src="img/Recorder_panel.png" alt="Recorder panel in VCV Rack" width="180"></p>

Recorder is a stereo WAV recorder.
It records IN L / IN R into a WAV file named with the date and time, then plays back the last
recording or any WAV file chosen with LOAD.

## Controls

| Element | Role |
|---|---|
| **Display** | State (READY / REC / SAVING... / PLAY), duration, file name, format, limiter gain reduction, L/R meter in dBFS |
| **GAIN** | Recording and THRU gain, −12 to +12 dB (at 0 dB, a 5 V peak signal is recorded at −3 dBFS) |
| **CLIP** | Lights up if the signal goes above 0 dBFS before the limiter: turn GAIN down |
| **LIMIT** | Up = limiter on (ceiling −0.3 dBFS, 1.5 ms look-ahead, no clipping). Down = hard clipping at 0 dBFS |
| **REC** | Starts recording, or stops it and closes the file. Blinks while saving |
| **PLAY** | Starts playback of the last recorded or loaded file, or stops it (5 ms fade). Stops by itself at the end of the file |
| **LOAD** | Opens the file browser to choose a WAV file. Playback starts as soon as the file is chosen |
| **REC TRIG / PLAY TRIG** | A trigger does the same as pressing the matching button |
| **IN L / IN R** | Recorded inputs. IN L alone also feeds the right side (mono to stereo) |
| **OUT L / OUT R** | During playback: the file, at its recording level (a file recorded at 5 V comes back out at 5 V). Otherwise (idle or while recording): THRU / monitoring, the input × GAIN. Switching between the two uses a 5 ms fade |

You can record and play at the same time (for example, play back one take while recording another).

## Levels

The file is written at a normal computer level, not at modular level:
5 V peak gives −3 dBFS. The meter is scaled from −48 to 0 dBFS. It is green, then yellow
above −12 dBFS and red above −3 dBFS. A peak marker stays on screen for 1.5 s.
With the limiter, aim for peaks around −6 to −3 dBFS. "LIM −x dB" shows the current gain
reduction: a few dB on the peaks is normal; much more, and you should turn GAIN down.

## Files

- **Name**: `YYYY-MM-DD_HH-MM-SS.wav`, at the time the recording started.
- **Default folder**: `<Rack user folder>/NotTooOld/Recordings` ("Open recording folder" menu item).
  The menu lets you choose another folder. This choice is saved in the patch.
- **Written format**: stereo PCM WAV, 24-bit (default) or 16-bit with dither, at the engine
  sample rate.
- **Formats read**: 8, 16, 24 or 32-bit PCM WAV, or 32/64-bit float, mono or stereo, at any
  sample rate (linear resampling). Beyond 2 channels, only the first 2 are read.

## Maximum length

**Max recording length** menu: 10 min, 30 min, 1 h (default), 2 h or unlimited.
Recording stops by itself at the chosen length.

At 24-bit / 48 kHz, a recording takes about 1 GB per hour (16-bit: 0.66 GB/h).
To stay readable by all software, a file does not exceed ~2 GB, i.e. about
2 h at 24-bit / 48 kHz. In unlimited mode, recording continues into a new file:
`…_part2.wav`, `…_part3.wav`, etc. The only limit is then the free space on the disk.

## Reliability

- **No dropouts if the disk slows down**: the audio never accesses the disk directly. The
  samples go through a ~10 s buffer, flushed in the background. If the disk is too slow for
  more than 10 s, some samples are lost and the display shows "DISK TOO SLOW".
- **Write refused**: a block whose write fails is retried ("DISK BUSY, RETRYING"), then the file
  is reopened after 1 s. The recording is only abandoned ("WRITE ERROR", with the error code)
  after 10 s of continuous failures.
- **Sudden stop**: the file header is updated every 5 s. After a crash or a power cut, the file
  stays readable and only the last few seconds are lost.
- **Closing the patch or deleting the module** while recording closes the file cleanly.
  Muting the patch, however, suspends writing: stop the recording before muting.
- **Changing the sample rate** while recording stops it: the file keeps its original sample rate.
- **Playback**: playback reads ~5 s ahead. A disk that is too slow causes a gap in the sound and the message "DISK TOO SLOW".

## Messages

| Message | Meaning |
|---|---|
| SAVED | File closed and saved |
| NO CARD / FOLDER | The folder cannot be created (missing or write-protected disk) |
| DISK BUSY, RETRYING | A write failed; it is retried, with no loss as long as this lasts less than ~10 s |
| CANNOT CREATE FILE / WRITE ERROR | Persistent write failure (disk full or removed); the error code is shown in the notification |
| DISK TOO SLOW | Disk too slow: samples lost while recording, or a gap in the sound during playback |
| NO FILE TO PLAY | Nothing has been recorded or loaded yet |
| CANNOT OPEN FILE / WAV NOT SUPPORTED | File not found, or format not supported (MP3, FLAC, AIFF…) |
| NEW FILE (2 GB) | Switching to the next file (`_partN`) |

---

## Appendix: 4ms MetaModule

The panel, controls and levels are the same as in VCV Rack. The differences concern the files, the SD card and the display.

### Files

- **Name**: `REC_001.wav`, `REC_002.wav`, etc. The MetaModule clock is not set, so the date is
  unusable: files show up on a computer dated 01/01/2000. The number follows the
  highest `REC_nnn` in the folder; after `REC_999` come `REC_1000`, etc.
- **Default folder**: the root of the SD card (`sdc:/`), or of the USB drive (`usb:/`) if there is no
  card. The "SAVED" notification shows the full path of the file.
- **Sample rate**: the engine's, usually 48 kHz.

### SD card

- The ~10 s buffer absorbs the slowdowns of the SD card.
- The card is shared with the firmware, so a write can occasionally fail. This is what the
  "DISK BUSY, RETRYING" message is for; it is harmless as long as it lasts less than ~10 s.
- **Card removed or device switched off while recording**: the file stays readable, only the last
  few seconds are lost (the header is updated every 5 s).
- "NO CARD / FOLDER" means there is no card or USB drive, or the card is write-protected.
- Messages also appear as a notification at the top of the screen.

### Full-screen display (Display)

On the MetaModule, the module's display is small in the panel view. To record
comfortably, open the module's display in the MetaModule **Display** view: it then fills
the whole screen and is easy to read from a distance. It shows, live:

- the state and duration: `● REC 02:47` in red while recording, `PLAY 00:12/03:05` in green
  during playback, `SAVING...` while the file is being closed, `READY` when idle;
- the name of the file being recorded, or of the file PLAY will play;
- the format (`24-bit 48.0k`) and, in yellow, the limiter gain reduction (`LIM -1.8`);
- the L/R meter: green up to −12 dBFS, yellow up to −3 dBFS, red above; the white line is the
  peak of the last 1.5 seconds;
- messages: `SAVED`, `DISK BUSY, RETRYING` (harmless), `WRITE ERROR`, etc.

![Recorder display during a recording](img/Recorder_display_rec.png)

*Illustration: the display redrawn from the module's code, with the MetaModule's text sizes.
On the device, the font and anti-aliasing differ slightly.*

This is the most convenient way to set GAIN before a take: aim for peaks in the yellow zone,
without `LIM` showing more than a few dB.
