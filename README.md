# Reverse Engineering Workshop

Hands-on material from the reverse engineering workshop I ran for the OSSEC cybersecurity club. It is a set of notes, small practice binaries and their C sources, built so you can follow the session on your own laptop or redo it later at your own pace.

You do not need any assembly experience. If you can read basic C and use a Linux terminal, you can follow along.

## What you will learn

By the end you should be able to:

- explain what a compiled binary is and how a C file becomes an ELF executable
- read the main parts of an ELF file (sections, segments, symbols, the PLT and GOT)
- recognise basic x86-64 assembly: registers, the stack, `mov`, `lea`, `cmp`, `jmp`, `call`
- open an unknown binary in Ghidra and find the interesting logic
- use a debugger (gdb) to watch a program run and change its behaviour at runtime

## Repository layout

```
rev/
├── Concepts/
│   └── Reverse Engineering ... .md      the theory notes, with images
└── demos/
    ├── src/                             C sources (and the hello_world build stages)
    │   ├── hello_world.c / .s / .o      the compilation pipeline example
    │   ├── demo1_password_check.c
    │   ├── demo2_license_check.c
    │   ├── demo3_vault.c
    │   └── dynamic_analysis.c
    └── bin/                             prebuilt x86-64 Linux binaries
        ├── demo1_password_check
        ├── demo2_license_check
        ├── demo3_vault
        └── dynamic
```

## Before you start

Use a Linux x86-64 machine. A virtual machine is the better choice, because you will be running programs you did not write. These binaries are harmless, but it is a good habit to build.

You need:

| Tool | Why | Check it with |
| --- | --- | --- |
| gcc and binutils | build the examples, run `objdump`, `readelf`, `strings` | `gcc --version` |
| Ghidra (needs JDK 17 or newer) | static analysis and decompiling | `java -version` |
| gdb (pwndbg or GEF optional) | dynamic analysis | `gdb --version` |

On Debian or Ubuntu: `sudo apt install build-essential binutils gdb openjdk-17-jdk`. Ghidra is a download from [ghidra-sre.org](https://ghidra-sre.org/): unzip it and run `./ghidraRun`.

```bash
git clone https://github.com/belhaj-zin/Reverse-Engineering-Workshop.git
cd Reverse-Engineering-Workshop/rev/demos/bin
chmod +x *
```

## How to work through it

Follow this order. Each step builds on the one before it.

### 1. Read the concepts notes

Open the file in `rev/Concepts/`. It covers, in this order:

- what a binary is, and the ELF, PE and Mach-O formats
- the four compilation phases: preprocessor, compiler, assembler, linker
- symbols and what stripping a binary removes
- registers, the stack and the handful of instructions you will see everywhere
- disassembling with `objdump`, and why an object file is full of placeholder addresses until the linker fixes them
- how the OS loads and runs an ELF file, including lazy binding with the PLT and GOT
- the ELF header, section headers and program headers

Do not try to memorise it. Read it once, then come back to it when something in Ghidra confuses you.

### 2. Rebuild the pipeline yourself

The `hello_world` example in `rev/demos/src/` is the one the notes use. Run each phase by hand and look at what changes:

Work in a scratch folder so you do not clutter the repo:

```bash
mkdir -p ~/re-lab && cp rev/demos/src/hello_world.c ~/re-lab/ && cd ~/re-lab
gcc -E -P hello_world.c > hello_world.i          # preprocess
gcc -S -masm=intel hello_world.c -o hw.s         # compile to assembly
gcc -c hello_world.c -o hw.o                     # assemble to an object file
gcc hello_world.c -o hw                          # link into an executable

file hw.o hw
objdump -M intel -d hw.o                         # note the placeholder addresses
readelf --relocs hw.o                            # what the linker will fill in
strip --strip-all -o hw_stripped hw
readelf --syms hw_stripped                       # compare with the unstripped one
```

### 3. Static analysis with Ghidra

Three binaries, in order of difficulty. For each one, start with the same four questions:

1. What is it? Run `file`, then `strings`, then run the program.
2. Where is the interesting logic? Use the Symbol Tree, or search the strings and follow the cross-references.
3. What does it do? Read the decompiler output first and check the assembly when something looks odd.
4. Can I prove it? Recover the input that makes the program accept it, and then run it.

| Binary | What it practises |
| --- | --- |
| `demo1_password_check` | recon with `strings`, reading decompiler output |
| `demo2_license_check` | tracing control flow through several functions, spotting encoded data and decoding it with a short script |
| `demo3_vault` | three small checks in a row: a string comparison, some arithmetic you have to run backwards, and a lookup table |

Try each binary before you open its `.c` file. The source is in the repo so you can check your work afterwards, not so you can skip the exercise.

Ghidra shortcuts worth knowing: `G` go to address, `L` rename, `X` cross-references, `;` comment, `Ctrl+Shift+E` search strings.

### 4. Dynamic analysis with gdb

`dynamic` is built from `dynamic_analysis.c`. Its access code is random on every run, so you cannot recover it by reading the file. The task is to make the program take its success branch while it is running, using a debugger.

```bash
gdb ./dynamic
```

Set a breakpoint, look at the registers and the flags around the comparison, and think about what you are allowed to change while the process is paused. Static analysis tells you what a program can do. A debugger shows you what it does on this run.

## Rebuilding the binaries

The prebuilt binaries are in `rev/demos/bin/`. If you want to rebuild them, the three static demos were compiled without PIE and without stack protector, which keeps the addresses stable and the code easy to read:

```bash
cd rev/demos/src
gcc -no-pie -fno-stack-protector -o demo1_password_check demo1_password_check.c
gcc -no-pie -fno-stack-protector -o demo2_license_check  demo2_license_check.c
gcc -no-pie -fno-stack-protector -o demo3_vault          demo3_vault.c
gcc -o dynamic dynamic_analysis.c
```

Different compiler versions produce different assembly, so what you see in Ghidra may not match a screenshot line for line. The logic will be the same.

## Notes and limitations

- The binaries are x86-64 Linux ELF files only. They will not run on Windows, macOS or ARM machines.
- The compile commands in the comments at the top of some `.c` files use shorter filenames than the ones in this repo. Use the commands in this README.
- `rev/demos/src/` also contains build outputs from the `hello_world` example (`hello_world`, `hello_world.o`, `main`). They are there so you can inspect them without compiling.
- The concepts file is an export from my Notion notes, so the filename has an ID in it. The images next to it need to stay in the same folder for the notes to render.
- These notes are my own study notes and parts of them follow *Practical Binary Analysis* by Dennis Andriesse closely. Buy the book if you want the full treatment.

## Ground rules

Only analyse software you wrote or have written permission to analyse. Reverse engineering is a normal part of malware analysis, vulnerability research and CTFs, and it stays that way as long as you stay inside those limits. Run unknown binaries in a VM.

## Where to go next

- [pwn.college](https://pwn.college/): free course from ASU covering reverse engineering and binary exploitation
- [crackmes.one](https://crackmes.one/): community crackme challenges, sorted by difficulty
- [Nightmare](https://guyinatuxedo.github.io/): binary exploitation through CTF write-ups
- [Reverse Engineering for Beginners](https://beginners.re/): free book by Dennis Yurichev
- [OpenSecurityTraining2](https://p.ost2.fyi/): deeper x86-64 courses
- [Ghidra](https://ghidra-sre.org/) and its built-in help, which is better than most tutorials

## Questions

Open an issue on this repo if something does not build or a note is wrong. If you solve a demo in a way I did not expect, I would like to hear about it.

Made by [belhaj-zin](https://github.com/belhaj-zin).
