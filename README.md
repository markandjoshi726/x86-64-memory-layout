# x86-64 memory layout and traversal time

How much space does a link take, and when does that space matter? At one million nodes, the pointer-linked array in this experiment occupies 16 MiB. The same chain represented with indices fits in 8 MiB.

## Original study

**Markand Joshi and Pankti Hedau** · *A Study of x86-64 Architectures* · Nirma University

Our literature study compared x86 and ARM instruction sets, examined x86-64 registers and addressing, and reviewed how moving to 64-bit execution affected integer workloads. One tradeoff stood out. Extra registers can reduce memory traffic, while larger pointers can increase the working set of a program that follows many links.

The SPEC CPU2006 results discussed in the study came from [Ye, Ray, Harle and Kaeli, 2006](https://ece.northeastern.edu/groups/nucar/publications/SWC06.pdf). Their results varied by workload, with mcf and xalancbmk among the cases that slowed down in 64-bit mode. The experiment below uses a separate synthetic workload. It does not reproduce SPEC.

## Follow-up C experiment

This experiment was added after the coursework. Both representations store one 32-bit value per node. A pointer can refer directly to another node. An index identifies a slot in the same array and requires the array base to locate the next node.

### 1. Compare compiled layouts

[The two structures](nodes.h) are compiled into [object files](layout.c) with GCC's 32-bit and 64-bit targets. GNU nm reports each symbol's size in bytes.

| Node representation | 32-bit object | 64-bit object |
| --- | ---: | ---: |
| Native pointer and value | 8 | 16 |
| 32-bit index and value | 8 | 8 |

In the 64-bit pointer layout, the pointer takes eight bytes, the value takes four and alignment adds four bytes of trailing padding. The layout check requires no 32-bit runtime.

### 2. Time the same traversal in one 64-bit executable

[The benchmark](bench.c) builds a deterministic shuffled cycle and follows the same sequence of nodes in both arrays. Each trial visits 1,048,576 nodes, counting repeated laps. Setup and allocation occur outside the timer. After a warm-up pair, the program alternates the order of the two representations over ten rounds. Each traversal must return to the start and produce the expected sum.

**Example medians** · Linux x86-64 · AMD EPYC 9V74 as reported by the host · GCC 14.2.0 with `-O2 -m64` · [120 raw samples](results/example.csv)

| Nodes | Pointer (ns/visit) | Index (ns/visit) |
| ---: | ---: | ---: |
| 1,024 | 1.28 | 1.44 |
| 4,096 | 2.94 | 1.59 |
| 16,384 | 3.94 | 3.76 |
| 65,536 | 8.57 | 5.85 |
| 262,144 | 19.16 | 14.36 |
| 1,048,576 | 120.64 | 28.06 |

Pointers were slightly faster at 1,024 nodes. Indices were faster at the largest size. Both footprint and address calculations change between representations. The experiment did not measure cache misses, and scheduling on a shared host can affect elapsed time. These timings describe one 64-bit process. Only the object sizes were compared across compiler targets.

## Run locally

Use Linux on x86-64 with GCC supporting both targets, GNU nm, a POSIX shell and Python 3.8 or later. Run from the repository root.

```sh
sh run.sh
```

The script prints both layouts and the timing table. It saves fresh samples to `build/run.csv` and leaves the example data intact. To check the saved data without compiling, run

```sh
python3 summarize.py results/example.csv
```

The summary checks every trial's size, representation, visit count and checksum. It rejects missing and duplicate trials.
