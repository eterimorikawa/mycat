# mycat
[![CI](https://github.com/eterimorikawa/mycat/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/eterimorikawa/mycat/actions/workflows/ci.yml)

## Overview

mycat is a lightweight command-line utility inspired by the Unix `cat` command, written in C17 for Linux environments.

The project explores fundamental systems programming concepts through low-level file I/O, POSIX system calls, standard stream handling, and command-line argument parsing.

Developed as an educational project, mycat emphasizes robust error handling, modular architecture, buffered I/O, performance optimization, and automated regression testing.

## Features

- Concatenation of single and multiple files.
- Standard input support, including pipes and the `-` argument.
- Line numbering and nonempty line numbering.
- Suppression of repeated empty lines.
- End-of-line markers.
- Short and long command-line options.
- Binary-safe file processing.
- Low-level POSIX file I/O using `open()`, `read()`, `write()`, and `close()`.
- Robust handling of partial writes, interrupted system calls (`EINTR`), and I/O errors.
- Buffered output to reduce system call overhead.
- Modular architecture with separated argument parsing and file processing.
- Incremental builds using GNU Make.
- Automated regression testing against GNU `cat`.

## Requirements

### Build

- Linux environment with POSIX-compatible APIs and GNU-compatible `getopt_long()`.
- GCC or another C17-compatible compiler.
- GNU Make.

### Testing and Profiling

- Bash.
- GNU Coreutils (`cat`, `dd`, `mktemp`).
- GNU Diffutils (`diff`).
- GNU Grep (`grep`).
- `strace` (optional, for system call analysis).

### Development Environment

The project was developed and tested using:

- Ubuntu 24.04 LTS (WSL2).
- GCC 13.3.0.
- GNU Make 4.3.

## Build

Clone the repository:

```bash
git clone https://github.com/eterimorikawa/mycat.git
cd mycat
```

Build the executable:

```bash
make
```

Remove generated build artifacts:

```bash
make clean
```

Rebuild the project from scratch:

```bash
make clean && make
```

## Usage

General syntax:

```bash
./mycat [OPTION]... [FILE]...
```

Display the contents of a single file:

```bash
./mycat file.txt
```

Concatenate multiple files:

```bash
./mycat file1.txt file2.txt
```

Read from standard input:

```bash
echo "hello world" | ./mycat
```

Combine files and standard input:

```bash
echo "hello world" | ./mycat file1.txt - file2.txt
```

Redirect output to another file:

```bash
./mycat file1.txt file2.txt > combined.txt
```

Number all output lines:

```bash
./mycat -n file.txt
```

Combine multiple options:

```bash
./mycat -nsE file.txt
```

Display help and version information:

```bash
./mycat --help
./mycat --version
```

## Supported Options

| Short Option | Long Option | Description |
|---|---|---|
| `-n` | `--number` | Number all output lines. |
| `-b` | `--number-nonblank` | Number nonempty output lines. Overrides `-n`. |
| `-s` | `--squeeze-blank` | Suppress repeated empty lines. |
| `-E` | `--show-ends` | Display `$` at the end of each newline-terminated line. |
| — | `--help` | Display help information and exit. |
| — | `--version` | Display version information and exit. |

### Additional Behavior

- With no file arguments, mycat reads from standard input.
- A single `-` argument represents standard input.
- `--` marks the end of option parsing.
- Line numbering and line-processing state are preserved across consecutive input files.

### Exit Status

| Code | Description |
|---|---|
| `0` | Successful execution. |
| `1` | An invalid option or an input/output error occurred. |

## Project Structure

```text
mycat/
├── main.c          # entry point and program flow
├── cat.c           # file processing and buffered I/O
├── cat.h           # processing interface and state
├── options.c       # command-line argument parsing
├── options.h       # option definitions and parsing interface
├── tests/
│   └── test.sh     # automated regression tests
├── .github/
│   └── workflows/
│       └── ci.yml        # CI workflow
├── Makefile        # build and test automation
├── .gitignore      # ignored build artifacts
└── README.md       # project documentation
```

The project follows a modular architecture with separated responsibilities:

- `main.c` coordinates option parsing, input processing, and exit status handling.
- `cat.c` implements low-level file I/O, output transformations, buffered writes, and error handling.
- `options.c` handles command-line options, help, and version information.
- Header files define public interfaces and shared data structures, while internal helper functions remain private to their respective modules.

Configuration and processing state are stored separately in `struct options` and `struct state`, allowing processing state to persist across multiple input files.

## Testing

The project includes an automated regression test suite written in Bash. It compares mycat's output and exit statuses against GNU `cat` for supported operations and performs additional checks for error handling and informational options.

Run the test suite:

```bash
make test
```

Alternatively, after building the project:

```bash
./tests/test.sh
```

### Test Coverage

- Basic file concatenation.
- Multiple and empty files.
- Individual and combined command-line options.
- Short and long options.
- Standard input handling.
- State preservation across input files.
- Binary files and files larger than the internal buffer.
- Filenames containing spaces.
- Missing files and directory inputs.
- Invalid command-line options.
- Output write failures using `/dev/full`.
- Exit status validation.
- Basic standard error validation.
- Help and version information.

The test suite creates isolated temporary files using `mktemp` and automatically removes them on exit using Bash's `trap` mechanism.

A summary of passed and failed tests is displayed at the end of execution. The script returns a nonzero exit status if any test fails.

All tests are also executed automatically through GitHub Actions on pushes to `main` and pull requests targeting `main`.

The CI workflow builds the project and runs the test suite on Ubuntu 24.04.

## Performance

### Output Buffering

The initial implementation processed transformed output one byte at a time, resulting in a large number of `write()` system calls when options were enabled.

To reduce system call overhead, an additional 16 KiB output buffer was introduced. Processed data is accumulated in memory and written in larger blocks.

The buffer is flushed when full and after processing each input block, ensuring responsive output when reading from standard input.

The optimization preserves output ordering, partial write handling, and error propagation.

### Benchmark Methodology

The benchmark uses a text file containing 1,000,000 lines (15,000,000 bytes).

Generate the benchmark file:

```bash
yes 'hello kitty :3' | head -n 1000000 > benchmark.txt
```

Measure execution time:

```bash
time ./mycat -n benchmark.txt > /dev/null
time cat -n benchmark.txt > /dev/null
```

Analyze system calls:

```bash
strace -c -e trace=read,write ./mycat -n benchmark.txt > /dev/null
```

Standard output is redirected to `/dev/null` to minimize terminal rendering and output storage overhead.

### Benchmark Results

Measurements were performed on Ubuntu 24.04 LTS (WSL2) using GCC 13.3.0 without compiler optimization flags.

| Metric | Before Optimization | After Optimization |
|---|---:|---:|
| Real time | 1.509 s | 0.135 s |
| User CPU time | 0.722 s | 0.119 s |
| System CPU time | 0.816 s | 0.016 s |
| `write()` calls | 16,000,000 (estimated) | 1,831 (measured) |

### Improvements

- ~ 11.2x faster execution.
- ~ 91% reduction in execution time.
- 51x reduction in system CPU time.
- ~ 99.99% fewer write system calls, based on the estimated baseline.

For comparison, GNU `cat -n` completed the same benchmark in 0.030 seconds after the optimization.

Execution times represent individual benchmark runs rather than averages and may vary depending on hardware, system load, and caching.

### Correctness Verification

The optimized implementation was verified using the automated regression test suite and by comparing its output against GNU `cat` on the benchmark file:

```bash
diff <(cat -n benchmark.txt) <(./mycat -n benchmark.txt)
```

No output differences were detected.

## Limitations

- mycat implements a subset of GNU `cat` functionality and is not intended to be a fully compatible replacement.
- Options such as `-A`, `-e`, `-T`, `-t`, and `-v` are not currently supported.
- The project has been developed and tested on Linux under WSL2. Compatibility with other operating systems has not been verified.
- Performance remains below GNU `cat`, particularly when output transformation options are enabled.
- Nonblocking I/O is not explicitly supported.
- The current implementation does not detect whether an input file and the output destination refer to the same file.
- The automated test suite covers common usage and selected edge cases but does not guarantee complete compatibility with GNU `cat`.

The primary goal of this project is educational: to explore Linux systems programming, low-level I/O, software architecture, testing, and performance optimization rather than reproduce every feature of GNU Coreutils.
