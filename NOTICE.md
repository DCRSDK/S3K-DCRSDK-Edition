This project contains C translations derived from the Sonic Retro Sonic 3 /
Sonic & Knuckles disassembly supplied in `../skdisasm`. Its checked-out commit
is `044fa46725c71187399e13f5ddb70e11d32dc024`.

The original README credits Stealth and community contributors. The source
also contains the original IDA attribution. Preserve those credits with this
project. No new blanket open-source license is asserted for derived game code.

The supplied source README states:

> Any and all content presented in this repository is presented for informational and educational purposes only.
> Commercial usage is expressly prohibited. Sonic Retro claims no ownership of any code in these repositories.

DCRSDK Edition requires a user-supplied original game ROM at runtime. No game
ROM is included. Unlike the base translation, this edition includes custom
artwork and imported Sonic Origins sprite sheets, generated sprite data and
an application icon. Those assets retain their respective owners' rights;
their inclusion does not grant redistribution or commercial-use rights.
The Origins Eggrobo sheet credits Dolphman; the supplied Super Sonic and Sonic
sheets credit Dolphman and Louplayer respectively. Preserve sheet credits.
The Sonic 3 style surfboard sprites in `assets/surfboard` (Sonic on the
board and the board) are from iCloudius's "S3 Surfboard Sprites" mod for
Sonic 3 A.I.R. The surfboard opening follows Sonic Retro's guide "Restore
Surfboard Intro to Sonic 3 Alone" by Inferno Gear, after Fred Bronze's
Sonic 3 Unlocked.

The controller database, `host/pads/padmap_db.c`, holds the mapping lines of
the community SDL_GameControllerDB and of SDL 2's default mappings, under the
zlib licence in `third_party/gamecontrollerdb/LICENSE` (Copyright (C)
1997-2025 Sam Lantinga). Only the mapping lines are used, no SDL code.
