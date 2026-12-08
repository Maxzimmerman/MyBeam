# MyErts

MyErts is a mini version of the **Erlang RunTime System (ERTS)**, modelled on the real
implementation here: https://github.com/erlang/otp

## Why "ERTS" and not "BEAM"?

- **BEAM** is strictly *just the virtual machine* — the thing that fetches, decodes and executes
  bytecode instructions (the interpreter / JIT).
- **ERTS** is the *whole runtime*: the BEAM VM **plus** the schedulers, run queues, memory
  allocators, per-process garbage collector, the process abstraction (heap / stack / mailbox),
  BIFs, I/O and more.

This project has a loader, an interpreter, **processes and a scheduler** — the scheduler and the
process memory model are ERTS concerns, not VM concerns — so it's a mini-ERTS. The VM core lives in
the `beam/` folder, which mirrors real OTP, where the whole emulator sits under
`erts/emulator/beam/` and the built binary is literally called `beam`.

Containment: **ERTS ⊃ BEAM ⊃ `.beam` files.**

## Features

- Load generic beam instructions into specific beam instructions
- Execute those specific beam instructions

## Build & Run projects

Get repo:
```sh
# Clone repo
git clone https://github.com/Maxzimmerman/MyBeam   # (GitHub repo not yet renamed)

# Move inside
cd MyErts
```

1. ERTS runtime (the C build — VM core + loader live under `beam/`)

```sh
cd beam/build

# Create build files
cmake ..

# Build
cmake --build .

# Execute
./beam
```

2. Mix debug project

```sh
cd my_erts

# run
iex -S mix
```

## Modules

### The Loader: Loads the generic beam instructions into specific beam instruction 

Responsibilities:
- Parse BEAM file header ("FOR1" "BEAM")
- Iterate through chunks (Atom, Code, ExpT, etc.)
- Register the module in a global module table (e.g. loaded_modules)

## The Interpreter (the BEAM VM core): Executes BEAM instructions for one process.

Responsibilities:
- Fetch, decode, execute BEAM opcodes
- Manipulate registers, heap, stack
- Perform BEAM operations like move, call, send, receive, etc.
- Count reductions and yield to the scheduler


## Process: Implements the lightweight ERTS process abstraction.

Responsibilities:
- Create/destroy processes (spawn, exit)
- Allocate process-local heap and stack
- Manage mailbox for message passing
- Track reductions, instruction pointer, registers

## Scheduler: Implements cooperative multitasking among processes.

Responsibilities:
- Maintain a run queue of ready processes
- Select next process to run (round-robin or priority)
- Invoke the interpreter
- Handle yield/preemption based on reduction count

## Main runtime: Entry point that ties everything together.

Responsibilities:
- Initialize the runtime system (atom table, memory)
- Load .beam files via loader
- Spawn the initial process (Module:init/0 or equivalent)
- Start the scheduler loop

## Folder structure guideline

```
MYERTS/
│
├── beam/                               # The BEAM VM core + loader (mirrors OTP's erts/emulator/beam/)
│   ├── loader.c                        # The Loader
│   ├── interp.c                        # The BEAM interpreter (VM core)
│   ├── process.c                       # The Process (ERTS)
│   ├── scheduler.c                     # The Scheduler (ERTS)
│   └── ...                             # Other runtime modules
│
├── input_files/                        # Elixir or Erlang files
│   └── first_module.ex                 # Just an input elixir file containing a simple module
│
├── my_erts/                            # An Elixir mix project to debug compiled .beam files
│
├── output_files/                       # Compiled .beam files
│   └── Elixir.FirstModule.beam
```
