# Streaming dependency on floor collision tie-breaking

Confirmed runtime floor tie-breaking behavioural difference, 2026-12-04. See [development note](../../DEVELOPMENT_HISTORY/2026-12-04_MAP_STREAMING_FLOOR_COLLISION.md) for snapshot evidence and runtime A/B test.

`Player_CollideWithMap` selects a floor hit and updates `player_state.map_index` and `record_flag_block`. In the map floor loop the corrected comparison is inclusive (`<=`): a later equal-height hit may replace the earlier candidate. `MapLoad_Update` uses the selected record's `neighbour_origin_index` to request a map and `needs_neighbour_map` to activate it. Consequently collision tie-breaking affects streaming as well as visibility and floor material. Changing the comparison to `<` can leave a streaming record unselected. The Central Tower transition failure was reproduced with the strict comparison and resolved with the inclusive comparison instruction via PNACH.

For a future independent engine, consider explicit transition volumes or swept crossing events, independent of the selected floor triangle, and retain separate visibility and simulation relevance data. This is a design proposal, not an implemented change. Fast-movement trigger tunnelling has not been demonstrated by this incident.


## Instruction provenance

The verified retail ELF contains the strict comparison.
The working retail runtime snapshot contains the inclusive comparison.
The reason for this discrepancy is not yet established.
The inclusive comparison is an experimentally validated bug fix,
not a proven restoration of the original retail instruction.
