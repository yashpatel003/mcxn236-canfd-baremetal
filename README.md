# MCXN236 CAN-FD (bare metal)

Register-level CAN-FD example for the MCXN236. No SDK drivers.

- CAN1 on P4_15 / P4_16
- TJA1057 transceiver on J13
- 500 kbps nominal / 2 Mbps data, 64-byte frames

## Build

    make ROLE=TX
    make ROLE=RX
