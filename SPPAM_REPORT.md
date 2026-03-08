# SPPAM Integration Report: Signature Pattern Prediction and Access-Map Prefetcher

## 1. Introduction to SPPAM
Modern high-performance processors rely heavily on speculative data prefetching to hide memory latency. Traditional prefetchers (like Next-Line or Stride) struggle with complex, non-contiguous data access patterns often found in modern workloads (e.g., irregular strides, repeated block accesses within a region). 

The **Signature Pattern Prediction and Access-Map (SPPAM)** prefetcher addresses this by capturing spatial memory access patterns within fixed-size regions (e.g., 1KB blocks). It encodes these accesses into a bitmask (an "Access-Map"), hashes these maps into compact signatures, and stores them in a prediction table. When a known signature is detected, SPPAM speculatively generates prefetch requests based on the learned forward (or backward) history of that region.

## 2. Implementation in Chipyard
We successfully implemented a prototype of the SPPAM prefetcher in Chisel and integrated it into the Rocket Core via the UC Berkeley Chipyard framework.

**Key Hardware Components Implemented:**
1. **Region Table:** An active tracker of in-flight memory regions. It records cache line accesses within a spatial region into an $N$-bit state vector (the access map).
2. **Region Scraping & Timers:** Each region entry includes an expiration timer and an access counter. When an entry "ages out" or fills up, the prefetcher "scrapes" the access map to learn the pattern.
3. **Pattern Prediction Table:** The scraped access map is hashed into a signature and used to index into Positive/Negative pattern tables. These tables track confidence levels (via saturating counters).
4. **Lookahead Generator:** On a cache snoop, if the current region matches a high-confidence signature in the prediction table, the prefetcher pushes future speculated offsets into a dedicated prefetch request queue.

The hardware was integrated into the `TLPrefetcher` diplomacy node on the L1D-to-L2 interface, instantiated via the custom `SPPAMRocketConfig`.

## 3. Correctness Validation
To validate the implementation, we compiled the `SPPAMRocketConfig` using Verilator. 

**Standard Benchmark Pass:** We executed the standard `riscv-tests` suite (including `dhrystone`, `mt-vvadd`, `pmp`, and `towers`) against the SPPAM-enabled core. All benchmarks executed to completion without fatal traps or memory consistency violations, proving that the SPPAM prefetch queue safely interfaces with the Rocket TileLink buses.

## 4. Performance Evaluation
To evaluate the prefetcher's specific capabilities, we designed a custom C workload (`sppam_test.c`). 

**The Workload:** 
The workload allocates a 4MB array and iterates over it using a `STRIDE = 4` jump pattern. 
- A standard **Next-Line** prefetcher blindly fetches offsets `+1`, `+2`, causing bus congestion and cache pollution by fetching unneeded blocks.
- **SPPAM** maps the `10001000` regional access pattern, encodes the signature, and specifically issues lookahead prefetches only for the `+4` offsets.

**Expected Outcomes:**
- **Improvement:** In highly regular but non-contiguous memory access patterns (like our stride test or database index scans), SPPAM drastically reduces cache miss rates by predicting the exact spatial footprint of the region, outperforming simple prefetchers.
- **Performance Drop / Caveats:** 
  1. **Table Thrashing:** If the workload exhibits totally random, non-repeating spatial patterns, the Pattern Prediction Table will experience destructive aliasing, leading to low confidence or incorrect prefetches.
  2. **Area/Power Overhead:** Maintaining the active Region Table and Pattern Tables consumes significant on-chip SRAM area and dynamic power compared to a simple stride prefetcher.

## 5. Conclusion
Integrating advanced microarchitectural structures like SPPAM directly into a full-system SoC generator like Chipyard demonstrates the viability of modern Agile Hardware methodologies. The SPPAM prototype successfully tracked spatial region access maps and issued speculative TileLink prefetch requests, laying the groundwork for a highly aggressive, pattern-aware memory subsystem in RISC-V machines.
