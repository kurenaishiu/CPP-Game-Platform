# Extensible Multiplayer Game Platform in C++

This project, developed for the "Introduction to Network Programming" course, is a fully-featured, extensible online multiplayer game platform built from the ground up in C++ using the Socket API.

The platform supports various turn-based games and currently features implementations of **Gomoku** and **Connect Four**. Its hybrid network architecture utilizes a high-concurrency central lobby server for matchmaking, while the core real-time gameplay occurs over direct Peer-to-Peer (P2P) connections to ensure a low-latency experience.

---

## Key Features & Highlights

* **High-Concurrency Lobby Server (I/O Multiplexing):** To handle numerous simultaneous players logging in, listing users, and forwarding invitations, the server core was implemented using the **`select()` I/O multiplexing model**. This allows a single thread to efficiently manage multiple asynchronous client requests without the complexity and resource overhead of a multi-threaded design.
* **Hybrid Network Architecture:** The design cleverly combines the advantages of both centralized and P2P models. A **centralized lobby server** handles management-related tasks like player state and matchmaking, ensuring data consistency. Latency-sensitive gameplay, however, transitions to a **direct P2P connection** after a match is made, significantly reducing lag and server load.
* **State Machine-based Client:** The client is designed as a state machine with distinct states such as "Lobby Chat" and "Main Menu." Users can transition between states using commands (e.g., `quit`) to perform various actions, ensuring a clear user flow and robust program stability.
* **Extensible Game Logic Framework:** The network communication layer is decoupled from the game logic layer. The core server/client logic is independent of the rules for specific games (Gomoku, Connect Four), allowing new turn-based games to be easily integrated in the future without significant modifications to the underlying network code.

---


## System Architecture & Flow

The operational flow involves complex interactions between the clients and the central lobby server, followed by a transition to a direct P2P link for gameplay. The architecture is detailed in the flowchart below.

### Login:
```mermaid
  sequenceDiagram
    Player->>Server: 啟動程式, 建立 TCP 連線 
    Player->>Server: 登入或註冊
    Note right of Server: 紀錄玩家資訊
    Server->>Player: 登入成功
    Note left of Player: 進入Globl Chat Room
```
### Game matching:
#### Public Room
```mermaid
sequenceDiagram
    Player A->>Server:Create Room
    Note over Server:紀錄房間資訊
    Note left of Player A: Wait in room
    Player B->>Server: 查看 room 
    Server->>Player B:Room list
    Note right of Player B:選加入哪個房間
    Player B->>Server: Room name
    Server->>Player B: Room Port
    Note right of Player B:直接連線 Player A
```
#### Private Room
```mermaid
sequenceDiagram
    Player A->>Server: Create room
    Note over Server:紀錄房間資訊
    Player A->>Server: 邀請 Player B
    Note left of Player A: Wait in room
    Server->>Player B: 轉發邀請
    Note right of Player B: 離開聊天室回應邀請
    Player B->>Server: 接受邀請
    Server->>Player B: Room Port
    Note right of Player B: 直接連線 Player A 
```


---

## Architectural Evolution

This project was developed incrementally over three major phases, with each phase introducing a new architectural concept and building upon the last.

* **Phase 1 (Initial P2P Concept):** The initial prototype explored a fully decentralized Peer-to-Peer architecture. Peer discovery and game invitations were handled via UDP broadcasts, while the core gameplay utilized a reliable TCP connection.

* **Phase 2 (Centralized Lobby for Matchmaking):** To improve stability and user management, the architecture was evolved into a hybrid model. A central, TCP-based Lobby Server was introduced to manage player lists and forward invitations, while the core gameplay remained a direct P2P connection to minimize latency.

* **Phase 3 (Concurrent Server & Full Gameplay Loop):** The final version hardened the Lobby Server by implementing a `select()` based I/O multiplexing model to handle multiple clients concurrently. Additionally, a complete gameplay loop, allowing players to return to the lobby after a match, was finalized.

---

## Build and Run

1. **Start the Lobby Server:**
    ```sh
    cd server
    g++ server.cpp -o server
    ./server
    ```

2.  **Start a Player:**
    In a new terminal window (take userA for example):
    ```sh
    cd userA
    g++ player.cpp -o player
    ./player
    ```
You can start another player to interact with userA

---

## Tech Stack

* C++
* Socket API
* TCP/IP & UDP
* Peer-to-Peer (P2P) Architecture
* Client-Server Architecture
* I/O Multiplexing (`select()`)
* State Machine Design

---

## Source & Acknowledgments

This project originated from the NYCU, "Introduction to Network Programming" course series, taught by Professor **Shyan-Ming Yuan** in Fall 2024.