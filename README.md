# CS214-Network-file-service
Project 4 of CS214 Systems Programming

By: Jeffrey Lu (jl3925) & Alexander Wong (amw408)

# Run Instructions
From the project root, run `make` to build and make the program. The executables are placed in the `build` directory. To remove all build outputs, run `make clean`

The program is run directly from the project root through `./build/nfsd [port num] [directory]`
- `[port num]` is the port number that the server is run on
- `[directory]` is the path to a directory. All the files in the server are in this directory

# Design Notes
**Concurrency:** nfsd supports multiple concurrent clients. The main thread accepts connections and creates one detached thread per client, and each client may have multiple files open at once.

**Data Structures:** A shared linked list holds one entry per file in the directory, recording its reader count and whether it is open for writing. The list is protected by a single global mutex. Each client also has a private open-file table mapping the descriptor numbers it chose in `OP` to the server's real file descriptors, along with each file's mode. Since only the client's own thread uses this table, it has no lock

**Locking:** The lock is held only while checking or updating a file's status on open and close, and while building a directory listing. It is never held during file or socket I/O, so `RE` and `WR` run without locking.

# Testing Straegy
