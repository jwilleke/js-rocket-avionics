# LiPo battery

__One battery feeds both MCUs.__ __103 minutes from full to the first brownout__ at full load — timed on the bench, ~290 mA average ([#8](https://github.com/jwilleke/js-rocket-avionics/issues/8)).

## The part

| | |
|---|---|
| Body | __29 × 36 × 4.75 mm__ — verified against the part, 2026-09-07. __36.6 mm long with the lead taped over its end__ (operator, 2026-09-16), which is what the sled's cage is sized to — [PCB-carrier.md](../PCB-carrier/PCB-carrier.md#low-side--faces-90-the-web) |
| Mass | __10.9 g__ with its pigtail — weighed. Adafruit's label says 10.5 |
| Leads | __80 mm__ measured, JST-PH. Adafruit's page says 102 — __the 80 is what governs__ |
| Output | 500 mAh at 3.7 V nominal |
| Vendor | [Adafruit 1578](https://www.adafruit.com/product/1578) |

__It is the largest single object in the nose__, and until 2026-09-07 this page recorded no dimension at all, so nothing about packaging could be settled.

### Reading the charge with a meter

__Neither XIAO can tell you__ — `BAT+`/`BAT−` are bare pads with no divider, and Meshtastic's battery figure is a placeholder. A multimeter across the battery's plug can.

__Measure it resting:__ unplugged from everything for at least a minute. Charging pushes the reading up and a load pulls it down, and a battery taken off a load keeps creeping back up for an hour or so.

| Resting voltage | Roughly | |
|---|---|---|
| __4.20 V__ | __full__ | the charger's limit. Its light goes out here |
| 4.05 V | ~85% | |
| 3.95 V | ~75% | where the #8 run started |
| 3.80 V | ~50% | __store it here__ if it will sit for weeks — a LiPo ages fastest held full |
| 3.70 V | ~30% | the "3.7 V" on the label is the average over a discharge, not a charge level |
| 3.60 V | ~15% | |
| 3.50 V | ~5% | where the #8 run ended, after 67 minutes at full load |
| below 3.4 V | empty | recharge now |
| __3.0 V__ | __never go below__ | a LiPo taken deeply flat may not come back. __Left connected after the timed run, it reached 2.77 V__ within ~5 hours |

__Approximate__ — the curve varies with the battery, its age and temperature, and it is flattest in the middle, so a 0.05 V difference there is a lot of charge. Read the ends of the table with more confidence than the middle.

__Charging, measured on the bench__ (2026-09-12), through XIAO-ESP32S3-cam's USB with XIAO-ESP32S3-lora unplugged — an inline USB power meter on the cable:

| USB meter, 5.15 V | Current |
|---|---|
| XIAO-ESP32S3-cam + charging the battery | __~200 mA__ |
| XIAO-ESP32S3-cam alone, idle, battery unplugged | __~83 mA__ (0.081–0.086 A) |
| __So the charger puts in__ | __~115–120 mA__ — a little above Seeed's 100 mA for the Sense |

| Time | Resting voltage |
|---|---|
| 16:23 | 3.50 V — charging starts |
| 16:49 | 3.57 V |
| 17:32 | 3.64 V — ~15–20% |
| 18:43 | __3.83 V__ — ~55%, after ~2 h 20 min of charging: ~115 mA × 2.3 h ≈ 270 mAh, which fits |

__Empty to full is about 4.5 hours__ at that rate, the slow top-off included. With XIAO-ESP32S3-lora also drawing, it levels off at __about 3.89 V__ and never fills ([One charger on the battery](#one-charger-on-the-battery)).

__Runtime, timed from full__ (2026-09-12): charged to __4.17 V__, both boards on it through the harness, XIAO-ESP32S3-cam running `soak-power` flat out and XIAO-ESP32S3-lora sending a Range Test packet every 15 s. __XIAO-ESP32S3-cam browned out after 6 161 s — 102.7 minutes__ — then restarted over twenty times as the battery collapsed ([#8](https://github.com/jwilleke/js-rocket-avionics/issues/8)). About 290 mA average.

> __Unplug the battery as soon as a run — or a flight — is over.__ Stock Meshtastic cannot switch itself off, so a powered rocket drains the battery past the 3.0 V floor. Left connected overnight after the timed run, it read __2.77 V__. It recovered: charged through XIAO-ESP32S3-cam's USB, it read __4.06 V__ by 08:17 on 2026-09-13. __Owed: re-measure it at rest after a day disconnected__ — a battery run that low can lose capacity or self-discharge; a clear drop means retire it.

__Measure the battery, not the pigtail.__ With the battery unplugged and USB in, the XIAO's BAT pigtail read __4.03 V__ — that is the charger idling with nothing to charge, looking for a battery (the same reason its light flashes), not a charge level.

### Where it goes — behind the carrier

__Decided__ (operator, 2026-09-14; position B2 chosen 2026-09-15): behind the carrier's low face, in the ElectronicsSled's cage against the web, 5.25 mm off the board. [PCB-carrier.md](../PCB-carrier/PCB-carrier.md#low-side--faces-90-the-web) owns the position and every number in it. __Superseded:__ flat on the sled's D-flat at nose z 125–161 (2026-09-07/08) — its forward corners met the Nosecone wall.

What that decides on this side:

- __The lead leaves the battery's aft end__ and runs to below the sled, to the Y-cable, where it unplugs for the charger (operator, 2026-10-11) — [The Y-cable](#the-y-cable)
- __The battery is not reachable without pulling the sled; its plug is.__ Changing the battery means the M3 × 55 out and the sled pushed out of the nose ([#1](https://github.com/jwilleke/js-rocket-avionics/issues/1)). Charging does not: the battery is unplugged below the sled and charged on its own charger — [LiPo-charger.md](../LiPo-charger/LiPo-charger.md)
- __Something restrains it, never its lead__ — a foam spacer in the 4.25 mm to the web, or ties clear of the modules; still owed. Never clamp the pouch

## Distribution

The battery plugs into a __Y-cable__. One leg plugs into the __soldered pigtail__ on XIAO-ESP32S3-cam's underside BAT pads (operator, 2026-10-11). The pigtail is forced, not chosen: __BAT+/BAT− are not on the castellated edge__, so the battery cannot reach a XIAO through the headers.

__XIAO-ESP32S3-lora is fed through its `5V` header pin, not its BAT pads__ (operator, 2026-12-14, [#41](https://github.com/jwilleke/js-rocket-avionics/issues/41)). Through its BAT pads it lost ~1 V and would not boot, and the pads are under the soldered-down module, so they cannot be reworked. The Y-cable's other leg feeds the `5V` pin by a wire soldered on the carrier's back face: __+ only__, its − taped over. XIAO-ESP32S3-lora's own BAT pigtail stays unplugged.

- __Ground reaches XIAO-ESP32S3-lora through the carrier's ground copper__, from XIAO-ESP32S3-cam's battery lead. So __XIAO-ESP32S3-lora runs only while XIAO-ESP32S3-cam's lead is plugged in__
- __It runs to the bottom of the battery.__ On battery alone it beaconed from 3.66 V down to 3.38 V, where the run was stopped to protect the battery (2026-12-14). The drop from the `5V` pin to its regulator does not stop it

- __Solder the pigtails before the XIAO goes onto its headers.__ Not before the expansion board — that mates to the *front* face and never covers the pads. What covers them is the __carrier__, at the header's 2.50 mm, and the breadboard does the same on the bench. Faces and evidence in [XIAO-ESP32S3-cam.md](../XIAO-ESP32S3-cam/XIAO-ESP32S3-cam.md#which-face-carries-what--settled-off-seeeds-two-drawings-and-the-stack-itself)
- __Never plug USB into XIAO-ESP32S3-lora with the battery connected.__ Its `5V` pin is wired to the battery's + lead, so USB 5 V would go straight onto the battery with no charger in between. Flash and test it with the battery unplugged — [One charger on the battery](#one-charger-on-the-battery)
- __XIAO-ESP32S3-cam's `5V` pin has no voltage on battery power__ — nothing can be fed from it
- __Reversing a LiPo into a XIAO destroys it__ — [design.md](../../docs/design.md) requires the pigtail polarity be silkscreened. Seeed's wiki: __BAT− is the pad nearer the USB-C__
- __The battery is mechanically restrained, never hangs off its lead.__ On the sled that is the cage and tape. __A plug is a connector, not a mount__

### The Y-cable

![The bench join harness: one JST plug for the battery, soldered and heat-shrunk into two plugs, one for each XIAO's pigtail](pigtail-joinharness.jpg)

__Built for the bench on 2026-09-12, and the flight harness from 2026-10-11__ (operator): one plug takes the battery, and two plugs take the XIAOs' pigtails. Each joint is under its own heat-shrink. The carrier never had to carry the battery after all. Since 2026-12-14 only XIAO-ESP32S3-cam's leg goes to a pigtail; the other leg's + feeds XIAO-ESP32S3-lora's `5V` pin ([Distribution](#distribution)).

> __The battery's JST and the XIAO pigtails' JSTs are wired opposite ways.__ Mated as bought, red met black. The harness is built with its wires crossed to correct it, and was checked with a meter — 3.95 V at each XIAO plug, red positive. __JST-PH housings do not fix a polarity__, and two parts that both look right can disagree. Check with a meter, every new cable — the charger's plug too ([LiPo-charger.md](../LiPo-charger/LiPo-charger.md#check-the-polarity-before-the-first-charge)).

### One charger on the battery

__Only XIAO-ESP32S3-cam's charger is on the battery.__ Until 2026-12-14 both XIAOs' BAT pads were, which put two chargers in parallel on one pack. XIAO-ESP32S3-lora is now fed through its `5V` pin ([Distribution](#distribution)), which is its charger's input, not its output.

The charger is an __SGM40567-4.2__, a linear charger with a 4.2 V limit. Seeed's wiki gives __100 mA fast / 0.9 mA trickle__ for the Sense. This is unverified here: the part number is from Seeed's forum, not read off the schematic.

__Never plug USB into XIAO-ESP32S3-lora with the battery connected.__ Its `5V` pin is wired to the battery's + lead, so USB 5 V would go straight onto the battery with no charger in between. That is the one way this wiring can hurt the battery. Flash and test XIAO-ESP32S3-lora with the battery unplugged.

__Charging through XIAO-ESP32S3-cam's USB-C, the service port, leaves XIAO-ESP32S3-lora running from the battery.__ Its whole draw (ESP32-S3, Wio-SX1262, L76K) comes out of the cam's charger along with the charge current. Two consequences:

- __It levels off at about 3.89 V__, roughly 60%, and never fills (operator, 2026-12-15, [#41](https://github.com/jwilleke/js-rocket-avionics/issues/41)). The charger's output and the boards' draw balance there. The external charger takes the same battery to __4.2 V__
- __The charger never terminates__, so its red LED never goes out. The usual "charged" signal does not exist here. It cannot overcharge: the 4.2 V limit is the charger's own

Before the `5V` wire it did not charge at all: on 2026-09-12, both boards on their BAT pads, the battery fell from 3.5 V to 3.4 V in 1 h 25 min of "charging" ([#8](https://github.com/jwilleke/js-rocket-avionics/issues/8)).

__So the battery is charged on its own__, unplugged from both XIAOs — [LiPo-charger.md](../LiPo-charger/LiPo-charger.md) ([#30](https://github.com/jwilleke/js-rocket-avionics/issues/30), under the charging epic [#32](https://github.com/jwilleke/js-rocket-avionics/issues/32)).

__USB into XIAO-ESP32S3-cam with the battery connected powers both boards.__ Unplugging its USB does not power the stack down while the battery is in — which is why the microSD, jammed by a reset mid-write, stayed jammed until everything was unplugged (2026-09-12).

### The pigtail is the fragile part, and the solder joint must not be the anchor

__`BAT+`/`BAT−` are 2.3 × 1.3 mm pads.__ That is an electrical connection, not a structural one. If the joint is what holds the wire, boost and landing put the load into the pad, and __the pad lifts__ — taking the copper with it and leaving nothing to re-solder to.

So the wire is anchored to the board, and the joint carries current only:

- __28–30 AWG fine-stranded, silicone insulated. Never solid core.__ Solid wire work-hardens and snaps at exactly this kind of joint; stranded silicone stays flexible and takes vibration without transmitting it
- __Bond the wire to the PCB 3–5 mm from the pad__, with UV-cure or two-part epoxy. __This is the actual fix__ — everything else on this list is secondary to it. It puts the flex point in the free wire instead of on the copper
- __Leave a service loop.__ Slack, so nothing is ever in tension. A taut pigtail is a pigtail under load whenever anything moves
- __Dress it through the 2.50 mm gap__ between the XIAO's back face and the carrier — clear of the header pins, and not lying on carrier copper. Route and tack it __before__ the XIAO goes down; there is no access afterwards
- __Conformal coat over the finished joint__, after bench testing, with the rest of the board
- __`+` silkscreened at each pigtail's anchor holes__ for the red wire — reversing a LiPo into a XIAO destroys it

> __A broken pigtail is silent.__ With both `3V3` pins on the same plane, the surviving regulator back-feeds the dead module and the rocket still works — so the first failure hides the fault and only the second one grounds you. __Inspect both joints as a step, rather than waiting to be told about them.__ It is also the strongest argument for keeping the plane tie until [#8](https://github.com/jwilleke/js-rocket-avionics/issues/8) says otherwise.

__No connector at the pad end.__ A connector there would put mass and leverage on the weakest joint in the assembly, which is the opposite of what is wanted. The disconnect belongs at the far end.

__At the far end, each pigtail goes through two holes directly behind its XIAO and is soldered on the carrier's far side__ — decided, operator 2026-09-13 ([#14](https://github.com/jwilleke/js-rocket-avionics/issues/14)). The bench JST plug is cut off; the XIAO pads are never re-soldered. The battery itself plugs into the carrier's JST. Holes, labels and the assembly order — pigtails before the sensors, which sit over the holes — are in [PCB-carrier-design.md](../PCB-carrier/PCB-carrier-design.md#the-xiao-pigtails-go-through-holes-behind-each-xiao--decided-in-the-generator).

## The known risk, observed: no brownout at bench load

[BOM.md](../../docs/BOM.md) accepts a coupling failure in writing: __*"a camera brownout on B can disturb A."*__ [design.md](../../docs/design.md) repeats it — separate batteries would isolate the boards but cost ~8 g the mass budget cannot afford.

__Measured on the bench, 2026-09-12 ([#8](https://github.com/jwilleke/js-rocket-avionics/issues/8)): neither board reset.__ Both boards on this battery through the join harness, XIAO-ESP32S3-cam running `soak-power` flat out — 82 925 capture-and-write cycles in __67 minutes__, 1.8 GB to the card — and XIAO-ESP32S3-lora transmitting a Range Test packet every 15 s. The battery went from __3.95 V to ~3.5 V resting__, nearly empty, which is the partly-discharged case this risk is about. XIAO-ESP32S3-cam's reset history and XIAO-ESP32S3-lora's uptime both show one unbroken run.

__Verdict: coupling acceptable at bench load; no decoupling added and no second battery.__ Repeat it on the carrier — its copper and shared ground differ from two breadboards and a harness — and once from a full charge to time the runtime.

__If decoupling is the answer it lands in the layout before the board is ordered__, not after.

## Rejected

__An 18650__ would put nose mass near the ~65 g weathercock limit.

---

Part numbers, vendors and masses live in [BOM.md](../../docs/BOM.md), which is the single source of truth for both. Purchase history is in [shopping-list.md](../../docs/shopping-list.md); the reasoning is in [design.md](../../docs/design.md).
