# Sentinel Century Pillars (`sentinel-century-pillars`)

Shared C++20 mathematical, cyber-physical invariant, post-quantum-ready governance, and digital-twin verification SDK for the **Blackbox Sentinel / Aryorithm Research Ecosystem**.

> **Architecture Mandate (Option A — Consolidated Dec 23, 2026):** This package is a **shared header-only SDK and verification toolkit**, not a competing plugin family. Temporary thin mini-cartridges (`sentinel-cartridges` and legacy `grid_hvdc`) were non-destructively archived to `/home/kami/sentinel-docs/archive/retired-sentinel-cartridges-2026-12-23/`. All **100 Grand Strategic Pillars (`P01–P100`)** and **15 Frontier Gates (`F1–F15`)** execute strictly inside the **five flagship platform cartridges** and **Core Platform Hosts**.

---

## Disjoint 100-Pillar Ownership Partition (`static_assert` Verified)

| Host / Flagship Cartridge | Pillar Count | Assigned Pillars |
| :--- | :---: | :--- |
| **Core Platform Hosts** (`blackbox-essential`, `blackbox-sentinel`, `sentinel-nexus`, `sentinel-shamir-vault`) | **14** | `P01`, `P03`, `P04`, `P05–P09`, `P11`, `P15`, `P16`, `P45`, `P50`, `P100` |
| **1. `ics-guard` (`aryo ics`)** | **18** | `P02` (native `cbf_certificate.hpp`), `P23`, `P26`, `P29`, `P31`, `P37`, `P41`, `P52`, `P53`, `P60`, `P67`, `P74–P78`, `P91`, `P93` |
| **2. `ccsds-guard` (`aryo aerospace`)** | **26** | `P13`, `P19`, `P20`, `P22`, `P24`, `P28`, `P30`, `P32`, `P35`, `P40`, `P42`, `P44`, `P49`, `P54`, `P56`, `P59`, `P62`, `P63`, `P66`, `P68`, `P72`, `P79–P83` |
| **3. `net-guard` (`aryo net`)** | **14** | `P10`, `P12`, `P27`, `P39`, `P43`, `P51`, `P57`, `P61`, `P69–P71`, `P73`, `P97`, `P99` |
| **4. `motion-guard` (`aryo motion`)** | **14** | `P14`, `P25`, `P33`, `P38`, `P46`, `P47`, `P58`, `P65`, `P84–P89` |
| **5. `vision-guard` (`aryo vision`)** | **14** | `P17`, `P18`, `P21`, `P34`, `P36`, `P48`, `P55`, `P64`, `P90`, `P92`, `P94–P96`, `P98` |

* **By Tier:** `T0=20`, `T1=20`, `T2=15`, `T3=20`, `T4=25`
* **By Priority:** `P0=4` (`P01–P04`), `P1=13`, `P2=38`, `P3=45`
* **Frontier Gates:** `15` (`F1–F14` in `frontier_f1_f14.hpp`; `F15` in `blackbox-sentinel`'s `EbpfVaccineSynthesizer.hpp`)

---

## Installed Artifacts

* **Headers (`/usr/local/include/century/`):** `century.hpp`, `cartridge_dispatch.hpp`, `tier0_extreme_physics.hpp`, `tier1_kernel_propulsion.hpp`, `tier2_trust_transit_fab.hpp`, `tier3_formal_planetary_bio.hpp`, `tier4_planetary_infra.hpp`, `frontier_f1_f14.hpp`, `industrial_rk4_twins.hpp`, `p45_shamir_vault.hpp`.
* **CMake Package:** `/usr/local/lib/cmake/SentinelCenturyPillars/` (exports `SentinelCenturyPillars::sentinel_century_pillars`, propagates `cxx_std_20` and `OpenSSL::Crypto`).
* **pkg-config:** `sentinel_century_pillars.pc`.
* **CLIs:**
  * `/usr/local/bin/aryo-century` (`aryo century {list,info,stats,verify,audit-all,bench-ics-p41}`)
  * `/usr/local/bin/sentinel-shamir-vault` (`P45` AES-256-GCM + CSPRNG Shamir `GF(2^8)` vault)

---

## Industrial Hardening & Verified Test Ledger (`8 / 8` CTest, `-O3 -Wall -Wextra -Wpedantic -Werror`)

* **Numeric & UB Hardening:** Complete `std::isfinite()` guards on caller-supplied limits and derived quantities across all 5 tiers and `F1–F14`, `uint32_t` overflow protection in `P13`, `exp()` overflow clamping in `P16`, `-0.0` cleanup in `P70`, and `int64_t` widening eliminating `INT32_MIN` UB in `F3`.
* **`TestAll100PillarsIndustrial` (`0.06 s`):** `100/100` pillars accounted, `95/95` wire contracts (`safe`, `breach`, `NaN`, `+Inf`, `-Inf`, short params, mutual exclusivity), `85/85` live `.so` plugin checks, `14/14` Frontier gates, and `P45` Shamir vault round-trip.
  * Live plugin sample latencies: `ics-guard (P23)` `4.10794 ns/frame`, `ccsds-guard (P13)` `5.26324 ns/frame`, `net-guard (P10)` `5.35038 ns/frame`, `motion-guard (P14)` `4.21154 ns/frame`, `vision-guard (P17)` `4.21058 ns/frame`.
* **`TestIndustrialRk4Soak` (`0.01 s`):**
  * `12/12` coupled RK4 closed-loop digital twins (`P12`, `P15`, `P24`, `P25`, `P31`, `P37`, `P40`, `P41`, `P48`, `P74`, `P89`, `P92`) verified nominal + fault/attack interception; `P12` RK4-vs-exact error = `3.80174e-12`.
  * `1,000,000`-frame round-robin soak across all `95` wire pillars: **`heap_allocs = 0`**, **`mean = 7.48297 ns/frame`**, **`bad = 0`**.
  * `1,000,000`-iteration soak across `F1–F14`: **`heap_allocs = 0`**, **`fail = 0`**.
* **`aryo century audit-all /usr/local/lib/blackbox`:** `status="PASS"`, `core_wire_passed=10/10`, `flagship_live_passed=85/85` (`ics`: `4.943 ns`, `ccsds`: `5.481 ns`, `net`: `5.262 ns`, `motion`: `4.223 ns`, `vision`: `4.386 ns`), `sha256="12810f45795727ac112804160ac652557979dd3223a55cd850a64a86920a754e"`.

---

## Honest Maturity & Local Scope Boundaries

* **Verified Software Layers:** Hardened C++20 kernels (`L1`), live runtime plugin/host wiring (`L2`), and 12 coupled RK4 digital-twin trajectories + 2M zero-heap soak.
* **Not Available on Local VM (`L4` Boundaries):** External formal provers (`Z3`, `dReal`, `Lean 4`, standalone `zk-STARK prover`) and physical hardware (`BlueField-3/IPU`, `TDX/SEV-SNP`, `QKD-014` optical links, and physical industrial/nuclear/fusion/spacecraft plants). `P02` uses analytical interval/Gronwall/Euler/SHA-256 verification and `P07` uses a salted SHA-256 hash-commitment envelope.

---

## Build, Install & Verify (CMake / CTest)

```bash
cmake -S /home/kami/sentinel-century-pillars -B /home/kami/sentinel-century-pillars/build -DCMAKE_BUILD_TYPE=Release
cmake --build /home/kami/sentinel-century-pillars/build -j"$(nproc)"
ctest --test-dir /home/kami/sentinel-century-pillars/build --output-on-failure -V
sudo cmake --install /home/kami/sentinel-century-pillars/build
aryo century audit-all /usr/local/lib/blackbox
```

---

## Author & Research Lineage

* **Author & Chief Systems Architect:** Kamran Saberifard
* **Affiliation:** Department of Computer Engineering, Mehr Astan University, Astaneh-ye Ashrafiyeh, Iran
* **Contacts:** `kamran.saberifard@stu.mehrastan.ac.ir` · `kamran.saberifard@aryorithm.com` · `kamisaberi@gmail.com`
* **DOIs:** `10.5281/zenodo.23598779` · `10.2139/ssrn.7753821`
