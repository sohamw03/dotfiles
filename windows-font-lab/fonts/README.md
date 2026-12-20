# Local font payload

Run `make fonts` from the lab root to download Microsoft's official Segoe UI
Variable archive and unpack it here.

The font binaries and EULA are intentionally ignored by git. The files remain
local, are never installed into `/usr/share/fonts`, and are visible only to
processes launched through `bin/winfont`.
