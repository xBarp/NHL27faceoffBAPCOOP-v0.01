# Development network diagnostics

These diagnostics are for the development build only. They are disabled unless
`CROSSCREASE_NETWORK_DIAGNOSTICS` is set to `1` before the emulator starts. Do not point a
development build at the existing Faceoff installation, its configuration, or its log directory.

## Enable on two PCs

Create the `logs` directory under `_Build\network-diagnostics` and a separate JSONL log file for
each PC inside it. Use a new filename for each run because the logger appends to the selected file.
In PowerShell, set the variables in the same window that launches the development executable:

```powershell
$env:CROSSCREASE_NETWORK_DIAGNOSTICS = '1'
$env:CROSSCREASE_NETWORK_DIAGNOSTICS_FILE = 'C:\path\to\workspace\_Build\network-diagnostics\logs\player1.jsonl'
$env:CROSSCREASE_NETWORK_DIAGNOSTICS_RUN_ID = 'p1-test1'
$env:CROSSCREASE_NETWORK_DIAGNOSTICS_ROLE = 'player1'
& 'C:\path\to\workspace\_Build\network-diagnostics\build\kyty_emulator.exe'
```

On the second PC, use its own development workspace and change the log filename, run ID, and role
to `player2`. Keep the two logs separate; do not write both processes to one file.

The log records guest API calls and host socket operations as JSONL. Each event includes a per-run
sequence, UTC and monotonic timestamps, a thread identifier, call correlation, result/error fields,
socket type and available ports. Hostnames, addresses, URLs, and request/endpoint identifiers are
represented by process-local numeric tags. Opaque NP session-signaling data is not inspected.
Credentials, tokens, cookies, keys, HTTP bodies, and packet payloads are not logged. Output is capped
at 65,536 events and 16 MiB per process; a bounded log ends with a truncation marker if either limit
is reached.

## Disable

Close the development emulator and remove the four variables from that PowerShell window:

```powershell
Remove-Item Env:CROSSCREASE_NETWORK_DIAGNOSTICS -ErrorAction SilentlyContinue
Remove-Item Env:CROSSCREASE_NETWORK_DIAGNOSTICS_FILE -ErrorAction SilentlyContinue
Remove-Item Env:CROSSCREASE_NETWORK_DIAGNOSTICS_RUN_ID -ErrorAction SilentlyContinue
Remove-Item Env:CROSSCREASE_NETWORK_DIAGNOSTICS_ROLE -ErrorAction SilentlyContinue
```

Diagnostics are read once at process startup. Changing variables while the emulator is running
does not enable or disable logging.
