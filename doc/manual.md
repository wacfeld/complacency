---
title: Complacency !VERSION Manual
author: Daniel Yu
date: !DATE
numbersections: true
---

\setcounter{tocdepth}{2}
\tableofcontents
\newpage{}
\setcounter{tocdepth}{6}

# Introduction

[*Complacency*](https://jazzriot.itch.io/complacency) is a 7-key rhythm game based around the song [The Inertia of Complacency](https://williamcarn.bandcamp.com/track/the-inertia-of-complacency) by William Carn.
The engine it runs on is called *Inertia*.

Among other things, the engine supports:

- [Randomized](#notes-and-randomization) note placement
- Charts with [multiple voices](#labels-and-gotos)
- Assigning [colors](#colors) to notes

The note-randomization process is augmented by numerous features, including:

- The ability to make note placements [match](#matching-notes), [avoid](#avoiding-notes), or [correlate](#parallel-notes) with other notes
- The ability to impose [clearances](#setting-clearances) on nearby notes in the same lane
- The ability to dynamically [shorten](#truncation) or [lengthen](#holdtarget) hold notes based on their surroundings

These features allow for efficient and expressive chart creation, ranging from very simple to extremely elaborate and detailed:

- Charts created using this engine are capable of representing polyphonic, rhythmically complex music
- Colors can be assigned to notes in order to color-code instruments and/or make the chart aesthetically pleasing
- Randomization can be used to add subtle variations to a chart or to completely randomize every aspect of a playthrough

At the same time, the engine does not compromise on ease-of-use or playability:

- Charts can be [written by hand](#chart-files)
- Charts load lightning-fast, even ones containing a high degree of randomization and thousands of notes
- The features listed above let the chart maker ensure that randomization never results in an impossible or unintentionally difficult chart

This manual details everything there is to know about the game, including the [judgment system](#judgment), [customization](#config), and how you can [make your own charts](#charting).

# Gameplay

## Screens/States

The game has four different screens:

- The Intro screen loops a calibration chart while allowing the user to select songs/charts and set [gameplay options](#settings-menu)
- The Play screen appears during active gameplay
- The Pause screen allows the user to pause gameplay in order to return to the Intro screen or restart the chart
- The Results screen shows the user's rank, max combo, and other statistics after [finishing a chart](#results)

![Game state flowchart](screens.png "Game state flowchart")

## Controls

- `Lane 1` through `Lane 7` are the keys used for gameplay
- `Start` is used to begin gameplay, pause/resume during gameplay, and to view the [results BMP](#results-bmp) from the Results screen
- `Menu` is used to return to the Intro screen from the Pause and Results screens
- `Restart` is used to restart the chart from the Pause and Results screens, and to reload the chart folder from the Intro screen
- `Left`, `Right`, `Up`, and `Down` are used to navigate the [settings menu](#settings-menu)
  - `Shift` can be held to adjust settings in larger increments

### Keyboard

> **Note:** All keyboard bindings are customizable by editing [`config/keybinds.txt`](#keybindings).

Input|Default keyboard binding
-:|-
`Lane 1`|S
`Lane 2`|D
`Lane 3`|F
`Lane 4`|Space
`Lane 5`|J
`Lane 6`|K
`Lane 7`|L
`Start`|Return
`Menu`|M
`Restart`|R
`Left`|Left Arrow
`Right`|Right Arrow
`Up`|Up Arrow
`Down`|Down Arrow
`Shift`|Left Shift

\newpage{}

### IIDX Controller

> **Note:** IIDX controller bindings are hardcoded.
> Also note that the IIDX controller does not have a `Shift` binding.
> Turntable sensitivity can be adjusted by editing [`config/turntable.txt`](#turntable-sensitivity).

![IIDX bindings](iidx.png "IIDX bindings")

## Judgment

### Timing Windows

Judgments are color-coded according to the below table, with $t$ being the current time.
All judgments have a letter rank and corresponding numerical score.
A rank of F has a score of 0 and always breaks combo.

Rank|Score|Color|Timing window (ms)
:-:|:-:|:-:|---------
S|4|<span style="color:#FFD700">[`#FFD700`]{color="mygold"}</span>|$t \in [-35, +35]$
A|3|<span style="color:#FFA500">[`#FFA500`]{color="myorange"}</span>|$t \in [-70, -35) \cup (+35, +70]$
B|2|<span style="color:#00FF00">[`#00FF00`]{color="mygreen"}</span>|$t \in [-105, -70) \cup (+70, +105]$
C|1|<span style="color:#00FFFF">[`#00FFFF`]{color="myturquoise"}</span>|$t \in [-140, -105) \cup (+105, +140]$
F|0|<span style="color:#FF0000">[`#FF0000`]{color="myred"}</span>|$t \in [-175, -140) \cup (+140, \infty)$

![Judgment windows (ms)](judgment.png "Judgment windows (ms)")

When the key for a lane is pressed, the engine searches for the earliest un-judged note head (either a tap note, or the start of a hold note) in the lane, and compares its exact timing with the timing of the input:

- If the note head is more than 175ms in the future, the input is discarded
- If the note head is within +/-175ms of the present, a judgment is assigned according to the above table

Un-judged note heads that are more than 175ms in the past automatically get judged as F.

### Hold Notes

Hold notes receive two judgments.
The first follows the process described above.

The second judgment is F if the note is released early, and matches the first judgment if held for at least the length of the note.
However, there is a 140ms leniency window during which an early release will not be punished.
There is no penalty for holding a note for too long.

More precisely, if a hold note begins at time $a$ and ends at time $b$, then releasing the note at time $t$ would result in the following:

Release timing (ms)|Judgment
:-|:-
$t \in [a, b-140]$|F
$t \in (b-140, \infty)$|match first judgment

### Tap Notes

Tap notes receive two identical judgments, acting identically to a hold note with length 0.

> **Note:** Because all notes receive two judgments, statistics such as max combo and rank counts are effectively doubled (e.x. a chart with 10 tap notes will have a max possible combo of 20).
> Early/late counts are only tracked for the first judgment of each note.

## Results

To calculate final rank, all judgments are converted to their numerical score and averaged to compute the final score.
The final score $s$ is then converted to a final rank according to the below table:

Final score|Final rank
:-|:-
$s = 4$|S
$s \in [3,4)$|A
$s \in [2,3)$|B
$s \in [1,2)$|C
$s \in [0,1)$|F

A final rank of S means that every judgment was an S.

Upon completing a chart, the game writes all judgments to a [BMP file](#results-bmp) in the `results/` folder, and displays the following information on the [Results screen](#screensstates):

- Early, late, and total counts for each rank
- Mean timing for every judged keypress
- Standard deviation for every judged keypress
- Max combo out of max possible combo
- Final score out of 4
- Final letter rank

A full combo is achieved when the max combo equals the max possible combo (a.k.a. the total number of judgments in the chart).

### Results BMP

> **Note:** All indices in this section are 0-indexed. All pixel coordinates are in row-major order, with $(0, 0)$ indexing the top-left pixel and $(y, x)$ indexing the pixel in row $y$, column $x$.

Upon completing a chart, the game stores all judgment and timing information a bitmap file in `results/`.
The filename has format <`[TIMESTAMP]_[SONG]_[CHART]_[FINAL SCORE]_[MAX COMBO].bmp`>, with the decimal point in the final score replaced by a hyphen.
This BMP contains everything needed to calculate the information shown on the Results screen, while also being viewable as an image:

- The width of the BMP is always 14, with columns 0-6 storing judgments and columns 7-13 storing timings
- The height of the BMP is equal to $2x$, where $x$ is the number of unique timestamps containing a note head in the chart
- Information for the  $n$th set of concurrent notes is stored in rows $2n$ and $2n+1$ (rows 0-1 store information for the first set of concurrent notes, rows 2-3 store information for the second set of concurrent notes, etc.)

Suppose a note in lane $k$ belongs to the $n$th set of concurrent notes:

- Pixels $(2n, k)$ and $(2n+1, k)$ store the note's judgment information, while pixel $(2n, k+7)$ stores the note's timing
- Pixel $(2n, k)$ contains the [rank color](#timing-windows) corresponding to the note's first judgment
- If the note is a hold note, pixel $(2n+1, k)$ contains the rank color for the second judgment
- If the note is a tap note, pixel $(2n+1, k)$ will be black, as the second judgment always matches the first
- Pixel $(2n+1, k+7)$ is always black

If the first judgment for the note failed automatically (i.e. it failed without any keypress), pixel $(2n, k+7)$ will be black.
Otherwise, it will contain a 24-bit RGB color $(r, g, b)$ which falls into one of three cases:

- If $r < g < b$ the timing is $g - b$ ms (early)
- If $r = g = b = 255$ the timing is 0 ms (spot-on)
- If $b < g < r$ the timing is $r - g$ ms (late)

![Timing colormap](colormap.png "Timing colormap")

> **Note:** A list of the exact RGB values used can be found in [`src/colormap.h`](https://github.com/wacfeld/complacency/blob/main/src/colormap.h).
> The formula used to create them can be found in [`colors.py`](https://github.com/wacfeld/complacency/blob/main/colors.py).

#### Example

Consider this BMP generated from playing the intro chart, as viewed in an image viewer with anti-aliasing turned off.

> **Note:** You can play the intro chart by copying `assets/Rhythm/` into `charts/` and reloading the chart directory.

![Example results BMP](example-result.png "Example results BMP"){ width=110px }

This chart has 11 sets of 7 concurrent notes filling every lane, with the first 8 being all tap notes and the last 3 being all holds.

Reading from top to bottom, we can deduce that:

1. Lane 1 was pressed early, receiving F
1. Lane 2 was pressed early, receiving C
1. Lane 3 was pressed early, receiving A
1. Lane 4 was pressed on time, receiving S
1. Lane 5 was pressed late, receiving C
1. Lane 6 was pressed late, receiving B
1. Lane 7 was pressed late, receiving B
1. No notes were pressed during set 8
1. Lane 1 was pressed on time and held to the end, receiving S twice
1. Lane 2 was pressed on time and released early, receiving S and F
1. Lane 3 was pressed late and held to the end, receiving B twice

All other judgments failed automatically.

> **Note:** Although the second judgment pixel is black for tap notes, the note still receives two identical judgments behind-the-scenes.

# Config

The `config/` folder contains several config files which are read by the game on startup.
Combined with the [settings menu](#settings-menu), they allow the user to configure gameplay options.

If a config file is missing or malformed, a warning will be printed to the console and the corresponding settings will be set to their defaults.

> **Note:** A <`#`> character in a config file causes the rest of the line to be ignored, allowing for comments.

## Keybindings

Keyboard bindings can be set in `config/keybinds.txt`.
Keys are specified by their [SDL scancode](https://wiki.libsdl.org/SDL3/SDL_Scancode) and follow the same order as the default keybind [table](#keyboard).

## Turntable Sensitivity

[IIDX controller](#iidx-controller) turntable sensitivity can be set in `config/turntable.txt`.
A single number specifies how many left or right inputs a single revolution of the turntable should correspond to.

## Custom Colors

When the `CUSTOM` or `HYBRID` color modes are selected in the [settings menu](#settings-menu), the game sets lane colors according to `config/colors.txt`.
It expects seven RGB hex strings corresponding to lanes 1 through 7.

## Settings Menu

The settings menu appears during the [Intro screen](#screensstates).
On startup, the game will initialize the settings according to `config/settings.txt`.
Upon closing normally, the game will save the current settings back into the same file.
Settings can be restored to their defaults by deleting the file.

- `SONG` selects the song to be played
- `CHART` selects the chart to be loaded for a given song
- `SEEK` allows the user to start the song from a given timestamp
- `OFFSET` lets the user set the input offset
- `V.OFFSET` lets the user set the visual offset
- `SPEED` controls note fall speed
- `COLORS` allows the user to select a color mode
  - `SET BY CHART` allows the chart to set note [colors](#colors)
  - `CUSTOM` allows the user to set [custom note colors](#custom-colors) for each lane
  - `HYBRID` causes the color of note heads to be custom, and the color of note bodies to be set by the chart
  - `OFF` disables note colors
- `JUDGMENT` controls the judgment overlay
  - `DEFAULT` displays the latest judgment
  - `PER LANE` displays the latest judgment for each lane
  - `HIDE` turns the judgment overlay off
- `COMBO` shows/hides the combo overlay
- `SURPRISE`, when set to any number besides 0, causes the chart to reload that many times per second when paused

# Development

The source code for the game is available at [https://github.com/wacfeld/complacency](https://github.com/wacfeld/complacency).

## Platform/Dependencies

The game is written in C, and is currently supported on Windows and Linux.

It uses [SDL3](https://www.libsdl.org/) for graphics, sound, and input processing.

[Emulsion](https://arturkovacs.github.io/emulsion-website/) is used to view [results BMPs](#results-bmp) and is bundled with the game's source code.

## Building

You will need:

- `git`
- `gcc`
- `make`
- [`SDL3`](https://github.com/libsdl-org/SDL/)
- [`SDL3_image`](https://github.com/libsdl-org/SDL_image)
- [`SDL3_ttf`](https://github.com/libsdl-org/SDL_mixer)
- [`SDL3_mixer`](https://github.com/libsdl-org/SDL_ttf)

> **Note:** Instructions for installing SDL3 and its sub-libraries can be found on their respective pages.
> You will also need [Mingw](https://www.mingw-w64.org/) for building on Windows.

To build the game, run

``` bash
$ git clone https://github.com/wacfeld/complacency
$ cd complacency
$ mkdir bin build
$ ./build.sh PLATFORM
```

where <`PLATFORM`> is either <`windows`> or <`linux`>.

The resulting build will be located in <`build/complacency-VERSION-PLATFORM-ARCHITECTURE/`>.
A zip file will also be generated alongside it.

## Troubleshooting

Every time the game starts it creates a timestamped logfile in <`log/`>.
All console messages, including engine and parser errors/warnings, are written to the logfile.

# Charting

Charts for the game are stored in text files and can be written by hand.
One song can have multiple charts, corresponding to different difficulty levels.
On startup, the game searches for [chart folders](#chart-folders) in <`charts/`> and loads them into the [settings menu](#settings-menu).
Once the user selects a song and chart to play, the parser reads the [chart file](#chart-files) and constructs a playable chart.
Any warnings and errors that occur during parsing are printed to the console and [logfile](#troubleshooting).

New chart folders and files can loaded by pressing `Restart` while on the Intro screen.
Existing chart files that have been modified are re-read automatically.

## Chart Folders

A chart folder must contain:

- Exactly one `.wav` file, containing the song
- One or more `.txt` files with format <`NUMBER-NAME.txt`> (where <`NUMBER`> is a non-negative integer), containing the charts in order of difficulty

The folder may also contain a file named <`info.txt`>, containing a short (up to 1024 characters) description of the song to be displayed in the settings menu.

All other files will be ignored.

For example, here are the contents of The Inertia of Complacency's chart folder:

``` bash
$ ls -1 The\ Inertia\ of\ Complacency
1-Beginner.txt
2-Intermediate.txt
3-Advanced.txt
4-Expert.txt
5-Grandmaster.txt
ABOUT.txt
inertia.wav
info.txt
```

## Chart Files

In this section we start by illustrating the basic chart file format with a simple example.
We then introduce the most important chart-making features in a logical order.

> **Note:** The [Appendix](#appendix) contains a detailed description of every [command](#commands-and-state-variables), including ones not covered in this section.
> It also contains a formal description of the chart [syntax](#note-syntax) and a [glossary](#glossary) defining all italicized terms.

### Basic Format

A chart file is a sequence of [*commands*](#command) and [*note lines*](#note-line):

- Commands allow you to set the BPM, jump to different points in the chart, set note colors, and set other variables used during chart creation
- Note lines allow notes to be placed one-at-a-time or in groups

Commands and note lines must be placed on separate lines, and are parsed in order like a computer program.

> **Note:** A <`#`> character causes the rest of a line to be ignored, allowing for comments.
Empty lines are ignored.

#### Example - Intro Chart

> **Note:** All lanes in chart files are 0-indexed. In other words, 0 refers to the leftmost lane and 6 refers to the rightmost lane.

Here is the chart that loops during the intro screen:

``` inertia {.number-lines}
# set the BPM to 120
bpm 120

goto +2000 # two beats of rest
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6

2000    0~1000 1~1000 2~1000 3~1000 4~1000 5~1000 6~1000
2000    0~1000 1~1000 2~1000 3~1000 4~1000 5~1000 6~1000
2000    0~1000 1~1000 2~1000 3~1000 4~1000 5~1000 6~1000
```

Lines 2 and 4 are both commands.
The first one sets the BPM of the chart to 120.
The second advances the [*current time*](#current-time) (initially 0) by 2000, equivalent to two beats, or one second.

Lines 5-12 are note lines.
Each line says that tap notes should be placed in lanes 0-6 at the current time.
After that is done, the current time is increased by 1000, or one beat.

Lines 14-16 are similar, except the <`~1000`> makes the notes into hold notes with length 1000,
and the current time is increased by 2000 instead of 1000.

Lines 3 and 13 are empty, and line 1 contains a comment and nothing else, so they are ignored.
Likewise, the <`#`> and everything after it in line 3 is ignored.

### BPM and Timing

All chart timings are measured in [*subdivisions*](#subdivision), where 1000 subdivisions equal 1 beat.
At 120 BPM, 1000 subdivisions equal half a second, 250 subdivisions equal one eighth of a second, etc.
When converting from real time, subdivisions are always rounded to the nearest whole number.

The [`bpm` command](#bpm) can be used to set the chart's BPM to any positive floating point number.
If no `bpm` command appears in the chart then the BPM will default to 60.

> **Note:** Because the engine uses the BPM to convert between subdivisions and real time, it is recommended to use this command once at the start of the chart and nowhere else.
> The [`tempbpm` command](#tempbpm) can be used for mid-chart tempo changes.

#### Aside - Musical Durations

The following sections sometimes use the following terms to refer to common note lengths and durations:

Note Name|Duration (Subdivisions)
-:|:-
quarter | 1000
eighth  | 500
sixteenth | 250
triplet | 333 or 334
thirty-second | 125

This is simply for convenience; there is nothing requiring beats to be quarter notes when setting BPM.

### Notes and Randomization

A [*note line*](#note-line) consists of a non-negative integer [*duration*](#duration) followed by zero or more [*note tokens*](#note-token), all separated by whitespace.
The duration is measured in subdivisions and determines how far the current time will advance [after]{.underline} all note tokens in the line have been placed.

A note token is, at its simplest, one or more digits from 0 to 6, specifying the lanes a note may be placed in.
A <`3`> means the note will always be placed in lane 3, while a <`135`> means the note may be placed in lanes 1, 3, or 5.

> **Note:** A <`*`> may be used as an alias for <`0123456`>, meaning that the note may be placed in any lane.

Placing a <`~`> followed by a non-negative integer length at the end of a note token turns the note into a hold note with the given length.
If the length is omitted, it will default to the note line's duration.

#### Example - Basic Randomization

Consider this modification of the intro chart:

``` inertia {.number-lines}
bpm 120

2000

# place tap notes randomly in the even-numbered lanes
1000 0246
1000 0246
1000 0246
1000 0246

# place tap notes randomly in the odd-numbered lanes
1000 135
1000 135
1000 135
1000 135

# place two hold notes in the leftmost and rightmost 3 lanes
2000 012~1000 456~1000
2000 012~1000 456~1000

# place a hold note in any lane
2000 *~
```

Note how line 3 has replaced the <`goto +2000`> with a note line with duration 2000, and zero note tokens.
This behaves identically to the original `goto`.

Since the hold note in line 22 does not specify a length,
it will default to the current duration, which is 2000.

### Colors

> **Note:** This section assumes that the [color mode](#settings-menu) is set to `SET BY CHART`.

The game provides two commands for setting note colors: `color` and `hue`.
Their main features are demonstrated in the two examples below.

#### The `color` Command

`color` provides an assortment of tools for setting colors, including setting colors by lane, picking them randomly, and making the head and body of notes different colors.

``` inertia {.number-lines}
bpm 120

goto +2000

# make all notes this hex color until further notice
color 33CCFF
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6

# pick a random color once
color random
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6

# pick a random color for every new note
color disco
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6

# assign a color to each lane
color lanes FF0000 FFA500 FFFF00 00FF00 2020FF CD00CD EE82EE
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6

# set note heads to one color
color start 00FFFF
2000    0~1000 1~1000 2~1000 3~1000 4~1000 5~1000 6~1000

# set note bodies to another color
color hold FF00FF
2000    0~1000 1~1000 2~1000 3~1000 4~1000 5~1000 6~1000

color start lanes FF0000 FFA500 FFFF00 00FF00 2020FF CD00CD EE82EE
2000    0~1000 1~1000 2~1000 3~1000 4~1000 5~1000 6~1000
```

#### The `hue` Command

`hue` allows for hue shifts, with the starting point and rate of hue shift being adjustable.

``` inertia {.number-lines}
bpm 120

goto +2000

# set hue to 0.5 * 360 deg = 180 deg a.k.a. turquoise,
# and set hue shift to 0.01
hue 0.5 0.01
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6

# increase hue shift rate
hue - 0.03
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6
1000    0 1 2 3 4 5 6

# set hue to 120 deg a.k.a. green, and keep hue shift
hue 0.33 -
2000    0~1000 1~1000 2~1000 3~1000 4~1000 5~1000 6~1000

# set hue to 240 deg a.k.a. blue, and keep hue shift
hue 0.66 -
2000    0~1000 1~1000 2~1000 3~1000 4~1000 5~1000 6~1000

# set hue to 0 deg a.k.a. red, and keep hue shift
hue 0 -
2000    0~1000 1~1000 2~1000 3~1000 4~1000 5~1000 6~1000
```

Both `color` and `hue` may be used in the same chart, with the most recently-used command dictating the color of the following notes.

Colors can also interact with each other by way of [truncation](#truncation) and the [`truncate color` command](#truncate-color).

### Labels and Gotos

A [*label*](#label) is a special command which associates an [*identifier*](#identifier) with the current time.

A [`goto` command](#goto) can then be used to jump to that time, e.x. in order to add more notes.

When used together, these two features make it easy to create complex charts with multiple voices.
A typical workflow is to place a label <`X:`> at the start of a section,
then fill in the voices one at a time, placing <`goto X`> at the start of each voice.

#### Example - Interweaving Voices with `goto`

Suppose we wanted to redo the intro chart, this time making the notes in even and odd lanes alternate colors.
We could achieve this by placing a <`color lanes`> command in front of every note line, or we could just use labels:

``` inertia {.number-lines}
bpm 120

goto +2000

# create a label at the start of the tap notes
A:
color FF0000 # red
1000    0 2 4 6
1000    1 3 5
1000    0 2 4 6
1000    1 3 5
1000    0 2 4 6
1000    1 3 5
1000    0 2 4 6
1000    1 3 5
# create another label at the start of the hold notes
B:

# go back and add more notes with a different color
goto A
color 0000FF # blue
1000    1 3 5
1000    0 2 4 6
1000    1 3 5
1000    0 2 4 6
1000    1 3 5
1000    0 2 4 6
1000    1 3 5
1000    0 2 4 6
2000    1~1000 3~1000 5~1000
2000    0~1000 2~1000 4~1000 6~1000
2000    1~1000 3~1000 5~1000

# finally, go back and add the remaining hold notes
goto B
color 00FF00 # green
2000    0~1000 2~1000 4~1000 6~1000
2000    1~1000 3~1000 5~1000
2000    0~1000 2~1000 4~1000 6~1000
```

> **Note:** The `goto` command also accepts numerical times, both absolute (measured in subdivisions or seconds) and relative (forward or backward), as detailed in the [Appendix](#goto).

### Decisions and Constraints

When randomizing, we often want the placement of one note to be informed by the placement of others.
Inertia makes this possible by allowing you to store the outcomes of [*decisions*](#decision) (the act of assigning a note token to a lane) for future reference.

Other notes can then be instructed to either match or avoid previously made decisions.
This can be used to make note placements match exactly, match with some offset, mirror each other, or stay out of each other's way, among other things.
These new placements can in turn have their own decisions stored, allowing for intricate crafting of randomized patterns.

Decisions are stored by attaching a [*constraint*](#constraint) to the start or end of a note token,
in the form of a <`+`> or <`-`> followed by an [*identifier*](#identifier) (e.x. <`+a`>, <`-b`>):

- Constraints at the start of a note token are called [*prefixes*](#prefix)
- Constraints at the end of a note token are colled [*suffixes*](#suffix)
- Constraints starting with <`+`> are *positive* (match another decision)
- Constraints starting with <`-`> are *negative* (avoid another decision)

Prefixes are generally used to store a fixed decision for long-term reference, while suffixes can be used to make a chain of decisions, each of which only cares about the outcome of the previous decision.

> **Note:** For a complete description of exactly how constraints work behind-the-scenes, see the [Decisions](#decisions) section of the Appendix.

#### Matching Notes

We can use positive prefixes to put multiple notes in the same randomly selected lane:

``` inertia {.number-lines}
1000 +a* # "*" is an alias for "0123456"
1000 +a*
1000 +a*
1000 +a*
# etc.
```

On line 1, the symbol <`a`> is created.
Since there is no decision to match yet, the first note may be placed anywhere, after which <`a`> will store whatever decision was made.

On all subsequent lines, the <`+a`> forces the note to be placed in the same lane as the note in line 1.

#### Mirroring Notes

Suppose we want to force two voices to be mirror images of each other.
We can accomplish this like so:

``` inertia {.number-lines}
A:
color FF0000 # red
1000 +a012
1000 +b012
1000 +c012
1000 +d012
# etc.

goto A
color 00FF00 # green
1000 +a654
1000 +b654
1000 +c654
1000 +d654
# etc.
```

When creating the symbols for <`a`>, <`b`>, ..., the engine remembers the index of the string <`012`> that it chose the lane from.
When these symbols are referenced in the green voice, the engine reapplies the same index to the string <`654`>, obtaining the mirror image of the corresponding red note.

Note that it is actually possible to create this same pattern in one pass, taking advantage of the fact that the engine parses note tokens from left to right:

``` inertia {.number-lines}
color lanes FF0000 FF0000 FF0000 FFFFFF 00FF00 00FF00 00FF00
1000 +a012 +a654
1000 +b012 +b654
1000 +c012 +c654
1000 +d012 +d654
# etc.
```

The first note token in each line creates the symbol, and the second note token applies it.

#### Parallel Notes

Using the same principle as the above two examples, we can make two voices run parallel to each other...

``` inertia {.number-lines}
A:
color FF0000
1000 +a01234
1000 +b01234
1000 +d01234
1000 +c01234
# etc.

goto A
color 00FF00
1000 +a23456
1000 +b23456
1000 +d23456
1000 +c23456
etc.
```

...or make a melody move between adjacent lanes...

``` inertia {.number-lines}
1000 +a01234
1000 +a12345
1000 +a23456
1000 +a12345
1000 +a01234
# etc.
```

...or do both at the same time:

``` inertia {.number-lines}
A:
color FF0000
1000 +a012
1000 +a123
1000 +a234
1000 +a123
1000 +a012
# etc.

goto A
color 00FF00
1000 +a234
1000 +a345
1000 +a456
1000 +a345
1000 +a234
# etc.
```

#### Avoiding Notes

> **Note:** We will see a more versatile method of avoiding notes in the section on [Setting Clearances](#setting-clearances).

Suppose we wish place a long hold note in some lane, and have everything else avoid it.
We can achieve this with negative prefixes:

``` inertia {.number-lines}
A:
8000 +a*~

goto A
1000 -a*
1000 -a*
1000 -a*
1000 -a*
1000 -a*
1000 -a*
1000 -a*
1000 -a*
```

The <`-a`> instructs each of the tap notes to look up the lane assigned to the symbol <`a`>, and remove that lane from its list of candidates.

We can stack prefixes in order to impose multiple constraints on a note's placement:

``` inertia {.number-lines}
# randomly place three notes in different lanes
1000 +a* -a+b* -a-b+c*

# place another three notes, avoiding the lanes used above
1000 -a-b-c+d* -a-b-c-d+e* -a-b-c-d-e+f*

# place a note in the final unused lane
1000 -a-b-c-d-e-f*
```

Each note introduces a new symbol as a positive prefix, which then appears as a negative prefix in all subsequent notes.
The result is that each note is placed in a new lane until all 7 are used up.

#### Overconstrained Notes

Stacking constraints opens up the possibility that a note token may be impossible to decide.
Suppose we modified the above example by adding one final note which tries to avoid the prevous 7:

``` inertia {.number-lines}
# randomly place three notes in different lanes
1000 +a* -a+b* -a-b+c*

# place another three notes, avoiding the lanes used above
1000 -a-b-c+d* -a-b-c-d+e* -a-b-c-d-e+f*

# place a note in the final unused lane
1000 -a-b-c-d-e-f+g*

# try to place one more note, avoiding all the others
1000 -a-b-c-d-e-f-g*
```

On loading this chart, the engine will reach line 11 and realize that placing the note is impossible.
Rather than fail to load the chart, the engine will print a warning to the console and skip the note token:

> `parsing file charts/Test/1-Normal.txt at line 11: could not decide for string -a-b-c-d-e-f-g*`

Note that, although rarer, positive prefixes can also be a source of overconstrained notes:

``` inertia {.number-lines}
1000 +a* -a+b*
1000 +a+b*
```

On line 1, symbols <`a`> and <`b`> will necessarily be assigned different lanes.
Applying them both to the same note on line 2 will cause a warning.

#### Chains of Disjoint Notes

Suppose we wish to create a long chain of random sixteenth notes.
Due to the speed we want to ensure that no two consecutive notes fall in the same lane.
Using prefixes we could achieve this like so:

``` inertia {.number-lines}
250   +a*
250 -a+b*
250 -b+c*
250 -c+d*
250 -d+e*
250 -e+f*
250 -f+g*
250 -g+h*
# etc.
```

For very long runs this can get quite tedious and require the creation of many single-use symbols.
This is where suffixes come in handy:

``` inertia {.number-lines}
250 *-a
250 *-a
250 *-a
250 *-a
250 *-a
250 *-a
250 *-a
250 *-a
# etc.
```

Unlike prefixes, which store one decision on creation and remember it forever, suffixes change their stored decision every time they are used.

Upon being created in line 1, <`a`> will store the lane chosen for the first note.
When it then appears in line 2, the <`-a`> suffix will ban the second note from choosing that lane.
<`a`> will then overwrite its stored decision with whatever the second note chooses,
in time for the process to repeat on line 3, and so on.

The result is the exact same as the example that uses prefixes, but only requiring one symbol for an indefinitely long chain of notes (and a single line which is easy to copy-paste).

This same technique can be applied to create strings of hold notes with no gaps in-between:

``` inertia {.number-lines}
1000 *-a~
1000 *-a~
1000 *-a~
1000 *-a~
1000 *-a~
1000 *-a~
1000 *-a~
1000 *-a~
# etc.
```

Note that the <`~`> goes [after]{.underline} any suffixes.

#### Mixing Prefixes and Suffixes

We can use prefixes and suffixes together to achieve all sorts of patterns.
For example, we can create two symmetrical chains of gapless holds:

``` inertia {.number-lines}
1000 +a012-m~ +a654~
1000 +b012-m~ +b654~
1000 +c012-m~ +c654~
1000 +d012-m~ +d654~
1000 +e012-m~ +e654~
1000 +f012-m~ +f654~
1000 +g012-m~ +g654~
1000 +h012-m~ +h654~
# etc.
```

We can place hold notes that gradually fill up the screen and then add fast tap notes that avoid all of them:

``` inertia {.number-lines}
A:

# set a label in the future
goto +5000
Z:

# if a label follows a "~",
# the length will be set so the hold ends where the label was placed
goto A
1000 +a*~Z
1000 -a+b*~Z
1000 -a-b+c*~Z
1000 -a-b-c+d*~Z
1000 -a-b-c-d+e*~Z

goto A
250 -a*-n
250 -a*-n
250 -a*-n
250 -a-b*-n
250 -a-b*-n
250 -a-b*-n
250 -a-b*-n
250 -a-b-c*-n
250 -a-b-c*-n
250 -a-b-c*-n
250 -a-b-c*-n
250 -a-b-c-d*-n
250 -a-b-c-d*-n
250 -a-b-c-d*-n
250 -a-b-c-d*-n
250 -a-b-c-d-e*-n
250 -a-b-c-d-e*-n
250 -a-b-c-d-e*-n
250 -a-b-c-d-e*-n
250 -a-b-c-d-e*-n
```

We can create chains that keep returning to a certain lane, for instance to imitate a melody repeating notes:

``` inertia {.number-lines}
# excerpt from BWV Anh. 114
1000   +a*-n~  # D
500  -a+b*-n~  # G
500    -a*-n~  # A
500    -a*-n~  # B
500    -a*-n~  # C
1000   +a*~500 # D
1000   +b*~500 # G
1000   +b*~500 # G
```

It's worth noting that symbols which initially appear as prefixes can later be used as suffixes, and vice versa.
For example, suppose we want to have two voices switch seamlessly between playing long holds and fast tap notes.
We can accomplish this with just two symbols like so:

``` inertia {.number-lines}
A:
color FF0000
2000 +a*~

goto A
color 00FF00
250 -a*-n
250 -a*-n
250 -a*-n
250 -a*-n
250 -a*-n
250 -a*-n
250 -a*-n
250 -a*-n
B:
2000 -a*-n~

goto B
color FF0000
250 -n*-a
250 -n*-a
250 -n*-a
250 -n*-a
250 -n*-a
250 -n*-a
250 -n*-a
250 -n*-a
```

> **Note:** Long charts may necessitate the usage of hundreds of symbols.
> The [`reset symbols` command](#reset-symbols) can be used to instruct the parser to forget all existing symbols, allowing identifiers to be reused.

### Setting Clearances

While symbols are very efficient at dealing with basic patterns,
they can become ungainly when trying to manage multiple rhythmically independent voices,
all of which need to avoid running into each other.

For example, suppose we want to represent two voices with held eighth notes and another with tapped sixteenth notes.
In addition to making sure no voices [*collide*](#collision),
we also don't want any tap notes being placed 250 subdivisions before any other note, be it a hold note or another tap note.
Using only the functionality described in the previous section, we might do something like this:

``` inertia {.number-lines}
# -n, -o, and -p keep each voice from interfering with itself

# +a, ..., +d record the lanes occupied by the red hold notes
A:
color FF0000
500 +a*-n~
500 +b*-n~
500 +c*-n~
500 +d*-n~
# etc.

# +e, ..., +g record the lanes occupied by the green hold notes,
# while avoiding all nearby red notes
goto A
color 00FF00
500 -a-b+e*-o~
500 -a-b-c+f*-o~
500 -b-c-d+g*-o~
500 -c-d+h*-o~
# etc.

# -a, ..., -g are used to avoid all nearby hold notes
goto A
color 0000FF
250 -a-e*-p
250 -a-b-e-f*-p
250 -a-b-e-f*-p
250 -b-c-f-g*-p
250 -b-c-f-g*-p
250 -c-d-g-h*-p
250 -c-d-g-h*-p
250 -d-h*-p
# etc.
```

As the length of the pattern grows, so does the number of symbols required.
Additionally, if we ever decide to split or combine any of the hold notes,
we would have to redo most or all of the prefixes.
Adding a fourth voice, or trying to incorporate more complex rhythms, would quickly become a headache.

Instead of micromanaging symbols, what we need is a way of telling the engine,
"Avoid any lanes that would lead to a collision when placing this note".
That is exactly what the clearance functionality provides.

#### The Underscore Constraint

The special identifier <`_`>, when used in a negative constraint,
will ban every lane with a note that would overlap with the current note if placed there.

More precisely, if the current time is $t_1$ and the current note has length $d_1$ (where $d_1=0$ if the note is a tap note),
a lane is banned if it contains a note at time $t_2$ with length $d_2$ such that the intersection

$$
[t_1, t_1+d_1] \cap [t_2, t_2+d_2]
$$

is nonempty.

This behavior is the same whether used in a prefix or suffix.

> **Note:** <`_`> cannot be used in a positive constraint.

Using this feature, we can (almost) recreate the above pattern like so:

``` inertia {.number-lines}
A:
color FF0000
500 *-n~
500 *-n~
500 *-n~
500 *-n~
# etc.

goto A
color 00FF00
500 -_*~
500 -_*~
500 -_*~
500 -_*~
# etc.

goto A
color 0000FF
250 -_*-p
250 -_*-p
250 -_*-p
250 -_*-p
250 -_*-p
250 -_*-p
250 -_*-p
250 -_*-p
# etc.
```

Notice how the green hold notes no longer require the <`-o`> suffix,
as the <`-_`> constraint will automatically avoid the tail of the preceding hold note
(the <`-n`>s in the red hold notes could similarly be replaced by <`-_`>,
at the cost of being marginally more computationally inefficient).

In addition to being significantly cleaner and more scalable,
modifying a voice no longer triggers a domino effect of symbols that need updating.
Instead, each voice can be dealt with almost entirely independently of the others.
Adding another line of sixteenth notes would be as simple as copy-pasting <`250 -_*-q`> (or something similar) a bunch of times.

#### Forward and Backward Clearances

As already hinted at, the above example is not quite identical to the original,
because tap notes may be placed within 250 subdivisions of the beginning of a hold note.

We could fix this by reintroducing the symbols <`a`> through <`d`> and then constraining the blue notes accordingly.
The engine, however, provides a much simpler way of enforcing this requirement with <`-_`>, through the `clearance` command.

We can set required clearances in the forward direction, the backward direction, or both.
If <`X`> is an unsigned, non-negative integer, then:

1. <`clearance +X`> sets the *forward [clearance](#clearance-1)* to X
1. <`clearance -X`> sets the *backward clearance* to X
1. <`clearance X`> sets both the forward and backward clearance to X

Whenever the engine applies a <`-_`> constraint, it checks to see if a forward and/or backward clearance has been set.
If so, it requires that the current note avoid being within that many subdivisions of any other note in the given direction.

Amending the previous section's formula, we can say that a lane is banned if

$$
[t_1 - B, t_1+d_1 + F] \cap [t_2, t_2+d_2]
$$

is nonempty, where $F$ and $B$ are the forward and backward clearances respectively.

> **Note:** The above formula is still not 100% accurate; there is an additional parameter called *hold clearance* which specifically pertains to the end of hold notes. See the [Appendix](#clearance) for details.

$F$ and $B$ are initially set to 0, meaning default behavior can be restored with <`clearance 0`>.

Using clearances, we can fix the discrepancy in the above example with a single line:

``` inertia {.number-lines}
A:
color FF0000
500 *-n~
500 *-n~
500 *-n~
500 *-n~
# etc.

goto A
color 00FF00
500 -_*~
500 -_*~
500 -_*~
500 -_*~
# etc.

# set the forward clearance to 250
clearance +250
goto A
color 0000FF
250 -_*-p
250 -_*-p
250 -_*-p
250 -_*-p
250 -_*-p
250 -_*-p
250 -_*-p
250 -_*-p
# etc.
```

In this particular example, any value of forward clearance from 250 to 499 (inclusive) on line 18 would have the same behavior,
since all notes begin and end on multiples of 250.
If we were working with thirty-second notes or triplets then we might find it useful to increase the required clearance to 499, or perhaps 334.

> **Note:** The clearance/underscore functionality is extremely powerful and indispensable when creating complicated charts.
> However, the behind-the-scenes implementation has quadratic time-complexity.
> The [`reset scope` command](#reset-scope) can mitigate this by isolating only the notes relevant to the current section.
>
> In practice, this is not a significant performance bottleneck; for instance, the final minute and a half of The Inertia of Complacency's Grandmaster chart does not use <`reset scope`> at all, resulting in a search space of nearly 1500 notes, over 900 of which have a <`-_`> constraint.
> Even so, the chart loads instantly even on slow computers.

### Truncation

The final major feature provided by Inertia is the ability to manipulate
the bodies of hold notes.
Hold notes may be deliberately interrupted or shortened in order to make room for other notes.
This process is fine-tunable with a variety of parameters exposed by the <`truncate`> command.
In combination with the clearance/underscore functionality described in the previous section,
this greatly increases the expressive potential of hold-note-centric patterns as well as facilitating high-density pattern creation in general.

#### Interrupt a Hold Note

Consider this modification of the second example from [Mixing Prefixes and Suffixes](#mixing-prefixes-and-suffixes):

``` inertia {.number-lines}
A:

goto +7000
Z:

goto A
1000 *~Z
1000 -_*~Z
1000 -_*~Z
1000 -_*~Z
1000 -_*~Z
1000 -_*~Z # new
1000 -_*~Z # new

goto A
clearance +499
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n # new
250 -_*-n # new
250 -_*-n # new
250 -_*-n # new
250 -_*-n # new
250 -_*-n # new
250 -_*-n # new
250 -_*-n # new
```

First, note that all the prefixes have been supplanted by the <`-_`> constraint.
More importantly, the pattern has been extended by two quarter notes, resulting in all seven lanes becoming occupied by hold notes.
Obviously, the notes on lines 37-44 (and sometimes line 36) will fail to decide.

Rather than scrap the pattern, we can choose to give the last 9 tap notes permission to temporarily interrupt one of the hold notes:

``` inertia {.number-lines}
A:

goto +7000
Z:

goto A
1000 *~Z
1000 -_*~Z
1000 -_*~Z
1000 -_*~Z
1000 -_*~Z
1000 -_*~Z
1000 -_*~Z

goto A
clearance +499
color 00FF00

# leave a gap of 250 subdivisions between the end
# of the interrupted note and the new note
truncate gap 250

# set the end of the new (hold) note to be where
# the original hold ended
truncate dur old

# make the head of the new note green, and the body white
truncate color mix
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n
250 -_*-n

# placing a "&" at the start of a note token
# allows it to interrupt (truncate) hold notes
250 &-_*-n~0
250 &-_*-n~0
250 &-_*-n~0
250 &-_*-n~0
250 &-_*-n~0
250 &-_*-n~0
250 &-_*-n~0
250 &-_*-n~0
250 &-_*-n~0
```

> **Note:** We have colored the tap notes green (and applied the <`truncate color mix`> directive) in order to better see what is going on.
> Additionally, the last 9 tap notes have been converted to length-0 holds,
> which (because tap notes receive two identical judgments) are functionally identical to tap notes.
> Without this the <`truncate dur old`> directive would be ignored,
> as it does not apply to tap notes.

When the <`&`> [*modifier*](#modifier) is used in conjunction with a <`-_`> constraint,
the engine treats all other notes as if they were tap notes when applying the constraint.
In other words, the current note will still avoid note heads, but it has free rein to interrupt the bodies of hold notes.

#### Facilitating Hold-Centric Patterns

While truncation is often paired with the <`-_`> constraint, it does not have to be.
Consider this excerpt from 0:48 to 1:00 of the chart for The Inertia of Complacency:

``` inertia {.number-lines}
# 0 - RED
E:
color FF0000
6000 0~5500
4000 0~3500
16000 0~15500
8000 0~7000

# 1 - ORANGE
goto E
color FFA500
5500 1~5000
2500 1~2000
4000 1~3500
2000 1~1500
10000 1~9500
9500 1~8750
#19500 1~18750

# 2 - YELLOW
goto E
color FFFF00
2000 2~1500
4000 2~3500
4000 2~3500
2500 2~2000
1500 2~1000
2500 2~2000
1500 2~1000
4000 2~3500
4000 2~3500
4000 2~3500
3000 2~2500
1000 2~500

# 3 - GREEN
goto E
color 00FF00
4000 3~3500
4000 3~3500
4000 3~3500
4000 3~3500
8000 3~7500
4000 3~3500
2000 3~1500
2500 3~2250

# 4 - BLUE
goto E
color 2020FF
2000 4~1500
8000 4~7500
7000 4~6500
1000 4~500
4000 4~3500
4000 4~3500
6500 4~6000
1500 4~1000

# 5 - INDIGO
goto E
color CD00CD
8000 5~7500
6000 5~5500
4000 5~3500
6000 5~5500
6000 5~5500
2000 5~1750

# 6 - VIOLET
goto E
color EE82EE
2000 6~1500
4000 6~3500
11500 6~11000
2500 6~2000
2000 6~1500
10000 6~9500
2000 6~1500
```

While envisioning (and playing) this pattern is fairly easy,
constructing it with conventional methods involves a lot of meticulous
calculation and adjustment of hold lengths, with the actual musical train of thought
being scattered among unrelated lanes.

Instead of describing the pattern lane-by-lane,
we can describe it in a much more natural way using truncation:

``` inertia {.number-lines}
color lanes FF0000 FFA500 FFFF00 00FF00 2020FF CD00CD EE82EE

truncate dur old
truncate gap 500

2000 0~33000 1~32750 2~32500 3~32250 4~32000 5~31750 6~31500
2000 &2~ &4~ &6~
1500 &3~
500 &1~
2000 &0~ &2~ &6~
2000 &1~ &3~ &5~

2000 &0~ &2~ &4~
500 &1~ &3~
1500 &2~
2000 &1~ &2~ &5~
500 &3~
500 &2~
500 &4~
500 &6~

2000 &2~ &4~ &5~
2000 &6~
2000 &2~ &4~ &6~
2000 &1~ &3~ &5~

2000 &0~ &2~ &4~
2000 &3~
2000 &2~ &3~ &5~
500 6~1500
500 4~1000
1000 2~500
```

The best part is, now that we can manipulate hold notes in this way,
we can introduce constraints and clearances back into the mix,
resulting in a randomized pattern that would have been impossible with the lane-by-lane method.
An example of this can be found from 2:51 to 3:16 in The Inertia of Complacency's Grandmaster chart,
where the idea from 0:48 returns, this time with a solo on top.

#### Truncation Parameters

As already mentioned, the `truncate` command allows us to change the behavior of truncation in important ways.
It consists of four different subcommands:

- [`truncate gap`](#truncate-gap) sets the length of the gap between the truncated note and the new note
- [`truncate dur`](#truncate-dur) tells the engine how to determine the length of the new hold note, if applicable
- [`truncate color`](#truncate-color) offers a number of methods for determining the color of the new note, including the option to blend the original colors together
- [`truncate group`](#truncate-group), together with the [`group` command](#group), allows certain notes to be made immune to truncation

> **Note:** The process of applying truncation is subject to the same performance considerations as the underscore functionality,
> and its search space is also affected by <`reset scope`>.
> Again, this is rarely ever a problem in practice.

# Appendix

## Note Syntax

In this section we formalize the syntax described in the [Chart Files](#chart-files) section.
We do this using [Backus-Naur form](https://en.wikipedia.org/wiki/Backus%E2%80%93Naur_form), interspersed with plain-English translations of each rule.

---

``` bnf
<note-line> ::= <duration> <note-token>*
```

A [note line](#note-line) is a non-negative integer [duration](#duration) followed by zero or more note tokens.

---

``` bnf
<note-token> ::= <whitespace>+ <modifier>*
                 <prefix>* <lanes> <suffix>*
                 <hold>?
```

A [note token](#note-token) is, in sequence:

- Zero or more modifiers
- Zero or more prefixes
- A lane specifier
- Zero or more suffixes
- An optional hold specifier

Note tokens must be whitespace-separated.

---

``` bnf
<modifier> ::= "&" | "^"
```

A [modifier](#modifier) is either an ampersand <`&`> or a caret <`^`>.

---

``` bnf
<prefix> ::= "+" <identifier> |
             "-" <identifier>
<suffix> ::= <prefix>
```

A [prefix](#prefix) is a plus <`+`> or minus <`-`> sign followed by an [identifier](#identifier) (corresponding to a [symbol](#symbol) or underscore <`_`>).
A [suffix](#suffix) is defined the same way.

---

``` bnf
<lanes> ::= "*" | <digit>+
<digit> ::= "0" | "1" | "2" | "3" | "4" | "5" | "6"
```

A [lane specifier](#lane-specifier) is either an asterisk <`*`> (which is an alias for <`0123456`>) or one or more digits from 0 to 6.

---

``` bnf
<hold> ::= "~" |
           "~" <length> |
           "~" <identifier>
```

A [hold specifier](#hold-specifier) is a tilde <`~`> followed by one of:

- Nothing
- A non-negative integer [length](#note-length)
- An identifier (corresponding to a [label](#label))

## Decisions

Every time the parser reads a [note token](#note-token), it must *decide* where the note will go.
In addition, it may have to make changes to the note's color and length.

This process consists of the following steps:

1. [Parse](#note-syntax) the note token into its constituent [modifiers](#modifier), [constraints](#constraint), [lane specifier](#lane-specifier), and [hold specifier](#hold-specifier) (all of these except the lane specifier may be absent)
1. **Extract the lane specifier** into an array of candidates
1. **Apply all constraints** to the candidates
1. **Pick one of the remaining candidates** (a.k.a. make the decision)
1. **Update all applicable constraints** based on the decision made
1. Perform [truncation](#truncation), if applicable
1. Extend to [hold target](#holdtarget), if applicable
1. Modify the note's [length](#truncate-dur) and [color](#truncate-color) based on the truncated note, if applicable

The steps in bold are detailed below.

### Extracting the Lane Specifier

If the lane specifier is <`*`>, `candidates` will be <`{0, 1, 2, 3, 4, 5, 6}`>.

Otherwise, `candidates` will contain all the digits in the specifier, [preserving order]{.underline}.

For example, the specifier <`0246`> will result in array <`{0, 2, 4, 6}`>,
while the specifier <`531`> will result in array <`{5, 3, 1}`>.

### Applying Constraints

A constraint influences the decision-making process by banning zero or more elements of the candidate array.
Banning may be either index-based (e.g. "ban `candidates[1]`") or lane-based (e.g. "ban `candidates[i]` for all `i` where `candidates[i] == 3`").

> **Note:** Banning an element does NOT remove it from the array, as that would change the indices of the remaining candidates.

All constraints fall into one of three types:

1. The [underscore constraint](#the-underscore-constraint)
1. Existing symbols
1. New symbols

Their behaviors are described below.

#### Underscores

The <`-_`> constraint will ban all lanes containing a note that would [collide](#collision) with the new note.

#### Existing Symbols

All symbols store one index and a list of occupied lanes.
Prefixes and suffixes both ban candidates in the same manner (they differ only in how they are [updated](#updating-constraints)):

- A positive constraint will ban every index besides its stored index
- A negative constraint will ban all of its occupied lanes

#### New Symbols

A constraint with a symbol appearing for the first time since a [`reset symbols`](#reset-symbols) command will not ban anything.

### Picking a Candidate

At this point, if every element of `candidates` has been banned,
the engine prints a warning to the console and skips the remaining steps.
Otherwise, it decides on a lane in one of two ways:

- If the note token contains the modifier <`^`>, the leftmost unbanned element of `candidates` will be picked
- If no such modifier is present, a random unbanned element will be picked

In either case, the chosen index `i` and lane `L := candidates[i]` are remembered for the next section.

### Updating Constraints

After a decision is made, some symbols are updated based on the result of the decision.
If a symbol that needs updating does not exist, it will be created at this point.

#### Updating Prefixes

Positive prefixes have their index set to `i`, and have `L` added to their occupied lanes.

Negative prefixes do not get updated.

#### Updating Suffixes

All suffixes, positive or negative, have their index set to `i` and list of occupied lanes set to just contain `L`.

## Commands and State Variables

### `blendmode`

Set the variable `blendmode` to either `rgb` or `hsv` (default `rgb`).

Whenever [truncation](#truncation) has to blend two colors,
it checks the value of `blendmode`.

If `blendmode` is `rgb`, it averages the red, green, and blue values of the two colors.

If `blendmode` is `hsv`, it does the following steps:

1. Convert both colors to HSV
1. Find the "midpoint" of the two hues
1. Average the saturations and values
1. Convert the result back to RGB

The midpoint of two hues between 0.0 and 1.0 is their "average" mod 1:

- The midpoint of 0.1 and 0.9 is 0.0
- The midpoint of 0.4 and 0.6 is 0.5

> **Note:** See [`src/color.c`](https://github.com/wacfeld/complacency/blob/main/src/color.c) for implementation details.

#### Example

``` inertia {.number-lines}
color 00FF00 # green (hue 0.33)
4000 0~ 1~ 2~ 3~

goto 2000
truncate gap 500
truncate color blend

color 0000FF # blue (hue 0.66)
blendmode hsv
0 &0~2000 # will have color #00FFFF (hue 0.5)
blendmode rgb
0 &1~2000 # will have color #008080

color FFFFFF
blendmode hsv
0 &2~2000 # HSV blending with white works unintuitively
blendmode rgb
0 &3~2000 # will have color #FF8080
```

### `bpm`

Set the variable `bpm` (default 60) to a given positive floating-point number.

The engine will assume there are `bpm` beats per minute when converting between subdivisions and real time (1000 [subdivisions](#subdivision) equal one beat).

It's recommended to set the BPM only once at the beginning of the chart, and then use [`tempbpm`](#tempbpm) if tempo changes are required mid-song.

#### Example

``` inertia {.number-lines}
bpm 120 # set bpm to 120
goto !1 # goto 1 second
A:
time    # will output 2000

bpm 240 # set bpm to 240
goto !1 # goto 1 second
time    # will output 4000

# bpm is only used to convert between real time and subdivisions,
# so changing it does not affect already-created labels
goto A
time    # will output 2000
```

### `clearance`

Set [forward, backward, or hold clearance](#clearance-1) for the [underscore constraint](#the-underscore-constraint).

All three clearance values are initially 0.

If <`X`> is an unsigned, non-negative integer, then:

1. <`clearance +X`> sets the forward clearance to X
1. <`clearance -X`> sets the backward and hold clearances to X
1. <`clearance ~X`> sets the hold clearance to X
1. <`clearance X`> sets all three clearances to X

Let $F$, $B$, and $H$ be the forward, backward, and hold clearances.

Suppose the current note X has [start time](#start-time) $t_1$ and length $d_1$, and some other note Y has start time $t_2$ and length $d_2$.

If Y is a tap note or a hold note that is [eligible for truncation](#eligibility), then

$$
[t_1 - B, t_1+d_1 + F] \cap [t_2, t_2+d_2] \text{ is nonempty} \leftrightarrow \text{X and Y collide}
$$

If Y is a hold note that is NOT eligible for truncation, then

$$
[t_1 - H, t_1+d_1 + F] \cap [t_2, t_2+d_2] \text{ is nonempty} \leftrightarrow \text{X and Y collide}
$$

If X's note token contains the <`-_`> constraint, then

$$
\text{There exists Y in lane $l$ such that X and Y collide} \leftrightarrow \text{Lane $l$ is banned}
$$

when deciding where X may go.

### `color`

Set the color(s) for new notes.
Colors can be assigned to lanes, and note heads and note bodies may be assigned colors independently.
Colors may also be randomized.

See [The `color` Command](#the-color-command) for examples.

#### Hex Colors

If <`HEX`> is a 6-digit hexadecimal RGB color, then:

- <`color HEX`> will color all note heads and bodies `#HEX`
- <`color start HEX`> will color all note heads `#HEX`, while leaving note bodies unchanged
- <`color hold HEX`> will color all note bodies `#HEX`, while leaving note heads unchanged

#### Lane Colors

If <`HEX1`>, ..., <`HEX7`> are 6-digit hexadecimal RGB colors, then:

- <`color lanes HEX1 HEX2 HEX3 HEX4 HEX5 HEX6 HEX7`> will color all notes in lane 1 `#HEX1`, all notes in lane 2 `#HEX2`, etc.
- <`color start lanes HEX1 HEX2 HEX3 HEX4 HEX5 HEX6 HEX7`> will do the same for all note heads, leaving note bodies unchanged
- <`color hold lanes HEX1 HEX2 HEX3 HEX4 HEX5 HEX6 HEX7`> will do the same for all note bodies, leaving note heads unchanged

#### Random Colors

Random colors are picked according to the pseudocode function

``` C
hex_color R() {
    return HSV_TO_RGB(U(0, 1), 1, 1);
}
```

where <`U(0,1)`> returns a uniformly random float from 0 to 1.

In other words, the saturation and value are always 1, and the hue is picked uniformly at random.

- <`color random`>, <`color start random`>, and <`color hold random`> will set <`HEX := R()`> and act as if <`color HEX`>, <`color start HEX`>, or <`color hold HEX`> had been run
- <`color disco`>, <`color start disco`>, and <`color hold disco`> will act as if <`color random`>, <`color start random`>, or <`color hold random`> had been run before every upcoming note (including between note tokens on the same line)

### `end`

> **Note:** This command does NOT halt chart parsing.

Set the variable `end_time` (default -1) to the [current time](#current-time).
When `end_time` is non-negative, gameplay will halt once the time exceeds `end_time` subdivisions.

Otherwise gameplay will halt once the song finishes playing.

#### Example

``` inertia {.number-lines}
1000 0
1000 2
1000 4
1000 6
end # end the chart after 4 beats, regardless of how long the song is

# this will still run
goto 0
4000 3~
``` 

### `goto`

Set the [current time](#current-time) to a given value, absolute or relative.

If <`X`> is an unsigned non-negative integer, <`F`> is a floating point number and <`L`> is an identifier associated with a label, then:

- <`goto X`> will set the current time to X
- <`goto +X`> will add X to the current time
- <`goto -X`> will subtract X from the current time
- <`goto !F`> will set the current time to F in seconds (after converting to subdivisions and rounding to the nearest integer)
- <`goto L`> will set the current time to wherever L is

#### Example

``` inertia {.number-lines}
bpm 120

goto !1.5 # go to 1.5 seconds (3000 subdivisions at 120 bpm)
goto +500 # current time is now 3500
A:
goto -250 # current time is now 3250
goto 5000 # current time is now 5000
goto A # current time is now 3500
```

### `group`

Set the variable `group` (default 0) to a non-negative integer.

Whenever a new note is placed, its group is set to the current value of `group`.

In combination with the `truncate group` command, this can be used to make only certain notes [eligible](#eligibility) for truncation.

See [`truncate group`](#truncate-group) for examples.

### `holdtarget`

Set the values of `holdtarget` (default -1) and `holdtarget_absolute` (default true).

Hold targets act as a sort of reverse [truncation](#truncation): they make it possible to extend a hold note as long as possible without overlapping with any other notes.

If <`X`> is an unsigned non-negative integer and <`L`> is an identifier assigned to a label, then:

- <`holdtarget X`> will set `holdtarget := X` and `holdtarget_absolute := true`
- <`holdtarget +X`> will set `holdtarget := X` and `holdtarget_absolute := false`
- <`holdtarget L`> will set `holdtarget` to wherever `L` is, and `holdtarget_absolute := true`
- <`holdtarget -`> will set `holdtarget := -1`

Suppose a hold note in lane `L` has [start time](#start-time) `T` and [end time](#end-time) `E`.
Whenever `holdtarget` is not -1, the engine performs the following calculations:

``` C {.number-lines}
target := holdtarget_absolute ? holdtarget : T + holdtarget;

if(/* there is a note in lane L with start time >= T */) {
    C := /* the earliest such start time */;

    target := min(target, C - truncate_gap);
    E := max(E, target);
}

else {
    E := target;
}
```

> **Note:** `truncate_gap` is the variable set by the [`truncate gap`](#truncate-gap) command.

> **Note:** The notes searched on lines 3 and 4 are determined by the [`reset scope`](#reset-scope) command.

In other words, the engine tries to extend the end of the hold note up to `target`, maintaining a clearance of `truncate_gap` from the next note in the lane if it exists.
This will only ever extend the hold note or leave it unchanged; this feature will never shorten the hold note.

#### Example

``` inertia {.number-lines}
# block the leftmost 2 lanes at time 5000
goto 5000
A:
0   0 1

goto 0
truncate gap 500

holdtarget 10000 # try to extend holds to absolute time 10000
0   0~0    # will end at time 4500
0   1~4750 # will end at time 4750
0   2~0    # will end at time 10000

holdtarget A # try to extend holds to absolute time 5000
0   3~0    # will end at time 5000

goto 1000
holdtarget +500 # try to extend holds to start time + 500
0   4~0    # will end at time 1500

holdtarget - # disable hold targets
0   5~0    # will end at time 1000
```

### `hue`

Set `current_hue`,  `hue_shift`, and `hue_active` (default `false`).

If `0.0 <= H <= 1.0` is an unsigned float and `S` is any float, then:

- <`hue H S`> will set `current_hue := H` and `hue_shift := S`
- <`hue H -`> will set `current_hue := H`
- <`hue +H S`> will set `current_hue += H` and `hue_shift := S`
- <`hue +H -`> will set `current_hue += H`
- <`hue - S`> will set `hue_shift := S`
- <`hue print`> will print the current values of `H` and `S` to the console

`hue_active` will also be set to `true` for all of the above besides <`hue print`>.

If `hue_active` is `true`, then any time a new note is placed,
the engine will set  `note_color := HSV_TO_RGB(H, 1, 1)` and then set `H += S`.

`hue_active` is set to `false` when any `color` command is read.

See [The `hue` command](#the-hue-command) for examples.

### `reset labels`

Forget all [labels](#label), allowing identifiers to be reused.

#### Example

``` inertia {.number-lines}
A: # create label A at time 0

goto 1000

# this will result in an error
A:

reset labels

# this will not (after deleting the above "A:")
A:
```

### `reset symbols`

Forget all [symbols](#symbol), allowing identifiers to be reused.

#### Example

``` inertia {.number-lines}
1000 +a0 # place a note in lane 0 and store that in symbol a
1000 -a0 # this will fail to decide
reset symbols
1000 -a0 # this will not
```

### `reset scope`

Instruct the parser to ignore all notes placed before this command when applying the [underscore constraint](#the-underscore-constraint), [truncation](#truncation), and [hold targets](#holdtarget).

#### Example

``` inertia {.number-lines}
# place a bunch of irrelevant notes
1000 0~500 1~500 2~500 3~500 4~500 5~500 6~500
1000 0~500 1~500 2~500 3~500 4~500 5~500 6~500
1000 0~500 1~500 2~500 3~500 4~500 5~500 6~500
1000 0~500 1~500 2~500 3~500 4~500 5~500 6~500
# ...

reset scope
1000 -_*~10000 # ignore the above notes when applying -_
1000 &*        # only consider the above note when applying &
```

### `tempbpm`

Set the variable `temp_bpm` (default -1) to a given positive floating-point number, or -1.

All [durations](#duration), [note lengths](#note-length),
[clearances](#clearance-1), etc. are passed through the following function whenever used:

``` C
int convertbpm(int bpm, int temp_bpm, int time) {
    // if no temp_bpm set, leave time unchanged
    if(temp_bpm == -1) {
        return time;
    }

    // convert from temp_bpm to "real" bpm used by chart
    else {
        return time * bpm / temp_bpm;
    }
}
```

The behavior of <`goto`>, output of <`time`>, and internal tracking of subdivisions remain tethered to the BPM set by the [<`bpm`>](#bpm) command.

#### Example

``` inertia {.number-lines}
# set the true BPM to something very high to reduce rounding error
bpm 60000

# play quarter notes at a gradually increasing tempo
tempbpm 100
1000 0~500
tempbpm 110
1000 0~500
tempbpm 120
1000 0~500
tempbpm 130
1000 0~500
tempbpm 140
1000 0~500
tempbpm 150
1000 0~500
tempbpm 160
1000 0~500
tempbpm 170
1000 0~500
tempbpm 180
1000 0~500
tempbpm 190
1000 0~500
tempbpm 200
1000 0~500

time # will output 4612626
goto +1
time # will output 4612627
```

### `time`

Print the [current time](#current-time) to the console as well as the logfile.

Useful for checking note alignment and calculating durations.

#### Example

``` inertia {.number-lines}
time # will output 0
1000
time # will output 1000
goto -250
time # will output 750
```

### `truncate color`

Set the variable `truncate_clr` (default `new`) to one of `new`, `old`, `mix`, `blend`, `blendbody`, or `blendstart`.

This variable changes how the [start](#start-color) and [hold](#hold-color) color of new notes are determined when performing [truncation](#truncation).

Suppose `Y` is a hold note being truncated by another hold note `X`.
Let `Y` have [hold color](#hold-color) $h_y$ and let `X` have start and hold colors $s_x$ and $h_x$.

Value of `truncate_clr` | Set $s_x$ to | Set $h_x$ to
-|-|-
`new` | $s_x$ | $h_x$
`old` | $h_y$ | $h_y$
`mix` | $s_x$ | $h_y$
`blend` | $\text{blend}(h_y, s_x)$ | $\text{blend}(h_y, h_x)$
`blendbody` | $s_x$ | $\text{blend}(h_y, h_x)$
`blendstart` | $\text{blend}(h_y, s_x)$ | $h_x$

> **Note:** $\text{blend}()$ has two modes of operation, `rgb` and `hsv`, as determined by the value of [`blendmode`](#blendmode).

#### Example

``` inertia {.number-lines}
# uncomment these and comment out the other color commands for some fun
# color start disco
# color hold disco

color FF0000
4000 0~ 1~ 2~ 3~ 4~ 5~ 6~

goto 2000
truncate gap 500
truncate dur old

color start FFA500
color hold FFFF00

truncate color new
0 &0~ # will have color unchanged

truncate color old
0 &1~ # start and hold will be #FF0000

truncate color mix
0 &2~ # start will be unchanged, hold will be #FF0000

truncate color blend

blendmode rgb
0 &3~ # start and hold will be RGB-blended with #FF0000
blendmode hsv
0 &4~ # start and hold will be HSV-blended with #FF0000

truncate color blendbody
0 &5~ # hold will be HSV-blended with #FF0000

truncate color blendstart
0 &6~ # start will be HSV-blended with #FF0000
```

### `truncate dur`

Set the variable `truncate_dur` (default `new`) to one of `new`, `old`, `longer`, or `shorter`.

This variable changes how the [end time](#end-time) of new hold notes is determined when performing [truncation](#truncation).

Suppose `Y` is a hold note being truncated by another hold note `X`.
Let `Y` and `X` have [start times](#start-time) $s_Y$ and $s_X$ and end times $e_Y$ and $e_X$ respectively.
The final end time of `X` is determined by the below table:

Value of `truncate_dur`|Final End Time of `X`
-|-
`new` | $e_X$
`old` | $e_Y$
`longer` | $\text{max}(e_X, e_Y)$
`shorter` | $\text{min}(e_X, e_Y)$

> **Note:** `longer` and `shorter` compare the end times of the two notes, not their lengths.

> **Note:** When applicable, this calculation is performed [after]{.underline} adjusting the end time of `X` according to [`holdtarget`](#holdtarget).

If X is a tap note, none of the above applies.

#### Example

``` inertia {.number-lines}
4000 0~ 1~ 2~ 3~ 4~ 5~ 6~

goto 2000
truncate gap 500

truncate dur old
0 &0~6000 # will have its length overridden to 2000

truncate dur new
0 &1~6000 # will have its length unchanged

truncate dur longer
0 &2~1000 # will have its length overridden to 2000
0 &3~6000 # will have its length unchanged

truncate dur shorter
0 &4~6000 # will have its length overridden to 2000
0 &5~1000 # will have its length unchanged
```

### `truncate gap`

Set the variable `truncate_gap` (default 0) to a non-negative integer.

When [truncating](#truncation), the engine will leave a gap of `truncate_gap` subdivisions between the end of the truncated note and the start of the new note.

Not to be confused with backward [clearance](#clearance), although it is often sensible to set both to the same value.

``` inertia {.number-lines}
4000 0~ 1~ 2~ 3~ 4~ 5~ 6~

goto 2000

# the truncated note will have its length set to 1500
truncate gap 500
0 &0

# the truncated note will have its length set to 0
truncate gap 2000
0 &1

# since hold lengths may not be negative,
# the truncated note will still have its length set to 0
truncate gap 2500
0 &2

# while technically playable due to leniency mechanics,
# this is usually bad
truncate gap 0
color FF0000 # without this the note would be invisible
0 &3
```

### `truncate group`

Set the variable `truncate_group` (default -1).

If `X` is a non-negative integer, then:

- <`truncate group X`> will set `truncate_group := X`
- <`truncate group any`> will set `truncate_group := -1`

When set to a non-negative integer, [truncation](#truncation) will only target hold notes with [group](#group) equal to `truncate_group`.
When set to -1, truncation will target all hold notes.

#### Example

``` inertia {.number-lines}
4000 0~ 1~ 2~ # these all have group 0

goto 0
group 1
4000 4~ 5~ 6~ # these all have group 1

goto 2000
truncate gap 500

# truncate_group starts at -1, meaning all the above notes may be targeted
0   &-_012 &-_456

# only target the rightmost three hold notes
truncate group 1
0   &-_012456

# this will fail to decide on account of the -_ constraint
0   &-_012
```

## Glossary

### Clearance

The required number of subdivisions between two notes when applying an [underscore constraint](#the-underscore-constraint).

- The required clearance between the end of the new note and the start of another note is called the *forward clearance*
- The required clearance between the end of a tap note and the start of the new note is called the *backward clearance*
- The required clearance between the end of a hold note and the start of the new note is called the *hold clearance*

See the [`clearance`](#clearance) command for more details.

### Collision

Two notes collide if they overlap, or are closer than the current [clearance](#clearance-1) settings allow.

See the [`clearance`](#clearance) command for a full definition.

### Command

A line containing a [token](#token) which specifies the command type,
followed by zero or more tokens for specifying parameters or sub-commands.

See [Commands and State Variables](#commands-and-state-variables) for a full list of commands.

### Constraint

A <`+`> or <`-`> followed by an [identifier](#identifier)
at the start or end of a [note token](#note-token).

- A constraint starting with a <`+`> is *positive*
- A constraint starting with a <`-`> is *negative*
- A constraint appearing before the [lane specifier](#lane-specifier) is a [prefix](#prefix)
- A constraint appearing after the lane specifier is a [suffix](#suffix)

See [Note Syntax](#note-syntax) for more details.

### Current Time

A non-negative integer representing the number of subdivisions since the beginning of the song.
When chart parsing begins, the current time is 0.
When evaluating a [note line](#note-line), all [note heads](#note-head) are placed at the current time.

The current time is updated after evaluating every note line and through [`goto`](#goto) commands.

### Decision

The process of assigning a lane for a [note token](#token).
Decisions are determined by:

- All [constraints](#constraint) that are part of the note token
- Any [modifiers](#modifier) at the start of the note token
- The current [scope](#scope) if applicable

As well as all [state variables](#state-variable) associated with the above factors.

See [Decisions](#decisions) for more details.

### Duration

A [token](#token) containing a non-negative integer at the start of a [note line](#note-line),
which specifies how far to advance the [current time](#current-time) after placing all its [note tokens](#note-token).

### Eligibility

A hold note Y is *eligible for truncation* by note X if both of the following are true:

1. X's note token contains the <`&`> [modifier](#modifier)
1. Y's [group](#group) equals [`truncate_group`](#truncate-group) OR `truncate_group` equals -1

If Y is eligible for truncation by X, then Y will be treated like a tap note when processing an [underscore constraint](#the-underscore-constraint) attached to X.

### End Time

The time at which a note ends (equal to a note's [start time](#start-time) plus its [length](#note-length)).

When the note is a tap note or a hold note with length zero, this is equal to the note's start time.

Not to be confused with the variable `end_time` set by the [`end`](#end) command.

### Hold Color

The color of the [body](#note-body) of a hold note.
Can be set independently with the [`color hold`](#color) command.

### Hold Specifier

Everything including and after the <`~`> in a hold note's [note token](#note-token),
specifying the intended length of the hold note.

See [Note Syntax](#note-syntax) for more details.

### Identifier

A string of characters matching the [regex](https://regex101.com/?regex=%5B_a-zA-Z%5D%5B_a-zA-Z0-9%5D*&testString=_%0Aa%0Ahello_world%0Aabc123%0AABC123&flags=gm&flavor=pcre2&delimiter=%2F) <`[_a-zA-Z][_a-zA-Z0-9]*`>.
In other words, a letter or underscore, followed by 0 or more letters, underscores, or digits.

Identifiers are used by [labels](#label) and [symbols](#symbol);
however, the two do not share a namespace, so the same identifiers may be used in both without issue.

### Label

An [identifier](#identifier) followed by a colon <`:`>.
Labels must be placed on a line by themselves.

### Lane Specifier

One or more digits from 0 to 6 (or the wildcard <`*`>, which is an alias for <`0123456`>), which specifies what lanes a [note token](#note-token) may be assigned to.

See [Note Syntax](#note-syntax) for more details.

### Modifier

Either <`^`> or <`&`>, placed at the start of a [note token](#note-token).

- <`^`> instructs the engine to pick the leftmost unbanned lane in the [lane specifier](#lane-specifier), as opposed to [deciding](#decisions) randomly
- <`&`> indicates that this note may [truncate](#truncation) other notes

See [Note Syntax](#note-syntax) for more details.

### Note Body

The part of a hold note that isn't the [note head](#note-head).

### Note Head

The entirety of a tap note, or the beginning of a hold note.

### Note Length

The length of a hold note, or 0 if the note is a tap note.
Always non-negative.

### Note Line

A line containing a duration and 0 or more [note tokens](#note-token).

See [Note Syntax](#note-syntax) for more details.

### Note Token

A [token](#token) which specifies a note in a [note line](#note-line).

See [Note Syntax](#note-syntax) for more details.

### Prefix

A [constraint](#constraint) appearing at the beginning of a [note token](#note-token) (but after any [modifiers](#modifier)).

See [Note Syntax](#note-syntax) for more details.

### Scope

The set of already-placed notes which the [underscore constraint](#the-underscore-constraint), [truncation](#truncation), and [hold targets](#holdtarget) check.
At any given point, the scope comprises all notes placed between the most recent <`reset scope`> command (or the start of the chart file initially) and the current note line, including already-placed note tokens on the current line.

### Start Color

The color of the [head](#note-head) of a note.
Can be set independently with the [`color start`](#color) command.

### Start Time

The time at which a note's [note head](#note-head) is located.

### State Variable

All the internal parameters utilized by the parser when reading a chart file.
Some variables (such as the [current time](#current-time)) will change automatically during parsing, while others (such as the BPM and [clearance values](#clearance-1)) must be set explicitly with [commands](#commands-and-state-variables).

### Subdivision

One one-thousandth of a beat.
If the chart's BPM is set to $X$, then one subdivision equals $60/X$ milliseconds.

### Suffix

A [constraint](#constraint) appearing at the end of a [note token](#note-token) (but before the [hold specifier](#hold-specifier) if present).

See [Note Syntax](#note-syntax) for more details.

### Symbol

An [identifier](#identifier) that is associated with the outcome of a particular [decision](#decision).
Symbols are created and used via positive and negative [constraints](#constraint).

See [Note Syntax](#note-syntax) for more details.

### Token

A whitespace-separated string of characters.

#### Example

``` inertia {.number-lines}
bpm 123.45
A: # comment which will be ignored
1000 * ^&+a+b+c+d-_0246-n-o-p~500
```

The above chart has the following tokens:

- <`bpm`>
- <`123.45`>
- <`A:`>
- <`1000`>
- <`*`>
- <`^&+a+b+c+d-_0246-n-o-p~500`>
