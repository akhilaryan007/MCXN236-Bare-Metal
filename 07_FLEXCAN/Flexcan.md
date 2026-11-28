# FlexCAN1 Bare-Metal Driver — FRDM-MCXN236

A register-level CAN driver for the NXP FRDM-MCXN236 development board, written from scratch without SDK dependencies. Supports Classical CAN 2.0B with standard 11-bit identifiers in loopback mode for single-board development and testing.

## Hardware


| Item           | Detail                                          |
| -------------- | ----------------------------------------------- |
| Board          | FRDM-MCXN236                                    |
| MCU            | MCX N236, Arm Cortex-M33 @ 150 MHz              |
| CAN Controller | FlexCAN1 (CAN0 is not routed on this board)     |
| Transceiver    | TJA1057GTK/3Z (on-board, active in normal mode) |
| CAN Header     | 4-pin: CANH, CANL, GND, VIO                     |
| CAN Pins       | P4_16 = CAN1_TXD, P4_15 = CAN1_RXD              |


## Configuration


| Parameter         | Value                                    |
| ----------------- | ---------------------------------------- |
| Clock Source      | FRO_HF (internal 48 MHz RC oscillator)   |
| Baud Rate         | 500 kbps                                 |
| Prescaler (BRP)   | 6 (register PRESDIV = 5)                 |
| Time Quanta / Bit | 16                                       |
| SYNC_SEG          | 1 tq (fixed)                             |
| PROP_SEG          | 5 tq (register = 4)                      |
| PHASE_SEG1        | 7 tq (register = 6)                      |
| PHASE_SEG2        | 3 tq (register = 2)                      |
| SJW               | 3 tq (register = 2)                      |
| Sample Point      | 81\.25%                                  |
| Mode              | Loopback (CTRL1.LPB = 1, MCR.SRXDIS = 0) |


### Bit Timing Diagram

```
├─ SYNC ─┼──── PROP_SEG ────┼────── PHASE_SEG1 ──────┼─SP─┼── PHASE_SEG2 ──┤
│  1 tq  │      5 tq        │        7 tq             │ ↑  │     3 tq       │
└────────┴──────────────────┴────────────────────────┴────┴────────────────┘
                                                     Sample
                                                     Point
                                                     81.25%
```

### Switching Baud Rate

All four standard automotive baud rates use the same segment layout. Only the prescaler changes:


| Baud Rate | PRESDIV Register | tq       |
| --------- | ---------------- | -------- |
| 500 kbps  | 5                | 125 ns   |
| 250 kbps  | 11               | 250 ns   |
| 1 Mbps    | 2                | 62\.5 ns |
| 125 kbps  | 23               | 500 ns   |


## Message Buffer Layout

The driver uses 5 of the 32 available FlexCAN message buffers:


| MB # | Direction | ID          | Mask               | Accepts       | Purpose                      |
| ---- | --------- | ----------- | ------------------ | ------------- | ---------------------------- |
| 0    | Tx        | set at send | —                  | —             | General purpose transmit     |
| 1    | Tx        | set at send | —                  | —             | Response messages            |
| 4    | Rx        | 0x123       | 0x1FFC0000 (exact) | Only 0x123    | Door status from BCM         |
| 5    | Rx        | 0x456       | 0x1FFC0000 (exact) | Only 0x456    | Temperature from Climate ECU |
| 6    | Rx        | 0x120       | 0x1FF00000 (range) | 0x120 – 0x12F | Light commands from BCM      |


### ID Filtering

Each Rx MB has a mask register that controls which bits of the incoming ID must match:

* Mask bit = 1 → that ID bit must match exactly
* Mask bit = 0 → that ID bit is "don't care"

The hardware performs the check: `(Incoming_ID XOR MB_ID) AND MASK == 0 → accept`.

## API Reference

### Initialization

```c
void FlexCAN1_Init(void);
```

Performs the full 9-step initialization sequence:

1. Enable FRO_HF clock for FlexCAN1 and PORT4
2. Configure P4_15 (RX) and P4_16 (TX) pin mux
3. Soft reset and enter Freeze Mode
4. Set MCR flags (self-reception ON, individual masks ON)
5. Configure bit timing (500 kbps, loopback)
6. Clear all 32 message buffers
7. Arm Rx MBs with IDs and masks
8. Set Tx MBs to inactive
9. Enable interrupts and exit Freeze Mode

### Transmit

```c
void FlexCAN1_Transmit(uint8_t mb, uint32_t id, const uint8_t *data, uint8_t dlc);
```


| Parameter | Description                            |
| --------- | -------------------------------------- |
| `mb`      | Tx MB index (0 or 1)                   |
| `id`      | Standard 11-bit CAN ID (0x000 – 0x7FF) |
| `data`    | Pointer to 8-byte payload array        |
| `dlc`     | Number of valid data bytes (0 – 8)     |


Write order is enforced internally: Data → ID → CS (CODE=0xC last, as it triggers transmission).

### Receive

```c
uint8_t FlexCAN1_Receive(uint8_t mb, CAN_Msg_t *msg);
```


| Parameter | Description                      |
| --------- | -------------------------------- |
| `mb`      | Rx MB index (4, 5, or 6)         |
| `msg`     | Pointer to output struct         |
| Returns   | 1 = success, 0 = no data or BUSY |


Implements the full lock-read-unlock protocol:

1. Read CS word → locks the MB
2. Check CODE (BUSY → abort and retry, FULL → proceed)
3. Read ID, Data words
4. Read TIMER register → unlocks the MB
5. Clear IFLAG bit

### Message Structure

```c
typedef struct {
    uint32_t id;            // 11-bit standard CAN ID
    uint8_t  data[8];       // Payload bytes
    uint8_t  dlc;           // Data Length Code (0–8)
    uint16_t timestamp;     // Free-running timer snapshot at SOF
} CAN_Msg_t;
```

## Loopback Mode

The driver operates in loopback mode by default. In this mode, the FlexCAN engine internally routes Tx output back to Rx input without reaching the physical bus or transceiver.

Two register bits control it:


| Register | Bit             | Loopback              | Normal Bus             |
| -------- | --------------- | --------------------- | ---------------------- |
| CTRL1    | LPB (bit 12)    | 1                     | 0                      |
| MCR      | SRXDIS (bit 17) | 0 (self-reception ON) | 1 (self-reception OFF) |


### What Loopback Validates

* Driver initialization (clock, pins, bit timing, MB configuration)
* CAN frame construction (SOF, arbitration, CRC, stuffing — all done by hardware)
* ID filtering and mask logic
* Rx MB lock-read-unlock protocol
* Interrupt flag handling (IFLAG1, IMASK1)
* Tx completion detection

### What Loopback Cannot Test

* Real bus arbitration (only one node)
* Physical layer / transceiver behavior
* Bus error handling (ACK errors, bus-off recovery)
* Propagation delay compensation (PROP_SEG not physically exercised)

## Verification Tests

The `main()` function runs four loopback tests:


| Test | Tx ID | Expected Rx MB | Filter Type         | Result                                        |
| ---- | ----- | -------------- | ------------------- | --------------------------------------------- |
| 1    | 0x123 | MB #4          | Exact match         |  Frame stored, CPU reads it                  |
| 2    | 0x456 | MB #5          | Exact match         |  Frame stored, CPU reads it                  |
| 3    | 0x12A | MB #6          | Range (0x120–0x12F) |  Frame stored, CPU reads it                  |
| 4    | 0x999 | None           | No match            |  Rejected by hardware, CPU never interrupted |


Test 4 confirms the filter is working correctly by proving unmatched IDs are silently dropped.

## File Structure

```
flexcan1_loopback/
├── flexcan1_driver.c       // Complete driver: init, Tx, Rx, ISR, main
└── README.md               // This file
```

## Register Map Reference

The driver defines a complete `FLEXCAN_Type` struct covering the standard FlexCAN IP:


| Offset      | Register    | Used By Driver                       |
| ----------- | ----------- | ------------------------------------ |
| 0x000       | MCR         |  Reset, freeze, SRXDIS, IRMQ        |
| 0x004       | CTRL1       |  Bit timing, loopback, clock source |
| 0x008       | TIMER       |  MB unlock (read to release lock)   |
| 0x010       | RXMGMASK    | — (using individual masks instead)   |
| 0x028       | IMASK1      |  Interrupt enable per MB            |
| 0x030       | IFLAG1      |  Interrupt flag per MB (W1C)        |
| 0x034       | CTRL2       | —                                    |
| 0x080–0x27C | RAMn\[128\] |  MB CS, ID, Data words              |
| 0x880–0x8FC | RXIMR\[32\] |  Per-MB individual Rx masks         |


## Switching to Normal Bus Mode

To move from loopback to real two-node communication:

1. Remove `CTRL1_LPB` from the CTRL1 configuration
2. Set `MCR_SRXDIS` in MCR (disable self-reception)
3. Connect the 4-pin CAN header to another node or bus analyzer
4. Ensure both nodes share identical bit timing (500 kbps, same segments)
5. Add 120 Ω termination resistors at each end of the bus

No other driver code changes are required.

## Items to Verify Before Flashing

Before building and downloading to the FRDM-MCXN236:

1. **Pin MUX value**: The driver uses `MUX = 2` for CAN1 on PORT4 pins 15/16. Confirm this in the MCX N23x Reference Manual under the "Port 4 Multiplexing" table.
2. **PORT4 clock register offsets**: `PORT4CLKSEL` at SYSCON + 0x7B4 and `PORT4CLKDIV` at SYSCON + 0x7B8. Cross-check these against the SYSCON register map chapter.
3. **Startup code**: Ensure your project includes the MCXN236 startup file (`startup_MCXN236.s`) and system init (`system_MCXN236.c`) for vector table and core clock setup.

## Future Integration

This CAN driver is designed as the first module in a three-peripheral project:

```
CAN Driver (this)  →  SPI Driver  →  I²C Driver  →  Integrated Demo
```

Planned demo flow:

1. CAN receives a "read sensor" request (loopback or real bus)
2. CPU reads temperature from an I²C sensor (e.g. LM75, TMP102)
3. CPU logs the reading to SPI flash (e.g. W25Q32)
4. CAN sends the temperature value back as a response frame

All three drivers follow the same init pattern: Clock → Pins → Reset → Config → Enable. How is this read me file