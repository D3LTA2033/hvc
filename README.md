# HV: Hybrid Virtualization Compiler and Virtual Machine

HV (Hybrid Virtualization) is a hybrid C compiler and virtual machine toolchain designed for safe execution, rigorous testing, and high-performance native compilation from a unified source base.

---

## ========================================================
## PROJECT OVERVIEW
## ========================================================

HV compiles C source code to an intermediate representation (HVIR), providing two execution paths:

1. **Virtual Machine Execution** (safe, sandboxed runtime)
2. **Native Compilation** (optimized machine code output)

### Design Objectives

- Safe execution for untrusted or experimental code
- Strong diagnostics and actionable error reporting
- Modern compiler pipeline (Lexer → Parser → IR → Backend)
- Debugging via VM execution
- Fast, fully-optimized native binaries when required

---

## ========================================================
## CORE WORKFLOW
## ========================================================

### Compilation Pipeline

```text
Source Code (.c)
   ↓
Lexer
   ↓
Parser
   ↓
AST
   ↓
Semantic Analysis
   ↓
HVIR (Intermediate Representation)
   ↓
Optimizer
   ↓
Backend
   ├── VM Bytecode → HV Virtual Machine
   └── Native Binary → Executable
```

---

## ========================================================
## FEATURES
## ========================================================

- Custom C-like compiler frontend
- HV Intermediate Representation (HVIR)
- Hybrid execution model (VM + Native)
- Sandboxed Virtual Machine
- Memory-safe execution model (planned/partial)
- Structured, actionable diagnostics
- Multi-stage compiler pipeline
- Extensible backend architecture
- Debug-friendly design
- Cross-platform (Windows, Linux, macOS)

---

## ========================================================
## PROJECT STRUCTURE
## ========================================================

```
HV/
├── include/   (compiler + VM headers)
├── src/       (compiler implementation)
├── stdlib/    (future runtime library)
├── examples/  (sample programs)
├── tests/     (compiler + VM tests)
├── build/     (output binaries)
```

---

## ========================================================
## BUILD INSTRUCTIONS
## ========================================================

### Building with CMake

```bash
cmake -S . -B build
cmake --build build
```

**Output Binary:**  
`hvcompile`

---

## ========================================================
## USAGE
## ========================================================

### CLI Usage Examples

**Compile normally:**
```bash
hvcompile main.c
```

**Run in VM mode:**
```bash
hvcompile main.c --vm
```

**Compile to native binary:**
```bash
hvcompile main.c --native
```

**Compile and execute immediately in VM:**
```bash
hvcompile main.c --run
```

**Run tests inside VM sandbox:**
```bash
hvcompile main.c --test
```

---

## ========================================================
## VM MODE
## ========================================================

- Source is compiled to HV bytecode
- Bytecode is executed in a sandboxed virtual machine
- Memory access is controlled and validated
- Execution limits prevent infinite loops and unhandled crashes
- Used for safe testing and debugging

---

## ========================================================
## NATIVE MODE
## ========================================================

- HVIR is lowered to machine-specific, optimized code
- Produces a standalone, optimized executable
- VM runtime is bypassed completely
- Used for production-quality builds

---

## ========================================================
## DIAGNOSTICS
## ========================================================

- Clear error messages with file, line, and column information
- Early reporting of syntax and semantic errors
- Warnings for potentially unsafe or suspicious code patterns
- Hint system for suggested fixes (planned/partial)
- Output designed for maximum readability and clarity (compared to GCC/Clang)

---

## ========================================================
## VM ARCHITECTURE
## ========================================================

- Register-based virtual machine architecture
- Fixed instruction set (HVISA)
- Memory model with stack and heap
- Sandboxed execution environment
- Deterministic execution semantics

---

## ========================================================
## FUTURE PLANS
## ========================================================

- Just-In-Time (JIT) compilation
- Language server protocol (LSP) integration
- Package manager (`hvpkg`)
- Incremental compilation and caching
- Improved SSA-based IR design
- Advanced optimizer passes
- Support for additional language frontends
- Integrated debugger (step execution in VM)
- Fuzz testing/validation support
- General plugin system for extending compiler passes

---

## ========================================================
## GOAL
## ========================================================

HV is designed to be:

> A safe, modern hybrid compiler that can both execute code securely in a virtual machine and produce high-performance native binaries from the same compilation pipeline.

For users seeking robust safety, modern diagnostics, and versatile deployment from one toolchain, HV aims to set a new standard in C compiler and VM design.

---