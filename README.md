# CS214-Network-file-service
Project 4 of CS214 Systems Programming

By: Jeffrey Lu (jl3925) & Alexander Wong (amw408)

## Run Instructions
From the project root, run `make` to build and make the program. The executables are placed in the `build` directory. To remove all build outputs, run `make clean`

The program is run directly from the project root through `./build/nfsd [port num] [directory]`
- `[port num]` is the port number that the server is run on
- `[directory]` is the path to a directory. All the files in the server are in this directory

## Design Notes
**Concurrency**: nfsd supports multiple concurrent clients. The main thread accepts connections and creates one detached thread per client, and each client may have multiple files open at once.

**Data Structures:** A shared linked list holds one entry per file in the directory, recording its reader count and whether it is open for writing. The list is protected by a single global mutex. Each client also has a private open-file table mapping the descriptor numbers it chose in `OP` to the server's real file descriptors, along with each file's mode. Since only the client's own thread uses this table, it has no lock

**Locking:** The lock is held only while checking or updating a file's status on open and close, and while building a directory listing. It is never held during file or socket I/O, so `RE` and `WR` run without locking.

**Disconnection:** When a client disconnects, its thread closes all of its open files and releases their status so other clients can open them.

## Testing Strategy

### How tests are run
Tests are run against a live server using `nc` (netcat) as the client. Messages are written with `printf` so the exact bytes, including vertical bars and newlines, are controlled:

```
./build/nfsd 15000 [testdir] &
printf 'OP|W|1|foo|WR|1|5|hello|CL|1|' | nc localhost 15000
```

Each reply is compared against the output expected from the protocol. Concurrency tests use several `nc` sessions open at the same time in separate terminals. All tests were also run with nfsd built with AddressSanitizer to check for memory errors and leaks.

### Protocol correctness
- **Open, write, close, read back:** `OP|W`, `WR`, `CL`, then `OP|R` and `RE` return exactly the data written.
- **Sequential reads:** repeated `RE` messages continue from the previous position, and reading at end of file returns `TX|0||`.
- **Create and truncate:** `OP|W` on a new name creates the file, and on an existing file truncates it.
- **Directory listing:** `LI` shows every file with the correct `r`, `w`, or `-` status, and the length field matches the body exactly. An empty directory returns `TX|0||`.
- **Multiple open files:** one client opens several files under different descriptors and uses them in interleaved order.
- **Leading zeros:** numeric fields such as `RE|001|005|` are accepted.

### Error handling
- **Malformed messages:** unknown message types, missing fields, non-numeric descriptors or lengths, and a `WR` whose data does not match its length or is missing its final bar return `ER|01|`.
- **Missing file:** `OP|R` on a nonexistent file returns `ER|11|`.
- **Descriptor misuse:** `RE`, `WR`, or `CL` on a descriptor that is not open, `RE` on a file opened for writing, `WR` on a file opened for reading, and reusing an open descriptor in `OP` all return errors, and the server keeps running afterward.

### Message boundaries
- **Split messages:** a message sent one byte at a time is processed once it is complete.
- **Several messages at once:** multiple messages sent in a single write are all processed, with replies in order.
- **Large messages:** a `WR` whose data is larger than the server's internal buffer is written correctly, which is verified by reading the file back.

### Concurrency and access rules
- **Concurrent readers:** several clients open the same file for reading and read it independently from their own positions.
- **Exclusive writing:** while one client has a file open for writing, another client's `OP|W` and `OP|R` on it return `ER|14|`.
- **No writing while reading:** while a file is open for reading, `OP|W` from another client returns `ER|13|`.
- **Release on close:** after the holder closes the file, another client can open it.
- **Release on disconnect:** a client that disconnects without closing its files (by ending `nc`) leaves them available to others, and `LI` shows them as `-`.
- **Independent descriptors:** two clients using the same descriptor number for different files do not affect each other.
