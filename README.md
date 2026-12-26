# Citadel System — Distributed Maester Network in C

![Language](https://img.shields.io/badge/Language-C-00599C?style=flat&logo=c&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Linux%20%2F%20POSIX-FCC624?style=flat&logo=linux&logoColor=black)
![Concurrency](https://img.shields.io/badge/Concurrency-Pthreads%20%2B%20fork()-blue?style=flat)
![Networking](https://img.shields.io/badge/Networking-TCP%2FIP%20Sockets-green?style=flat)

**Authors:** Alexia Julià & Pere Grau · **Course:** Operating Systems

**Citadel System (`Maester`)** is a distributed, peer-to-peer systems programming application written in C. Inspired by *Game of Thrones*, each node represents a **Maester** managing a realm's inventory, diplomatic alliances, and inter-realm commerce over a custom binary TCP protocol with multi-hop routing, concurrent worker processes, and file integrity verification.

---

## Engineering Highlights

- **Hybrid Concurrency Model (`pthread` + `fork`)**: Combines POSIX threads for concurrent TCP connection handling, interactive CLI processing, and mission monitoring with a pool of forked child processes (**Envoys**) executing asynchronous network missions.
- **IPC & Synchronization**: Uses unnamed Unix pipes (`pipe()`), `select()`-based mission timeouts, **System V semaphores** (`sys/sem.h`) for worker dispatch, and **POSIX mutexes** (`pthread_mutex_t`) to protect shared state (pledges, envoy pool, shopping lists, and binary inventory).
- **Custom Binary TCP Protocol**: Implements a fixed-size **320-byte frame protocol** featuring 2-byte big-endian payload lengths, checksum validation, ACK/NACK flow control, and chunked binary file transfers (realm sigil images, stock databases, and trade orders) verified via **MD5 checksums**.
- **Multi-Hop Routing & Dynamic Topology**: Supports static routing tables with `DEFAULT` gateway forwarding for indirect realms (`*.*.*.* 0`), automatically upgrading routes to direct peer-to-peer connections once an alliance is established.
- **Fault Tolerance & Graceful Shutdown**: Handles `SIGINT`/`SIGTERM` cleanly, reaps child processes (`waitpid`), releases System V IPC resources, detects unexpected envoy crashes, and notifies allied peers upon disconnection.

---

## System Architecture

Each `Maester` instance operates simultaneously as a **TCP server**, a **TCP client**, an **interactive CLI**, and a **process supervisor** for its pool of `Envoy` worker processes.

```mermaid
flowchart LR
    subgraph NodeA["Maester Node (Main Process)"]
        CLI["Command Loop Thread\n(stdin CLI)"]
        LST["TCP Listener Thread\n(accept -> worker threads)"]
        MON["Envoy Monitor Thread\n(ResponsePipe reader)"]
        STATE[("Shared Realm State\nMutex-protected:\nRoutes, Pledges, Inventory")]

        CLI <--> STATE
        LST <--> STATE
        MON <--> STATE
    end

    subgraph Workers["Forked Child Processes"]
        E1["Envoy #1\n(Mission Worker)"]
        E2["Envoy #N\n(Mission Worker)"]
    end

    CLI -- "MissionPacket Pipe +\nSystem V Semaphore" --> E1
    CLI -- "MissionPacket Pipe +\nSystem V Semaphore" --> E2
    E1 -- "ResponsePacket Pipe" --> MON
    E2 -- "ResponsePacket Pipe" --> MON

    E1 <-- "320-byte TCP Frames" --> Peer["Peer Maester Node(s)\n(Direct or Multi-Hop)"]
    LST <-- "320-byte TCP Frames" --> Peer
```

---

## Custom Binary Protocol

All inter-realm communication uses fixed **320-byte TCP frames** (`Trama`), padded with `$` where unused:

| Field | Size (Bytes) | Description |
| :--- | :---: | :--- |
| `type` | 1 | Frame opcode (e.g., `0x01`, `0x14`, `0x31`, `0x69`) |
| `origin` | 20 | Source endpoint (`<IP>:<Port>`) |
| `dest_kingdom` | 20 | Target realm identifier |
| `data_length` | 2 | Payload length (big-endian unsigned 16-bit integer) |
| `data` | 275 | Payload (metadata or raw binary file chunk) |
| `checksum` | 2 | Frame integrity checksum |

### Supported Frame Types

| Category | Opcodes | Purpose |
| :--- | :--- | :--- |
| **Alliances (Pledges)** | `0x01`, `0x02`, `0x03` | Initiate alliance request, stream sigil file chunks, and send `ACCEPT`/`REJECT` response |
| **Commerce & Trade** | `0x11` – `0x16` | Request ally product catalog, transfer stock DB chunks, submit shopping list, and return order validation (`OK`, `OUT_OF_STOCK`, `UNKNOWN_PRODUCT`) |
| **Control & Errors** | `0x21`, `0x25`, `0x27` | Unknown realm error, unauthorized/unallied access error, and peer disconnect notification |
| **Acknowledgments** | `0x31`, `0x32`, `0x69` | Generic ACK, MD5/file verification ACK, and NACK on corrupted frames |

---

## CLI Commands

Once running, the Maester exposes an interactive shell (`$ `):

| Command | Description |
| :--- | :--- |
| `LIST REALMS` | Displays all known realms in the routing table. |
| `LIST PRODUCTS` | Displays the local realm's inventory ledger (item, stock, weight). |
| `LIST PRODUCTS <REALM>` | Dispatches an envoy to fetch an allied realm's product catalog. |
| `PLEDGE <REALM> <sigil>` | Dispatches an envoy to request an alliance, sending the local sigil file with MD5 verification. |
| `PLEDGE RESPOND <REALM> ACCEPT \| REJECT` | Accepts or rejects an incoming alliance request. |
| `PLEDGE STATUS` | Lists pending, accepted, and rejected alliance requests. |
| `START TRADE <REALM>` | Enters interactive trade mode with an allied realm (requires listing their products first). |
| `ENVOY STATUS` | Displays the real-time state (`FREE`, `ON MISSION`, `OUT OF SERVICE`) of all envoy processes. |
| `EXIT` | Gracefully shuts down envoys, notifies peers, frees resources, and exits. |

### Interactive Trade Subcommands (`(trade)> `)

| Subcommand | Description |
| :--- | :--- |
| `ADD <product> <quantity>` | Adds a product and quantity to the current trade order. |
| `REMOVE <product> <quantity>` | Decreases quantity or removes the product from the trade order. |
| `SEND` | Serializes the shopping list, computes its MD5 checksum, and transmits it to the allied realm. |
| `CANCEL` | Aborts the trade session and releases the assigned envoy. |

---

## Project Structure

```text
SO_P1/
├── README.md
├── maester.c                 # Entry point, signal setup, thread & lifecycle orchestration
├── globals.h                 # Core data structures (Realm, Maester, Envoy, Route, Inventory)
├── makefile                  # Build configuration (-Wall -Wextra -lm -pthread)
├── config/
│   └── configRealm.{c,h}     # .dat configuration parser, directory setup, resource teardown
├── management/
│   ├── inventory.{c,h}       # Binary stock.db loader and trade inventory updates
│   ├── pledgeManager.{c,h}   # Alliance state tracking and request lifecycle
│   └── productsManager.{c,h} # Catalog and shopping list file management
├── network/
│   ├── network.{c,h}         # TCP server/client sockets, multi-hop forwarding, frame handlers
│   ├── trama.{c,h}           # 320-byte binary frame builders and serialization
│   └── envoy.{c,h}           # Forked envoy worker pool, pipe IPC, timeout & crash handling
├── ui/
│   ├── commands.{c,h}        # Command parser, mission dispatcher, interactive trade loop
│   └── userInterface.{c,h}   # Stdin reader and CLI help formatting
├── utils/
│   ├── semaphore.{c,h}       # System V semaphore wrapper
│   └── utilities.{c,h}       # Low-level file I/O, string helpers, safe memory utilities
└── *.dat / *_stock.db / *.png # Sample realm configs, binary inventories, and sigil assets
```

---

## Getting Started

### Prerequisites

- **OS**: Linux (or POSIX-compliant environment supporting System V semaphores and `md5sum`)
- **Compiler & Tools**: `gcc`, `make`, `md5sum`

### Build

```bash
make
```

To clean build artifacts:

```bash
make clean
```

### Configuration File Format (`.dat`)

Each realm is configured via a plain-text `.dat` file:

```text
Cole                  # Realm name
/cole                 # Working directory for received sigils, catalogs & trade lists
2                     # Number of forked Envoy worker processes
192.168.1.3           # Listening IP address
8206                  # Listening TCP port
--- ROUTES ---
DEFAULT 192.168.1.4 8205   # Default gateway for multi-hop forwarding
Greyjoy 192.168.1.4 8205   # Direct neighbor route
Arryn *.*.*.* 0            # Indirect realm (resolved via DEFAULT gateway)
Stark *.*.*.* 0
Tully *.*.*.* 0
```

### Running a Multi-Realm Network

Five sample realm configurations (`stark.dat`, `greyjoy.dat`, `arryn.dat`, `tully.dat`, `cole.dat`) along with binary inventories (`*_stock.db`) and sigil images (`*.png`) are included in the repository root.

Update the IPs in the `.dat` files (e.g., to `127.0.0.1` for local testing) and launch each realm in a separate terminal:

```bash
# Terminal 1
./Maester stark.dat stark_stock.db

# Terminal 2
./Maester greyjoy.dat greyjoy_stock.db

# Terminal 3
./Maester cole.dat cole_stock.db
```

---

## Example Workflow

```text
Maester of Stark initialized. The board is set.
$ LIST REALMS
- Greyjoy
- Tully
- Cole
- Arryn

$ PLEDGE Greyjoy stark.png
# (Greyjoy runs: PLEDGE RESPOND Stark ACCEPT)

$ LIST PRODUCTS Greyjoy
$ START TRADE Greyjoy
Trade with Greyjoy begins.
A direct path is open; your houses are allied, and no intermediaries stand in between.
(trade)> ADD Iron 10
(trade)> SEND
Trade list has been dispatched to greyjoy.
$ ENVOY STATUS
   -  Envoy 1: FREE
$ EXIT
The Maester of Stark signs off. The ravens rest.
```

