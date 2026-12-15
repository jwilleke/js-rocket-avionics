# js-rocket-avionics

Carrier PCB and flight firmware for the [js-rocket](https://github.com/jwilleke/js-rocket) electronics sled.

__This is one candidate payload for the rocket, not *the* payload.__ The rocket flies on ballast alone. The interface it has to satisfy — 40.0 mm bore × 150 mm, an M3 × 55 retainer at nose z 15, a ~50 g mass ceiling, an optional camera port — is [`js-rocket/docs/payload-bay.md`](https://github.com/jwilleke/js-rocket/blob/main/docs/payload-bay.md), and that is the only page in that repo this project depends on.

__Flying the rocket, not building it? Read [docs/using-avionics.md](docs/using-avionics.md)__ — what the electronics do, and what to do before, during and after a flight. Everything below is for builders.

Separate from the rocket repo on purpose: `js-rocket` is geometry and documentation with no code, no package manager and no dependencies, and its `CLAUDE.md` says so explicitly. Copper, firmware and __the design record — every decision and why, in [docs/design.md](docs/design.md)__ — live here instead.

__Why it is built this way is in [docs/design.md](docs/design.md).__ __Every part this project needs is in [docs/BOM.md](docs/BOM.md), which is the single source of truth for part numbers and weights__ — plus what each part is, which board it serves, and what was rejected. __What to change next time, and what can be bought ready-made, is in [docs/next-electronics.md](docs/next-electronics.md).__ __What was actually bought is in [docs/shopping-list.md](docs/shopping-list.md)__ — orders, costs, arrival status. The printed sled that carries these boards, and the [PayloadAdapter](https://github.com/jwilleke/js-rocket/blob/main/docs/3d-printed-parts/payload-adapter.md) it loads through, are rocket parts and stay in [js-rocket](https://github.com/jwilleke/js-rocket).

__Status: one two-sided board ([PCB-carrier-design.md](hardware/PCB-carrier/PCB-carrier-design.md)), placed, netted and routed. DRC: 0 violations, 0 unconnected.__ The generator routes the signal nets itself ([`carrier_router.py`](hardware/scripts/carrier_router.py), [#15](https://github.com/jwilleke/js-rocket-avionics/issues/15)); ground and 3.3 V reach every pad through the two inner planes. What the board is, both sides with a drawing, is [hardware/PCB-carrier/PCB-carrier.md](hardware/PCB-carrier/PCB-carrier.md).

> __Do not order it yet.__ Left before ordering: the reprinted fit mock, fitted, and the pre-order review — regenerate the fabrication files from this board and read its connections back ([#16](https://github.com/jwilleke/js-rocket-avionics/issues/16)).

## What a flight records

__Planned, not yet written.__ The recorder firmware on XIAO-ESP32S3-cam is __not started__ — today a flight would record nothing. The GPS is not recorded at all; its only copy is what the ground receiver hears.

| Data | From | Recorded? | Where it ends up |
|---|---|---|---|
| Acceleration and rotation | [LSM6DSO32](hardware/LSM6DSO32/LSM6DSO32.md), XIAO-ESP32S3-cam | __planned__ — 500 Hz, read from the sensor's FIFO | PSRAM through the flight (~900 KB a minute), __written to microSD in slices as it goes__ |
| Pressure, so altitude | [BMP388](hardware/BMP388-barometer/BMP388-barometer.md), XIAO-ESP32S3-cam | __planned__ — in the same log | the same |
| Video | OV3660 on the [Sense camera board](hardware/Sense-camera-board/Sense-camera-board.md), XIAO-ESP32S3-cam | __planned__ — from launch, with a few seconds before it, until landing is detected; idle on the pad | microSD, as it records |
| Position and GPS altitude | [L76K-GNSS](hardware/L76K-GNSS/L76K-GNSS.md), XIAO-ESP32S3-lora | __no__ — broadcast over LoRa by stock Meshtastic every so often, stored nowhere on the rocket | the ground receiver and the phone on it — [#23](https://github.com/jwilleke/js-rocket-avionics/issues/23), ordered 2026-09-11 |

__Two things that follow:__

- __A reset of XIAO-ESP32S3-cam in flight loses the slice of the sensor log not yet on the card__ — the rest is already written. Whether the shared battery browns it out is [#8](https://github.com/jwilleke/js-rocket-avionics/issues/8)
- __The sensor log has no GPS in it.__ The two XIAOs share power and nothing else, so position and motion are never in one record

Why the log sits in PSRAM rather than going straight to the card: [design.md](docs/design.md#data-path--why-the-log-lives-in-psram).

## The interface to the sled

__One board on the PayloadSled's centre line__, hanging off the web on two standoffs: the tall side (both XIAO stacks) faces 270°, the camera port; the low side (sensors, standoffs) faces 90°, the web. The sled side is [js-rocket#99](https://github.com/jwilleke/js-rocket/issues/99), which moves the web toward 90° and drills it at the standoffs. __Change these and the sled changes.__

| | Value |
|---|---|
| Board | __24.0 × 115.7 mm__, aft end at nose z 25.4, forward end 141.1 |
| Thickness | __1.6 mm__, 4 copper layers — OSH Park's only 4-layer thickness |
| Corner radius | 2.0 mm |
| Standoffs | __2 plain M3 holes__ (3.2 mm) at board (x, y) __(12.0, 4.0)__ and __(16.5, 110.5)__ — nose z 29.4 and 135.9, neither under a module. A __female-female M3 hex standoff__, 10 mm, between the board's low face and the web, a screw into it from each side, as on the fit mock — nothing soldered |
| XIAO-ESP32S3-cam centre | board y __18.0__ (nose z 43.4), under the camera pad |
| XIAO-ESP32S3-lora centre | board y __41.4__ (nose z 66.8), turned 90° |

Board x runs across the board, y from the aft end, forward positive, in KiCad's top view (the tall side). Everything above is read out of the generated board by `gen_carrier.py`; the gerbers in `fab/` predate it ([#16](https://github.com/jwilleke/js-rocket-avionics/issues/16)).

__Why 24 mm wide.__ It matches the web. The sensors fit across it or hang just past its edges, below the web — [PCB-carrier.md](hardware/PCB-carrier/PCB-carrier.md#low-side--faces-90-the-web).

__Why 115.7 mm long.__ The camera fixes the cam XIAO at the aft end, and the tall side then carries the lora XIAO, the L76K-GNSS, the data-link jumpers and the buzzer end to end. The low side carries the battery as well as the sensors (layout B2, 2026-09-15): LSM6DSO32 aft, the battery behind the lora XIAO and the L76K, the BMP388 forward of it, turned across the board under the buzzer ([#36](https://github.com/jwilleke/js-rocket-avionics/issues/36)). 90.4 mm until the battery moved onto the board.

__Why 1.6 mm.__ It is the only thickness OSH Park makes a 4-layer board in — "63mil (1.6mm) nominal". The 1.0 mm this page carried until 2026-09-15 was never checked against the fab; the operator caught it on the printed fit mock ("looks too thin"). It is also the better board: the standoffs are now __106.5 mm apart__ (81 before 2026-09-15), and 1.6 mm is __about 4× as stiff__ as 1.0 over that span (stiffness goes as thickness cubed). The low face — the standoffs' face — stays at r 0.5, so the sled does not change; the tall side moves __0.6 mm toward 270°__. What that costs across the bore is in [PCB-carrier-design.md](hardware/PCB-carrier/PCB-carrier-design.md#across-the-bore)

## The XIAO stack

__The expansion board — Sense or Wio-SX1262 — sits above the XIAO__, on the B2B connector on its front face. The XIAO stands on __two standard 7-pin headers__, ~2.50 mm, onto the board. No cutout and no tall stacking headers are needed. Stack heights and the fit across the bore are in [docs/design.md](docs/design.md#headers-and-the-expansion-board-on-top).

## Connections

There is __no schematic file__. Nets are assigned to pads directly in the generator, which is more robust than hand-authoring schematic s-expressions for 11 nets and keeps one generator as the single source of truth. The cost is no ERC and no drawn diagram — so this table *is* the wiring diagram. __Keep it in step with `gen_carrier.py`.__

| Net | From | Also reaches |
|---|---|---|
| `GND` | both XIAOs, pin 13 | In1 plane, every module |
| `+3V3` | XIAO-ESP32S3-cam pin 12 __only__ | In2 plane; LSM6DSO32 `VIN`; BMP388 `VIN` __and `CS`__ (I2C mode, [#19](https://github.com/jwilleke/js-rocket-avionics/issues/19)) |
| `+3V3_LORA` | XIAO-ESP32S3-lora pin 12 | the L76K-GNSS's `3V3` only — __kept off the plane__, so the two regulators are never paralleled |
| `SDA` | cam __D4__ (pin 5, GPIO5) | LSM6DSO32, BMP388 |
| `SCL` | cam __D5__ (pin 6, GPIO6) | LSM6DSO32, BMP388 |
| `BUZZER` | cam __D0__ (pin 1, GPIO1) | one buzzer lead (`TP_BUZ`); the PS1240 sits on the tall side's forward end |
| `BUZZER_B` | cam __D2__ (GPIO3) | the other buzzer lead (`TP_BUZ_G`), driven in opposite phase to `BUZZER` for about +6 dB ([#25](https://github.com/jwilleke/js-rocket-avionics/issues/25)) |
| `GPS_TX` | lora __D6__ (pin 7, GPIO43) | the L76K-GNSS's pad at the D6 position, which is the module's __RX__ |
| `GPS_RX` | lora __D7__ (pin 8, GPIO44) | the L76K-GNSS's pad at the D7 position, which is the module's __TX__ |
| `LINK_GPS` | the GPS link's 2-pin header, pin 2 (pin 1 is on `GPS_RX`) | its 1 kΩ, whose far end is `GPS_CAM` |
| `LINK_EVT` | the event link's 2-pin header, pin 1 | its 1 kΩ, whose far end is `EVT_CAM` |
| `GPS_CAM` | XIAO-ESP32S3-cam __D1__ (GPIO2) | the GPS link's 1 kΩ: the cam XIAO hears the GPS ([#26](https://github.com/jwilleke/js-rocket-avionics/issues/26)) |
| `EVT_CAM` | XIAO-ESP32S3-cam __D3__ (GPIO4) | the event link's 1 kΩ: event text out |
| `EVT_LORA` | XIAO-ESP32S3-lora __D1__ (GPIO2) | the event link's 2-pin header, pin 2: Meshtastic's Serial module receives here. Stock Meshtastic leaves D1 free ([#26](https://github.com/jwilleke/js-rocket-avionics/issues/26)) |

`GPS_TX` and `GPS_RX` are named from the XIAO's side. __Wire the L76K-GNSS by position, never by its silkscreen word__ — [L76K-GNSS.md](hardware/L76K-GNSS/L76K-GNSS.md#pinout--from-seeeds-schematic-not-the-listing).

### The pin map, and an error worth not repeating

The KiCad footprint numbers its pads 1–14 with no signal names, DIP-style — 1 at top-left, down to 7 at bottom-left, 8 at bottom-right, up to 14 at top-right. Seeed's pinout gives the meaning:

```text
pin  1  2  3  4  5  6  7   8  9  10  11   12   13   14
sig  D0 D1 D2 D3 D4 D5 D6  D7 D8 D9  D10  3V3  GND  5V
```

An earlier revision of the generator put GPS on pins 6/7 and I2C on 4/5 — which are __D5/D6 and D3/D4, every one off by one__. Caught by reading the mapping back out of the saved board rather than trusting the script's own output. The generator now names pins (`XIAO_PIN["D6"]`) so the numbers never appear by hand.

__Each 1×7 header numbers its own pads 1–7.__ The second row's pad 1 is XIAO pin 8, at the far end, so `xiao_pin = pad + 7` running back toward the USB-C. This file once said `15 − pad`, which is [#18](https://github.com/jwilleke/js-rocket-avionics/issues/18)'s mirrored row, written down as the rule.

## The GPS is an L76K

The MAX-M10S was rejected on 2026-08-06: __44.2 × 30.5 mm — wider than this 24 mm board — and ~$60__. The chosen part is Seeed's __L76K GNSS for XIAO (109100021)__ — 18 × 21 mm, UART on __D6/D7__. It takes its own footprint on the tall side, forward of the lora XIAO ([where](hardware/PCB-carrier/PCB-carrier.md#tall-side--faces-270-the-camera)), and its antenna is a separate part on the sled. Pinout, power and orientation: [L76K-GNSS.md](hardware/L76K-GNSS/L76K-GNSS.md).

The same staleness once reached the barometer: __BMP390 → BMP388__, settled on 2026-08-06 when the 390 went out of stock. Same BMP3xx driver, same 25.5 × 17.8 mm STEMMA QT outline, address 0x77, and its pinout __confirmed off the physical part__.

## Battery — read before assembling

__BAT+/BAT− are underside pads on the XIAO__, not brought out to the castellated edge, so the battery cannot reach a XIAO through the headers. The battery reaches XIAO-ESP32S3-cam through a __Y-cable__, off the board, and a short __soldered pigtail__ on its BAT pads. __XIAO-ESP32S3-lora is fed through its `5V` pin__ from the Y-cable's other leg, because its BAT path dropped ~1 V; its ground comes back through the carrier ([Distribution](hardware/LiPo-500mAh/LiPo-500mAh.md#distribution), [#41](https://github.com/jwilleke/js-rocket-avionics/issues/41)).

- __Solder the pigtails before the XIAO goes onto its headers.__ The board, not the expansion board, is what covers the pads.
- __XIAO-ESP32S3-cam's `5V` pin has no voltage on battery power__ — nothing can be fed from it.
- __Never plug USB into XIAO-ESP32S3-lora with the battery connected__ — USB 5 V would go straight onto the battery. Fill the battery on the [LiPo charger](hardware/LiPo-charger/LiPo-charger.md); USB into XIAO-ESP32S3-cam only holds it at about 3.89 V ([why](hardware/LiPo-500mAh/LiPo-500mAh.md#one-charger-on-the-battery)).
- __The battery is not on the board.__ A Y-cable joins it to both XIAOs' pigtails ([LiPo-500mAh.md](hardware/LiPo-500mAh/LiPo-500mAh.md#the-y-cable)). Check every new cable's polarity with a meter; reversing a LiPo into a XIAO destroys it.

## No RF on this board

The L76K and the Wio-SX1262 each carry their own U.FL connector, and both antennas mount on the sled, so __no RF ever crosses the carrier__. It is a purely digital and power board of 9 nets, which is what makes it tractable to generate and verify headlessly.

## Building

Requires KiCad 10. The generator uses KiCad's bundled Python so `pcbnew` matches the CLI exactly.

```bash
KPY=/Applications/KiCad/KiCad.app/Contents/Frameworks/Python.framework/Versions/3.9/bin/python3
CLI=/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli

$KPY hardware/scripts/gen_carrier.py
$CLI pcb drc  --format json -o /tmp/drc.json hardware/PCB-carrier/PCB-carrier.kicad_pcb
$CLI pcb export gerbers -o fab/gerbers/ hardware/PCB-carrier/PCB-carrier.kicad_pcb
$CLI pcb export drill   -o fab/gerbers/ hardware/PCB-carrier/PCB-carrier.kicad_pcb
```

__The board is generated, not hand-edited.__ `.kicad_pcb` format shifts between KiCad releases; building it through `pcbnew` means the file is written by the same code that reads it. Edit `hardware/scripts/gen_carrier.py` and re-run — do not edit the board file directly, or the next run overwrites you.

`gen_outline.py` is the superseded 2a-only version, kept for reference.

DRC must report __0 violations__ before anything is ordered.

## Remaining stages

| Stage | State |
|---|---|
| 2a — outline, standoffs, stackup | __done__, one two-sided board |
| 2b — nets + footprints | __done__ — every footprint placed and netted |
| 2b — GND/+3V3 planes | __done__, In1 and In2 filled |
| 2c — placement | __done in the generator__, pending review of the drawing — [#14](https://github.com/jwilleke/js-rocket-avionics/issues/14) |
| 2d — signal routing | not started — [#15](https://github.com/jwilleke/js-rocket-avionics/issues/15) |
| 2e — Gerber + drill for fab | chain proven; needs a finished board |

__Do not order copper before breadboarding.__ A layout error costs ~$43 and two weeks; a wiring error costs minutes.

Fab target is __OSH Park__. The 24 × 70 mm version quoted **$26.00 for 3 copies** — OSH Park's 4-layer price is $10/in² for three — so 24 × 115.7 mm (4.30 in²) should land near __$43__. Re-upload to confirm; three copies — one to fly, two spares.

__OSH Park accepts the `.kicad_pcb` directly__ — confirmed by upload, not assumed. It read the layer count and outline unaided, so `fab/gerbers/` is not in the ordering path and exists only as a check that the export chain works.
