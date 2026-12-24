# R37: raw VMU packages and save preservation

Root cause verified in installed KOS fs_vmu.c: without O_META, opening a
valid package strips its header and presents only the SRAM payload. The
frontend then erroneously parsed that payload as a full package. Existing
files opened for writing could also be wrapped again by VMUFS.

Read complete packages with O_RDONLY|O_META. Write self-built packages with
O_WRONLY|O_CREAT|O_TRUNC|O_META. Check both write length and close status,
because VMUFS commits on close. Use the same VMU slot that loaded the save.

Validate bounded package metadata before KOS parsing. Continue checking
other supported slots if one is invalid; if no valid save loads and an
unreadable existing package was found, disable saving for that session to
preserve it. Only mark SRAM dirty when bytes actually change.

hosttest/vmu_save_check.c contains the production save functions extracted
for this change with mocked VMUFS. Tested exact imported payload loading,
raw open flags, iconless compatibility, unchanged writes, save round-trip,
invalid CRC protection, alternate valid VMU selection, invalid metadata,
and failure on close retaining the dirty flag. All passed.

The supplied PC SRAM's primary and backup competition and game integrity
words and checksums were also checked: all valid. The existing complete
VMI/VMS pair does not need regeneration; reinstall it before running R37
if an older build already replaced it. Physical VMU testing pending.

R36 artwork and R35 rendering/audio settings retained. Standard CDI uses
/cd audio; separately named dcload ELF uses /pc audio and the
A+B+X+Y+Start exit shortcut. The original dcload package audio assets can
be reused with the new ELF.
