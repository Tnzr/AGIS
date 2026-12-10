# Draft reply to Elie Bwira, Africa Community Village

**Internal status:** draft for Bryan's review; not sent.

**Subject:** Re: AGIS feasibility around Goma: scale, cost, adaptation, and training

Dear Elie,

Thank you for the thoughtful questions. We see ACV as a potential co-design partner, not a sales target, so I want to answer directly and avoid overstating what AGIS has already proven. AGIS is an open-source greenhouse monitoring and irrigation controller in development, intended as a retrofit for existing protected growing structures. At this stage, Pioneer Innovations Collective is looking for stakeholders who can help us understand needs, run pilot testing, and generate evidence before investor outreach. We are not presenting AGIS as a finished or investor-ready product.

**Scale and cost.** The public demo at [agis.pioneerinnovations.org](https://agis.pioneerinnovations.org) uses a 100 m² reference greenhouse, so 100 to 500 m² is a reasonable range to co-design around, but we have **not yet validated AGIS in the field at those sizes**. The demo is a planning model, not a deployment result.

The historical parts list distinguishes the controller from the greenhouse structure: about **$173.87 for a minimal controller parts set** and **$404.85 for a complete parts set** including higher-end compute and camera components. Those are historical US parts totals, **not current supplier quotes, DRC landed cost, installation labor, spares, or the cost of the greenhouse structure itself**. I would not want to give you a false per-unit number. The credible next step is to build a local bill of materials with ACV: what can be sourced around Goma, what must be imported, what local technicians can repair, and what the full installed cost becomes.

**Local adaptation.** We cannot yet claim testing in tropical highland climates or with materials available in the Goma region. The IEEE-published AGIS framework emphasizes modular open-source hardware, low-cost sensors, local adaptation, offline-capable control, solar and battery options where appropriate, and connectivity options such as LoRaWAN or satellite where infrastructure is weak. Those are design directions to validate locally, not field results. The control loop is intentionally local-first: it does not depend on a cloud service or AI to irrigate.

The current firmware is build- and simulation-verified: it reads air temperature/humidity and water flow, controls pump and fan output, and exposes local telemetry. It has **not yet run on physical hardware**, so the first pilot step would be bench validation with the actual pump, fan, sensors, power supply, and locally available substitutes before greenhouse installation.

**Capacity building.** Open firmware and hardware are central to the project so local technicians can inspect, repair, and adapt the system rather than wait on a vendor. We do not yet have a proven ACV-specific training program, but the pilot design includes train-the-trainer sessions, farmer orientation, assembly and repair checklists, spare-parts planning, maintenance logs, and a handover test in which a local technician demonstrates that they can operate and repair common failure modes independently. We agree that sustainability after the pilot is the central requirement.

Useful references:

- AGIS firmware and hardware repository: [github.com/Tnzr/AGIS](https://github.com/Tnzr/AGIS)
- Live planning demo: [agis.pioneerinnovations.org](https://agis.pioneerinnovations.org)
- Guided technical tutorial: [agis.pioneerinnovations.org/learn](https://agis.pioneerinnovations.org/learn)
- Pilot-partner data room: [github.com/Tnzr/agis-intelligence/tree/main/data-room](https://github.com/Tnzr/agis-intelligence/tree/main/data-room)
- IEEE SoutheastCon 2025 paper: [doi:10.1109/SoutheastCon56624.2025.10971557](https://doi.org/10.1109/SoutheastCon56624.2025.10971557)

On the broader mission, Pioneer Innovations Collective is building open, locally maintainable infrastructure across food, connectivity, and health, alongside venture work intended to sustain the impact portfolio. Public progress tracking currently reports 2 IEEE publications, 29 public repositories, and working code in 3 of 4 major initiatives. AGIS is the sustainable-agriculture initiative.

A related food-sovereignty example is NourishOS, a recent hackathon prototype whose pilot implementation was for Miami-Dade because that is my locality and where the necessary public data was available. The interactive MVP maps food-access and related food-system conditions across 706 real Miami-Dade census tracts. It is not an international deployment. I am exploring how a future international implementation could bring awareness to food-security needs in developing contexts, and this narrated walkthrough explains the prototype and its significance: [NourishOS walkthrough](https://www.youtube.com/watch?v=xPV_0uMqjvQ).

MeshNet/Nodalba is a separate proof-of-concept connectivity effort for underserved areas; its firmware includes store-and-forward telemetry concepts, but production hardware, radio range, and field networking are not yet validated, so it would be an optional pilot track rather than a dependency. Asculto, in the Medi-AI Connect family, is an open-source heart and lung sound research prototype with a listening-training game; it is not a medical device and does not diagnose. If ACV works with health stakeholders, we could explore that separately as an education and research collaboration with clinician review and local governance, not as part of the greenhouse pilot.

For transparency, I have been in contact with UNDP and UNESCO as part of building toward the next bridge that can turn validated pilots into scalable, tangible impact. Those conversations do not imply endorsement, partnership, or funding. Our sequence is first to understand stakeholder needs, then run careful pilot testing and publish the evidence, and only then use that evidence in investor and institutional fundraising.

A practical next step would be a scoping discussion around one site, crop, water source, power situation, local materials, technician availability, and the success criteria ACV would want measured. From there we could produce a locally costed pilot plan before either side commits to installation.

Best regards,

Bryan Garcia Rodriguez  
Founder, Pioneer Innovations Collective
