# Milestone 6B requirements revision

The project owner approved this revision for the playable prototype. The
Software Requirements Specification v1.0 remains the historical baseline.

- **FR-10, shared light resource** — The same finite balance represents player life and ability energy. Harmful enemy contact deducts light. Damage that exceeds the remaining balance clamps it to zero. The meter remains the only life and light indicator.
- **FR-13, passive glow** — The player retains a non-consuming passive glow during gameplay. At zero light, the defeat screen replaces gameplay immediately.
- **FR-14, navigation at depletion** — Replaced by immediate defeat at zero. Movement, enemies, drain, and purchased ability effects stop when the run ends. Depletion takes precedence over an exit or victory in the same frame.
- **FR-04 through FR-07 and FR-11 through FR-12** — Ordinary light costs, cumulative drain, affordability checks, the shared HUD meter, and the absence of automatic regeneration still apply during play. Restart begins a fresh run at full light.

The prototype now supports a four-room, one-way campaign with two alternative
routes from Room 1 and a victory exit in Room 4.
