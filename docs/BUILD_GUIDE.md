# Build your PocketOBI — step by step

**A Makita 18 V LXT battery reader you build yourself, from bare board to first reading.**

PocketOBI is a small handheld box with a screen. You clip a Makita LXT battery on, and it shows what the
battery's management board knows: cell voltages, temperatures, charge count, lock state. It ends in one verdict,
and when a still-good battery is only held back by a false lock, it can try to clear it.

This guide takes one path from start to finish. Do the steps in order; each one ends with a check, and you do
not go further until the check passes.

**On video:** [the whole build](https://youtu.be/8Qe2dTXrJ8g?t=238), from parts to first power-up.

> **Not affiliated with or endorsed by Makita.** "Makita", "LXT" and the BL model names are trademarks of their
> owner, used here only to say which batteries this works with.
>
> Built on the Makita protocol documented by
> [Open Battery Information](https://github.com/mnh-jansson/open-battery-information) (Martin Jansson, MIT).

---

## Contents

0. [Before you start](#0-before-you-start)
1. [Choose your path](#1-choose-your-path)
2. [Path A: the carrier board](#2-path-a-the-carrier-board)
3. [Path B: the CYD](#3-path-b-the-cyd)
4. [Path C: the ES3C28P](#4-path-c-the-es3c28p)
5. [Checks before the first power-up](#5-checks-before-the-first-power-up)
6. [Flash the firmware](#6-flash-the-firmware)
7. [The battery side](#7-the-battery-side)
8. [The case](#8-the-case)
9. [Your first reading](#9-your-first-reading)
10. [Reading the verdict](#10-reading-the-verdict)
11. [The unlock](#11-the-unlock)
12. [Troubleshooting](#12-troubleshooting)
13. [Going further](#13-going-further)

---

## 0. Before you start

### What it does, and what it does not

- It **reads** a battery and gives a verdict: healthy, worth an unlock, or a hardware fault to look at.
- When the lock is a false alarm, typically after one cell was slightly over-discharged, it can **try** to clear
  it. That is never a promise: a battery with a real fault locks itself again.
- It never repairs a broken part. A dead cell stays dead.
- Validated on real **BL18xx** (18 V LXT) batteries. 14.4 V batteries are read only: the reader never writes to
  them. Some older batteries can be read but not unlocked; the screen then says **NOT SUPPORTED**.

### The one safety rule

> ⚠️ **Never connect the battery's `B+` (18 V) to anything on your board.** It destroys the ESP32 at once. The
> board runs on **USB power only**. Only three battery contacts are ever used: **`DATA`**, **`ENABLE`** and the
> main **`B−`** terminal.

| Battery contact | Goes to |
|---|---|
| Pin 1, `B+` (18 V) | **nothing, ever** |
| Pin 2, `DATA` | the board's **Data** |
| Pin 6, `ENABLE` | the board's **Enable** |
| Main `B−` terminal | the board's **GND** |

### Tools

> The AliExpress and FNIRSI links in this guide are affiliate links: buying through them supports the project,
> at no extra cost to you.

- [ ] A soldering iron with a fine tip ([FNIRSI HS-03, portable](https://www.fnirsi.com/products/hs-03?sca_ref=12258778.elt3r1xkqk7sL7sV&utm_source=af&utm_medium=12258778&utm_campaign=standard-affiliate-commission)), [solder](https://s.click.aliexpress.com/e/_c4BJj91Z),
  [flux](https://s.click.aliexpress.com/e/_c322KCTX)
- [ ] A **[multimeter](https://s.click.aliexpress.com/e/_c3dXrpSX)** (continuity, resistance, DC volts). You will use it before the first power-up.
- [ ] Side cutters, wire strippers, a small screwdriver, isopropyl alcohol and a brush to clean the flux
- [ ] Optional: a [crimping tool](https://s.click.aliexpress.com/e/_c3p0vHRr) for the ground terminal (or solder it), and a breadboard to hold header pins straight
- [ ] A computer with **Chrome or Edge**, and a USB cable that carries **data** (not a charge-only cable)
- [ ] Optional: a 3D printer for the case (or order the printed case, see [step 8](#8-the-case))

---

## 1. Choose your path

| You want… | Your path | Then |
|---|---|---|
| The reference build: rotary knob, printed case | **A — carrier board** (ESP32-C3) | [Step 2](#2-path-a-the-carrier-board) |
| To use a **CYD** (ESP32-2432S028R, "Cheap Yellow Display") | **B — CYD**, touch screen | [Step 3](#3-path-b-the-cyd) |
| To use an **ES3C28P** (ESP32-S3, 2.8") | **C — ES3C28P**, touch screen | [Step 4](#4-path-c-the-es3c28p) |

All three run the same firmware and show the same screens. **The printed case of [step 8](#8-the-case) is drawn
for path A only.** From [step 5](#5-checks-before-the-first-power-up) on, the three paths meet again.

---

## 2. Path A: the carrier board

![All the parts of the carrier build, laid out](img/parts.jpg)

### 2.1 Order the parts

- [ ] **The board.** The ready-to-order project on PCBWay has the Gerbers attached:
  [PocketOBI Makita carrier on PCBWay](https://www.pcbway.com/project/shareproject/PocketOBI_Makita_18V_LXT_battery_diagnostic_tool_ESP32_C3_carrier_PCB_d090f32a.html).
  Ordering elsewhere: the settings are in [ORDERING.md](https://github.com/TheRepairforge/PocketOBI/blob/main/hardware/ORDERING.md).
- [ ] **[ESP32-C3 SuperMini](https://s.click.aliexpress.com/e/_c39VtIA1)**, with its header pins
- [ ] **[2.4" ST7789 TFT + EC11 rotary encoder](https://s.click.aliexpress.com/e/_c3gDEVBj)**, the 12-pin
  two-in-one module, with its header pins
- [ ] **Two [470 Ω resistors](https://s.click.aliexpress.com/e/_c3J3db6b)**, through-hole
- [ ] **[JST-PH 6-pin connector](https://s.click.aliexpress.com/e/_c3kkkGFF)**, for the board
- [ ] **[Makita battery connector](https://s.click.aliexpress.com/e/_c3kjHXSd)**: the orange one, with its yellow
  six-wire lead ending in a JST-PH plug
- [ ] **One flat male terminal** for `B−`: [7.8 mm](https://s.click.aliexpress.com/e/_c3p1OCxj) **or**
  [6.3 mm](https://s.click.aliexpress.com/e/_c4aShGcH). Print the connector holder of the same size.
- [ ] About 15 cm of flexible wire, for the ground
- [ ] Optional: a [2-pin screw terminal, 3.5 mm](https://s.click.aliexpress.com/e/_c3J44jCH). Without it, solder
  the ground wire straight into the board.
- [ ] The case and its hardware: [step 8](#8-the-case)

### 2.2 Check the bare board

![The bare v1.0 board, component side](img/board-back.jpg)

- [ ] The marking reads **`PocketOBI v1.0 - rev A`**.
- [ ] With the multimeter: **3V3 to GND is not a short** (the screen's `VCC` and `GND` holes).

**Got a `v2.1 - rev A` board instead?** It is the shared Makita / HiKOKI board. Build its **LXT** column: R1 and
R2 at 470 Ω, the JST-PH fitted, **R3, R4 and J4 left empty**. The v1.0 is the one validated on the Makita build.

### 2.3 What goes where

| Position | Part |
|---|---|
| R1 and R2 | **470 Ω** each (yellow-violet-brown with a gold band; five-band: yellow-violet-black-black) |
| `Battery_Interface1` | JST-PH 6-pin |
| `Battery_GND1` | 2-pin screw terminal, or the ground wire soldered in; either hole, both are GND |
| `ESP32-C3` | the SuperMini, **USB port towards the edge** marked `USB Port` |
| 12-pin row | the screen module, on the **other side** of the board |

> **Why 470 Ω and not the 4.7 kΩ seen elsewhere?** On the ESP32's 3.3 V, 4.7 kΩ is marginal. 470 Ω is the value
> this build was validated with. Measure both before you solder them.

### 2.4 Solder, in this order

1. [ ] **The header pins** on the SuperMini and on the screen module, if they came loose. Push the long ends into
   a breadboard to hold them straight, solder two opposite corners, check, then solder the rest.
2. [ ] **The JST-PH connector, the right way round.** Compare its open side and its notches with the outline
   printed on the board **before** you solder.
   > ⚠️ Fitted backwards it still accepts the plug, but `DATA` and `ENABLE` land on the wrong pins and nothing
   > ever reads. It is the easiest mistake of the whole build, and a slow one to find.
3. [ ] **The SuperMini**, on the printed side, soldered directly on the board. Then shorten the pins that stick
   out on the other side: the screen module sits there.
4. [ ] **R1 and R2**. Bend the legs behind the board to hold them, solder, cut.
5. [ ] **The screw terminal**, if you use one.
6. [ ] **The screen module.** First slip the two printed **spacers** between the board and the module: they set
   the height the case expects. Then solder the 12 pins.
7. [ ] Clean the flux. Inspect every joint, especially neighbouring pins of the SuperMini.

> **Female headers instead?** The board accepts them, and they make the modules removable. They also change the
> height of the stack: the case is designed around the soldered build above.

![The finished board: SuperMini, resistors, ground terminal and JST-PH, with the spacers holding the screen module underneath](img/board-assembled.jpg)

### 2.5 No carrier board: perfboard or loose wires

The same circuit works on a perfboard. Follow the drawing, and add the two 470 Ω resistors: one from GPIO3
(`DATA`) to 3V3, one from GPIO4 (`ENABLE`) to 3V3.

![Wiring of the SuperMini to the screen module](wiring.png)

**Next:** [step 5, the checks](#5-checks-before-the-first-power-up).

---

## 3. Path B: the CYD

![The back of the CYD: CN1 on the right edge, the two USB sockets at the bottom](cyd_board.jpg)

- [ ] A **CYD ESP32-2432S028R with two USB sockets** (USB-C and micro-USB), and its 4-pin `CN1` cable
- [ ] Two **470 Ω** resistors, the Makita battery connector and the `B−` terminal, as in
  [path A](#21-order-the-parts)

| CYD `CN1` | Goes to | And also |
|---|---|---|
| IO22 | battery `DATA` | a **470 Ω** resistor to 3.3V |
| IO27 | battery `ENABLE` | a **470 Ω** resistor to 3.3V |
| GND | battery main `B−` | |
| 3.3V | the two resistors, nothing else | |

1. [ ] Solder the two resistors at the cable end or on a small piece of perfboard. Insulate the joints.
2. [ ] Follow the labels printed next to `CN1`, **not the colours of the cable**: they do not always match.

The [CYD guide](https://github.com/TheRepairforge/PocketOBI/blob/main/docs/CYD_GUIDE.md) goes into more detail
on this board: how to recognise the right revision, touch calibration, building from source.

**Next:** [step 5, the checks](#5-checks-before-the-first-power-up).

---

## 4. Path C: the ES3C28P

- [ ] An LCDWiki **ES3C28P** (the touch version)
- [ ] Two **470 Ω** resistors, the Makita battery connector and the `B−` terminal, as in
  [path A](#21-order-the-parts)

| ES3C28P socket | Goes to | And also |
|---|---|---|
| Expand, pin 1 (IO2) | battery `DATA` | a **470 Ω** resistor to 3.3V |
| Expand, pin 2 (IO3) | battery `ENABLE` | a **470 Ω** resistor to 3.3V |
| I2C, pin 1 (3.3V) | the two resistors, nothing else | |
| I2C, pin 2 (GND) | battery main `B−` | |

> ⚠️ Take the 3.3 V from the **I2C** socket. The UART socket carries **5 V**: never use it here. Leave the I2C
> socket's other two pins (IO15, IO16) alone, the touch panel uses them.

**Next:** [step 5, the checks](#5-checks-before-the-first-power-up).

---

## 5. Checks before the first power-up

Board **unpowered**, no USB, no battery, multimeter in resistance mode.

`DATA` and `ENABLE` below are, on path A, the JST-PH pins marked **Data** (pin 5) and **Enable** (pin 1). On paths
B and C, the two wires you prepared for the battery.

| # | Between | Expected |
|---|---|---|
| 1 | 3V3 ↔ GND | not a short |
| 2 | `DATA` ↔ 3V3 | **about 470 Ω** |
| 3 | `ENABLE` ↔ 3V3 | **about 470 Ω** |
| 4 | `DATA` ↔ `ENABLE` | **about 940 Ω** (the two resistors in a row), never 0 |
| 5 | `DATA` ↔ GND, `ENABLE` ↔ GND | not a short |
| 6 | `DATA` ↔ 5V, `ENABLE` ↔ 5V | not a short |
| 7 | ground terminal or wire ↔ GND | about 0 Ω |

Path A, also check that each signal reaches the right pin of the SuperMini:

- [ ] JST-PH **Data** ↔ SuperMini pin **3**: about 0 Ω
- [ ] JST-PH **Enable** ↔ SuperMini pin **4**: about 0 Ω

**Stop at the first wrong reading.** Rows 2 and 3 at 4.7 kΩ mean the wrong resistors. Row 4 at 0 Ω is a solder
bridge.

**First power, USB only, no battery:**

- [ ] Plug the USB cable in. Nothing gets warm in 10 seconds.
- [ ] Measure **3V3 to GND: 3.2 to 3.4 V**.

The screen may stay blank or show garbage: there is no firmware yet. That is the next step.

---

## 6. Flash the firmware

Nothing to install: the firmware is flashed from the browser.

1. [ ] No battery connected. Plug the board into the computer with a **data** USB cable.
2. [ ] Open **[the PocketOBI web flasher](https://therepairforge.github.io/pocketobi/#flash)** in Chrome or Edge.
3. [ ] On the line of your board, pick a language set. You choose the language inside it later, on the device.

    | Button | Languages on the device | Boards |
    |---|---|---|
    | **Install standard** | English, Français, Deutsch, Español, Polski, Русский, Български | ESP32-C3, CYD, ES3C28P (which adds Tiếng Việt) |
    | **Install Asia** | English, 日本語, 한국어, Tiếng Việt, 简体中文, 繁體中文 | ESP32-C3, CYD |

4. [ ] Choose the board's port in the browser's list, click **Install** and confirm. Wait for the end. Leave
   **Erase device** unticked for an update: it wipes your settings.
5. [ ] The board restarts on a splash screen, then the **Launcher**. Pick your language in
   **Tools > Settings**. The **About** screen shows the version.

![Launcher](https://therepairforge.github.io/assets/img/screens/po-launcher.png)

**Moving around.** Path A: turn the knob to move, push it to select; the button next to it goes back, and held
down it returns to the Launcher. Paths B and C: tap an item to open it, tap the title bar to go back. If taps
land in the wrong place on the CYD, run **Tools > Settings > Calibrate touch** once.

**Board not detected?** ESP32-C3: hold **BOOT** while plugging it in. ES3C28P: hold BOOT, press RESET, release
BOOT. On Windows, the CYD may need the **CH340** USB driver. And try another cable: many only charge.

**Prefer the command line?** The firmware files are in the
[latest release](https://github.com/TheRepairforge/PocketOBI/releases/latest), and the
[README](https://github.com/TheRepairforge/PocketOBI#readme) explains esptool and building from source.

---

## 7. The battery side

Two things touch the battery: the **orange connector** (`DATA` and `ENABLE`) and **one flat male terminal**
(`B−`). On path A both sit in the small printed **connector holder**. On paths B and C you can use the same
holder and battery part, or any LXT adapter: the checks below are the same.

1. [ ] **Find `B+` first, so you can stay away from it.** Multimeter on DC volts, black probe on the battery's
   main `B−` terminal, red probe on the contacts in turn. The ones at **about 18 to 20 V are `B+`**.
2. [ ] Strip the ground wire and crimp it onto the flat terminal, or solder it and close the tabs with pliers.
   Pull on it: it must hold.
3. [ ] Push the **flat terminal** into its slot in the holder until it is held.

   ![The ground terminal pushed into its slot in the holder](img/holder-ground.jpg)

4. [ ] Push the **orange connector** into its opening: its lip goes into the recess and its tab locks. It must
   not move, since it takes the effort each time you clip a battery on.

   ![The orange connector and the ground terminal in the holder, wires on the inside](img/holder-connector.jpg)

5. [ ] Slide the holder into the **battery part** of the case. It only fits one way.

   ![The holder in the battery part, with its two leads](img/case-battery-part.jpg)

**Check, before any battery:**

- [ ] The flat terminal lines up with the battery's **`B−`**, not `B+`. Look at it against the battery before you
  slide it on.
- [ ] No wire goes to the battery's main `B+` terminal.

> **Do not trust the numbers moulded in the orange connector.** Some are counted from the other end, so `DATA`
> looks like it is on 6 and `ENABLE` on 2. Go by the board: **Data** and **Enable** as printed next to the
> JST-PH.

---

## 8. The case

The printed case is for **path A**.

| Print it yourself | No printer |
|---|---|
| [Printables model 1833871](https://www.printables.com/model/1833871-pocketobi-makita-18v-lxt-battery-diagnostic-tool-c) | [Printed on PCBWay](https://www.pcbway.com/project/shareproject/PocketOBI_enclosure_3D_printed_case_for_the_Makita_18V_LXT_battery_diagnostic_cb6f891f.html) (keep only the connector holder of your size) |

You need: the top shell, the middle part, the battery part, two board spacers, the button cover, and **one**
connector holder, 7.8 or 6.3 mm, to match your terminal. Plus:

- [ ] Eight [M3 brass threaded inserts](https://s.click.aliexpress.com/e/_c3JQ7a4D), M3 × L5 × OD4
- [ ] [M3 screws](https://s.click.aliexpress.com/e/_c37s8yDR): **six of 16 mm** and **two of 10 mm**

Put it together:

1. [ ] **Set the inserts**, four in the top shell and four in the middle part. Rest the insert on its hole and
   press gently with the hot iron until it sits **slightly below** the surface, never proud of it: the parts
   would not close.

   ![An insert set in the top shell](img/case-insert.jpg)

2. [ ] **Lay the screen module in the top shell**, in its four slots, screen facing out.
3. [ ] **Put the middle part on**, without pinching the spacers, and screw it to the top shell with **four 16 mm
   screws**.

   ![The board in the shell, with the middle part on: the ground terminal and the JST-PH stay reachable](img/case-board-in.jpg)

4. [ ] **Connect the ground wire** to the ground terminal (either hole) and tighten. Pull on it gently.
5. [ ] **Plug the yellow lead** into the JST-PH.

   ![The battery part open next to the board, ground wire connected](img/case-ground-wire.jpg)

6. [ ] **One last check, with the multimeter:** the flat terminal ↔ the board's GND (the SuperMini's USB shell will do):
   **under 1 Ω**.
7. [ ] Tuck the long yellow lead inside and close the battery part, with the **two 10 mm screws** and the **last
   two 16 mm screws**. The depth of each hole tells you which length goes where. Never force: a screw
   that stops early is in the wrong hole.
8. [ ] **Press the button cover in** around the knob, with a small drop of super glue if it is loose, then fit the knob
   and the button cap.

---

## 9. Your first reading

![The finished reader on a BL1860B](img/finished.jpg)

1. [ ] Power the reader from USB: a computer, a charger or a power bank.
2. [ ] Slide the battery on. There is nothing to press on a Makita battery.
3. [ ] Pick **Battery** in the Launcher. The reading and its verdict come within a couple of seconds.
4. [ ] Turn the knob (or tap the edges of the screen) to page through **Overview → Health → Identity**. Push the
   knob (or tap the middle) to read again.

![Battery overview](https://therepairforge.github.io/assets/img/screens/po-battery-overview.png)

**Sanity check:** measure the battery's main terminals with the multimeter. The pack voltage on the screen should
be close to it.

**`Comm error`?** Go to [step 12](#12-troubleshooting). On a first build it is nearly always the wiring.

---

## 10. Reading the verdict

| Verdict | What it means | What you do |
|---|---|---|
| **HEALTHY** (green) | Nothing wrong measured now. | Use the battery. |
| **UNLOCK** (yellow) | The charger lock is set, and nothing measured says the battery has a real fault. | Try the unlock, [step 11](#11-the-unlock). |
| **RESET ERROR** (yellow) | Only the battery's error flag is set. | **Tools > Reset error**. |
| **LOCKED** (yellow) | A locked 14.4 V battery. | Nothing from here: these are read only. |
| **POSSIBLE HW FIX** (orange) | A cell is low (2.0 to 2.5 V), or the two temperatures disagree by more than 10 °C. | Look closer before you trust it: the Health page says what was found. |
| **HARDWARE FIX** (red) | A cell under 2.0 V, more than 0.30 V between cells, a failed temperature sensor or a broken sense wire. | No unlock. A sensor or a wire can be repaired; a dead cell usually means the battery is done. |

![Battery health page](https://therepairforge.github.io/assets/img/screens/po-battery-health.png)

The **Condition** percentage is our own estimate, worked out from the charge count. It is not a capacity
measurement. The exact rules behind each verdict are in the
[README](https://github.com/TheRepairforge/PocketOBI#readme).

---

## 11. The unlock

Only on an **UNLOCK** verdict. This is the step that **writes** to the battery.

1. [ ] From the Launcher, open **Repair**. The first screen gives the diagnosis.
2. [ ] **Unlock pack?** Push the knob to confirm, turn it to cancel. On a touch screen, only the **Unlock** button
   writes. Nothing is written before you confirm.
3. [ ] **Leave the battery on** while it works.
4. [ ] The reader reads the battery again and shows the lock **before** and **after**: **UNLOCKED** or
   **STILL LOCKED**. **NOT RE-READ** means the result could not be checked: seat the battery again and read it.

![Confirm](https://therepairforge.github.io/assets/img/screens/po-confirm-unlock.png)

What it never does:

- It does not write to a battery whose reading is incomplete, or that was swapped since the diagnosis.
- It does not clear the battery's failure code.
- It does not turn a bad battery into a good one. **If it locks again, the fault is real:** stop there, and do not
  keep unlocking it.

---

## 12. Troubleshooting

| What you see | Look at |
|---|---|
| **NO RESPONSE** | In this order: slide the battery off and on again. Ground: flat terminal ↔ board GND under 1 Ω, and the terminal really touching `B−`. The two 470 Ω resistors: rows 2 and 3 of [step 5](#5-checks-before-the-first-power-up). `DATA` and `ENABLE` swapped: the most common cause. On path A, check the JST-PH is not soldered backwards. |
| **NO RESPONSE**, wiring all good | Try a second battery. If that one reads, the first battery's own board is not answering. |
| **READ INCOMPLETE** | A poor contact. Seat the battery again and read it once more. Coming back often: the ground wire or a joint. |
| **PACK CHANGED** | The battery is not the one that was diagnosed. Read it again, then start the repair again. |
| The unlock says **NOT SUPPORTED** | An older battery type. It can be read, not unlocked. |
| The battery unlocks, then locks again | The battery's own board found a real fault. It is usually right. |
| The flash fails or the board is not seen | A data cable (try another one)? On the C3, hold BOOT while plugging in. |
| The screen stays blank after a good flash | The 12 joints of the screen module, then `VCC` and `GND`. Then check that you picked the right board in the flasher. |
| CYD: the image is mirrored | Some CYDs carry an ILI9341 screen instead of the ST7789. The [CYD guide](https://github.com/TheRepairforge/PocketOBI/blob/main/docs/CYD_GUIDE.md#the-image-is-mirrored-text-reads-right-to-left) says which build to flash. |
| The verdict surprises you | Read the Health page: it gives the reason. Then [open an issue](https://github.com/TheRepairforge/PocketOBI/issues) with the battery model and a photo of the screens. |

![Comm error](https://therepairforge.github.io/assets/img/screens/po-comm-error.png)

More cases, with the measurements to take:
[TROUBLESHOOTING.md](https://github.com/TheRepairforge/PocketOBI/blob/main/TROUBLESHOOTING.md).

---

## 13. Going further

- **On a PC:** [PackScope](https://github.com/TheRepairforge/PackScope/releases/latest) reads the battery through
  the device and keeps a history of every reading. Turn on **Tools > PC bridge** first.
- **Watch it built:** [the build video](https://youtu.be/8Qe2dTXrJ8g?t=238).
- **See it working:** [three locked batteries](https://youtu.be/57KsQQ7-Qd0), and
  [a temperature sensor repair](https://youtu.be/Fxc9aUqT9bo).
- **The project page:** <https://therepairforge.github.io/makita-lxt/>
- **The source, the wiring reference, the build from source:** <https://github.com/TheRepairforge/PocketOBI>
- **Support the project:** [Ko-fi](https://ko-fi.com/therepairforge)

PocketOBI is free and source-available for non-commercial use (PolyForm Noncommercial 1.0.0). Built by The Repair
Forge, on the protocol work of Open Battery Information (Martin Jansson, MIT). The case is a remix of
[Yanev's Makita battery adaptor](https://www.printables.com/model/247856-makita-battery-adaptor-xt60-obi),
CC BY-SA 4.0.
