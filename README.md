# File System Implementation

A custom file system implementation in C++ that simulates Unix-like file and directory operations with efficient block-based storage management.

## Overview

This project implements a hierarchical file system from scratch, supporting standard file operations, directory navigation, and memory management. The system operates in both interactive and script modes, making it suitable for both real-time usage and automated testing.

## Features

### Directory Operations
- **mkdir**: Create new directories
- **ls**: List directory contents with proper formatting
- **cd**: Navigate to subdirectories
- **home**: Return to root directory
- **rmdir**: Remove empty directories

### File Operations
- **create**: Create empty files
- **append**: Add data to files with efficient block allocation
- **stat**: Display detailed file and directory statistics
- **cat**: Display complete file contents
- **tail**: Show last N bytes of files
- **rm**: Remove files and reclaim allocated blocks

### System Features
- **Block-based storage**: Efficient memory allocation and deallocation
- **Hierarchical structure**: Support for nested directories
- **Interactive mode**: Real-time command execution
- **Script mode**: Batch processing of commands from files

## Getting Started

### Prerequisites
- C++ compiler (g++ recommended)
- Make utility
- Unix-like environment (Linux/macOS)

### Compilation
```bash
# Compile the program
make

# Clean build files
make clean
```

### Usage

#### Interactive Mode
```bash
./filesys
```
Enter commands interactively. Type commands and press Enter to execute.

#### Script Mode
```bash
./filesys -s <script_filename>
```
Execute commands from a script file in batch mode.

### Example Commands
```bash
mkdir documents
cd documents
create readme.txt
append readme.txt "Hello, World!"
cat readme.txt
stat readme.txt
cd ..
ls
rmdir documents
```

## Author

Mohammed Noureddine  
Northeastern University - Master of Science Computer Science

---