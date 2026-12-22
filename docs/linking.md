# Linking whole modules

Matching functions one by one does not show unused data, the order of functions or the number of source files. Linking a whole module does.
`python -I tools/linkdll.py [-v] client` compiles and links `client.dll` with the original linker and compares the complete file.

State of `client.dll` (28,672 bytes): the source of every first-party function is there, the built file has the same size.

- `.data` (8,192 bytes) is identical (PROVEN), as long as the unused variable `cvar_t r_screen_size` stands in `client.cpp`. No function refers to it. Only the link revealed it.
- Code and `.rdata` still differ in addresses. Known causes:
  - The interface functions (`src/vexgen/*_if.cpp`) were one source file, not ten (STRONG). The original's Rich header counts 4 C++ objects; compiled as one file, their variables come closer to the original order.
    dx8, input and skmod have 2 C++ objects each, gl 3, pmd and psm 5.
  - One of the four objects is not identified yet, and the original has two more imported names (17 against 15).
  - `operator delete` stands behind the first class in the original (`0x10f0`). Our inline definition puts it first. 24 variants of declaration and flags did not reproduce this (NEGATIVE for those).
- `--order` places named functions with an order file. That only helps to see what else differs. It is not a proof and never used by the gate.

C++ objects according to the Rich headers, all modules: duke_base 318, p3shared 115, prism3d 65 plus runtime library, loaders 14, pmd 5, psm 5, client 4, gl 3, dx8 2, ds8 2, input 2, skmod 2.
