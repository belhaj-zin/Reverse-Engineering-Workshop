# Reverse Engineering

---

**First off , what is a binary ?**

A binary is compiled code. When a programmer writes code in a language like C, the C code isn't what gets actually ran. It is compiled into a binary and the binary is run.

---

# Binary formats: ELF (Linux), PE (Windows), Mach-O (macOS)

- A binary isn't just code. It's a package, like a ZIP file with a strict layout: machine code, data, and a label telling the OS how to load it.
- "ELF, PE and Mach-O hold the same kinds of things. They just arrange them differently: code in `.text`, constants in `.rodata`, global variables in `.data`. Learn one format well and the other two feel familiar."

---

# The C compilation process

Binaries are produced through compilation , which mainly represented by 4 phases as follows : 

![image.png](Reverse%20Engineering/image.png)

## Preprocessor :

The preprocessor is a text-transformation pass that runs before the real compiler: it reads your `.c` file and rewrites it as plain text, without understanding C at all.

taking this example code :

```c
#include <stdio.h>

#define FORMAT_STRING "%s" 
#define MESSAGE "Hello, World!\n" 

int main(int argc , char *argv[]) {
    printf(FORMAT_STRING,MESSAGE);
    return 0;
}
```

after running `gcc -E -P hello_world.c` we get this output 

```c
/* ... */

extern int fsetpos (FILE *__stream, const fpos_t *__pos) __attribute__ ((__nonnull__ (1)));
extern void clearerr (FILE *__stream) __attribute__ ((__nothrow__ , __leaf__)) __attribute__ ((__nonnull__ (1)));
extern int feof (FILE *__stream) __attribute__ ((__nothrow__ , __leaf__)) __attribute__ ((__nonnull__ (1)));
extern int ferror (FILE *__stream) __attribute__ ((__nothrow__ , __leaf__)) __attribute__ ((__nonnull__ (1)));
extern void clearerr_unlocked (FILE *__stream) __attribute__ ((__nothrow__ , __leaf__)) __attribute__ ((__nonnull__ (1)));
extern int feof_unlocked (FILE *__stream) __attribute__ ((__nothrow__ , __leaf__)) __attribute__ ((__nonnull__ (1)));
extern int ferror_unlocked (FILE *__stream) __attribute__ ((__nothrow__ , __leaf__)) __attribute__ ((__nonnull__ (1)));
extern void perror (const char *__s) __attribute__ ((__cold__));
extern int fileno (FILE *__stream) __attribute__ ((__nothrow__ , __leaf__)) __attribute__ ((__nonnull__ (1)));
extern int fileno_unlocked (FILE *__stream) __attribute__ ((__nothrow__ , __leaf__)) __attribute__ ((__nonnull__ (1)));
extern int pclose (FILE *__stream) __attribute__ ((__nonnull__ (1)));
extern FILE *popen (const char *__command, const char *__modes)
  __attribute__ ((__malloc__)) __attribute__ ((__malloc__ (pclose, 1))) ;
extern char *ctermid (char *__s) __attribute__ ((__nothrow__ , __leaf__))
  __attribute__ ((__access__ (__write_only__, 1)));
extern void flockfile (FILE *__stream) __attribute__ ((__nothrow__ , __leaf__)) __attribute__ ((__nonnull__ (1)));
extern int ftrylockfile (FILE *__stream) __attribute__ ((__nothrow__ , __leaf__)) __attribute__ ((__nonnull__ (1)));
extern void funlockfile (FILE *__stream) __attribute__ ((__nothrow__ , __leaf__)) __attribute__ ((__nonnull__ (1)));
extern int __uflow (FILE *);
extern int __overflow (FILE *, int);

int main() {
    printf("Hello, World!\n");
    return 0;

```

The stdio.h header is included in its entirety, with all of its type definitions, global variables, and function prototypes “copied in” to the source file.

## Compilation Phase :

The compilation phase takes the preprocessed `.i` file and turns it into assembly code (`.s`). It's the step where your C actually gets understood, checked and translated.

after running `gcc -S -masm=intel hello_world.c` and `cat hello_world.s` 

```nasm
	.file	"hello_word.c"
	.intel_syntax noprefix
	.text
	.section	.rodata
.LC0:
	.string	"Hello, World!"
	.text
	.globl	main
	.type	main, @function
main:
.LFB0:
	.cfi_startproc
	endbr64
	push	rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	mov	rbp, rsp
	.cfi_def_cfa_register 6
	lea	rax, .LC0[rip]
	mov	rdi, rax
	call	puts@PLT
	mov	eax, 0
	pop	rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE0:
	.size	main, .-main
	.ident	"GCC: (Ubuntu 13.3.0-6ubuntu2~24.04) 13.3.0"
	.section	.note.GNU-stack,"",@progbits
	.section	.note.gnu.property,"a"
	.align 8
	.long	1f - 0f
	.long	4f - 1f
	.long	5
0:
	.string	"GNU"
1:
	.align 8
	.long	0xc0000002
	.long	3f - 2f
2:
	.long	0x3
3:
	.align 8
4:
```

## The Assembly Phase:

In the assembly phase , you finally get to generate some real machine code 
after running `gcc -c hello_world.c` 

```bash
╰─$file hello_world.o
hello_world.o: ELF 64-bit LSB relocatable, x86-64, version 1 (SYSV), not stripped
```

as seen in the output of the file command the example we are working on is relocatable which means that this file don’t rely on being placed in a particular address in memory ;rather ,they can be moved around at will ,When you  see the term relocatable in the binary that means you are dealing with an object file .

object files are compiled independently from each others that way the assembler has no idea where the addresses of the other object files are that’s why they should be relocatable , that way you can link them all in any order to form a full binary 

## The Linking phase :

As the name tells this phase links all the object files together into a single binary executable , The program that performs the linking is called a *linker .*

Moreover ,object files may reference functions or variables in other object files or in libraries that are external to the program . Before the linking phase the addresses at which the referenced code and data will be placed are not yet known , so the object files only contain <u>*relocation symbols*</u> that specify how function and variable references should be resolved , in the context of linking the references that needs a relocation symbol are called <u>*symbolic references .*</u>

---

# Symbols and stripped binaries :

High level programming languages as C code centers around functions and variables with meaningful names . When compiling a program compilers emit <u>*symbols .*</u>

To see the what the symbolic information look like 

```bash
$ readelf --syms main 

Symbol table '.dynsym' contains 7 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND 
     1: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND _[...]@GLIBC_2.34 (2)
     2: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_deregisterT[...]
     3: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND puts@GLIBC_2.2.5 (3)
     4: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND __gmon_start__
     5: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_registerTMC[...]
     6: 0000000000000000     0 FUNC    WEAK   DEFAULT  UND [...]@GLIBC_2.2.5 (3)

Symbol table '.symtab' contains 36 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND 
     1: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS Scrt1.o
     2: 000000000000038c    32 OBJECT  LOCAL  DEFAULT    4 __abi_tag
     3: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS crtstuff.c
     4: 0000000000001090     0 FUNC    LOCAL  DEFAULT   16 deregister_tm_clones
     5: 00000000000010c0     0 FUNC    LOCAL  DEFAULT   16 register_tm_clones
     6: 0000000000001100     0 FUNC    LOCAL  DEFAULT   16 __do_global_dtors_aux
     7: 0000000000004010     1 OBJECT  LOCAL  DEFAULT   26 completed.0
     8: 0000000000003dc0     0 OBJECT  LOCAL  DEFAULT   22 __do_global_dtor[...]
     9: 0000000000001140     0 FUNC    LOCAL  DEFAULT   16 frame_dummy
    10: 0000000000003db8     0 OBJECT  LOCAL  DEFAULT   21 __frame_dummy_in[...]
    11: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS hello_world.c
    12: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS crtstuff.c
    13: 00000000000020f0     0 OBJECT  LOCAL  DEFAULT   20 __FRAME_END__
    14: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS 
    15: 0000000000003dc8     0 OBJECT  LOCAL  DEFAULT   23 _DYNAMIC
    16: 0000000000002014     0 NOTYPE  LOCAL  DEFAULT   19 __GNU_EH_FRAME_HDR
    17: 0000000000003fb8     0 OBJECT  LOCAL  DEFAULT   24 _GLOBAL_OFFSET_TABLE_
    18: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND __libc_start_mai[...]
    19: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_deregisterT[...]
    20: 0000000000004000     0 NOTYPE  WEAK   DEFAULT   25 data_start
    21: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND puts@GLIBC_2.2.5
    22: 0000000000004010     0 NOTYPE  GLOBAL DEFAULT   25 _edata
    23: 0000000000001174     0 FUNC    GLOBAL HIDDEN    17 _fini
    24: 0000000000004000     0 NOTYPE  GLOBAL DEFAULT   25 __data_start
    25: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND __gmon_start__
    26: 0000000000004008     0 OBJECT  GLOBAL HIDDEN    25 __dso_handle
    27: 0000000000002000     4 OBJECT  GLOBAL DEFAULT   18 _IO_stdin_used
    28: 0000000000004018     0 NOTYPE  GLOBAL DEFAULT   26 _end
    29: 0000000000001060    38 FUNC    GLOBAL DEFAULT   16 _start
    30: 0000000000004010     0 NOTYPE  GLOBAL DEFAULT   26 __bss_start
    31: 0000000000001149    41 FUNC    GLOBAL DEFAULT   16 main
    32: 0000000000004010     0 OBJECT  GLOBAL HIDDEN    25 __TMC_END__
    33: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_registerTMC[...]
    34: 0000000000000000     0 FUNC    WEAK   DEFAULT  UND __cxa_finalize@G[...]
    35: 0000000000001000     0 FUNC    GLOBAL HIDDEN    12 _init
```

As seen , There is a symbol for the main function with the address `0x1149` , That address is where the main will reside when the binary is loaded into memory .

The output also shows the size of the binary ( 41 byte ) and indicates that we are dealing with a function symbol

---

### Stripping a Binary :

```bash
$strip --strip-all main
$readelf --syms main 

Symbol table '.dynsym' contains 7 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND 
     1: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND _[...]@GLIBC_2.34 (2)
     2: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_deregisterT[...]
     3: 0000000000000000     0 FUNC    GLOBAL DEFAULT  UND puts@GLIBC_2.2.5 (3)
     4: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND __gmon_start__
     5: 0000000000000000     0 NOTYPE  WEAK   DEFAULT  UND _ITM_registerTMC[...]
     6: 0000000000000000     0 FUNC    WEAK   DEFAULT  UND [...]@GLIBC_2.2.5 (3)
```

These left are used to resolve dynamic dependencies (such as references to dynamic libraries )

---

# Assembly

## Registers

Registers are essentially places that the processor can store memory. You can think of them as buckets which the processor can store information in. 

```nasm
rbp: Base Pointer, points to the bottom of the current stack frame
rsp: Stack Pointer, points to the top of the current stack frame
rip: Instruction Pointer, points to the instruction to be executed
rdi:    First Argument
rsi:    Second Argument
rdx:    Third Argument
rcx:    Fourth Argument
r8:     Fifth Argument
r9:     Sixth Argument
	rax:   return value
```

## Stack

![x64_frame_nonleaf.png](Reverse%20Engineering/x64_frame_nonleaf.png)

## Common Instructions

1. **`MOV dst, src`** copies data between registers and memory.`mov eax, [rbp-4]` loads a local variable into `eax`.
2. **`LEA dst, [addr]`** computes an address without reading memory. It's also used for quick arithmetic.`lea rdi, [rip+0xea1]` gets a string's address, and `lea eax, [rdi+rdi*4]` computes `x*5`.
3. **`CMP a, b` / `TEST a, b`** compare two values and set the CPU flags without storing a result.`cmp eax, 5` is "is x == 5?", and `test eax, eax` is "is x == 0?"
4. **`JMP` / `JE` / `JNE` / `JG` / `JL`...** jump, either always or depending on the flags set by `CMP`/`TEST`. This is how `if`, loops and `switch` look in assembly.`test eax, eax` + `jne fail` after `strcmp` is the classic password check.
5. **`CALL` / `RET`** call a function (pushing the return address) and return from it. The return value comes back in `EAX`/`RAX`.`call strcmp` → the result is in `eax`.

# Disassembling a binary :

Now lets take a look at the object files produced in the assembly phase of compilation

## looking inside an object file :

```bash
$objdump -sj .rodata hello_world.o

hello_world.o:     file format elf64-x86-64

Contents of section .rodata:
 0000 48656c6c 6f2c2057 6f726c64 2100      Hello, World!. 
```

```bash
$objdump -M intel -d hello_world.o

hello_world.o:     file format elf64-x86-64

Disassembly of section .text:

0000000000000000 <main>:
   0:	f3 0f 1e fa          	endbr64
   4:	55                   	push   rbp
   5:	48 89 e5             	mov    rbp,rsp
   8:	48 83 ec 10          	sub    rsp,0x10
   c:	89 7d fc             	mov    DWORD PTR [rbp-0x4],edi
   f:	48 89 75 f0          	mov    QWORD PTR [rbp-0x10],rsi
  13:	48 8d 05 00 00 00 00 	lea    rax,[rip+0x0]        # 1a <main+0x1a>
  1a:	48 89 c7             	mov    rdi,rax
  1d:	e8 00 00 00 00       	call   22 <main+0x22>
  22:	b8 00 00 00 00       	mov    eax,0x0
  27:	c9                   	leave
  28:	c3                   	ret
```

---

As seen in the first command i called objdump with `-sj` to only see the content of `.rodata` .
The second call disassemble all the code in the object file with intel flavor 
What is interesting that the pointer to the hello world string is set to zero at `offset 13` , the subsequent call that should print the string to the screen at `offset 1d` is pointing to a nonsensical location ( `offset 22` inside main ) .
In fact the object file is waiting for the linker to fill in the correct value for this reference , That can bee seen like this :

```bash
$readelf --relocs hello_world.o

Relocation section '.rela.text' at offset 0x1b0 contains 2 entries:
  Offset          Info           Type           Sym. Value    Sym. Name + Addend
000000000016  000300000002 R_X86_64_PC32     0000000000000000 .rodata - 4
00000000001e  000500000004 R_X86_64_PLT32    0000000000000000 puts - 4

Relocation section '.rela.eh_frame' at offset 0x1e0 contains 1 entry:
  Offset          Info           Type           Sym. Value    Sym. Name + Addend
000000000020  000200000002 R_X86_64_PC32     0000000000000000 .text + 0
```

The first relocation symbol tells the linker it should resolve the reference to the string to point to whatever address it ends up at `.rodata` , The second tells the linker to resolve the call to puts .
The first column in the output of read elf  specify the offset where the resolved value should be replaced in , But the Offset is plus 1 to the offset in the object file that’s because the linker should only overwrite the operand of the instruction and not the opcode 

---

## Examining a Complete binary executable :

```bash
$objdump -M intel -d main

main:     file format elf64-x86-64

Disassembly of section .init:

0000000000001000 <.init>:
    1000:	f3 0f 1e fa          	endbr64
    1004:	48 83 ec 08          	sub    rsp,0x8
    1008:	48 8b 05 d9 2f 00 00 	mov    rax,QWORD PTR [rip+0x2fd9]        # 3fe8 <puts@plt+0x2f98>
    100f:	48 85 c0             	test   rax,rax
    1012:	74 02                	je     1016 <__cxa_finalize@plt-0x2a>
    1014:	ff d0                	call   rax
    1016:	48 83 c4 08          	add    rsp,0x8
    101a:	c3                   	ret

Disassembly of section .plt:

0000000000001020 <.plt>:
    1020:	ff 35 9a 2f 00 00    	push   QWORD PTR [rip+0x2f9a]        # 3fc0 <puts@plt+0x2f70>
    1026:	ff 25 9c 2f 00 00    	jmp    QWORD PTR [rip+0x2f9c]        # 3fc8 <puts@plt+0x2f78>
    102c:	0f 1f 40 00          	nop    DWORD PTR [rax+0x0]
    1030:	f3 0f 1e fa          	endbr64
    1034:	68 00 00 00 00       	push   0x0
    1039:	e9 e2 ff ff ff       	jmp    1020 <__cxa_finalize@plt-0x20>
    103e:	66 90                	xchg   ax,ax

Disassembly of section .plt.got:

0000000000001040 <__cxa_finalize@plt>:
    1040:	f3 0f 1e fa          	endbr64
    1044:	ff 25 ae 2f 00 00    	jmp    QWORD PTR [rip+0x2fae]        # 3ff8 <puts@plt+0x2fa8>
    104a:	66 0f 1f 44 00 00    	nop    WORD PTR [rax+rax*1+0x0]

Disassembly of section .plt.sec:

0000000000001050 <puts@plt>:
    1050:	f3 0f 1e fa          	endbr64
    1054:	ff 25 76 2f 00 00    	jmp    QWORD PTR [rip+0x2f76]        # 3fd0 <puts@plt+0x2f80>
    105a:	66 0f 1f 44 00 00    	nop    WORD PTR [rax+rax*1+0x0]

Disassembly of section .text:

0000000000001060 <.text>:
    1060:	f3 0f 1e fa          	endbr64
    1064:	31 ed                	xor    ebp,ebp
    1066:	49 89 d1             	mov    r9,rdx
    1069:	5e                   	pop    rsi
    106a:	48 89 e2             	mov    rdx,rsp
    106d:	48 83 e4 f0          	and    rsp,0xfffffffffffffff0
    1071:	50                   	push   rax
    1072:	54                   	push   rsp
    1073:	45 31 c0             	xor    r8d,r8d
    1076:	31 c9                	xor    ecx,ecx
    1078:	48 8d 3d ca 00 00 00 	lea    rdi,[rip+0xca]        # 1149 <puts@plt+0xf9>
    107f:	ff 15 53 2f 00 00    	call   QWORD PTR [rip+0x2f53]        # 3fd8 <puts@plt+0x2f88>
    1085:	f4                   	hlt
    1086:	66 2e 0f 1f 84 00 00 	cs nop WORD PTR [rax+rax*1+0x0]
    108d:	00 00 00 
    1090:	48 8d 3d 79 2f 00 00 	lea    rdi,[rip+0x2f79]        # 4010 <puts@plt+0x2fc0>
    1097:	48 8d 05 72 2f 00 00 	lea    rax,[rip+0x2f72]        # 4010 <puts@plt+0x2fc0>
    109e:	48 39 f8             	cmp    rax,rdi
    10a1:	74 15                	je     10b8 <puts@plt+0x68>
    10a3:	48 8b 05 36 2f 00 00 	mov    rax,QWORD PTR [rip+0x2f36]        # 3fe0 <puts@plt+0x2f90>
    10aa:	48 85 c0             	test   rax,rax
    10ad:	74 09                	je     10b8 <puts@plt+0x68>
    10af:	ff e0                	jmp    rax
    10b1:	0f 1f 80 00 00 00 00 	nop    DWORD PTR [rax+0x0]
    10b8:	c3                   	ret
    10b9:	0f 1f 80 00 00 00 00 	nop    DWORD PTR [rax+0x0]
    10c0:	48 8d 3d 49 2f 00 00 	lea    rdi,[rip+0x2f49]        # 4010 <puts@plt+0x2fc0>
    10c7:	48 8d 35 42 2f 00 00 	lea    rsi,[rip+0x2f42]        # 4010 <puts@plt+0x2fc0>
    10ce:	48 29 fe             	sub    rsi,rdi
    10d1:	48 89 f0             	mov    rax,rsi
    10d4:	48 c1 ee 3f          	shr    rsi,0x3f
    10d8:	48 c1 f8 03          	sar    rax,0x3
    10dc:	48 01 c6             	add    rsi,rax
    10df:	48 d1 fe             	sar    rsi,1
    10e2:	74 14                	je     10f8 <puts@plt+0xa8>
    10e4:	48 8b 05 05 2f 00 00 	mov    rax,QWORD PTR [rip+0x2f05]        # 3ff0 <puts@plt+0x2fa0>
    10eb:	48 85 c0             	test   rax,rax
    10ee:	74 08                	je     10f8 <puts@plt+0xa8>
    10f0:	ff e0                	jmp    rax
    10f2:	66 0f 1f 44 00 00    	nop    WORD PTR [rax+rax*1+0x0]
    10f8:	c3                   	ret
    10f9:	0f 1f 80 00 00 00 00 	nop    DWORD PTR [rax+0x0]
    1100:	f3 0f 1e fa          	endbr64
    1104:	80 3d 05 2f 00 00 00 	cmp    BYTE PTR [rip+0x2f05],0x0        # 4010 <puts@plt+0x2fc0>
    110b:	75 2b                	jne    1138 <puts@plt+0xe8>
    110d:	55                   	push   rbp
    110e:	48 83 3d e2 2e 00 00 	cmp    QWORD PTR [rip+0x2ee2],0x0        # 3ff8 <puts@plt+0x2fa8>
    1115:	00 
    1116:	48 89 e5             	mov    rbp,rsp
    1119:	74 0c                	je     1127 <puts@plt+0xd7>
    111b:	48 8b 3d e6 2e 00 00 	mov    rdi,QWORD PTR [rip+0x2ee6]        # 4008 <puts@plt+0x2fb8>
    1122:	e8 19 ff ff ff       	call   1040 <__cxa_finalize@plt>
    1127:	e8 64 ff ff ff       	call   1090 <puts@plt+0x40>
    112c:	c6 05 dd 2e 00 00 01 	mov    BYTE PTR [rip+0x2edd],0x1        # 4010 <puts@plt+0x2fc0>
    1133:	5d                   	pop    rbp
    1134:	c3                   	ret
    1135:	0f 1f 00             	nop    DWORD PTR [rax]
    1138:	c3                   	ret
    1139:	0f 1f 80 00 00 00 00 	nop    DWORD PTR [rax+0x0]
    1140:	f3 0f 1e fa          	endbr64
    1144:	e9 77 ff ff ff       	jmp    10c0 <puts@plt+0x70>
    1149:	f3 0f 1e fa          	endbr64
    114d:	55                   	push   rbp
    114e:	48 89 e5             	mov    rbp,rsp
    1151:	48 83 ec 10          	sub    rsp,0x10
    1155:	89 7d fc             	mov    DWORD PTR [rbp-0x4],edi
    1158:	48 89 75 f0          	mov    QWORD PTR [rbp-0x10],rsi
    115c:	48 8d 05 a1 0e 00 00 	lea    rax,[rip+0xea1]        # 2004 <puts@plt+0xfb4>
    1163:	48 89 c7             	mov    rdi,rax
    1166:	e8 e5 fe ff ff       	call   1050 <puts@plt>
    116b:	b8 00 00 00 00       	mov    eax,0x0
    1170:	c9                   	leave
    1171:	c3                   	ret

Disassembly of section .fini:

0000000000001174 <.fini>:
    1174:	f3 0f 1e fa          	endbr64
    1178:	48 83 ec 08          	sub    rsp,0x8
    117c:	48 83 c4 08          	add    rsp,0x8
    1180:	c3                   	ret
```

Notice that the main functions does no appear to be in here , that’s in fact because the binary is stripped 

---

# Loading and executing a Binary :

This is how a loaded ELF binary looks like in memory 

![image.png](Reverse%20Engineering/image%201.png)

When you decide to run a binary, the operating system starts by setting up a new process for the program to run in, including a virtual address space. Subsequently, the operating system maps an interpreter into the process’s virtual memory. This is a user space program that knows how to load the binary and perform the necessary relocations. On Linux, the interpreter is typically a shared library called [ld-linux.so](http://ld-linux.so/) , linux comes with a special section called `.interp` that specifies the path of the interpreter that is to be used to load the binary 

```bash
$readelf -p .interp main 

String dump of section '.interp':
  [     0]  /lib64/ld-linux-x86-64.so.2
```

As mentioned, the interpreter loads the binary into its virtual address
space (the same space in which the interpreter is loaded). It then parses the binary to find out (among other things) which dynamic libraries the binary uses. The interpreter maps these into the virtual address space (using mmap or an equivalent function) and then performs any necessary last-minute relocations in the binary’s code sections to fill in the correct addresses for references to the dynamic libraries.After relocation is complete , the interpreter looks up the entry point of the program and transfers control to it

---

# The ELF format :

![image.png](Reverse%20Engineering/image%202.png)

---

## The executable header :

Each ELF file starts with an executable header which is just a structured number of bytes , to see the format of the executable header you can see its type definition .

All the ELF file type definition are found in `/usr/include/elf.h` 

```bash
typedef struct
{
  unsigned char	e_ident[EI_NIDENT(16)];	/* Magic number and other info */
  Elf32_Half	e_type;			/* Object file type */
  Elf32_Half	e_machine;		/* Architecture */
  Elf32_Word	e_version;		/* Object file version */
  Elf32_Addr	e_entry;		/* Entry point virtual address */
  Elf32_Off	e_phoff;		/* Program header table file offset */
  Elf32_Off	e_shoff;		/* Section header table file offset */
  Elf32_Word	e_flags;		/* Processor-specific flags */
  Elf32_Half	e_ehsize;		/* ELF header size in bytes */
  Elf32_Half	e_phentsize;		/* Program header table entry size */
  Elf32_Half	e_phnum;		/* Program header table entry count */
  Elf32_Half	e_shentsize;		/* Section header table entry size */
  Elf32_Half	e_shnum;		/* Section header table entry count */
  Elf32_Half	e_shstrndx;		/* Section header string table index */
} Elf32_Ehdr;

```

The executable header starts with e_ident a 16-byte array , it start with 4 magic bytes , 0x7f followed by the ascii of E , L and F .

To see the binary executable header : 

```bash
ELF Header:
  Magic:   7f 45 4c 46 02 01 01 00 00 00 00 00 00 00 00 00 
  Class:                             ELF64
  Data:                              2's complement, little endian
  Version:                           1 (current)
  OS/ABI:                            UNIX - System V
  ABI Version:                       0
  Type:                              DYN (Position-Independent Executable file)
  Machine:                           Advanced Micro Devices X86-64
  Version:                           0x1
  Entry point address:               0x1060
  Start of program headers:          64 (bytes into file)
  Start of section headers:          12616 (bytes into file)
  Flags:                             0x0
  Size of this header:               64 (bytes)
  Size of program headers:           56 (bytes)
  Number of program headers:         13
  Size of section headers:           64 (bytes)
  Number of section headers:         29
  Section header string table index: 28
```

- **The e_entry Field :** this donates the entry point of the binary , this is the virtual address at which execution should start , This is where the interpreter should transfer control after it finished loading the binary .
- **The e_phoff and e_shoff Fields**  **:** The only data structure that can be assumed to be at a fixed location is the executable header , The offsets of the program header and section header are provided in here , Note that those are offsets from the beginning and not a virtual addresses .

---

## The section headers :

The code and data in an ELF Binary are logically divided into contiguous non-overlapping chunks called sections , The division into sections is intended to provide a convenient organization for use by the linker .
To load the binary into a process you need a different organization of the code and data , For this reason ELF executable specify another type if organization called segments which are used in the runtime not like sections that are used at link time .

Taking a look at `Elf64_Shdr`  Definition 

```bash
typedef struct
{
  Elf64_Word	sh_name;		/* Section name (string tbl index) */
  Elf64_Word	sh_type;		/* Section type */
  Elf64_Xword	sh_flags;		/* Section flags */
  Elf64_Addr	sh_addr;		/* Section virtual addr at execution */
  Elf64_Off	sh_offset;		/* Section file offset */
  Elf64_Xword	sh_size;		/* Section size in bytes */
  Elf64_Word	sh_link;		/* Link to another section */
  Elf64_Word	sh_info;		/* Additional section information */
  Elf64_Xword	sh_addralign;		/* Section alignment */
  Elf64_Xword	sh_entsize;		/* Entry size if section holds table */
} Elf64_Shdr;
```

- **The sh_name Field :** This field contains an index into the *string table* . if the index is zero the section has no name

```bash
$readelf -x .shstrtab main 

Hex dump of section '.shstrtab':
  0x00000000 002e7368 73747274 6162002e 696e7465 ..shstrtab..inte
  0x00000010 7270002e 6e6f7465 2e676e75 2e70726f rp..note.gnu.pro
  0x00000020 70657274 79002e6e 6f74652e 676e752e perty..note.gnu.
  0x00000030 6275696c 642d6964 002e6e6f 74652e41 build-id..note.A
  0x00000040 42492d74 6167002e 676e752e 68617368 BI-tag..gnu.hash
  0x00000050 002e6479 6e73796d 002e6479 6e737472 ..dynsym..dynstr
  0x00000060 002e676e 752e7665 7273696f 6e002e67 ..gnu.version..g
  0x00000070 6e752e76 65727369 6f6e5f72 002e7265 nu.version_r..re
  0x00000080 6c612e64 796e002e 72656c61 2e706c74 la.dyn..rela.plt
  0x00000090 002e696e 6974002e 706c742e 676f7400 ..init..plt.got.
  0x000000a0 2e706c74 2e736563 002e7465 7874002e .plt.sec..text..
  0x000000b0 66696e69 002e726f 64617461 002e6568 fini..rodata..eh
  0x000000c0 5f667261 6d655f68 6472002e 65685f66 _frame_hdr..eh_f
  0x000000d0 72616d65 002e696e 69745f61 72726179 rame..init_array
  0x000000e0 002e6669 6e695f61 72726179 002e6479 ..fini_array..dy
  0x000000f0 6e616d69 63002e64 61746100 2e627373 namic..data..bss
  0x00000100 002e636f 6d6d656e 7400              ..comment.
```

- **The sh_type Field :** Every section has a type, indicated by an integer field called sh_type, that tells
the linker something about the structure of a section’s contents.
- **The sh_flags Field :** Provides additional information about a section , `SHF_WRITE` indicates the section is writable at run time , `SHF_ALLOC` indicates that the contents of the section will be loaded at runtime , `SHF_EXECINSTR`  tells you that the section contains executable instructions .
- **The sh_addr, sh_offset, and sh_size Fields :** Describe the virtual address , file offset and size of the section
- **The sh_link Field :** Sometimes there are relationships between sections , The `sh_link` field makes these relationships explicit by denoting the index ( in the section header table ) of the related section .
- **The sh_info Field :** The `sh_info` field contains additional information about the section.
- **The sh_addralign Field :** Some sections may need to be aligned in memory in a particular way for efficiency of memory accesses.
For example, a section may need to be loaded at some address that is a multiple of 8 bytes or 16 bytes.
- **The sh_entsize Field :** Some sections, such as symbol tables or relocation tables, contain a table of well-defined data structures (such as `Elf64_Sym` or `Elf64_Rela`). For such sections, the `sh_entsize` field indicates the size in bytes of each entry in the
table. When the field is unused, it is set to zero.

---

## Sections :

```bash
$readelf --sections -W main 
There are 29 section headers, starting at offset 0x3148:

Section Headers:
  [Nr] Name              Type            Address          Off    Size   ES Flg Lk Inf Al
  [ 0]                   NULL            0000000000000000 000000 000000 00      0   0  0
  [ 1] .interp           PROGBITS        0000000000000318 000318 00001c 00   A  0   0  1
  [ 2] .note.gnu.property NOTE            0000000000000338 000338 000030 00   A  0   0  8
  [ 3] .note.gnu.build-id NOTE            0000000000000368 000368 000024 00   A  0   0  4
  [ 4] .note.ABI-tag     NOTE            000000000000038c 00038c 000020 00   A  0   0  4
  [ 5] .gnu.hash         GNU_HASH        00000000000003b0 0003b0 000024 00   A  6   0  8
  [ 6] .dynsym           DYNSYM          00000000000003d8 0003d8 0000a8 18   A  7   1  8
  [ 7] .dynstr           STRTAB          0000000000000480 000480 00008d 00   A  0   0  1
  [ 8] .gnu.version      VERSYM          000000000000050e 00050e 00000e 02   A  6   0  2
  [ 9] .gnu.version_r    VERNEED         0000000000000520 000520 000030 00   A  7   1  8
  [10] .rela.dyn         RELA            0000000000000550 000550 0000c0 18   A  6   0  8
  [11] .rela.plt         RELA            0000000000000610 000610 000018 18  AI  6  24  8
  [12] .init             PROGBITS        0000000000001000 001000 00001b 00  AX  0   0  4
  [13] .plt              PROGBITS        0000000000001020 001020 000020 10  AX  0   0 16
  [14] .plt.got          PROGBITS        0000000000001040 001040 000010 10  AX  0   0 16
  [15] .plt.sec          PROGBITS        0000000000001050 001050 000010 10  AX  0   0 16
  [16] .text             PROGBITS        0000000000001060 001060 000112 00  AX  0   0 16
  [17] .fini             PROGBITS        0000000000001174 001174 00000d 00  AX  0   0  4
  [18] .rodata           PROGBITS        0000000000002000 002000 000012 00   A  0   0  4
  [19] .eh_frame_hdr     PROGBITS        0000000000002014 002014 000034 00   A  0   0  4
  [20] .eh_frame         PROGBITS        0000000000002048 002048 0000ac 00   A  0   0  8
  [21] .init_array       INIT_ARRAY      0000000000003db8 002db8 000008 08  WA  0   0  8
  [22] .fini_array       FINI_ARRAY      0000000000003dc0 002dc0 000008 08  WA  0   0  8
  [23] .dynamic          DYNAMIC         0000000000003dc8 002dc8 0001f0 10  WA  7   0  8
  [24] .got              PROGBITS        0000000000003fb8 002fb8 000048 08  WA  0   0  8
  [25] .data             PROGBITS        0000000000004000 003000 000010 00  WA  0   0  8
  [26] .bss              NOBITS          0000000000004010 003010 000008 00  WA  0   0  1
  [27] .comment          PROGBITS        0000000000000000 003010 00002b 01  MS  0   0  1
  [28] .shstrtab         STRTAB          0000000000000000 00303b 00010a 00      0   0  1
Key to Flags:
  W (write), A (alloc), X (execute), M (merge), S (strings), I (info),
  L (link order), O (extra OS processing required), G (group), T (TLS),
  C (compressed), x (unknown), o (OS specific), E (exclude),
  D (mbind), l (large), p (processor specific)
```

- **The .init and .fini Sections :** The `.intit` section contains executable code that perform initialization tasks and needs to run before any other code in the binary , The `.fini` runs after the program finishes
- **The .text Section :** The `.text` Section is where the main code of the program resides , the `.text`section also have special functions that performs some initializations such as `_start`, `register_tm_clones`, and `frame_dummy`.

```bash
$objdump -M intel -d main.unstripped 
Disassembly of section .text:

0000000000001060 <_start>:
    1060:	f3 0f 1e fa          	endbr64
    1064:	31 ed                	xor    ebp,ebp
    1066:	49 89 d1             	mov    r9,rdx
    1069:	5e                   	pop    rsi
    106a:	48 89 e2             	mov    rdx,rsp
    106d:	48 83 e4 f0          	and    rsp,0xfffffffffffffff0
    1071:	50                   	push   rax
    1072:	54                   	push   rsp
    1073:	45 31 c0             	xor    r8d,r8d
    1076:	31 c9                	xor    ecx,ecx
    1078:	48 8d 3d ca 00 00 00 	lea    rdi,[rip+0xca]        # 1149 <main>
    107f:	ff 15 53 2f 00 00    	call   QWORD PTR [rip+0x2f53]        # 3fd8 <__libc_start_main@GLIBC_2.34>
    1085:	f4                   	hlt
    1086:	66 2e 0f 1f 84 00 00 	cs nop WORD PTR [rax+rax*1+0x0]
    108d:	00 00 00 
    
    ........
    
    0000000000001149 <main>:
    1149:	f3 0f 1e fa          	endbr64
    114d:	55                   	push   rbp
    114e:	48 89 e5             	mov    rbp,rsp
    1151:	48 83 ec 10          	sub    rsp,0x10
    1155:	89 7d fc             	mov    DWORD PTR [rbp-0x4],edi
    1158:	48 89 75 f0          	mov    QWORD PTR [rbp-0x10],rsi
    115c:	48 8d 05 a1 0e 00 00 	lea    rax,[rip+0xea1]        # 2004 <_IO_stdin_used+0x4>
    1163:	48 89 c7             	mov    rdi,rax
    1166:	e8 e5 fe ff ff       	call   1050 <puts@plt>
    116b:	b8 00 00 00 00       	mov    eax,0x0
    1170:	c9                   	leave
    1171:	c3                   	ret
```

When writing a C program there is always a main function where the program begins , But when inspecting the entry point of the binary it wont be pointing to main , it’s pointing to _start instead .
Looking back there is an instruction in the _main function that moves the address of main into `rdi` ( a register that holds the parameters of a function ) Then _start calls a function named `__libc_start_main` . It resides in the `.plt` section which means it’s a part of a shared library .

- **The .bss, .data, and .rodata Sections :**  Because code sections are generally not writable, variables are kept in one or more dedicated sections, which are writable.
The `.rodata` sections , stands for “read only data” is dedicated to storing constant values .
The `.data` contains the default values of initialized variables .
The `.bss` reserves space for uninitialized variables . The name historically stands for “block started by symbol,”
- **Lazy Binding and the .plt, .got, and .got.plt Sections :** When a binary is loaded into a process , the *dynamic linker* performs a last minute relocations , in reality , many of the relocations are typically not done right away when the binary is loaded but are deferred until the first reference to the unresolved location is actually made , This is called  *lazy binding .*
    
    <u>**lazy binding and the PLT</u> :** lazy binding ensure that the dynamic linker never needlessly waste time on relocations , it only performs them when needed on runtime , On linux this is the default behavior of the dynamic linker , it’s possible to force the linker do all the relocations right away by exporting a virtual environment called `LD_BIND_NOW`  .
    lazy binding is performed with the help of the ‘*global offset table’* `.got`  and ‘*Procedure Linkage Table’* `.plt` special sections Though the following discussion focuses on lazy binding, the GOT is actually used for more than just that. ELF binaries often contain a separate GOT section called `.got.plt` for use in conjunction with `.plt` in the lazy binding process.
    
    > The difference is that `.got.plt` is runtime-writable, while `.got` is not if you enable a defense against GOT overwriting attacks called RELRO (relocations read-only).
    > 
    
    ![image.png](Reverse%20Engineering/image%203.png)
    
    the PLT stub begins with an indirect jump instruction, which jumps to an address stored in the `.got.plt` section (step ➋ in Figure 2-2). Initially, before the lazy binding has happened, this address is simply the address of the next instruction in the function stub, which is a push instruction. Thus, the indirect jump simply transfers control to the instruction directly after it (step ➌ in Figure 2-2)! That’s a rather roundabout way of getting to the next
    instruction, but there’s a good reason for doing it this way, as you’ll now see. The push instruction pushes an integer (in this case, 0x0) onto the stack. As mentioned, this integer serves as an identifier for the PLT stub in question. Subsequently, the next instruction jumps to the common default stub shared among all PLT function stubs (step ➍ in Figure 2-2). The default stub pushes another identifier (taken from the GOT), identifying the executable itself, and then jumps (indirectly, again through the GOT) to the dynamic linker (step ➎ in Figure 2-2).
    Using the identifiers pushed by the PLT stubs, the dynamic linker figures out that it should resolve the address of puts and should do so on behalf of the main executable loaded into the process. This last bit is important because there may be multiple libraries loaded in the same process as well, each with their own PLT and GOT. The dynamic linker then looks up the address at which the puts function is located and plugs the address of that function into the GOT entry associated with puts@plt. Thus, the GOT entry no longer points back into the PLT stub, as it did initially, but now points to the actual address of puts. At this point, the lazy binding process is complete.
    Finally, the dynamic linker satisfies the original intention of calling puts by transferring control to it. For any subsequent calls to puts@plt, the GOT entry already contains the appropriate (patched) address of puts so that the jump at the start of the PLT stub goes directly to puts without involving the dynamic linker (step ➏ in the figure).
    
    <u>**Why using GOT ?</u>** This extra layer of indirectness allows you to avoid creating writable code sections . 
    
- **The .rel.* and .rela.* Sections :** These sections contain informations used by the  linker for performing relocations .
    
    ```bash
     $readelf --relocs main.unstripped 
    
    Relocation section '.rela.dyn' at offset 0x550 contains 8 entries:
      Offset          Info           Type           Sym. Value    Sym. Name + Addend
    000000003db8  000000000008 R_X86_64_RELATIVE                    1140
    000000003dc0  000000000008 R_X86_64_RELATIVE                    1100
    000000004008  000000000008 R_X86_64_RELATIVE                    4008
    000000003fd8  000100000006 R_X86_64_GLOB_DAT 0000000000000000 __libc_start_main@GLIBC_2.34 + 0
    000000003fe0  000200000006 R_X86_64_GLOB_DAT 0000000000000000 _ITM_deregisterTM[...] + 0
    000000003fe8  000400000006 R_X86_64_GLOB_DAT 0000000000000000 __gmon_start__ + 0
    000000003ff0  000500000006 R_X86_64_GLOB_DAT 0000000000000000 _ITM_registerTMCl[...] + 0
    000000003ff8  000600000006 R_X86_64_GLOB_DAT 0000000000000000 __cxa_finalize@GLIBC_2.2.5 + 0
    
    Relocation section '.rela.plt' at offset 0x610 contains 1 entry:
      Offset          Info           Type           Sym. Value    Sym. Name + Addend
    000000003fd0  000300000007 R_X86_64_JUMP_SLO 0000000000000000 puts@GLIBC_2.2.5 + 0
    ```
    
- **The .dynamic Section :** functions as a road map for the operating system and dynamic liker when loading and setting up an ELF binary for execution
    
    Taking a look at the `.dynamic` section
    
    ```bash
    $readelf --dynamic main.unstripped 
    
    Dynamic section at offset 0x2dc8 contains 27 entries:
      Tag        Type                         Name/Value
     0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
     0x000000000000000c (INIT)               0x1000
     0x000000000000000d (FINI)               0x1174
     0x0000000000000019 (INIT_ARRAY)         0x3db8
     0x000000000000001b (INIT_ARRAYSZ)       8 (bytes)
     0x000000000000001a (FINI_ARRAY)         0x3dc0
     0x000000000000001c (FINI_ARRAYSZ)       8 (bytes)
     0x000000006ffffef5 (GNU_HASH)           0x3b0
     0x0000000000000005 (STRTAB)             0x480
     0x0000000000000006 (SYMTAB)             0x3d8
     0x000000000000000a (STRSZ)              141 (bytes)
     0x000000000000000b (SYMENT)             24 (bytes)
     0x0000000000000015 (DEBUG)              0x0
     0x0000000000000003 (PLTGOT)             0x3fb8
     0x0000000000000002 (PLTRELSZ)           24 (bytes)
     0x0000000000000014 (PLTREL)             RELA
     0x0000000000000017 (JMPREL)             0x610
     0x0000000000000007 (RELA)               0x550
     0x0000000000000008 (RELASZ)             192 (bytes)
     0x0000000000000009 (RELAENT)            24 (bytes)
     0x000000000000001e (FLAGS)              BIND_NOW
     0x000000006ffffffb (FLAGS_1)            Flags: NOW PIE
     0x000000006ffffffe (VERNEED)            0x520
     0x000000006fffffff (VERNEEDNUM)         1
     0x000000006ffffff0 (VERSYM)             0x50e
     0x000000006ffffff9 (RELACOUNT)          3
     0x0000000000000000 (NULL)               0x0
    ```
    
    The type of each tag is shown in the second column , for instance the tags for *libc.so.6 shared* library is `NEEDED` so it needs to be loaded when executing the binary
    
- **The .init_array and .fini_array Sections :** The .init_array section contains an array of pointers to functions to use as constructors. Each of these functions is called in turn when the binary is initialized, before main is called. While the aforementioned .init section contains a single startup function that performs some crucial initialization needed to start the executable, .init_array is a data section that can contain as many function pointers as you want, including pointers to your own custom constructors. In gcc, you can mark functions in your C source files as constructors by decorating them with **attribute**((constructor)).
    
    ```bash
    $objdump -d --section=.init_array main.unstripped 
    
    main.unstripped:     file format elf64-x86-64
    
    Disassembly of section .init_array:
    
    0000000000003db8 <__frame_dummy_init_array_entry>:
        3db8:	40 11 00 00 00 00 00 00 
    ```
    
    In this case it only contains a pointer to another default initialization function called `frame_dummy` .
    
    you can notice that we have those values `40 11 00 00 00 00 00 00` , these are simply the little indian speak for the address `0x1140` , i can confirm that by : 
    
    ```bash
    $objdump -d main.unstripped  | grep frame_dummy
    0000000000001140 <frame_dummy>:
    ```
    
    The `.fini_array` section is analogous to `.init_array` except it has arrays of destructor functions 
    
- **The .shstrtab, .symtab, .strtab, .dynsym, and .dynstr Sections :**
    - **.shstrtab :** An array of null terminated strings that contain the names of all the sections in the binary
    - **.symtab :** contains a symbol table , each of which associates a symbolic name with a piece of code or data elsewhere in the binary such as functions or variables
    - **.strtab :** The actual strings containing the symbolic names are located in here
    
    ```bash
    $readelf -p .strtab main.unstripped
    
    String dump of section '.strtab':
      [     1]  Scrt1.o
      [     9]  __abi_tag
      [    13]  crtstuff.c
      [    1e]  deregister_tm_clones
      [    33]  __do_global_dtors_aux
      [    49]  completed.0
      [    55]  __do_global_dtors_aux_fini_array_entry
      [    7c]  frame_dummy
      [    88]  __frame_dummy_init_array_entry
      [    a7]  hello_world.c
      [    b5]  __FRAME_END__
      [    c3]  _DYNAMIC
      [    cc]  __GNU_EH_FRAME_HDR
      [    df]  _GLOBAL_OFFSET_TABLE_
      [    f5]  __libc_start_main@GLIBC_2.34
      [   112]  _ITM_deregisterTMCloneTable
      [   12e]  puts@GLIBC_2.2.5
      [   13f]  _edata
      [   146]  _fini
      [   14c]  __data_start
      [   159]  __gmon_start__
      [   168]  __dso_handle
      [   175]  _IO_stdin_used
      [   184]  _end
      [   189]  __bss_start
      [   195]  main
      [   19a]  __TMC_END__
      [   1a6]  _ITM_registerTMCloneTable
      [   1c0]  __cxa_finalize@GLIBC_2.2.5
      [   1db]  _init
    ```
    
    - The **.dynsym** and **.dynstr** sections are analogous to **.symtab** and **.strtab**, except that they contain symbols and strings needed for dynamic linking rather than static linking.
    These cannot be stripped because they are needed for the dynamic linking
    
    ```bash
    $readelf -p .dynstr main.unstripped
    
    String dump of section '.dynstr':
      [     1]  puts
      [     6]  __libc_start_main
      [    18]  __cxa_finalize
      [    27]  libc.so.6
      [    31]  GLIBC_2.2.5
      [    3d]  GLIBC_2.34
      [    48]  _ITM_deregisterTMCloneTable
      [    64]  __gmon_start__
      [    73]  _ITM_registerTMCloneTable
    ```
    

---

## Program Headers :

The program header provides a *segment view* of the binary , An ELF segment encompasses zero or more sections .

```bash
typedef struct
{
  Elf64_Word	p_type;			/* Segment type */
  Elf64_Word	p_flags;		/* Segment flags */
  Elf64_Off	p_offset;		/* Segment file offset */
  Elf64_Addr	p_vaddr;		/* Segment virtual address */
  Elf64_Addr	p_paddr;		/* Segment physical address */
  Elf64_Xword	p_filesz;		/* Segment size in file */
  Elf64_Xword	p_memsz;		/* Segment size in memory */
  Elf64_Xword	p_align;		/* Segment alignment */
} Elf64_Phdr;
```

```bash
$readelf -W --segments main.unstripped 

Elf file type is DYN (Position-Independent Executable file)
Entry point 0x1060
There are 13 program headers, starting at offset 64

Program Headers:
  Type           Offset   VirtAddr           PhysAddr           FileSiz  MemSiz   Flg Align
  PHDR           0x000040 0x0000000000000040 0x0000000000000040 0x0002d8 0x0002d8 R   0x8
  INTERP         0x000318 0x0000000000000318 0x0000000000000318 0x00001c 0x00001c R   0x1
      [Requesting program interpreter: /lib64/ld-linux-x86-64.so.2]
  LOAD           0x000000 0x0000000000000000 0x0000000000000000 0x000628 0x000628 R   0x1000
  LOAD           0x001000 0x0000000000001000 0x0000000000001000 0x000181 0x000181 R E 0x1000
  LOAD           0x002000 0x0000000000002000 0x0000000000002000 0x0000f4 0x0000f4 R   0x1000
  LOAD           0x002db8 0x0000000000003db8 0x0000000000003db8 0x000258 0x000260 RW  0x1000
  DYNAMIC        0x002dc8 0x0000000000003dc8 0x0000000000003dc8 0x0001f0 0x0001f0 RW  0x8
  NOTE           0x000338 0x0000000000000338 0x0000000000000338 0x000030 0x000030 R   0x8
  NOTE           0x000368 0x0000000000000368 0x0000000000000368 0x000044 0x000044 R   0x4
  GNU_PROPERTY   0x000338 0x0000000000000338 0x0000000000000338 0x000030 0x000030 R   0x8
  GNU_EH_FRAME   0x002014 0x0000000000002014 0x0000000000002014 0x000034 0x000034 R   0x4
  GNU_STACK      0x000000 0x0000000000000000 0x0000000000000000 0x000000 0x000000 RW  0x10
  GNU_RELRO      0x002db8 0x0000000000003db8 0x0000000000003db8 0x000248 0x000248 R   0x1

 Section to Segment mapping:
  Segment Sections...
   00     
   01     .interp 
   02     .interp .note.gnu.property .note.gnu.build-id .note.ABI-tag .gnu.hash .dynsym .dynstr .gnu.version .gnu.version_r .rela.dyn .rela.plt 
   03     .init .plt .plt.got .plt.sec .text .fini 
   04     .rodata .eh_frame_hdr .eh_frame 
   05     .init_array .fini_array .dynamic .got .data .bss 
   06     .dynamic 
   07     .note.gnu.property 
   08     .note.gnu.build-id .note.ABI-tag 
   09     .note.gnu.property 
   10     .eh_frame_hdr 
   11     
   12     .init_array .fini_array .dynamic .got 
```

- **The p_type Field :** Segments of type `PT_LOAD` are intended to be loaded into memory when setting up the process , there are at least two LOAD segments one encompassing the non-writable sections and one for the writable ones .
The `PT_INTERP` segment contains the `.interp` section . which provides the name of the interpreter that is to be used to load the binary.
The `PT_DYNAMIC` segment contains the `.dynamic` section , which tells the interpreter how to parse and prepare the binary for execution .
It’s also worth mentioning the `PT_PHDR` segment, which encompasses the program header table.
- **The p_flags Field :**  The flags specify the runtime access permissions for the segment , `E` executable , `W`  writable , `R` readable .
- **The p_align Field :** it indicates the required memory alignment for the segment

---

## 📚 Essential Resources

- **pwn.college:** https://pwn.college/ — Free RE and binary exploitation course from ASU
- **crackmes.one:** https://crackmes.one/ — Community CrackMe challenges (sorted by difficulty)
- **Nightmare:** https://guyinatuxedo.github.io/ — Learn binary exploitation through CTF write-ups
- **Reverse Engineering for Beginners:** https://beginners.re/ — Free book by Dennis Yurichev
- **OpenSecurityTraining2:** https://p.ost2.fyi/ — x86-64 architecture deep dives