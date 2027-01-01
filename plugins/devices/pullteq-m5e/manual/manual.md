# ASP Pullteq M-5E User Manual

![ASP Pullteq M-5E](images/plugin.png)

ASP Pullteq M-5E is a free equalizer plugin by ClouDSP. It is a model of a classic passive tube
midrange equalizer: a boost for the low mids, a cut you can place almost anywhere in the midrange, a
boost for the high mids, and a tube stage that adds warmth when you push it.

**Inspired by the Pultec MEQ-5.**

This manual explains every control, gives you some starting points, and answers common questions.
You do not need to know the original hardware to use it.

## Contents

1. [What it is](#1-what-it-is)
2. [Installing](#2-installing)
3. [Quick start](#3-quick-start)
4. [The front panel](#4-the-front-panel)
5. [The special trick: peaks and dip together](#5-the-special-trick-peaks-and-dip-together)
6. [The top bar](#6-the-top-bar)
7. [Presets](#7-presets)
8. [Mouse and keyboard](#8-mouse-and-keyboard)
9. [Starting points](#9-starting-points)
10. [How it measures](#10-how-it-measures)
11. [Troubleshooting and questions](#11-troubleshooting-and-questions)
12. [Licence and independence](#12-licence-and-independence)

---

## 1. What it is

An *equalizer* (EQ) makes some parts of a sound louder and other parts quieter. ASP Pullteq M-5E
does this in the *midrange*, from about 200 Hz to 7 kHz. That is where voices, guitars, snares and
pianos have their body, their words and their bite. It is also where the parts of a mix fight for
space.

It has three sections:

- **Low Peak** boosts the low mids: body, weight and warmth.
- **Dip** cuts: boxy, muddy, nasal or hard tones.
- **High Peak** boosts the high mids: presence, clarity and attack.

Most curves are wide and gentle, so it is made for shaping a sound, not for surgical fixes. The
highest settings, at 4 to 7 kHz, are narrower and more focused.

### The original unit and how it is used

The unit that inspired this plugin is a passive midrange equalizer. "Passive" means that the EQ part
is made of coils, capacitors and resistors, and a tube amplifier makes up the lost level afterwards.
Engineers use it on vocals, guitars, snares, bass, keys, horns and strings, mostly in three ways:

- **Cut the box, then add presence.** A dip in the low mids and a high peak make a voice or a guitar
  clear without making it thin.
- **Move a part forward.** One boost in the right place helps an instrument to be heard in a busy
  mix, often without turning it up.
- **Shape body and box together.** A low peak and a dip side by side keep the weight and remove the
  cardboard sound.

It is often used next to an equalizer for the lows and the highs, because it does nothing useful
below about 100 Hz, and nothing for the "air" at the very top.

ASP Pullteq M-5E is our own software model of this kind of unit. It is not made by, or approved by,
any hardware maker.

What you get:

- Two midrange boosts and one midrange cut, which you can use **all at the same time**.
- 5 frequencies for each boost and 11 for the cut.
- A tube stage that adds gentle warmth, more when you drive it harder.
- Input and output trims, a dry/wet Mix, A/B compare and factory presets.
- Optional oversampling (up to 4x), with separate settings for playback and for rendering.

### Our extra features (the top bar)

The strip above the panel holds tools the original did not have. Each is explained in
[The top bar](#6-the-top-bar).

| Feature | In one line |
|---|---|
| **Presets** | 46 factory settings sorted by use, plus a flat Default and your own. Load, save and browse them. |
| **A / B** | Two slots, to compare two settings at once. |
| **In and Out trims** | Set the level into and out of the plugin, -24 to +24 dB each. In also sets how hard the tube stage is driven. |
| **Link** | Moves In and Out in opposite directions, so the loudness stays about the same. |
| **Mix** | Blends the clean and processed sound, 0 to 100 %. |
| **Power (bypass)** | Switches the plugin off and on without clicks. |
| **Oversampling** | Runs the plugin at 2x or 4x for cleaner highs, at the cost of CPU. |
| **Menu** | Window size, graphics options, preset folder, help and About. |

Formats: VST3 and CLAP, for Windows, macOS and Linux. The plugin works on mono and stereo tracks.

---

## 2. Installing

Download the plugin from [Gumroad](https://cloudsp.gumroad.com/l/asp-pullteq-m5e). It is free: enter 0,
or pay what you like. Then copy the plugin file into your plugin folder:

| System | VST3 folder | CLAP folder |
|---|---|---|
| Windows | `C:\Program Files\Common Files\VST3` | `C:\Program Files\Common Files\CLAP` |
| macOS | `~/Library/Audio/Plug-Ins/VST3` | `~/Library/Audio/Plug-Ins/CLAP` |
| Linux | `~/.vst3` | `~/.clap` |

The files are called `ASP Pullteq M-5E.vst3` and `ASP Pullteq M-5E.clap`. Start your DAW and let it
scan for new plugins. The plugin is listed under **ClouDSP**, usually in the effects or filter
group.

On Windows, the folders are inside `Program Files`, so copying into them needs administrator
rights.

### macOS: first start

The Mac builds are signed, but not yet with a paid Apple developer certificate, so macOS marks a
downloaded copy as "from an unidentified developer". After copying the plugin into your plugin
folder, clear that mark once in Terminal:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ASP Pullteq M-5E.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/"ASP Pullteq M-5E.clap"
```

A plugin you build yourself on your own Mac does not need this.

### Files the plugin makes

| What | Where |
|---|---|
| Your presets | `Documents/ClouDSP/ASP Pullteq M-5E/Presets` |
| Settings shared by all ClouDSP plugins | Windows: `%APPDATA%\ClouDSP\settings.json`<br>macOS: `~/Library/Application Support/ClouDSP/settings.json`<br>Linux: `~/.config/ClouDSP/settings.json` |

### Uninstalling

1. Close your DAW.
2. Delete the plugin files from the folders above.
3. If you also want to remove your presets and settings, delete the `ClouDSP` folders in
   Documents and in the settings location above. Copy your presets somewhere safe first.

---

## 3. Quick start

1. Put **ASP Pullteq M-5E** on a track or bus.
2. Pick a factory preset from the preset bar at the top (see [Presets](#7-presets)), or start from
   the flat **Default**.
3. To clean up a boxy or muddy sound: choose a **Dip** frequency, then turn up the dip amount. Try
   300, 500 and 700 Hz, and keep the one that helps most.
4. For more presence: choose a **High Peak** frequency, then turn up its amount.
5. For more body: choose a **Low Peak** frequency, then turn up its amount.
6. Click the power icon in the top bar to hear the track without the plugin, and again to bring it
   back.
7. If the plugin made the track louder, turn the **Out** trim down until the level matches. If it
   made it quieter, turn **Out** up. Louder almost always sounds "better", so compare at equal
   loudness.
8. Save your sound with **Save…** in the preset menu.

---

## 4. The front panel

![The front panel, numbered](images/overview-numbered.png)

| # | Control | Name in your DAW | What it does | Range |
|---|---|---|---|---|
| 1 | **Low Peak frequency** | Low Peak Freq | Chooses where the low boost works. | 200, 300, 500, 700 Hz, 1 kHz |
| 2 | **Low Peak amount** | Low Peak Boost | Raises the low mids around that frequency. | 0 to 10 |
| 3 | **Dip frequency** | Dip Freq | Chooses where the cut works. | 200, 300, 500, 700 Hz, 1, 1.5, 2, 3, 4, 5, 7 kHz |
| 4 | **Dip amount** | Dip Atten | Lowers the sound around that frequency ("atten" means attenuate, cut). | 0 to 10 |
| 5 | **High Peak frequency** | High Peak Freq | Chooses where the high boost works. | 1.5, 2, 3, 4, 5 kHz |
| 6 | **High Peak amount** | High Peak Boost | Raises the high mids around that frequency. | 0 to 10 |
| 7 | **In/Out switch** | EQ In | IN (up): the EQ is working. OUT (down): the EQ is flat, but the sound still passes through the tube stage. | IN, OUT |
| 8 | **Power switch** | Bypass | ON: the plugin is working. OFF: the plugin is bypassed. | ON, OFF |
| 9 | **Power lamp** | | Lit while the plugin is on. Click it to switch power on or off. | |

**Reading the panel.**

- The word **PEAK** is printed twice. The left one is the Low Peak, the right one is the High Peak.
  **DIP** is between them.
- The frequencies are printed without units. Numbers from **200 to 1000 are Hz**. Numbers from
  **1 to 7 are kHz**, so 1.5 means 1.5 kHz (1500 Hz). The Dip scale has both: 200, 300, 500 and 700
  are Hz, and 1 to 7 are kHz.

**Reading the dials.** The 0 to 10 scales are dial positions, as on the hardware, not decibels. 0 is
off and 10 is the most. The table shows about how much you get when you use one section alone:

| Section | Setting | Change |
|---|---|---|
| Low Peak | 200 Hz at 3 | about +2.4 dB |
| Low Peak | 700 Hz at 6 | about +5.3 dB |
| Dip | 3 kHz at 3.1 | about -3.0 dB |
| Dip | 700 Hz at 4 | about -4.9 dB |
| High Peak | 2 kHz at 3 | about +2.3 dB |
| High Peak | 3 kHz at 5 | about +3.9 dB |

The Dip works faster than the peaks: at 4 it already changes more than the High Peak does at 5. For
a small cut, stay at about 2 to 3.

**Seeing a value.** Hover the mouse over any control to see its exact value, with its unit.

**Built-in starting values:** Low Peak 500 Hz, Dip 1.5 kHz, High Peak 3 kHz, all three amounts at 0,
and the In/Out switch on IN. With these settings no section boosts or cuts. A very small fixed
colour remains; see [Troubleshooting and questions](#11-troubleshooting-and-questions).

**No bandwidth knob.** You cannot make the curves narrower or wider with a knob. The width depends
on the frequency you choose. Low settings are broad and also move the sound around them. High
settings are narrower: the High Peak at 5 kHz is the most focused of all.

### Low Peak

![Low Peak](images/section-low-peak.png)

Choose the frequency first, then turn up the amount.

- **200 and 300 Hz**: body and warmth. Good for a thin voice, snare or guitar. Too much sounds
  muddy.
- **500 and 700 Hz**: the thick middle of a sound. Helps a bass to be heard on small speakers. Too
  much sounds boxy.
- **1 kHz**: pushes notes forward, for example on a bass.

### Dip

![Dip](images/section-dip.png)

The Dip only cuts. It is often the best place to begin: take away what is in the way, and you need
less boost.

- **200 and 300 Hz**: boom and mud, for example on a voice recorded very close to the microphone.
- **500 and 700 Hz**: the boxy, cardboard sound of snares, toms and guitars.
- **1 and 1.5 kHz**: nasal, honking tones.
- **2 to 4 kHz**: hard, tiring tones. A cut here also moves a part back, to make room for a voice.
- **5 and 7 kHz**: a sharp edge, for example from a bright microphone.

### High Peak

![High Peak](images/section-high-peak.png)

- **1.5 and 2 kHz**: definition. The notes of a guitar or piano get easier to follow.
- **3 kHz**: bite and presence, so a part is heard in a busy mix.
- **4 and 5 kHz**: attack and clarity: the stick on a snare, the consonants of a voice, the nails on
  a guitar.

The High Peak ends at 5 kHz. For air and sparkle above that, use another equalizer after this one.

### Switch and power

![In/Out switch, Power switch and lamp](images/section-switch-and-power.png)

- The **In/Out switch** is on the far left of the panel. It belongs to all three sections, not only
  to the Low Peak.
- The **Power** switch and the lamp are on the right. They turn the whole plugin on and off. This is
  the same control as the power icon in the top bar and the bypass button of your DAW. Switching
  makes a short, smooth fade, so it does not click.

**In/Out switch or Power?** OUT flattens the EQ but keeps the tube stage, so you can hear what the EQ
curves do on their own. Power OFF bypasses the whole plugin.

---

## 5. The special trick: peaks and dip together

The three sections are not separate. They work on each other, and that is the most useful thing to
know about this equalizer.

Most of the curves are wide, so neighbours overlap. Two things happen:

- **The dip takes some of the peak away.** When you add a dip next to a peak, the peak gets smaller.
  You need to turn it up to get it back.
- **The dip also cleans the peak.** It cuts away the side of the peak that is next to it. What is
  left is narrower: body without the boxy part above it.

Two factory presets show it, with rounded numbers from our own measurements. "Alone" is what a section does
when the other two are at 0. "Together" is what the finished preset does (Out trim at 0):

| Preset | Setting | Alone | Together |
|---|---|---|---|
| **Fusion Lead Mids** | Low Peak 1 kHz at 6.8 | +6.3 dB | +2.9 dB |
| | Dip 500 Hz at 5 | -7.0 dB | -4.4 dB |
| | High Peak 4 kHz at 3.8 | +2.9 dB | +3.3 dB |
| **Big Guitar Mids** | Low Peak 500 Hz at 5.6 | +4.9 dB | +3.8 dB |
| | Dip 300 Hz at 2.5 | -2.1 dB | trims the low side of the peak |
| | High Peak 1.5 kHz at 3.1 | +2.4 dB | +3.1 dB |

A peak close to the dip gets smaller. Two peaks close to each other help each other a little. So do
not worry if a dial ends up near 6 or 7 when a dip is next to it. The dial number looks big, but the
change you hear is moderate.

Try it on a snare or a guitar:

1. Start from **Default**. Set the **Low Peak** to 200 Hz and turn its amount to about 4. The sound
   gets fuller, and probably a little boxy.
2. Set the **Dip** to 500 Hz. Slowly turn its amount up to about 4.5. The box goes away, but some of
   the body goes too.
3. Turn the **Low Peak** amount up to about 6. The body comes back, now cleaner than before.
4. For a guitar, add the **High Peak** at 1.5 kHz and turn it up until the notes are clear.
5. Match the loudness with the **Out** trim, then compare with the plugin off.

**Peak and dip on the same frequency.** You can also set a peak and the dip to the same number. They
partly cancel, and what is left is a boost with a character of its own. The peak has to be much
higher than the dip. In the preset **Snare Top Snap**, the High Peak is at 9.6 and the Dip at 3.7,
both on 5 kHz. The peak alone would add about 8.8 dB; with the dip, about 4.9 dB is left.

---

## 6. The top bar

The strip above the panel holds the tools the original hardware did not have.

![The top bar, numbered](images/top-bar-numbered.png)

| # | Control | What it does |
|---|---|---|
| 1 | **Previous / Next** | Loads the previous or next preset in the same folder. |
| 2 | **Preset name** | Shows the loaded preset. Click it to open the preset browser. |
| 3 | **A / B** | Two slots for comparing two settings. |
| 4 | **In** | Input trim, -24 to +24 dB. |
| 5 | **Link** | Links the In and Out trims. |
| 6 | **Out** | Output trim, -24 to +24 dB. |
| 7 | **Mix** | Blends the original (dry) and processed (wet) sound, 0 to 100%. |
| 8 | **Power** | Turns the plugin on and off (bypass). Lit means on. |
| 9 | **Oversampling** | Shows and sets the oversampling, for example "2x LP". |
| 10 | **Menu** | Settings, preset folder, help and information. |

### In, Out and Link

- **In** changes the level going into the equalizer. More input drives the tube stage harder,
  which adds warmth and, at high levels, audible distortion.
- **Out** changes the level of the processed sound. Use it to match loudness when you compare
  with the plugin off.
- **Link** (the chain icon): when it is lit, In and Out move in opposite directions. Turn In up by
  3 dB and Out goes down by 3 dB, so you can change the drive without changing the loudness much.
  When you switch Link on, Out jumps to the opposite of In.

Both trims start at 0 dB, and Link starts off. Changes are smoothed, so they do not click. In your
DAW the trims are called **Input Trim** and **Output Trim**.

### Mix

**Mix** blends the original sound with the processed sound. 100% (the start value) is fully
processed; 0% is the original sound only. Lower values are a quick way to make any setting more
subtle. The In and Out trims work on the processed sound only, before the Mix.

### Power

The power icon turns the whole plugin on (lit) or off. It is the same control as the Power switch
on the panel and the bypass button of your DAW. Your DAW shows it as **Active** or **Bypassed**.
Switching fades quickly (10 ms), so it does not
click.

### A/B compare

A/B lets you try a change and compare it with what you had.

1. Start on **A** with a sound you like.
2. Click **B** and change something. A keeps the settings you had.
3. Click **A** and **B** to switch between the two.

**Copy A to B** in the menu makes B the same as A again. The A/B slots are saved with your project.
They are not part of presets.

### Oversampling

Oversampling runs the plugin internally at a higher sample rate. This reduces aliasing (harsh,
false high tones that distortion can create), at the cost of more CPU. Oversampling matters most
when you drive the tube stage hard.

Click the oversampling button (9) to open its menu:

| Row | Choices | Starts at |
|---|---|---|
| **Real-time** (playback and recording) | 1x, 2x, 4x | 2x |
| Phase for real-time | Zero latency, Linear phase | Linear phase |
| **Offline** (render and export) | 1x, 2x, 4x | 4x |
| Phase for offline | Zero latency, Linear phase | Zero latency |

If you have saved your own defaults in any ClouDSP plugin, the plugin starts with those instead.

- **Real-time** is used while you play and record. Keep it low to save CPU.
- **Offline** is used when your DAW renders or exports. It can be higher, because nothing has to
  run live.
- **Zero latency** (shown as ZL) has the lowest delay, but changes the phase of the highest tones.
  At 2x and 4x a delay of a few samples remains. At 1x there is practically none.
- **Linear phase** (shown as LP) keeps the phase untouched, but adds a small delay: 85 samples at
  2x, which is about 1.8 ms at 48 kHz. Your DAW compensates for it.

The button shows the real-time setting, for example "1x ZL" or "2x LP". The bottom of the menu
always shows the real-time latency in samples and milliseconds, whatever mode your DAW is in. After
an export, it also shows how long the last offline render took and at which oversampling.

### The menu

Click the three-line icon (10) to open the menu.

| Item | What it does |
|---|---|
| **Settings > UI Scale** | Sets the window size: 75%, 85%, 100%, 150% or 200%. |
| **Settings > GPU Acceleration** | Draws the window with your graphics card (ticked) or in software (not ticked). Only shown when your system offers both. |
| **Settings > Animations** | When ticked, knobs and switches glide smoothly to new values, for example when a preset loads. Untick it to make them jump at once. |
| **Settings > Save Settings as Default…** | Saves the current oversampling, UI scale, GPU acceleration and animation settings for new instances of every ClouDSP plugin. It asks first. |
| **Copy A to B** | See [A/B compare](#ab-compare). |
| **Open Preset Folder** | Shows your preset folder in your file manager. |
| **Change Preset Folder…** | Chooses another folder for your presets. Your old presets stay where they are. |
| **Manual** | Opens this manual. |
| **Report a Problem…** | Opens a new issue page on GitHub with details about your system filled in, and copies the same details to the clipboard. You need a free GitHub account to send it. |
| **About** | Shows the version, build date, plugin format, system and DAW. **Check for Updates** (or a click on the version) asks GitHub whether a newer version exists and offers to open its release page, which links to the download on Gumroad. **GitHub** opens the plugin's page on GitHub, **Copy Info** copies the details, and **Licences & Credits** lists the open-source software inside the plugin. |
| **Support Development…** | Opens a page about supporting the project. |

**Privacy.** The plugin only goes online when you click **Check for Updates**, **Report a
Problem**, **GitHub**, **Support Development**, or a link in the About box. Nothing is sent when
the plugin loads, and nothing is checked in the background.

**Where the window settings are kept.** Oversampling, UI Scale, GPU Acceleration and Animations
are settings for your computer, not for a song. They are not saved in projects or presets. Each new
instance of the plugin starts with the settings saved by **Save Settings as Default** (or the
built-in ones), and a project you open later uses them too. To keep a change for the future, use
**Save Settings as Default**.

---

## 7. Presets

![The preset browser](images/preset-browser.png)

Click the preset name to open the preset browser. Folders open to the side when you point at them.
A tick marks the preset that is loaded. Point at a preset to read its notes, if it has any.

- When no preset is loaded, the bar shows **-init-**.
- A `*` and an underline after the name mean you have changed something since loading it.
- The arrows left of the name load the previous or next preset in the same folder.

At the bottom of the browser:

- **Initialize Preset** sets every control to its built-in starting value (all amounts at 0) and
  clears the preset name.
- **Save…** opens a form with a **Name**, optional **Notes** and a **Folder**. New presets go to
  the `User` folder unless you pick another. If the name already exists, you are asked before it
  is replaced.
- **Delete** deletes the loaded preset, after asking. The file goes to the Recycle Bin (Windows)
  or the Trash (macOS).

### Presets in your DAW's own menu

Some DAWs also list the factory presets in their own preset menu, above the plugin window. In FL
Studio this works with the VST3 version only, because FL Studio does not read presets from CLAP
plugins. If the menu is empty, load the VST3 version instead. The preset browser inside the plugin
works the same in both.

### What a preset holds

A preset holds the six equalizer controls, the In/Out switch, the In and Out trims, Link and Mix.
It does not hold Power, A/B, oversampling, or the window settings.

### The Default preset

A new instance of the plugin loads the preset called **Default** from the top of your preset
folder. The factory Default has every control at its built-in starting value, the same as
**Initialize Preset**.

To start every new instance your own way, save a preset named "Default" in the top folder (not in
a subfolder) and replace the old one. If there is no Default preset, the plugin starts with the
built-in values.

A project you saved earlier always restores its own settings. It never loads Default.

### Your preset folder

Presets are ordinary files ending in `.aspreset`, in `Documents/ClouDSP/ASP Pullteq M-5E/Presets`.
You can copy them to another computer, share them, and sort them into your own folders. The
browser lists up to 1000 presets, in folders up to 10 levels deep.

The factory presets are copied into this folder when the plugin first starts.

### Factory presets after an update

A new version of the plugin can bring new and improved factory presets. They arrive by themselves
the first time you open the new version:

- **New factory presets** are added to your folder.
- **Old factory presets you have not edited** are replaced by their new version.
- **Presets you edited or made yourself are never changed**, even if they have a factory name.
- A factory preset you **deleted, renamed or moved** comes back once after an update that changes
  the factory presets. You can delete it again.

To get deleted factory presets back without an update, move or rename `Default.aspreset` and open
the plugin again. Files that are already there are not overwritten.

### Factory presets

**Default** is a flat starting point. The other 46 presets are in six folders, grouped by what
they are for. Treat them as starting points and adjust to your material.

The tables show the frequency and the dial position (0 to 10) of each section. The Out trim of each
preset is set so that our test recordings stay about as loud as without the plugin. Your track is
different, so check the level.

**Vocals**: bring a voice forward, or give it an older colour.

| Preset | Low Peak | Dip | High Peak |
|---|---|---|---|
| Vocal Focus | 1 kHz at 6.4 | 200 Hz at 2.3 | 5 kHz at 4.6 |
| Vocal Mid Weight | 200 Hz at 1.2 | 5 kHz at 2.3 | 1.5 kHz at 3.6 |
| Vocal Up | 1 kHz at 2.3 | off | off |
| Vocal Older Mic | 500 Hz at 1 | off | 1.5 kHz at 1.1 |

**Guitar**: electric, lap steel and acoustic guitar, from thicker mids to less boom.

| Preset | Low Peak | Dip | High Peak |
|---|---|---|---|
| Big Guitar Mids | 500 Hz at 5.6 | 300 Hz at 2.5 | 1.5 kHz at 3.1 |
| Electric Thicken | 500 Hz at 4.1 | off | 2 kHz at 2.4 |
| Electric Focus | 200 Hz at 1.2 | 700 Hz at 0.4 | 5 kHz at 4.3 |
| Solo Guitar Cut | 300 Hz at 4.1 | 200 Hz at 1.7 | 5 kHz at 3.6 |
| Solo Guitar Push | 300 Hz at 6 | 300 Hz at 0.7 | 3 kHz at 2.2 |
| Fusion Lead Mids | 1 kHz at 6.8 | 500 Hz at 5 | 4 kHz at 3.8 |
| Clean Guitar Spike | 1 kHz at 8.7 | off | 4 kHz at 4.3 |
| Plucky Guitar Full | 1 kHz at 3.7 | off | 4 kHz at 6.3 |
| Plucky Guitar Lean | 1 kHz at 3.7 | 300 Hz at 2.9 | 4 kHz at 6.3 |
| Lap Steel Presence | 500 Hz at 3.1 | off | 3 kHz at 3.2 |
| Acoustic Focus | 500 Hz at 2.2 | 200 Hz at 2 | 5 kHz at 3.7 |
| Acoustic Boom Tamer | off | 200 Hz at 4 | off |
| Acoustic Body Tamer | 500 Hz at 1.6 | 200 Hz at 6.5 | 1.5 kHz at 4.2 |
| Acoustic Less Bulk | off | 700 Hz at 3.8 | 5 kHz at 3 |
| Big Acoustic Clear | 1 kHz at 3.1 | 200 Hz at 6.9 | 5 kHz at 5 |

**Bass**: notes you can follow, more growl, or a rounder tone.

| Preset | Low Peak | Dip | High Peak |
|---|---|---|---|
| Bass Focus | 300 Hz at 2.6 | 200 Hz at 1 | 3 kHz at 7.5 |
| Bass Mid Growl | 1 kHz at 6.7 | 300 Hz at 2.3 | off |
| Bass Up | 700 Hz at 2.3 | off | off |
| Soul Bass Round | 300 Hz at 5.1 | 3 kHz at 5.1 | off |
| Soul Bass Thick | 300 Hz at 6.7 | 3 kHz at 5.1 | off |
| Bass Bottom Up | 200 Hz at 3.4 | 2 kHz at 10 | off |
| Sub Bass Speaks | 1 kHz at 7.6 | 300 Hz at 7.9 | 3 kHz at 6.1 |

**Drums**: kick, snare, hi-hat, overheads and the drum bus.

| Preset | Low Peak | Dip | High Peak |
|---|---|---|---|
| Kick Unboxed | 200 Hz at 0.4 | 500 Hz at 4.6 | 4 kHz at 3.9 |
| Clicky Kick | 1 kHz at 1.4 | 300 Hz at 2.9 | 4 kHz at 2.8 |
| Round Kick Crisp Snare | 200 Hz at 0.3 | 300 Hz at 7.9 | 3 kHz at 6.1 |
| Snare Top Snap | 200 Hz at 1 | 5 kHz at 3.7 | 5 kHz at 9.6 |
| Snare Full Snap | 300 Hz at 2.8 | 700 Hz at 1.3 | 5 kHz at 4.7 |
| Snare Crisp Not Boxy | off | 500 Hz at 2.9 | 3 kHz at 3.3 |
| Snare Girth | 200 Hz at 5.7 | 300 Hz at 1.8 | 2 kHz at 5.5 |
| Snare In Your Face | off | off | 1.5 kHz at 9.4 |
| Hat Clear | off | off | 3 kHz at 5.1 |
| Overheads Clear | off | 500 Hz at 3.9 | 5 kHz at 3.3 |
| Drum Bus Bigger | 200 Hz at 6.4 | 7 kHz at 0.6 | 1.5 kHz at 7.1 |

**Keys**: piano, electric piano and organ.

| Preset | Low Peak | Dip | High Peak |
|---|---|---|---|
| Piano Clarity | 700 Hz at 6.1 | 200 Hz at 3.9 | 5 kHz at 4.4 |
| Grand Piano Open | 200 Hz at 2.7 | 500 Hz at 3.2 | 5 kHz at 4 |
| Warm Keys | 500 Hz at 5.4 | 2 kHz at 5.9 | off |
| Reed Piano Range | 700 Hz at 7.2 | 4 kHz at 4.1 | off |
| Reed Piano Bark | 700 Hz at 10 | 4 kHz at 4.1 | off |
| Organ Body | 200 Hz at 3.7 | 300 Hz at 2.6 | 1.5 kHz at 3.6 |

**Tone**: strong, special colours for any source.

| Preset | Low Peak | Dip | High Peak |
|---|---|---|---|
| Boombox Mids | 500 Hz at 9.5 | off | 2 kHz at 1 |
| Hollow Mid Scoop | off | 500 Hz at 8.8 | 2 kHz at 1 |
| Fixed Wah | 1 kHz at 6.2 | 500 Hz at 6.6 | 2 kHz at 10 |

**Boombox Mids**, **Hollow Mid Scoop** and **Fixed Wah** are strong effects on purpose. Turn **Mix**
down for a milder version.

The factory presets also appear in your DAW's own preset (program) list, with Default first and then
in the order above. Your own presets do not.

---

## 8. Mouse and keyboard

| Action | What happens |
|---|---|
| **Drag up or down** | Turns a knob. Up turns it clockwise. |
| **Mouse wheel** | Turns a knob. On the panel, one step is 0.1 on a 0 to 10 dial, or one position on a frequency selector. |
| **Hover** | Shows the exact value of a control. |
| **Double-click** | Opens a box where you type a value. Press Enter to apply. Press Esc, or click elsewhere, to cancel. Works on all knobs and selectors, not on switches. |
| **Alt + click** | Resets a knob or selector to its built-in starting value. On the 0 to 10 dials and the top bar knobs, holding Alt during a drag holds the starting value. |
| **Ctrl + drag** (Cmd on a Mac) | Fine adjustment, at one tenth of the speed. On the 0 to 10 dials and the top bar knobs. |
| **Shift + drag** | Snaps to round values: whole numbers on the 0 to 10 dials, 1 dB steps on In and Out, 10% steps on Mix. |
| **Right-click** | Opens your DAW's own menu for that control (for automation and similar), where the DAW offers one. Some DAWs have none; then nothing happens. |

Switches (In/Out and Power) change with a click. You can also drag them: drag the In/Out switch
up for IN and down for OUT; drag the Power switch up for OFF and down for ON, as the knob turns.

You can press or release Shift, Ctrl and Alt in the middle of a drag; the knob does not jump. If
you hold more than one, the one you pressed last counts.

### Typing values

On the 0 to 10 dials and the top bar knobs, the type-in box understands units and simple maths:

- A plain number: `4.5`.
- A unit: `3 dB` or `50%`. Units are optional.
- Sums: `3+1.5`, `12/2`, with `+ - * /` and brackets.
- A change to the current value: start with a doubled sign. `++1` adds 1, `--1` takes 1 away,
  `**2` doubles, `//2` halves.
- Pressing Enter with the number left as it was changes nothing.

On the frequency selectors, type the frequency **with its unit**: `700 Hz`, `3 kHz` or `3k`. The
selector jumps to the nearest position. Without a unit, the box uses the unit it is already showing.
So if the Dip is at 1.5 kHz and you type only `700`, it reads 700 kHz and jumps to 7 kHz.

Values outside a control's range are set to the nearest allowed value.

---

## 9. Starting points

These are places to start, not rules. Every recording is different: listen, then adjust. Always
compare with the plugin off at equal loudness (use the Out trim).

**Vocal: clear and in front**

- Low Peak 1 kHz at about 6, Dip 200 Hz at about 2, High Peak 5 kHz at about 4.5.
- If the voice only needs to be heard a little better, use one section: Low Peak 1 kHz at about 2.
- If the voice sounds boxy, move the Dip to 500 Hz. If it is thin, try the Low Peak at 300 Hz.
- Presets: **Vocal Focus**, **Vocal Up**, **Vocal Mid Weight**.

**Electric guitar: bigger mids**

- Low Peak 500 Hz at about 5.5, Dip 300 Hz at about 2.5, High Peak 1.5 kHz at about 3.
- For a simple, thicker tone, leave the Dip at 0: Low Peak 500 Hz at about 4, High Peak 2 kHz at
  about 2.5.
- Presets: **Big Guitar Mids**, **Electric Thicken**, **Solo Guitar Cut**.

**Acoustic guitar: less boom**

- Dip 200 Hz at about 4, nothing else.
- If it needs more detail too, add High Peak 5 kHz at about 3.5.
- Presets: **Acoustic Boom Tamer**, **Acoustic Focus**, **Acoustic Less Bulk**.

**Snare: crisp, not boxy**

- Dip 500 Hz at about 3, High Peak 3 kHz at about 3.5.
- For more body, use the Low Peak at 200 or 300 Hz. For a snare that jumps out, use High Peak
  1.5 kHz alone and turn it up a lot.
- Presets: **Snare Crisp Not Boxy**, **Snare Girth**, **Snare In Your Face**.

**Bass: notes that come through**

- Low Peak 700 Hz at about 2.5 is a small push. Low Peak 1 kHz at about 6.5 with Dip 300 Hz at about
  2.5 gives growl.
- For phones and small speakers, push 700 Hz or 1 kHz.
- This plugin does not boost the deep bass. Use another equalizer for that.
- Presets: **Bass Up**, **Bass Mid Growl**, **Sub Bass Speaks**.

**Piano: clear, not muddy**

- Low Peak 700 Hz at about 6, Dip 200 Hz at about 4, High Peak 5 kHz at about 4.5.
- For a softer electric piano: Low Peak 500 Hz at about 5.5 and Dip 2 kHz at about 6.
- Presets: **Piano Clarity**, **Grand Piano Open**, **Warm Keys**.

---

## 10. How it measures

These graphs come from our own test signals, run through the finished plugin at 48 kHz with every
trim at 0 dB. They show what the plugin does, so you know what to expect. Each graph answers one
question, and the text under it says how to read it. The knob settings are printed under each title
(dial numbers 0 to 10, as on the panel), so you can set the same on your own copy.

UADx Pultec MEQ-5 and RF-MQ-5 are trademarks of their respective owners. They are named only to say
what was measured; their owners have not endorsed or reviewed this plugin.

Some graphs also show two other plugins at the same settings, only so you can see how the lines
compare: UADx Pultec MEQ-5 1.2.16 and RF-MQ-5 0.5.5. We make no claim about which is best or closest
to any hardware. The graphs show plugins only; no hardware was measured. ASP Pullteq M-5E was tuned
toward the UADx plugin (the dashed green line), so the two lying close is by design.

You will see two small things in the frequency graphs. A peak that is turned to 0 still leaves a tiny
bump (0.2 to 0.4 dB) at the frequency its switch stands on, for example 500 Hz and 3 kHz in
the first two graphs. And the very top
falls slightly, by about 0.8 dB at 20 kHz, at every setting. Both belong to the model.

### What does turning up the Low Peak do?

![What does turning up the Low Peak do](images/comparison-1-low-peak-amounts.png)

Each line shows how much louder (above 0 dB) each frequency comes out, with the Low Peak at 500 Hz.
At 2.5 it adds about 2 dB, at 5 about 4 dB, at 7.5 about 7 dB and at 10 about 11 dB.

### What does the Dip cut at different frequency settings?

![What does the Dip cut at different frequency settings](images/comparison-2-dip-frequencies.png)

Each line dips where that frequency setting cuts the most: about 7 dB with the Dip at 5. The cut at
7 kHz is much narrower than the other three.

### What does a single High Peak do?

![What does a single High Peak do](images/comparison-3-single-high-peak.png)

The higher the hump, the louder that range comes out. Here the High Peak adds about 9 dB around
1.5 kHz. That is a strong boost, so it also lifts its neighbours, but the deep lows stay almost
untouched.

### What happens when a Low Peak and a Dip sit side by side?

![What happens when a Low Peak and a Dip sit side by side](images/comparison-4-low-peak-and-dip.png)

Above 0 dB is louder and below is quieter. This setting adds about 3.3 dB around 470 Hz and takes
away about 8.2 dB around 2 kHz: a warm sound with a soft top. Each knob does a little more alone
(about 4.7 dB up and 8.7 dB down), because neighbours pull on each other, as described in
[peaks and dip together](#5-the-special-trick-peaks-and-dip-together).

### What do all three sections do together?

![What do all three sections do together](images/comparison-5-all-three-sections.png)

Follow the line from left to right: almost no change below 200 Hz, where the Dip holds the low mids
back, then about 3.8 dB more around 540 Hz and about 3.1 dB more around 1.4 kHz. You see no deep
valley, because the Dip mostly works against the low side of the first peak.

### How much distortion does it add as you push the level?

![How much distortion does it add as you push the level](images/comparison-6-distortion.png)

The higher a line, the more distortion (THD, in percent) the plugin adds at that input level. This is
a 100 Hz sine with every EQ amount at 0. ASP adds 0.011 % at -20 dBFS in, 0.10 % at 0 dBFS in and
1.5 % at +10 dBFS in. The dotted blue line marks where ASP reaches 1 %, at +6.6 dBFS. Above about
+11 dBFS it rises steeply, to 12 % at +14 dBFS and 36 % at +20 dBFS. That is clearly audible
overload. Normal music levels sit far below this; if you drive the plugin that hard and do not want
the effect, turn the In trim down.

### Which overtones does it add, and how loud are they?

![Which overtones does it add, and how loud are they](images/comparison-7-harmonics.png)

Each bar shows how loud one added overtone (a harmonic) is compared with the note itself. Closer to
0 dB is louder. This is a 100 Hz sine at 0 dBFS with every EQ amount at 0. For ASP, the 2nd harmonic
is about 61 dB below the note, the 3rd about 74 dB and the 4th about 80 dB. This is the gentle warmth
of the tube stage. Push the In trim up for more.

- Method: 48 kHz, the same settings on every plugin, frequency response measured with a quiet
  impulse (-40 dBFS), distortion measured with steady 100 Hz sines from -40 to +24 dBFS.
- These are measurements of plugins only. They show how the plugins differ from each other, not
  which one is closest to the hardware.

More graphs are on the project's [GitHub page](https://github.com/cloudsp-audio/asp-pullteq-m5e).

---

## 11. Troubleshooting and questions

**The plugin does not show up in my DAW.**
Check that the file is in the right folder (see [Installing](#2-installing)), then rescan plugins
in your DAW or restart it. Make sure your DAW supports the format you installed (VST3 or CLAP).

**macOS will not open the plugin, or warns about an unidentified developer.**
Run the Terminal commands in [macOS: first start](#macos-first-start).

**I turned up a peak, but I hear almost nothing.**
Check that the In/Out switch is on IN. Then look at the Dip: if it is close to the peak, it takes
part of the boost away. Turn the peak up or the Dip down. See
[peaks and dip together](#5-the-special-trick-peaks-and-dip-together).

**A frequency selector does nothing.**
A frequency only matters when the amount next to it is above 0.

**Can I boost the deep bass or the air?**
No. This is a midrange equalizer. The lowest boost is at 200 Hz and the highest at 5 kHz. Use another
equalizer for the lows and the highs, before or after this one.

**All amounts are at 0, but the sound still changes a tiny bit.**
That is normal. The model keeps a small colour of its own: a tiny bump (0.2 to 0.4 dB) at the
frequencies the two peak switches stand on, and about 0.8 dB less at 20 kHz. The tube stage also adds
a very small amount of distortion. For the untouched sound, switch the plugin off with Power.

**The window is too small or too big.**
Open the menu and choose another **UI Scale**. To keep it for new instances, use **Save Settings
as Default**.

**The window looks wrong, flickers or feels slow.**
Open the menu and switch **GPU Acceleration** off (or on). If the window still feels slow, untick
**Animations**.

**The plugin uses too much CPU.**
Set the **Real-time** oversampling to 1x. You can keep **Offline** higher for a clean export.

**The sound is delayed.**
Linear phase oversampling, the start setting, adds a small delay. The menu shows the exact latency,
and your DAW should compensate. For the shortest delay, for example while recording, set
**Real-time** to 1x, or choose **Zero latency**.

**My level jumps when I turn the plugin on.**
The EQ changes the level. Match it with the **Out** trim.

**My saved project opens with different oversampling or window size.**
These are computer settings, not project settings (see [The menu](#the-menu)). Set them as you like
and use **Save Settings as Default**.

**Right-click does nothing.**
Right-click opens your DAW's own menu for a control, and some DAWs have none. Use double-click to
type a value and Alt + click to reset.

**My factory presets are gone, or one came back.**
See [Factory presets after an update](#factory-presets-after-an-update).

**Does the plugin go online?**
Only when you click an item that needs the internet, such as **Check for Updates**. See
[The menu](#the-menu).

**How do I report a problem or ask for a feature?**
Use **Report a Problem…** in the menu, or open an issue on the
[GitHub page](https://github.com/cloudsp-audio/asp-pullteq-m5e/issues). Please describe what you
did, what happened and what you expected.

---

## 12. Licence and independence

ASP Pullteq M-5E is made by ClouDSP and is free software under the GNU Affero General Public
License version 3 (AGPL-3.0). The source code is on
[GitHub](https://github.com/cloudsp-audio/asp-pullteq-m5e). The open-source software it uses, with
each licence, is listed in the plugin under **About > Licences & Credits**.

ASP Pullteq M-5E is an independent software model. ClouDSP has no connection to any maker of the
hardware that inspired it, and the plugin is not made, licensed or endorsed by them. The name,
graphics and code are our own.

Pultec and MEQ-5 are trademarks of their owner, named here only to say which hardware inspired this plugin.

VST is a registered trademark of Steinberg Media Technologies GmbH.

© 2026 ClouDSP.
