# Physical Xbox evidence — `spike5-ab4e307`

- **Verification level: 3 for the WASAPI/OpenAL API path — physical Xbox Series S Dev Mode hardware.**
- Release: `spike5-ab4e307`; package `0.1.6.0`.
- Source: Homedroid `XboxLogs/2026-12-29T04-02-56-821Z`, collected by `sc-console`.

The complete result marker reports device, context, and tone API PASS with
`BACKEND=WASAPI`. OpenAL explicitly logged `Initialized backend "wasapi"` and
`Added "wasapi" for playback`; the device opened on a worker thread, and the
source transitioned through `PLAYING` to `STOPPED`.

**Audible output is not verified.** No human listening result exists, so
`AUDIBLE=NOT_VERIFIED` remains authoritative. This isolated three-second mono
tone does not test streaming, spatial mixing, suspend/resume, rumble, or
integration with LWJGL/the engine.

The retained OpenAL log is an excerpt with verbose device-format records omitted;
the result and SCUWPP logs are complete retrieved files.
