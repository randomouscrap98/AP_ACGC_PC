# Wii scripts

Hardware test scripts for the Nintendont fork ([Wii kernel networking rules](../../records/research/20261121_wii-kernel-networking.md)).

- [wii_round.sh](wii_round.sh): one unattended round: loader -> test card -> client test -> kernel log -> remote quit (Wii on the HBC menu first).
- [wii_ap_client.py](wii_ap_client.py): local AP server (GC e2e seed) + the GC client against the Wii's kernel server for 90 s.
- [wii_latency.py](wii_latency.py): read-only latency probe of the kernel link (sequential vs pipelined header reads; kicks the PC client).
