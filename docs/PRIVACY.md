# Privacy and diagnostics

GRAND P2 contains no analytics SDK, network client, account system, telemetry upload, or cloud preset service.

The plug-in maintains only in-process, non-identifying runtime values needed by the interface: MIDI activity and output peak/RMS metering. Those values are discarded when the process exits and are not written to disk or transmitted.

If a crash report is requested from a user, obtain explicit consent before collecting or sharing any DAW, operating-system, plug-in-state, or project information.
