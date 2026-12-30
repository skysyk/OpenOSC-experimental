# Menu shortcuts

Hold **MENU** to open **Settings**. Choose **Keys & tips → Key guide** to see what
each key does in the active instrument, including long presses and your assigned shortcuts.

Tap **MODE** to switch between Scope and DMM. Hold **MODE** to open GEN.
From GEN, tap for Scope or hold for DMM.

Press **HOLD + MODE** together on the Scope or DMM screen to open
[Recorder](RECORDER.md). It plots a measurement over time and can save it as CSV.
In Scope, **Keys & tips → Scope shortcuts** can also assign Recorder to a held
F1, F2, F3 or F4.

Under **Settings → Display → Status bar**, set **Battery** to volts or percent.
**Battery color** changes the digits in all three instruments. **Default** uses
the screen's usual color. The low-battery warning keeps its alert color.

## While browsing a menu

| Open menu | F1 | F2 | F3 | F4 |
| --- | --- | --- | --- | --- |
| Channel | Measurements | Probe ratio | Settings | Back |
| Trigger | Measurements | Set trigger level to 50% | Settings | Back |
| Analyze | Measurements | Cursor settings | Settings | Back |
| Measurement (DMM) | Logging | Reading digits size | Settings | Back |
| Settings, top level | Previous page | Next page | Language | Back |

The bottom of the screen shows the keys available now. In a choice list, **MENU** accepts
the highlighted option and **F4** cancels. The **<** mark identifies the current value.

## Scope

Press **MENU** with Scale or Position selected to edit the channel. With Trigger selected,
**MENU** opens the trigger controls. **F4** opens **Analyze** from the standard waveform view.
When cursors are active, **F4** selects a cursor line and **MENU** opens Analyze from that line.

With **Scale** selected, **Up** and **Down** step through the standard
1–2–5 V/div sequence. To include 40 mV/div and 2.5 V/div (400 mV/div and
25 V/div with a ×10 probe), hold **MENU** and choose **Keys & tips → Scope
shortcuts → V/div steps → All**. Both ranges remain available in the channel
menu and through SCPI.

With **Position** selected, use **Left** and **Right** to pan the trace.
**D** shows the time offset from the original view. Negative values indicate
an earlier part of the record and positive values a later part. Under
**Analyze → Display → Zoom & pan → Delay label (D)**, choose **Auto** (default)
to show the label only while shifted, **Off** to hide it, or **Always on**
to show **D 0** in the original view. The trigger can be off center at **D 0**.

To see individual samples, select **Analyze → Display → Trace → Trace style →
Points** and zoom in until the samples are separated. Each dot marks a captured
sample at its time position. Choose **Vectors** to connect samples using the
selected interpolation. When several samples share a column, the sample
reduction setting still applies.

| Task | Path from Analyze |
| --- | --- |
| Set record memory or interleaving | Acquisition |
| Change grid style or brightness | Display → Grid |
| Configure FFT or the [waterfall](SCOPE_WATERFALL.md) | Display → FFT settings |
| Change persistence or capture a reference | Display → History |
| Move or center traces | Position & reset |
| Save a waveform | Save waveform → Save CSV.gz or Save RAW.gz |
| Set up a decoder | Decoder → Protocol, then Protocol settings |
| Configure a frequency sweep | Bode (FRA) → Drive or Sampling |

To browse saved waveforms, open **Settings → Files & USB → Waveforms**.

### Scope+DMM

Open **Analyze → Scope+DMM** and turn **DMM overlay** on. The meter starts in
its saved function. Check the function and input jacks before connecting leads.
The number is measured at the DMM inputs, independently of CH1 and CH2.

- **Overlay position** selects any of the four plot corners. The default is **Top right**.
  The overlay aligns with the left or right edge of the scope grid, leaving
  the side margins clear for channel and trigger markers. It shifts vertically
  to clear labels, the trigger time marker and the decoder strip.
- **Text size** selects **Normal** (default) or **Small**. Both use the same
  IBM Plex Sans family as the rest of the UI and reserve space for a minus sign.
  Longer readings can use smaller digits inside the same fixed border.
- **Text align** places the reading and unit together. **Right** (default)
  keeps the unit at the right edge as the value changes. **Center** centers
  them in the available space, leaving the mode icon clear.
- **Digit limit** defaults to **MAX**, which keeps the meter's own precision for
  each function and range. The ZT703S (25,000 counts) and ZT706S (66,000 counts)
  both have up to five digits. Choose **4** or **3** for a narrower overlay.
  For example, a reading of −1.2345 V appears as −1.235 V or −1.23 V.
  The sign and decimal point do not count. The overlay rounds fractional
  digits and keeps the whole number whenever it fits. If the value and unit
  are still too wide at the smallest font size, the overlay uses engineering
  notation. For example, −100000 CFM appears as −100k CFM.
  The DMM screen, logs and SCPI readings keep their original precision.
- **Status bar** shows the DMM function, AUTO or MAN and the detected range
  when available. Turn it off for a shorter overlay with a blue function symbol
  fixed in the top left. In both text sizes, the minus sign can sit below
  the symbol. The digits stay to its right. The scope's own status bar stays visible.
- The device saves the position, text size, alignment, digit limit and status bar
  setting even when the DMM overlay is off.
- **At startup** defaults to **Off**. Choose **Restore last** to remember whether
  Scope+DMM mode was on or off, including changes made with `SYST:PAR`.
- Tap **MODE** to adjust the function or range on the DMM screen. Tap again to
  return to Scope. Both instruments continue measuring across screen changes.
- **HOLD** acts on the current screen. A red border marks a held DMM reading,
  even with the status bar off. **REL** indicates a relative reading. The
  amber voltage warning **!** follows the live input even while a reading is held.
  The digits use the selected warning color when it is legible on the dark
  overlay and fall back to amber otherwise.

On full firmware, choose **MENU → Hold** on the DMM screen, press **HOLD**
to arm the selected mode, then tap **MODE** to return to Scope. The line
inside the lower edge of the DMM overlay works with either status bar setting.

- **Delayed** shrinks the amber line as the delay expires. If the meter still
  needs a valid reading, the full amber line returns until one arrives.
- **Stable** and **Auto** shrink the line as fresh readings meet both the
  stable time and minimum reading count. A full amber line means the meter
  is waiting for a qualifying reading. A jump outside the band restarts it.
- A red border marks the captured reading. In **Auto**, a short blue dash
  shows the meter remains armed. When it starts looking for the next stable
  reading, the amber line returns and the previous reading keeps its red border.

Only **Text size**, **Digit limit** and **Status bar** set the overlay dimensions.
The size stays fixed during live readings, HOLD and auto-ranging, including
when the sign or unit changes.

| Text size | Digit limit | Status bar on | Status bar off |
|---|---|---|---|
| Normal | MAX | 120 × 42 px | 120 × 28 px |
| Normal | 4 | 106 × 42 px | 106 × 28 px |
| Normal | 3 | 92 × 42 px | 92 × 28 px |
| Small | MAX | 80 × 30 px | 84 × 18 px |
| Small | 4 | 78 × 30 px | 76 × 18 px |
| Small | 3 | 76 × 30 px | 70 × 18 px |

Turn **DMM overlay** off to return to Scope alone. This also ends any active
DMM logging session. See [SCPI parallel operation](SCPI_DESKTOP.md#scope-dmm-and-generator-together)
for the USB profile behavior.

## Multimeter and generator

From the DMM screen press **MENU**, **F1**, **MENU** to open [Session log](DMM_SESSION_LOGGING.md).
Select **Start session** to record. Open **MENU → Hold** to set up reading capture.

For direct access to continuity, choose **MENU → Function keys → F2 priority → Continuity**.
The priority applies when entering the F2 group from another function group. Further F2
presses cycle as usual. Choose **Default** to follow the **Remember function** setting.

In Generator, **Wave (F1)** selects a shape or an [AWG file](AWG.md). **F2** sets the frequency
or sample rate. **Params (F3)** opens the controls for the selected shape. On a ZT703S with a DAC,
open **Params → [Sweep / Burst](GENERATOR_SWEEP_BURST.md)** to program the output. Choose
**Level → Custom** to edit **DAC min** and **DAC max**. On the main screen **Output (F4)**
switches the output on or off.

## Common settings

| Task | Path from Settings |
| --- | --- |
| Change layouts, colors or theme ([Themes](THEMES.md)) | Display → Appearance |
| Configure Scope key assignments | Keys & tips → Scope shortcuts |
| Check the module's connection | Wireless Module → IPv4 address |
| Set the performance profile | Device → Performance |
| Access calibration | Device → Scope calibration |
| Open USB controls | Files & USB → USB |
| Review files for removal | Files & USB → Clear files |
