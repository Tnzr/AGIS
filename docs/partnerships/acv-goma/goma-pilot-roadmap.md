# Evidence-gated AGIS pilot roadmap for Goma

**Internal status:** draft for Bryan and ACV co-design review; not a commitment, cost quote, deployment plan, partnership agreement, or health program.

## Purpose

Define a feasible first pilot for one smallholder or community greenhouse in the 100 to 500 m² range around Goma, with Africa Community Village (ACV) as a potential co-design partner. The pilot should test whether AGIS can be locally sourced, installed, operated, maintained, and repaired under real constraints before anyone considers scale.

## Positioning and funding path

AGIS is in development, not a finished or investor-ready product. The intended sequence is:

1. Understand stakeholder needs and local operating constraints.
2. Co-design and run careful pilot testing with a host organization.
3. Publish honest evidence, including negative results and unresolved risks.
4. Use validated evidence for investor, grant, and institutional fundraising.

Bryan has been in contact with UNDP and UNESCO while building toward scalable, tangible impact. Those conversations do not imply endorsement, partnership, funding, or procurement. They should not be used as evidence of validation.

## Evidence boundary

The following are **not yet validated**:

- AGIS field performance in tropical highland climates or in DRC
- AGIS suitability at 100 to 500 m²
- Physical hardware operation of the current firmware
- Local material availability, durability, or repairability around Goma
- Current per-unit bill of materials, landed cost, installation cost, or maintenance cost
- Solar/battery sizing, sensor accuracy, sensor lifetime, controller uptime, or water savings
- A delivered local technician/farmer training program
- MeshNet/Nodalba production hardware, radio range, certification, or field networking
- Asculto clinical validation, diagnostic use, or operational health impact

The live AGIS demo and Learn tutorial are useful evaluation aids, but all demo outputs are modeled planning estimates rather than field observations.

## Pilot objective

Install and evaluate one conservative AGIS retrofit controller in an existing greenhouse or protected growing structure, starting near 100 m² unless ACV has a strong reason to begin larger. Expansion toward 500 m² should happen only after evidence gates are passed.

Core questions:

1. Can the controller and sensors be sourced or substituted locally at an acceptable installed cost?
2. Can local technicians assemble, calibrate, operate, and repair the system independently?
3. Does metered irrigation measurably reduce water use or operator time without harming crop outcomes?
4. Is the system robust enough under local power, water, connectivity, security, and maintenance conditions?
5. Should the project stop, revise, repeat, or expand after one crop cycle?

## Workstreams

### A. Core AGIS greenhouse pilot

This is the primary track and must be able to operate without MeshNet, cloud service, AI, or external connectivity.

Current technical baseline:

- ESP32 firmware reads DHT air temperature/humidity and water-flow pulses.
- Firmware controls pump and fan PWM through irrigation-control logic.
- Telemetry is exposed locally through WebSocket/JSON.
- Firmware is build- and simulation-verified only; physical hardware validation is still ahead.
- GreenPrints PCB/schematic designs are published, but no fabricated board has been validated.
- Historical US parts totals are $173.87 minimal and $404.85 complete; neither is a current quote or installed cost.

### B. Optional Nodalba MeshNet connectivity exploration

Separate and non-blocking. Nodalba may eventually help moving telemetry in low-connectivity areas through store-and-forward and multi-gateway concepts, but it is still prototype work. No production unit, RF performance, certification, or working field mesh is claimed. It cannot be a dependency of the first greenhouse pilot.

### C. Optional Asculto health-stakeholder exploration

Separate from the greenhouse. If ACV already works with health stakeholders, Asculto can be introduced only as an open-source education/research prototype for heart- and lung-sound training. It is not a medical device, does not diagnose, and requires clinician review, local governance, and privacy review before any further exploration.

## Indicative timeline

Approximately **24 weeks / 6 months** after site selection, adjusted for season, security, logistics, funding, and ACV availability. Phases overlap where safe, but no evidence gate should be skipped to protect the timeline.

## Phase 0: Scoping and co-design

**Weeks 1 to 3**

Activities:

- Confirm the candidate site, greenhouse type, community/farmer participants, crop, irrigation practice, water source, power availability, security, access, and connectivity constraints.
- Agree roles, data ownership, consent/privacy expectations, success criteria, stop criteria, and whether optional tracks B or C are worth exploring.
- Identify local technician candidates and local suppliers.
- Record baseline water use, operator time, crop practice, and existing maintenance capacity where feasible.

Deliverables:

- Co-design memo and site-selection checklist
- Baseline site notes
- Roles/responsibilities matrix
- Data and consent outline
- Optional-track decision
- Initial risk register

Evidence gate:

- ACV confirms site access and technician/farmer participation.
- Data ownership and consent expectations are documented.
- No cost or deployment commitment is made before the local BOM phase.

Responsibilities:

- ACV: community context, site coordination, farmer participation, local constraints.
- Pioneer: technical scoping, documentation, measurement design.
- Local technicians/farmers: practicality review and constraints.

## Phase 1: Local BOM and adaptation design

**Weeks 3 to 6**

Activities:

- Price the controller configuration from actual supplier quotes, distinguishing controller hardware, sensors, pump/fan interface, power supply, enclosure, wiring, installation labor, spares, and greenhouse structure.
- Identify what can be sourced locally, what must be imported, and what acceptable substitutions exist.
- Design for local repairability: spare parts, connectors, enclosure, cable protection, water exposure, dust, heat, and power interruption.
- Decide whether solar/battery power is necessary or whether existing power is adequate.

Deliverables:

- Local BOM with dated quotes and lead times
- Substitution/gap list
- Installation sketch
- Maintenance and spare-parts plan
- Training outline
- Updated risk register

Evidence gate:

- Critical parts are sourceable or documented substitutes are acceptable.
- Local technicians judge the design repairable.
- No unsafe electrical or water assumptions remain.
- Cost figures come only from real quotes or clearly labeled estimates.

Responsibilities:

- Pioneer: technical options, control design, documentation.
- ACV/local technicians: sourcing, repairability, local installation constraints.
- ACV: farmer/community feasibility and budget boundary.

## Phase 2: Bench validation before field installation

**Weeks 5 to 10**

Activities:

- Flash firmware onto the ESP32 target and test with real sensor and actuator hardware.
- Validate pump PWM behavior, fan response, flow-meter calibration, sensor noise, watchdog/power-loss behavior, telemetry stability, and safe failure modes.
- Test locally available substitute components where possible.
- Train technicians on bench assembly, disassembly, fault injection, and repair before field installation.

Deliverables:

- Bench validation report
- Firmware configuration and wiring notes
- Flow calibration notes
- Telemetry sample
- Failure-mode and repair checklist
- Training materials v0

Evidence gate:

- Sensor readings are plausible against local references.
- Pump/fan control behaves safely.
- Telemetry remains stable in bench conditions.
- A local technician can perform setup, restart, basic fault diagnosis, and component replacement with documentation.

Responsibilities:

- Pioneer: bench validation leadership and firmware fixes.
- Local technicians: supervised assembly and troubleshooting.
- ACV: site-relevant operating constraints and training feedback.

## Phase 3: Pilot installation and commissioning

**Weeks 8 to 16, subject to season and gate closure**

Activities:

- Install one AGIS retrofit unit at the selected site.
- Complete electrical and water safety checks.
- Establish manual override and escalation procedures.
- Begin metered data collection and farmer/technician orientation.

Deliverables:

- Installation log and as-built BOM
- Commissioning checklist
- Safety signoff
- Baseline crop/water/energy observations
- Farmer orientation notes
- Technician training record
- Local troubleshooting and escalation process

Evidence gate:

- Safe installation signoff is complete.
- Manual override works.
- Data collection has started.
- A local technician demonstrates basic maintenance, restart, and escalation procedures.

Responsibilities:

- ACV: site access and community coordination.
- Pioneer: technical supervision and documentation.
- Local technicians: lead installation under supervision.
- Farmers: operational feedback and practical review.

## Phase 4: Monitored operation and adaptation

**Weeks 12 to 24**

Activities:

- Operate through a crop cycle or a meaningful measurement window agreed with ACV.
- Record water applied, pump/fan duty, environmental readings, uptime, manual overrides, maintenance events, part failures, operator time, and farmer feedback.
- Treat crop outcomes as observations unless measured against a clear baseline or comparison practice.
- Adapt documentation, training, control settings, and maintenance procedures based on evidence.

Deliverables:

- Field data log
- Issue/repair log
- Water-use and operator-time measurements
- Adapted maintenance checklist
- Training materials v1
- Farmer/technician feedback summary

Evidence gate:

- Data completeness is adequate for evaluation.
- Repair events are resolved locally or escalation paths are documented.
- Local technician independence checklist is passed.
- ACV and farmers confirm practical fit.

Responsibilities:

- ACV/local technicians: day-to-day operation and maintenance.
- Pioneer: analysis support and open-source documentation updates.
- Farmers: practical operation and feedback.

## Phase 5: Evaluation, handover, and scale decision

**Weeks 20 to 24**

Activities:

- Review actual costs, measured water use, operator time, uptime, maintenance burden, training outcomes, crop observations, and open risks.
- Decide whether to stop, revise, repeat, or expand.
- Publish build and maintenance guidance if the pilot supports it.

Deliverables:

- Evaluation report
- Actual cost record, if ACV permits publication
- Training and handover package
- Maintenance plan
- Updated open-source documentation
- Go/no-go recommendation for a second site or larger size

Evidence gate:

- Field evidence and local maintenance capability are documented.
- Safety, data, privacy, and governance issues are closed.
- No scale decision occurs without explicit ACV agreement.

## Optional Track B gates: Nodalba MeshNet

Scope:

- Bench exploration of typed agricultural telemetry, store-and-forward buffering, and gateway/dongle form factors.
- Mapping AGIS telemetry to a future low-connectivity transport concept.

Required evidence before any field use:

- Continuity/pinout validation and Bryan's hardware approval
- Real hardware validation and a working radio path
- Measured link behavior appropriate to the site
- Security, power, and maintenance plan
- ACV consent for any connectivity or data trial

Non-negotiable boundary:

- The AGIS pilot must run with local control and local/offline logging even if MeshNet is unavailable.
- No RF range, certification, production hardware, or operational mesh claim is made.

## Optional Track C gates: Asculto stakeholder exploration

Scope:

- Education/research demonstration of the listening-training game and explained-report research app.
- Discussion with qualified health stakeholders only if ACV wants a separate exploration.

Required evidence before any further work:

- Clinician review
- Local governance and privacy review
- Clear non-diagnostic labeling
- Agreement that no operational health use is implied

Non-negotiable boundary:

- Asculto is not a medical device and does not diagnose.
- It is not part of the greenhouse pilot's success criteria.

## Key risks

- Insecurity, displacement, access constraints, and logistics around Goma
- Erratic rainfall, degraded soils, crop variability, and seasonal effects
- Local sourcing delays, substitutions, counterfeit or low-quality parts, and maintenance burden
- Power interruptions, water quality, pump wear, sensor drift, and enclosure exposure
- Connectivity constraints and MeshNet hardware immaturity
- Weak baseline measurement or incomplete field data
- Data consent, privacy, ownership, and governance gaps
- Training time, language fit, and local technician availability
- Overclaiming cost, adaptation, water savings, health capability, or readiness to scale

## Open questions for ACV co-design

1. Which site, community, farmer group, crop, and greenhouse type would host the pilot?
2. Should the first installation start near 100 m² and expand only after evidence gates?
3. What water source, pump setup, power supply, security, and physical access conditions exist?
4. Which local suppliers, technicians, spare-parts channels, and repair tools are realistically available?
5. What budget ceiling or funding pathway should shape the BOM before detailed design?
6. Who owns the hardware, telemetry, crop data, and maintenance responsibility after handover?
7. Which languages and literacy levels should training materials use?
8. Is offline/local logging enough for the first pilot, or is connectivity a priority worth a separate bench track?
9. Does ACV want a separate Asculto health-stakeholder exploration, and which clinicians or governance body would review it?
10. What explicit success, revision, and stop criteria should govern the pilot?
